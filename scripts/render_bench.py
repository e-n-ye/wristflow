"""Capture fixed rendering scenarios from the verified USB board."""

import argparse
import json
from pathlib import Path
import re
import threading
import time

from battery_device import port_identity
from battery_lab import Journal
from lab_evidence import write_json
from lab_serial import ProtocolError, RecordedClient, RecordedSession, SerialTransport
from serial_awake import AwakeLease, MAX_SECONDS


SCENES = ("menu", "menu-images", "watch", "cards", "activity-overview", "activity-metrics", "breathing")
STATUS = re.compile(r"\[ota-usb\] protocol=1 slot=([AB]) release=(\d+) trial=(\d+) services=(\d+)")
END = re.compile(r"\[bench\] end error=(\w+)")
FRAME = re.compile(r"\[bench\] \d+(?:,\d+){7}")


def clean(line):
    return line.rsplit("msh />", 1)[-1].strip()


def clock(lines):
    # sysinfo prints HPSYS first, then LPSYS and BLESYS with different HCLKs.
    fields = {key: next((line[len(key) + 1:].strip() for line in lines if line.startswith(key + ":")), None)
              for key in ("HCLK", "MPI1", "MPI2", "Bandwidth", "pm current run mode")}
    if None in fields.values() or not any("Power Management Mode" in line for line in lines):
        raise ProtocolError("Incomplete sysinfo or pm_dump receipt")
    return fields


def parse_run(lines, scene):
    clean_lines = [clean(line) for line in lines]
    before = clean_lines.index("[bench] snapshot=before")
    request = clean_lines.index(f"[bench] request scene={scene}")
    after = clean_lines.index("[bench] snapshot=after")
    if not before < request < after or clean_lines.count("[bench] end error=none") != 1:
        raise ProtocolError("Bench aborted or snapshot markers are out of sequence")
    pre, post = clock(clean_lines[before:request]), clock(clean_lines[after:])
    prefix = f"[bench] result scene={scene} "
    result = next((line for line in clean_lines[after:] if line.startswith(prefix)), "")
    count = re.search(r" frames=(\d+)$", result)
    frames = [line for line in clean_lines[after:] if FRAME.fullmatch(line)]
    phases = [line for line in clean_lines[after:] if line.startswith("[bench] phase=")]
    if scene == "breathing":
        expected_phases = ("start",)
    else:
        expected_phases = ("drag", "snap") if scene in ("watch", "cards") else ("drag",)
    if (not count or not 1 < len(frames) == int(count[1]) <= 512 or
            tuple(line.split()[1].split("=")[1] for line in phases) != expected_phases):
        raise ProtocolError("Missing or inconsistent frame export")
    return {"scene": scene, "before": pre, "after": post, "clock_changed": pre != post,
            "result": result, "phases": phases, "frame_count": len(frames)}


class BenchClient(RecordedClient):
    COMMAND_PATTERN = r"wf_ota status|wf_bench (?:" + "|".join(SCENES) + ")"

    def status(self, release):
        lines = self.request("wf_ota status", lambda line: STATUS.fullmatch(clean(line)))
        records = [match.groups() for line in lines if (match := STATUS.fullmatch(clean(line)))]
        if len(records) != 1 or records[0][1:] != (str(release), "0", "1"):
            raise ProtocolError("Expected the identified stable release with healthy services")
        return records[0][0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--location", required=True)
    parser.add_argument("--release", required=True, type=int)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--scene", required=True, action="append", choices=SCENES)
    parser.add_argument("--repeat", type=int, choices=(1, 2, 3), default=1)
    args = parser.parse_args()

    seconds = max(60, 25 + 18 * len(args.scene) * args.repeat)
    if seconds >= MAX_SECONDS:
        parser.error("拆分场景批次，使单次采集保持在 20 分钟以内")
    endpoint = port_identity(args.port, args.location)

    def same_endpoint():
        actual = port_identity(args.port, args.location)
        if actual != endpoint:
            raise ProtocolError("Board endpoint changed")
        return actual

    report = {"kind": "render-bench", "endpoint": endpoint, "release": args.release, "groups": [], "passed": False}
    output = args.out.resolve()
    journal = Journal(output, binding=report.copy(), mode="render-bench")
    session = RecordedSession(journal, SerialTransport(args.port), threading.Event(), BenchClient,
                              identity=same_endpoint, timeout=16)
    try:
        with session as client:
            lease = AwakeLease(client, same_endpoint, seconds=seconds)
            try:
                lease.start(lambda: print("等待唤醒，请短按 KEY1 一次。", flush=True))
                report["slot"] = client.status(args.release)
                for scene in args.scene:
                    for group in range(1, args.repeat + 1):
                        lease.ensure(18)
                        lines = client.request(f"wf_bench {scene}", lambda line: END.fullmatch(clean(line)))
                        report["groups"].append({"group": group, **parse_run(lines, scene)})
                        time.sleep(.6)  # Let the normal return-to-watchface transition finish.
                lease.ensure(18)
                if client.status(args.release) != report["slot"]:
                    raise ProtocolError("Running slot changed during collection")
            finally:
                lease.close()
        report["passed"] = True
    except (Exception, KeyboardInterrupt) as exc:
        report["error"] = repr(exc)
    report["port_closed"] = session.port_closed
    write_json(output / "bench.json", report)
    print(json.dumps(report, indent=2))
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
