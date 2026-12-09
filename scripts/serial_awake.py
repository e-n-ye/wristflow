"""Wake Product and hold its display temporarily through the board's USB UART."""

import argparse
import json
from pathlib import Path
import re
import secrets
import threading
import time

from battery_device import port_identity
from battery_lab import Journal
from lab_evidence import write_json
from lab_serial import ProtocolError, RecordedClient, RecordedSession, SerialTransport


MAX_SECONDS = 1200
TOKEN = r"(?!00000000)[0-9a-f]{8}"


def hold_seconds(text):
    seconds = int(text)
    if not 1 <= seconds <= MAX_SECONDS:
        raise argparse.ArgumentTypeError(f"Expected 1..{MAX_SECONDS} seconds")
    return seconds


class AwakeClient(RecordedClient):
    can_renew = False
    COMMAND_PATTERN = rf"wf_awake (?:(?:start|renew) {TOKEN} [1-9][0-9]{{0,3}}|stop {TOKEN})"
    BOOT_MARKERS = (*RecordedClient.BOOT_MARKERS, b"SFBL", b"RT-Thread")

    def _action(self, command, token, accepted, *, drain_before=True):
        response = re.compile(rf"\[wf-awake\] token={re.escape(token)} result=([a-z_]+)$")

        def match(line):
            return response.search(line.strip())

        lines = self.request(command, match, drain_before=drain_before)
        results = [reply[1] for line in lines if (reply := match(line))]
        if len(results) != 1:
            raise ProtocolError("Expected one fresh display response for this token")
        if results[0] not in accepted:
            raise ProtocolError(f"Product rejected the display request: {results[0]}")
        marker = f"[wf-awake] token={token} renew=1"
        self.can_renew = self.can_renew or any(line.strip().endswith(marker) for line in lines)
        return results[0]

    def start(self, token, seconds, *, drain_before=True):
        if type(seconds) is not int or not 1 <= seconds <= MAX_SECONDS:
            raise ValueError(f"Temporary screen hold must be 1–{MAX_SECONDS} seconds")
        return self._action(f"wf_awake start {token} {seconds}", token, {"active"}, drain_before=drain_before)

    def renew(self, token, seconds):
        return self._action(f"wf_awake renew {token} {seconds}", token, {"renewed"})

    def stop(self, token):
        return self._action(f"wf_awake stop {token}", token, {"stopped", "inactive"})

    def send_line_boundary(self, event):
        self.journal.event(event, raw_offset=self.raw.tell())
        # MSH accepts CR and LF independently. Interrupted probes leave no command text.
        wire = b"\r\n"
        if self.transport.write(wire) != len(wire):
            raise ProtocolError("Partial MSH line boundary")

    def synchronize(self, identity):
        identity()
        if self.cancel.is_set():
            raise ProtocolError("Wake synchronization cancelled")
        start_offset = len(self.buffer)
        self.send_line_boundary("wake_sync")
        deadline = time.monotonic() + 1.5
        while time.monotonic() < deadline:
            if self.cancel.is_set():
                raise ProtocolError("Wake synchronization cancelled")
            if self.read_chunk() and self.buffer.find(b"msh />", start_offset) >= 0:
                identity()
                self.journal.event("wake_sync_ready", raw_offset=self.raw.tell())
                return
        raise TimeoutError("唤醒后未收到 MSH 提示符")


