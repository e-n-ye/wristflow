"""Plan or run an attended, signed WristFlow A/B installation over the original board USB."""
import argparse
from contextlib import contextmanager
from datetime import datetime
import hashlib
import json
from pathlib import Path
import re
import secrets
import struct
import sys
import time
from types import SimpleNamespace

from battery_device import port_identity
from battery_lab import Journal
from device_snapshot import DATE, timestamp
from lab_check import check_build, load, require
from lab_evidence import digest, file_record, verify_files, write_json
from lab_serial import RecordedClient
from ota_first_window import inhibit, owned_endpoint, run_owned
from ota_preflight import crc32_mpeg2
from ota_rom_backup import application, recovery
from ota_rom_device import FileCancel
from ota_rom_process import ReaderCleanupError
from ota_rom_transport import BoundedSerial
from serial_awake import TOKEN, AwakeClient, AwakeLease


ROOT = Path(__file__).resolve().parents[1]
BOARD = b"sf32lb52-lchspi-ulp".ljust(24, b"\0")
SDK_STUB = ROOT / "vendor/SiFli-SDK/tools/uart_download/file/ram_patch_52X.bin"
RELEASE_KEY = ROOT / "apps/ota_loader/src/release_public_key.inc"
ORIGINAL_FIRMWARE = 2026120202
SLOT_BYTES = 0x400000
HEADER_BYTES = 336


def verify_signature(header):
    # Fixed SPKI shape of the compiled RSA-2048 release key. Verify the complete
    # EMSA-PKCS1-v1_5 encoding, including the SHA-256 AlgorithmIdentifier.
    der = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", RELEASE_KEY.read_text(encoding="ascii")))
    prefix = bytes.fromhex("30820122300d06092a864886f70d01010105000382010f003082010a0282010100")
    require(len(der) == 294 and der.startswith(prefix) and der[-5:] == bytes.fromhex("0203010001"),
            "Compiled release key is not the expected RSA-2048 SPKI")
    modulus = int.from_bytes(der[len(prefix):-5], "big")
    signature = int.from_bytes(header[80:336], "big")
    require(0 < signature < modulus, "Invalid RSA signature representative")
    digest_info = bytes.fromhex("3031300d060960864801650304020105000420") + hashlib.sha256(header[:80]).digest()
    expected = b"\x00\x01" + b"\xff" * (253 - len(digest_info)) + b"\x00" + digest_info
    require(pow(signature, 65537, modulus).to_bytes(256, "big") == expected, "Release signature rejected")


def signed_payload(path):
    with path.open("rb") as stream:
        wire = stream.read(SLOT_BYTES + 19)
    require(18 + HEADER_BYTES + 8 <= len(wire) <= 18 + SLOT_BYTES, "Offline package size out of range")
    payload = wire[18:]
    magic, version, board, role, address, length, release, sha = struct.unpack("<4sI24s4I32s", payload[:80])
    require((magic, version, board, role, address) == (b"WFR1", 1, BOARD, 1, 0x12020000)
            and length == len(payload) - HEADER_BYTES and release > 0, "Wrong signed release identity")
    body = payload[HEADER_BYTES:]
    require(hashlib.sha256(body).digest() == sha, "Candidate body SHA-256 differs")
    verify_signature(payload[:HEADER_BYTES])
    expected = struct.pack("<4sBBHIBBI", b"FCES", 1, 0xff, 1, crc32_mpeg2(payload), 0, 0, len(payload))
    require(wire[:18] == expected, "Offline wrapper rejected")
    sp, reset = struct.unpack_from("<II", body)
    require(sp % 8 == 0 and 0x20000000 < sp <= 0x2007fc00 and reset & 1
            and 0x12020008 <= reset - 1 < 0x12020000 + length, "Candidate vectors out of range")
    return payload, release, sha.hex()


def plan(package, build):
    source = load(build)
    require(source.get("example") == "product" and not any(source.get(flag) for flag in
            ("resource_probe", "storage_probe", "fs_probe", "cycle_log")), "Expected an ordinary Product build")
    images = check_build(build)["images"]
    main, = (image for image in images if image["name"] == "main.bin")
    payload, release, sha = signed_payload(package)
    require(main["sha256"] == sha and main["bytes"] == len(payload) - HEADER_BYTES
            and int(main["address"], 0) == 0x12020000, "Package differs from build main.bin")
    return payload, {"release": release, "body_bytes": main["bytes"], "body_sha256": sha, "package": file_record(package),
                     "build": file_record(build), "slot_selection": "from fresh stable journal",
                     "rollback_test": source.get("ota_rollback_test") is True}


class RtcClient(RecordedClient):
    COMMAND_PATTERN = r"show_date|wf_time \d+"
    BOOT_MARKERS = (b"SFBL", b"[product] storage=")


