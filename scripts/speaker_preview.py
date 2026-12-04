"""Attended TD1511-C preview with one bounded tone per PCM level."""
import argparse
import io
import os
from pathlib import Path
import queue
import re
import subprocess
import sys
import threading
import time

from battery_console import Cancelled, Console
from battery_lab import Journal
from lab_evidence import file_record, write_json
from lab_serial import ProtocolError, RecordedClient, RecordedSession, SerialTransport
from serial_awake import AwakeLease

LEVELS = (5, 15, 30, 50)
OPERATOR_TIMEOUT = 600
OPERATOR_PORT = 8765
ROOT = Path(__file__).resolve().parents[1]
FIELDS = r"seq=(\d+) percent=(\d+) active=([01]) fault=([01]) pa_on_latch=([01]) end=(\d+) queued=(\d+) muted=(\d+) tick_hz=(\d+)"
STATUS = re.compile(r"\[audio-preview\] " + FIELDS)
SAMPLE = re.compile(r"\[audio-vbat\] phase=(before|load|after) valid=([01]) mv=(\d+) begin=(\d+) end=(\d+)")
LOUDNESS = ("未听见", "偏轻", "合适", "过响", "无法判断")
QUALITY = ("清晰", "失真或爆音", "无法判断")
SCREEN = ("画面正常", "屏闪或黑屏", "疑似重启", "无法判断")


def match_line(pattern, line):
    return pattern.fullmatch(line.rsplit("msh />", 1)[-1].strip())


class SpeakerClient(RecordedClient):
    COMMAND_PATTERN = r"wf_ota status|wf_audio (?:preview|beep (?:5|15|30|50))"
    BOOT_MARKERS = (b"SFBL", b"[product] storage=")

    def state(self, deadline):
        def complete(line):
            sample = match_line(SAMPLE, line)
            return sample is not None and sample[1] == "after"

        lines = self.request("wf_audio preview", complete, deadline=deadline)
        summaries = [m for line in lines if (m := match_line(STATUS, line))]
        if len(summaries) != 1:
            raise ProtocolError("Expected exactly one audio status")
        fields = ("sequence", "percent", "active", "fault", "pa", "end", "queued", "muted", "tick_hz")
        state = dict(zip(fields, map(int, summaries[0].groups())))
        samples = {}
        for line in lines:
            if match := match_line(SAMPLE, line):
                phase, valid, mv, begin, end = match.groups()
                if phase in samples:
                    raise ProtocolError("Duplicate VBAT observation")
                samples[phase] = {"valid": valid == "1", "mv": int(mv), "begin": int(begin), "end": int(end)}
        state["vbat"] = samples
        return state

    def play_once(self, percent):
        deadline = time.monotonic() + 5
        before = self.state(deadline)
        if any(before[k] for k in ("active", "fault", "pa")):
            raise ProtocolError("Audio is busy or did not clean up")
        expected = re.compile(r"\[audio\] beep accepted=([01])")
        lines = self.request(f"wf_audio beep {percent}", lambda line: match_line(expected, line), deadline=deadline)
        replies = [m[1] for line in lines if (m := match_line(expected, line))]
        if replies != ["1"]:
            raise ProtocolError("Missing unique audio acceptance. This tone will not be resent")
        while time.monotonic() < deadline:
            state = self.state(deadline)
            sequence = (before["sequence"] + 1) & 0xffffffff
            if state["sequence"] != sequence or state["percent"] != percent:
                raise ProtocolError("Audio session identity changed")
            if not state["active"]:
                if state["fault"] or state["pa"] or state["end"] != 1 or set(state["vbat"]) != {"before", "load", "after"}:
                    raise ProtocolError(f"Incomplete tone or VBAT report: {state}")
                return state
            self.cancel.wait(.08)
        raise TimeoutError("Missing final audio state")


def device(args):
    from battery_device import port_identity
    from lab_check import load
    from ota_usb_install import plan

    _, candidate = plan(args.package, args.build)
    accepted = load(args.install / "result.json")
    install_binding = load(args.install / "binding.json")
    release = candidate["release"]
    if not accepted.get("passed") or accepted.get("release") != release or any(
            candidate[key]["sha256"] != install_binding[key]["sha256"] for key in ("package", "build")):
        raise ValueError("An accepted wired installation of this build and package is required")
    endpoint = port_identity(args.port, args.location)
    if endpoint != install_binding["endpoint"]:
        raise ValueError("Wired installation endpoint differs")

    def identity():
        current = port_identity(args.port, args.location)
        if current != endpoint:
            raise ValueError("CH340 endpoint changed")
        return current

    return release, endpoint, identity


