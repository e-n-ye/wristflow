"""Attended TD1511-C preview with one bounded tone per PCM level."""
import argparse
from pathlib import Path
import re
import sys
import time

from battery_console import Console
from battery_lab import Journal
from lab_evidence import file_record, write_json
from lab_serial import ProtocolError, RecordedClient, RecordedSession, SerialTransport
from serial_awake import AwakeLease

LEVELS = (5, 15, 30, 50)
FIELDS = r"seq=(\d+) percent=(\d+) active=([01]) fault=([01]) pa_on_latch=([01]) end=(\d+) queued=(\d+) muted=(\d+) tick_hz=(\d+)"
STATUS = re.compile(r"\[audio-preview\] " + FIELDS)
SAMPLE = re.compile(r"\[audio-vbat\] phase=(before|load|after) valid=([01]) mv=(\d+) begin=(\d+) end=(\d+)")
LOUDNESS = ("未听见", "偏轻", "合适", "过响", "无法判断")
QUALITY = ("清晰", "失真或爆音", "无法判断")
SCREEN = ("画面正常", "屏闪或重启", "无法判断")


def match_line(pattern, line):
    return pattern.fullmatch(line.rsplit("msh />", 1)[-1].strip())


class SpeakerClient(RecordedClient):
    COMMAND_PATTERN = r"wf_ota status|wf_audio (?:preview|beep (?:5|15|30|50))"
    BOOT_MARKERS = (b"SFBL", b"[product] storage=")

    def state(self, deadline):
        lines = self.request("wf_audio preview", lambda line: match_line(STATUS, line), deadline=deadline)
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


def run(args):
    release, endpoint, identity = (0, None, None) if args.simulate else device(args)
    binding = {"simulation": args.simulate, "release": release, "endpoint": endpoint}
    if not args.simulate:
        binding.update(authorization=args.authorized, package=file_record(args.package),
                       installation=file_record(args.install / "result.json"),
                       tool=file_record(Path(__file__).resolve()))
    journal = Journal(args.out, binding=binding, mode="speaker-preview")
    phases = [(str(level), f"PCM 峰值 {level}%") for level in LEVELS]
    report = {"release": release, "simulation": args.simulate, "levels": []}

    def rounds(console, play, ensure):
        def keep_awake():
            ensure(15)
            console.cancelled.wait(.10)

        for level in LEVELS:
            key = str(level)
            console.prompt(key, f"保持相同摆位与距离。准备好后确认，随即播放一次 {level}% 短音。", 90, pump=keep_awake)
            ensure(15)
            observation = play(level)
            row = {"percent": level, "device": observation}
            report["levels"].append(row)
            for field, prompt, options in (("loudness", "这一档的响度如何？", LOUDNESS),
                                           ("quality", "声音是否清晰？", QUALITY),
                                           ("screen", "屏幕是否出现闪烁、黑屏或重启？", SCREEN)):
                row[field] = console.prompt(key, prompt, 90, pump=keep_awake, choices=options)
                if console.cancelled.is_set():
                    return
                if row[field] in ("过响", "失真或爆音", "屏闪或重启", "无法判断") and not (
                        field == "quality" and row.get("loudness") == "未听见" and row[field] == "无法判断"):
                    report["stopped_after"] = level
                    return
            console.stage(key, "complete")

    with Console(journal, phases, mode="TD1511-C 喇叭分档试听") as console:
        print(console.url, flush=True)
        try:
            if args.simulate:
                rounds(console, lambda level: {"simulated": True}, lambda seconds: None)
            else:
                session = RecordedSession(journal, SerialTransport(args.port), console.cancelled, SpeakerClient,
                                          identity=identity, timeout=2)
                try:
                    with session as client:
                        lease = AwakeLease(client, identity, seconds=120)
                        try:
                            lease.start(lambda: print("等待唤醒，请短按 KEY1 一次。", flush=True))
                            firmware = re.compile(rf"\[ota-usb\] protocol=1 slot=[AB] release={release} trial=0 services=1")
                            client.request("wf_ota status", lambda line: match_line(firmware, line))
                            rounds(console, client.play_once, lease.ensure)
                        finally:
                            lease.close()
                finally:
                    report["port_closed"] = session.port_closed
            outcome = "error" if "stopped_after" in report else "passed"
            if console.cancelled.is_set():
                outcome = "cancelled"
            message = (f"已停止升档，最后一档 {report['stopped_after']}%。" if "stopped_after" in report
                       else "四档观察已保存，请回报最适合作为提醒的档位。")
        except Exception as error:
            outcome, message = "error", str(error)
            if console.cancelled.is_set():
                outcome = "cancelled"
            report["error"] = repr(error)
        report["outcome"] = console.seal(outcome)
        write_json(args.out / "result.json", report)
        console.finish(outcome, message)
    return int(report["outcome"] != "passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--simulate", action="store_true")
    parser.add_argument("--package", type=Path)
    parser.add_argument("--build", type=Path)
    parser.add_argument("--install", type=Path)
    parser.add_argument("--port", default="COM5")
    parser.add_argument("--location", default="1-1.1")
    parser.add_argument("--authorized")
    args = parser.parse_args()
    if not args.simulate and not all((args.package, args.build, args.install, args.authorized)):
        parser.error("Device preview requires --package, --build, --install, and --authorized")
    return run(args)


if __name__ == "__main__":
    sys.exit(main())