def clock_sync(client, _records, replies, deadline):
    rtc = RtcClient(client.transport, client.raw, client.journal, client.cancel, timeout=6)
    if abs(timestamp(replies["date"]) - time.time()) > 60:
        now = int(time.time())
        replies["time_sync"] = rtc.request(f"wf_time {now}",
            lambda line: "[product] RTC synchronized:" in line, deadline=deadline)
        acknowledged = [int(m[1]) for line in replies["time_sync"]
                        if (m := re.search(r"\[product\] RTC synchronized: UTC=(\d+);", line))]
        require(acknowledged in ([now], [now + 1]), "RTC echo differs from requested UTC")
    replies["date_after"] = rtc.request("show_date", lambda line: bool(DATE.fullmatch(line.strip())), deadline=deadline)
    require(abs(timestamp(replies["date_after"]) - time.time()) <= (8 if "time_sync" in replies else 60), "RTC readback mismatch")
    replies["clock_checked_ns"] = time.time_ns()


class InstallAwake:
    def __init__(self, journal, identity, phase):
        self.journal = journal
        self.identity = identity
        self.phase = phase
        self.lease = None
        self.keep = False

    def start(self, client):
        self.lease = AwakeLease(client, self.identity)
        self.lease.start(lambda: (self.journal.directory / "waiting-key1").touch(),
                         before_request=lambda token: write_json(
                             self.journal.directory / "awake-intent.json", {"token": token}))

    def finish(self):
        if self.phase == "before":
            self.lease.ensure(45)
            write_json(self.journal.directory / "awake-handoff.json", {"deadline": self.lease.deadline})
            self.keep = True

    def close(self):
        if self.lease is not None and not self.keep:
            receipt = self.lease.close()
            if receipt is not None:
                write_json(self.journal.directory / "awake-release.json", {"receipt": receipt})


def snapshot_worker(config_path, expected_sha, phase):
    require(digest(config_path) == expected_sha and phase in ("before", "after"), "Unexpected application worker input")
    config = load(config_path)
    root = Path(config["root"])
    journal = Journal(root / f"app-{phase}", binding=config, mode="ota-usb")
    cancel = FileCancel(root / "cancel")

    def check():
        require(not cancel.is_set(), "Application window cancelled")

    def identity():
        require(port_identity(config["port"], config["location"]) == config["endpoint"], "CH340 endpoint changed")

    action = inhibit if phase == "before" and config["legacy"] else clock_sync if phase == "after" else None
    transport = BoundedSerial(config["port"], phase, journal, check, identity)
    awake = InstallAwake(journal, identity, phase)
    application(phase, transport, journal, SimpleNamespace(cancelled=cancel), identity,
                cycle=False, before_close=action, awake=awake, retry_power_interleave=phase == "before")


def release_worker(config_path, expected_sha, phase):
    require(digest(config_path) == expected_sha and phase in ("before", "after"), "Unexpected cleanup worker input")
    config = load(config_path)
    root = Path(config["root"])
    app = root / f"app-{phase}"
    require(phase != "before" or not (root / "media/rom-entry-intent").exists(),
            "Application cleanup requires a pre-RTS endpoint")
    token = load(app / "awake-intent.json")["token"]
    require(re.fullmatch(TOKEN, token) is not None, "Invalid owned display token")
    journal = Journal(root / f"release-{phase}", binding={"endpoint": config["endpoint"], "token": token},
                      mode="ota-usb-awake-release")
    cancel = FileCancel(root / f"cancel-release-{phase}")

    def check():
        require(not cancel.is_set(), "Display cleanup timed out")

    def identity():
        require(port_identity(config["port"], config["location"]) == config["endpoint"], "CH340 endpoint changed")

    transport = BoundedSerial(config["port"], phase, journal, check, identity)
    with (journal.directory / "rx.bin").open("xb") as raw:
        # The shell can queue stop while Product is still saving or waiting for RTS.
        client = AwakeClient(transport, raw, journal, cancel, timeout=24)
        try:
            transport.open()
            client.drain()
            client.synchronize(identity)
            receipt = client.stop(token)
            write_json(app / "awake-release.json", {"receipt": receipt})
        finally:
            transport.close()