class FirmwareReplay:
    """Replay command responses emitted by the host build of the Product code."""

    def __init__(self, executable):
        result = subprocess.run([str(executable.resolve()), "--preview-wire"], capture_output=True, timeout=10)
        if result.returncode:
            raise ProtocolError(f"Product command replay failed: {result.stdout.decode('ascii', errors='replace').strip()}")
        responses = result.stdout.split(b">>> ")
        if responses[0] or len(responses) == 1:
            raise ProtocolError("Product replay did not emit command boundaries")
        self.responses = iter(block.split(b"\n", 1) for block in responses[1:])
        self.pending = b""

    def write(self, wire):
        command, response = next(self.responses, (b"", b""))
        if self.pending or wire.strip() != command.strip():
            raise ProtocolError(f"Product replay expected {command!r}, got {wire!r}")
        self.pending = response
        return len(wire)

    def read(self, size):
        chunk, self.pending = self.pending[:size], self.pending[size:]
        return chunk


def install_candidate(console, args):
    from ota_usb_install import plan

    _, candidate = plan(args.package, args.build)
    release = candidate["release"]
    console.prompt("install", f"候选 {release} 已完成离线核验。已获当次授权且现场就绪后，确认开始有线安装。", OPERATOR_TIMEOUT)
    command = [sys.executable, "-B", str(ROOT / "scripts/ota_usb_install.py"), "install",
               "--package", str(args.package.resolve()), "--build", str(args.build.resolve()),
               "--stable-package", str(args.stable_package.resolve()), "--host-tools", str(args.host_tools.resolve()),
               "--port", args.port, "--location", args.location, "--authorized", args.authorized, "--allow-time-sync"]
    console.lock_cancellation()
    try:
        console.stage("install", "running")
        console.announce("正在核对串口、设备前态和写入条件。请保持 USB 和电池连接。")
        console.journal.event("installation_started", release=release, command=command)
        directory = follow_install(console, command)
        console.stage("install", "complete")
        console.announce(f"{release} 安装和 RTC 核对通过，正在准备分档试听。")
        return directory
    finally:
        console.unlock_cancellation()


def follow_install(console, command):
    lines = queue.Queue()
    directory = None
    current_phase = None
    with subprocess.Popen(command, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          encoding="utf-8", errors="replace", env=dict(os.environ, PYTHONIOENCODING="utf-8"),
                          creationflags=getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0)) as process:
        def read_output():
            for line in process.stdout:
                lines.put(line.strip())
            lines.put(None)

        reader = threading.Thread(target=read_output, daemon=True)
        reader.start()
        try:
            while True:
                if directory is not None:
                    for key, label in (("after", "正在核对稳定启动、RTC 和运行记录。"),
                                       ("media", "正在有线写入、校验和试启动，请保持双供电。"),
                                       ("before", "正在读取安装前态。")):
                        if (directory / f"job-{key}").is_dir():
                            if current_phase != key:
                                current_phase = key
                                console.announce(label)
                            break
                try:
                    line = lines.get(timeout=.2)
                except queue.Empty:
                    continue
                if line is None:
                    break
                print(line, flush=True)
                if "等待唤醒，请短按 KEY1 一次" in line:
                    console.announce("现在请短按手表 KEY1 一次，等待串口回执。")
                elif directory is None:
                    path = Path(line)
                    if path.is_absolute() and path.is_relative_to(ROOT / "artifacts/ota-usb-install"):
                        directory = path
                        console.journal.event("installation_directory", path=str(directory))
        except KeyboardInterrupt:
            console.announce("有线安装尚未结束，正在等候设备安全退出。")
            process.wait()
            raise
        status = process.wait()
    if status or directory is None:
        detail = "未取得成功的有线安装记录"
        if directory is not None:
            record = directory / "result.json"
            if record.exists():
                from lab_check import load
                detail = load(record).get("error", detail)
        raise ProtocolError(f"安装已停止：{detail}。")
    return directory