class AwakeLease:
    """Use the already owned UART and the same token until exit or handoff."""

    def __init__(self, client, identity, *, seconds=120):
        self.source = client
        self.client = AwakeClient(client.transport, client.raw, client.journal, client.cancel, timeout=5)
        self.identity = identity
        self.seconds = seconds
        self.token = f"{secrets.randbelow(0xffffffff) + 1:08x}"
        self.started = self.deadline = 0
        self.attempted = False

    def start(self, prompt, *, before_request=None):
        self.identity()
        client = self.client
        started = time.monotonic()
        next_probe = started
        prompted = False
        while time.monotonic() < started + 25:
            if client.cancel.is_set():
                raise ProtocolError("Wake wait cancelled")
            now = time.monotonic()
            if now >= started + 1.5 and not prompted:
                prompt()
                prompted = True
            if now >= next_probe:
                self.identity()
                client.send_line_boundary("wake_probe")
                next_probe = now + .75
            if client.read_chunk():
                client.journal.event("wake_bytes", prompted=prompted)
                client.synchronize(self.identity)
                if before_request is not None:
                    before_request(self.token)
                self.started = time.monotonic()
                self.attempted = True
                self._request_window()
                return
        raise TimeoutError("等待唤醒超时，串口没有回传字节")

    def _request_window(self):
        sent = time.monotonic()
        self.client.start(self.token, self.seconds)
        self.deadline = sent + self.seconds
        self.source.tail = self.client.tail

    def ensure(self, seconds):
        self.identity()
        now = time.monotonic()
        if now + seconds >= self.started + MAX_SECONDS:
            raise TimeoutError("串口常亮达到本次会话上限")
        if now + seconds < self.deadline:
            return
        if not self.client.can_renew or now >= self.deadline:
            raise TimeoutError("设备常亮剩余时间不足")
        window = min(120, int(self.started + MAX_SECONDS - now) - 1)
        if window <= seconds:
            raise TimeoutError("设备常亮剩余时间不足")
        self.client.renew(self.token, window)
        self.deadline = now + window
        self.source.tail = self.client.tail

    def close(self):
        if not self.attempted or self.client.booted or self.source.booted or self.client.cancel.is_set():
            return
        try:
            self.identity()
            return self.client.stop(self.token)
        except Exception as error:
            self.client.journal.event("awake_release_pending_expiry", error=repr(error))


def operate(args):
    if args.action == "start":
        port, location = args.port, args.location
        token = f"{secrets.randbelow(0xffffffff) + 1:08x}"
        endpoint = port_identity(port, location)
    else:
        start = json.loads(args.start_result.read_text(encoding="utf-8"))
        if start.get("kind") != "serial-awake" or start.get("action") != "start":
            raise ValueError("Start receipt required")
        token, endpoint = start["token"], start["endpoint"]
        if not re.fullmatch(TOKEN, token):
            raise ValueError("Invalid display hold token")
        port, location = endpoint["device"], endpoint["location"]

    def same_endpoint():
        actual = port_identity(port, location)
        if actual != endpoint:
            raise ValueError("Board endpoint changed")
        return actual

    output = args.out.resolve()
    report = {"kind": "serial-awake", "action": args.action, "token": token,
              "endpoint": endpoint, "passed": False}
    if args.action == "start":
        report["seconds"] = args.seconds
    journal = Journal(output, binding=report.copy(), mode="serial-awake")
    session = RecordedSession(journal, SerialTransport(port), threading.Event(), AwakeClient,
                              identity=same_endpoint, timeout=4)
    try:
        with session as client:
            if args.action == "start":
                report["result"] = client.start(token, args.seconds)
            else:
                report["result"] = client.stop(token)
        report["passed"] = True
    except (Exception, KeyboardInterrupt) as exc:
        report["error"] = repr(exc)
    report["port_closed"] = session.port_closed
    write_json(output / "awake.json", report)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="action", required=True)
    start = modes.add_parser("start", help="Wake and hold the display for a fixed duration")
    start.add_argument("--port", required=True)
    start.add_argument("--location", required=True, help="USB endpoint location")
    start.add_argument("--seconds", type=hold_seconds, default=300, metavar="1..1200")
    stop = modes.add_parser("stop", help="Release only the hold in the saved start receipt")
    stop.add_argument("--start-result", required=True, type=Path)
    for mode in (start, stop):
        mode.add_argument("--out", required=True, type=Path, help="New evidence directory")
    result = operate(parser.parse_args())
    print(result["result"] if result["passed"] else result["error"], flush=True)
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