@contextmanager
def owned_awake_cleanup(root, app_config, report):
    worker_unconfirmed = False
    try:
        yield
    except ReaderCleanupError:
        worker_unconfirmed = True
        raise
    finally:
        results = report["awake_cleanup"] = {}
        for phase in ("before", "after"):
            app = root / f"app-{phase}"
            receipt = app / "awake-release.json"
            if not (app / "awake-intent.json").exists():
                continue
            if not receipt.exists():
                if worker_unconfirmed:
                    results[phase] = {"state": "worker_exit_unconfirmed"}
                    continue
                if phase == "before" and (root / "media/rom-entry-intent").exists():
                    results[phase] = {"state": "rom_entry_attempted"}
                    continue
                job = root / f"job-release-{phase}"
                try:
                    job.mkdir()
                    cancel = root / f"cancel-release-{phase}"
                    observer = SimpleNamespace(cancelled=FileCancel(cancel))
                    code = run_owned([sys.executable, "-B", str(Path(__file__).resolve()), "_release",
                                      str(app_config), digest(app_config), phase], job, observer, cancel, 32)
                    require(code == 0 and receipt.exists(), "Display release unconfirmed. See cleanup worker log.")
                except ReaderCleanupError as error:
                    results[phase] = {"state": "worker_exit_unconfirmed", "error": str(error)}
                    raise
                except Exception as error:
                    results[phase] = {"state": "release_unconfirmed", "error": str(error)}
                    continue
            results[phase] = load(receipt)