def run(args):
    binding = {"simulation": args.simulate}
    if not args.simulate:
        binding.update(authorization=args.authorized, package=file_record(args.package),
                       build=file_record(args.build), tool=file_record(Path(__file__).resolve()))
    journal = Journal(args.out, binding=binding, mode="speaker-preview")
    install_on_page = args.install is None
    phases = [("install", "有线安装")] if install_on_page else []
    phases.extend((str(level), f"PCM 峰值 {level}%") for level in LEVELS)
    phases.append(("reminder", "最低提醒档"))
    report = {"simulation": args.simulate, "levels": [], "reminder": None}

    def rounds(console, play):
        for level in LEVELS:
            key = str(level)
            console.prompt(key, f"保持相同摆位与距离。确认就绪后准备亮屏，并播放一次 {level}% 短音。", OPERATOR_TIMEOUT)
            observation = play(level)
            row = {"percent": level, "device": observation}
            report["levels"].append(row)
            for field, prompt, options in (("loudness", "这一档的响度如何？", LOUDNESS),
                                           ("quality", "声音是否清晰？", QUALITY),
                                           ("screen", "屏幕是否出现闪烁、黑屏或重启？", SCREEN)):
                row[field] = console.prompt(key, prompt, OPERATOR_TIMEOUT, choices=options)
                if console.cancelled.is_set():
                    return
                if row[field] in ("过响", "失真或爆音", "屏闪或黑屏", "疑似重启", "无法判断") and not (
                        field == "quality" and row.get("loudness") == "未听见" and row[field] == "无法判断"):
                    report["stopped_after"] = level
                    report["stop_reason"] = row[field]
                    return
            console.stage(key, "complete")

    with Console(journal, phases, port=OPERATOR_PORT, mode="TD1511-C 喇叭分档试听") as console:
        print(console.url, flush=True)
        try:
            if args.simulate:
                console.prompt("install", "离线演练。确认后模拟有线安装。", OPERATOR_TIMEOUT)
                console.stage("install", "running")
                console.announce("正在模拟有线安装和 RTC 核对。")
                if console.cancelled.wait(.5):
                    raise Cancelled("离线安装演练已取消")
                console.stage("install", "complete")
                with (journal.directory / "simulated-uart.bin").open("xb") as raw:
                    client = SpeakerClient(FirmwareReplay(args.firmware_replay), raw, journal, console.cancelled)
                    rounds(console, client.play_once)
            else:
                if install_on_page:
                    args.install = install_candidate(console, args)
                release, endpoint, identity = device(args)
                report.update(release=release, endpoint=endpoint, installation=file_record(args.install / "result.json"))
                session = RecordedSession(journal, SerialTransport(args.port), console.cancelled, SpeakerClient,
                                          identity=identity, timeout=2)
                try:
                    with session as client:
                        firmware = re.compile(rf"\[ota-usb\] protocol=1 slot=[AB] release={release} trial=0 services=1")

                        def play(level):
                            # Keep the same serial session, with a fresh bounded screen hold per tone.
                            # Long operator waits occur with no screen lease held.
                            client.last_bytes.clear()
                            client.drain()
                            lease = AwakeLease(client, identity)
                            try:
                                console.announce("正在准备亮屏并核对设备状态。")
                                lease.start(lambda: console.announce("现在请短按手表 KEY1 一次。"))
                                client.request("wf_ota status", lambda line: match_line(firmware, line))
                                return client.play_once(level)
                            finally:
                                # The cancellation flag stops playback commands, not cleanup of our token.
                                lease.client.cancel = threading.Event()
                                lease.close()

                        rounds(console, play)
                finally:
                    report["port_closed"] = session.port_closed
            if "stopped_after" in report:
                outcome = "error"
                message = f"{report['stopped_after']}% 档：{report['stop_reason']}，已停止升档。"
            elif console.cancelled.is_set():
                outcome, message = "cancelled", "操作者已取消，本轮停止。"
            else:
                try:
                    choices = tuple(f"{level}%" for level in LEVELS) + ("没有合适档位", "无法判断")
                    report["reminder"] = console.prompt("reminder", "请选择适合用作提醒的最低档。",
                                                       OPERATOR_TIMEOUT, choices=choices)
                except TimeoutError:
                    report["reminder"] = "未在限时内选择"
                console.stage("reminder", "complete")
                outcome, message = "passed", f"四档观察已保存。最低提醒档：{report['reminder']}。"
        except TimeoutError as error:
            outcome, message = "timeout", ("等待操作者确认超时，本轮已停止。" if str(error) == "Operator confirmation expired"
                                           else f"超时，已停止：{error}")
            report["error"] = repr(error)
        except KeyboardInterrupt:
            outcome, message = "cancelled", "本轮已由主机终止。"
        except Exception as error:
            outcome, message = "error", str(error)
            if console.cancelled.is_set():
                outcome = "cancelled"
            report["error"] = repr(error)
        report["outcome"] = console.seal(outcome)
        report["detail"] = message
        write_json(args.out / "result.json", report)
        console.finish(outcome, message)
        print(message, flush=True)
        print("结果页将继续保留。按 Ctrl+C 关闭协作页。", flush=True)
        try:
            while True:
                time.sleep(.5)
        except KeyboardInterrupt:
            pass
    return int(report["outcome"] != "passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--simulate", action="store_true")
    parser.add_argument("--firmware-replay", type=Path, help="CTest Product audio executable for offline simulation")
    parser.add_argument("--package", type=Path)
    parser.add_argument("--build", type=Path)
    parser.add_argument("--install", type=Path)
    parser.add_argument("--stable-package", type=Path)
    parser.add_argument("--host-tools", type=Path)
    parser.add_argument("--port", default="COM5")
    parser.add_argument("--location", default="1-1.1")
    parser.add_argument("--authorized")
    args = parser.parse_args()
    if args.simulate:
        if not args.firmware_replay or any((args.package, args.build, args.install, args.stable_package, args.host_tools, args.authorized)):
            parser.error("Simulation takes --firmware-replay and no device inputs")
    elif args.firmware_replay or not all((args.package, args.build, args.authorized)) or not (
            (args.install and not (args.stable_package or args.host_tools)) or
            (not args.install and args.stable_package and args.host_tools)):
        parser.error("Device preview requires --package, --build, --authorized and either --install or --stable-package with --host-tools")
    return run(args)


if __name__ == "__main__":
    sys.exit(main())