def install(args):
    payload, binding = plan(args.package, args.build)
    stable, revision, _ = signed_payload(args.stable_package)
    require(revision != binding["release"], "Candidate must have a distinct release number")
    require(binding["rollback_test"] == args.expect_rollback, "Rollback test builds require explicit --expect-rollback")
    require(not args.expect_rollback or not (args.legacy or args.recover_from or args.pause_after_first_body),
            "Rollback verification needs its own saved-handoff window")
    require(not args.legacy or revision == ORIGINAL_FIRMWARE, "Legacy entry is bound to the initial 2026120202 release")
    require(args.allow_time_sync and args.authorized, "This window requires explicit install and RTC authorization")
    prior = args.recover_from
    require(not prior or not (args.legacy or args.pause_after_first_body), "Recovery has its own scope")
    if prior:
        prior_binding = load(prior / "binding.json")
        prior_media = prior / "media"
        require(prior_binding["disconnect_test"] and (prior_media / "disconnect-boundary").exists()
                and not (prior_media / "ready-write-intent.bin").exists()
                and prior_binding["package"]["sha256"] == binding["package"]["sha256"]
                and prior_binding["stable_package"]["sha256"] == digest(args.stable_package),
                "Only a controlled, pre-READY interruption can use this recovery")
    host = load(args.host_tools)
    require(host.get("kind") == "ota-usb-install" and host.get("passed") is True, "Accepted USB host tools required")
    verify_files([*host["sources"], host["executable"], host["codec"], host["sdk_lock"], host["stub"]], ROOT)
    endpoint = port_identity(args.port, args.location)
    require(not prior or endpoint == prior_binding["endpoint"], "Recovery endpoint differs")
    root = ROOT / "artifacts/ota-usb-install" / f"{datetime.now():%Y%m%d-%H%M%S-%f}-{binding['release']}"
    media = root / "media"
    media.mkdir(parents=True, exist_ok=False)
    print(root, flush=True)
    app_config = root / "binding.json"
    write_json(app_config, dict(binding, root=str(root), endpoint=endpoint, port=args.port, location=args.location,
                               legacy=args.legacy, authorization=args.authorized, host_tools=file_record(args.host_tools),
                               stable_release=revision, stable_package=file_record(args.stable_package),
                               disconnect_test=args.pause_after_first_body, recover_from=str(prior) if prior else None))
    if prior:
        (media / "recovery-journal.bin").write_bytes((prior_media / "journal-before.bin").read_bytes())
        for path in prior_media.glob("guard-before-????????.bin"):
            (media / path.name.replace("guard-before-", "recovery-guard-", 1)).write_bytes(path.read_bytes())
    (media / "candidate.bin").write_bytes(payload)
    (media / "stable-header.bin.input").write_bytes(stable[:HEADER_BYTES])
    config = root / "media-config.json"
    write_json(config, {"port": args.port, "out": str(media), "cancel": str(root / "cancel"), "stub": str(SDK_STUB),
                        "codec": str(ROOT / host["codec"]["path"]), "codec_sha": host["codec"]["sha256"],
                        "candidate_sha": hashlib.sha256(payload).hexdigest(),
                        "stable_header_sha": hashlib.sha256(stable[:HEADER_BYTES]).hexdigest(),
                        "token": 1 + secrets.randbelow(999999999), "legacy": args.legacy,
                        "pause_after_first_body": args.pause_after_first_body, "recovery": bool(prior)})
    executable = ROOT / host["executable"]["path"]
    observer = SimpleNamespace(cancelled=FileCancel(root / "cancel"))
    report = {"release": binding["release"], "stable_before": revision, "passed": False, "rtc_verified": False}

    def snapshot(phase):
        job = root / ("job-" + phase)
        job.mkdir()
        prompted = False

        def observe():
            nonlocal prompted
            if not prompted and (root / f"app-{phase}/waiting-key1").exists():
                print("等待唤醒，请短按 KEY1 一次。", flush=True)
                prompted = True

        code = run_owned([sys.executable, "-B", str(Path(__file__).resolve()), "_snapshot",
                          str(app_config), digest(app_config), phase], job, observer, root / "cancel", 100, observe=observe)
        require(code == 0, f"Application {phase} query failed")
        return load(root / f"app-{phase}/{phase}-snapshot.json")

    try:
        with owned_endpoint(args.port, report), owned_awake_cleanup(root, app_config, report):
            before = load(prior / "app-before/before-snapshot.json") if prior else snapshot("before")
            require(port_identity(args.port, args.location) == endpoint, "CH340 endpoint changed before ROM worker")
            started = time.monotonic()
            if not prior:
                handoff = load(root / "app-before/awake-handoff.json")
                require(handoff["deadline"] - started >= 40, "UART screen hold expired before media worker")
            job = root / "job-media"
            job.mkdir()
            code = run_owned([str(executable), str(config), digest(config)], job, observer, root / "cancel",
                             1150 if args.pause_after_first_body else 230)
            report["media_and_boot_seconds"] = time.monotonic() - started
            require(code == 0, "Media or boot failed. Read the recorded intent before opening a recovery window")
            report["boot"] = load(media / "boot-result.json")
            after = snapshot("after")
            report["media_boot_rtc_seconds"] = round(time.monotonic() - started, 3)
            report["rtc_verified"] = True
            report["under_180_seconds"] = report["media_boot_rtc_seconds"] <= 180
            recovery(before, after, check_rtc=False, boot_deltas=(1, 2))
            report["runtime_preserved"] = True
            if args.expect_rollback:
                withheld = b"[ota-product] rollback-test withholding healthy receipt" in (media / "rx.bin").read_bytes()
                report["rollback_verified"] = ((media / "ready-verified").exists() and withheld
                                               and report["boot"]["trial_seen"] and not report["boot"]["installed"])
                report["passed"] = report["rollback_verified"]
            elif prior:
                report["passed"] = not report["boot"]["installed"]
            else:
                report["passed"] = report["boot"]["installed"] and report["boot"]["trial_seen"]
    except Exception as error:
        report["error"] = str(error)
    finally:
        report["ready_verified"] = (media / "ready-verified").exists()
        report["ready_write_intent"] = (media / "ready-write-intent.bin").exists()
        write_json(root / "result.json", report)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    for action in ("plan", "install"):
        command = commands.add_parser(action)
        command.add_argument("--package", type=Path, required=True)
        command.add_argument("--build", type=Path, required=True)
        if action == "install":
            command.add_argument("--stable-package", type=Path, required=True)
            command.add_argument("--host-tools", type=Path, required=True, help="USB host-tools result.json")
            command.add_argument("--port", default="COM5")
            command.add_argument("--location", default="1-1.1")
            command.add_argument("--authorized", required=True, help="Record the attended window authorization")
            command.add_argument("--allow-time-sync", action="store_true")
            command.add_argument("--legacy", action="store_true", help="Initial bound release without wf_ota")
            command.add_argument("--expect-rollback", action="store_true", help="Verify an explicitly built no-health candidate")
            command.add_argument("--pause-after-first-body", action="store_true", help="Attended disconnect test, stops before READY")
            command.add_argument("--recover-from", type=Path, help="Read back a controlled disconnect window and restart the stable slot")
    status = commands.add_parser("status")
    status.add_argument("--from", dest="directory", type=Path, required=True)
    for name in ("_snapshot", "_release"):
        worker = commands.add_parser(name, help=argparse.SUPPRESS)
        worker.add_argument("config", type=Path)
        worker.add_argument("sha")
        worker.add_argument("phase", choices=("before", "after"))
    args = parser.parse_args()
    if args.action == "_snapshot":
        snapshot_worker(args.config, args.sha, args.phase)
        return 0
    if args.action == "_release":
        release_worker(args.config, args.sha, args.phase)
        return 0
    if args.action == "plan":
        _, report = plan(args.package, args.build)
    elif args.action == "install":
        report = install(args)
    else:
        source = args.directory / "result.json"
        media = args.directory / "media"
        report = load(source) if source.exists() else {
            "result": "pending-or-interrupted", "ready_write_intent": (media / "ready-write-intent.bin").exists(),
            "ready_verified": (media / "ready-verified").exists(), "disconnect_boundary": (media / "disconnect-boundary").exists(),
        }
    print(json.dumps(report, indent=2, ensure_ascii=False))
    return int(args.action == "install" and not report["passed"])


if __name__ == "__main__":
    raise SystemExit(main())
