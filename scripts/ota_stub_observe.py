"""Bound official-stub observation. Capture has no Flash write/erase entry."""
import argparse
import json
from pathlib import Path
import subprocess
import time

from lab_evidence import digest, file_record, verify_files, write_json
from ota_backup_review import review_pair

ROOT = Path(__file__).resolve().parents[1]
LIMITS = dict(bind=30, before=60, rom=600, after=60, grace=10)
SCENARIOS = ("success", "fragmented", "short-read", "lcpu-running", "register-read-fail", "immutable-changed", "pair-changed", "crc-fail", "hang-read", "rtc-reset")
REVISION = "be2adab37bfb0ef4eb623b7e47e7b8693918b1e1"
STUB_SHA = "d4db9c27a0539da431fd253ee4b09c8d3ddb033bf0dc1ae4cc3bf322fa069e43"
HEADERS = ("register.h", "lpsys_aon.h", "lpsys_rcc.h", "dmac.h", "extdma.h")


def load(path):
    path = Path(path)
    if path.stat().st_size > 2 * 1024 * 1024:
        raise ValueError("Observer JSON too large")
    return json.loads(path.read_text(encoding="utf-8"))


def prepare(options):
    if not isinstance(options, dict) or set(options) != {"build", "first", "second"}:
        raise ValueError("Explicit observer build and original backup pair required")
    options = {k: str(Path(v).resolve()) for k, v in options.items()}
    build = load(options["build"])
    if (not isinstance(build, dict) or build.get("kind") != "ota-stub-observer" or build.get("passed") is not True
            or build.get("source_revision") != REVISION or build.get("flash_write_entry") is not False
            or build.get("device_actions") is not False or build.get("stub", {}).get("sha256") != STUB_SHA):
        raise ValueError("A successful original-library observer build is required")
    records = build["sources"] + [build["executable"], build["sdk_lock"], build["stub"]]
    verify_files(records, ROOT)
    pair = review_pair(options["first"], options["second"])
    if not pair["passed"]:
        raise ValueError("Original backup pair rejected")
    records += [file_record(options[k]) for k in ("build", "first", "second")]
    records += [file_record(ROOT / "vendor/SiFli-SDK/drivers/cmsis/sf32lb52x" / name) for name in HEADERS]
    records.append(file_record(ROOT / "vendor/SiFli-SDK/drivers/cmsis/Include/usart.h"))
    records = [dict(item, path=str((ROOT / item["path"]).resolve())) for item in records]
    return options, records


def sample_summary(value):
    """Describe finite observations without treating them as a write permit."""
    expected = [base + 0x14 * i for base in (0x50081008, 0x40001008) for i in range(8)] + [0x50001008]
    if (not isinstance(value, dict) or not isinstance(value.get("channels"), list)
            or any(not isinstance(channel, dict) for channel in value["channels"])):
        raise ValueError("Invalid register snapshot shape")
    if (any(type(value.get(key)) is not int or not 0 <= value[key] <= 0xffffffff for key in ("pmr", "rstr1"))
            or [c.get("address") for c in value.get("channels", [])] != expected):
        raise ValueError("Incomplete or foreign register snapshot")
    enabled = []
    for channel in value["channels"]:
        if any(type(channel.get(k)) is not int or not 0 <= channel[k] <= 0xffffffff
               for k in ("ccr", "count", "source", "destination")):
            raise ValueError("Invalid DMA register word")
        if channel["ccr"] & 1:
            endpoints = (channel["source"], channel["destination"])
            flash = any(0x12000000 <= address < 0x13000000 for address in endpoints)
            uart = any(address in (0x50084024, 0x50084028) for address in endpoints)
            ram = any(0x20000000 <= address < 0x20080000 for address in endpoints)
            enabled.append(dict(address=channel["address"], flash_endpoint=flash,
                                uart1_ram_endpoints=uart and ram, count=channel["count"]))
    return dict(cpuwait=bool(value["pmr"] & 4), lcpu_reset_asserted=bool(value["rstr1"] & 1),
                enabled_dma=enabled, all_flash_users_controlled=False,
                limits="Finite values and endpoint hints only; no DMA ownership or continuous quiescence proof")


def probe(config, directory, port, phase_end):
    """Run one fixed observer under the outer worker's inherited Windows Job."""
    directory = Path(directory)
    options, _ = prepare(config["observer"])
    build = load(options["build"])
    binary = (ROOT / build["executable"]["path"]).resolve()
    cancel = directory.parent / "cancel.json"
    request = dict(schema=1, simulation=config["simulation"], port=port,
        out=str(directory / "stub-observer"),
        stub={**build["stub"], "path": str((ROOT / build["stub"]["path"]).resolve())},
        baseline=file_record(options["first"]), cancel=str(cancel),
        seconds=max(1, min(600, int(phase_end - time.monotonic()) - 1)),
        entry_reset_authorized=config["rom_reset_authorized"], ram_stub_authorized=True,
        register_observation_authorized=True, original_start_authorized=True,
        exit_reset_authorized=config["allow_exit_reset"],
        scenario="success" if config["scenario"] == "rtc-reset" else config["scenario"])
    path = directory / "stub-request.json"
    if path.exists():
        raise ValueError("Never replace a stub request")
    write_json(path, request)
    argv = [str(binary), "--config", str(path), digest(path)]
    child = None
    forced, closed, exit_code = False, True, None
    with (directory / "stub-process.log").open("xb") as log:
        try:
            # The outer ReadProcess Job owns this process too. It spawns no descendants.
            child = subprocess.Popen(argv, cwd=directory, stdin=subprocess.DEVNULL,
                                     stdout=log, stderr=subprocess.STDOUT)
            grace_end = None
            while child.poll() is None:
                if cancel.exists() or time.monotonic() >= phase_end:
                    if not cancel.exists():
                        write_json(cancel, dict(reason="Observer phase budget ended"))
                    if grace_end is None:
                        grace_end = time.monotonic() + 6
                    if time.monotonic() >= grace_end:
                        forced = True
                        break
                time.sleep(.02)
            exit_code = child.poll()
        finally:
            if child is not None:
                if child.poll() is None:
                    forced = True
                    child.kill()
                try:
                    child.wait(timeout=2)
                    exit_code = child.returncode
                except subprocess.TimeoutExpired:
                    closed = False
    result_path = directory / "stub-observer/observer.json"
    result, summaries, pair, evidence_error = {}, {}, {}, ""
    try:
        result = load(result_path) if result_path.exists() else {}
        if not isinstance(result, dict):
            raise ValueError("Observer result must be an object")
        if result and (result.get("schema") != 1 or result.get("simulation") is not config["simulation"]
                       or result.get("config_sha") != digest(path)
                       or result.get("source_rev") != REVISION or result.get("flash_write") is not False
                       or result.get("erase") is not False or result.get("stub_sha256") != STUB_SHA):
            raise ValueError("Foreign observer result")
        for label in ("ready", "after"):
            if label + "_registers" in result:
                summaries[label] = sample_summary(result[label + "_registers"])
        if result.get("read_pair_passed") is True:
            pair = review_pair(directory / "stub-observer/nor-first.bin", directory / "stub-observer/nor-second.bin")
            if not pair["passed"] or pair["flash_sha256"] != result.get("nor_sha256"):
                raise ValueError("Observer read-pair claim differs from independently parsed files")
    except (OSError, ValueError, KeyError, TypeError) as exc:
        # The process may already have reset the device. Malformed evidence cannot
        # turn unknown entry into a claim that no device action occurred.
        evidence_error = "Observer evidence rejected: " + repr(exc)
        result, summaries, pair = {}, {}, {}
    error = "" if exit_code == 0 and result.get("passed") is True and not forced else (
        "Observer failed or needed termination; raw files and completed facts retained: "
        + repr(result.get("errors", [])) + "; exit=" + str(exit_code))
    if evidence_error:
        error = evidence_error
    observed = dict(observation_passed=result.get("snapshots_complete") is True
                    and result.get("read_pair_passed") is True,
                    read_pair_passed=result.get("read_pair_passed") is True,
                    summaries=summaries, pair_review=pair, all_flash_users_controlled=False,
                    physical_erase_envelope_verified=False, report=result)
    return dict(observations=observed, entry_attempted=result.get("entry_attempted"),
                cleanup=dict(resources_closed=closed, child_forced=forced, child_exit=exit_code,
                             application_return_needs_operator=True),
                error=error, argv=argv, request=file_record(path))


def main():
    from ota_rom_device import run
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    for mode in ("simulate", "capture"):
        cmd = sub.add_parser(mode)
        cmd.add_argument("--out", type=Path, required=True)
        cmd.add_argument("--observer-build", type=Path, required=True)
        cmd.add_argument("--baseline-first", type=Path, required=True)
        cmd.add_argument("--baseline-second", type=Path, required=True)
        if mode == "simulate":
            cmd.add_argument("--before-fixture", type=Path, required=True)
            cmd.add_argument("--after-fixture", type=Path, required=True)
            cmd.add_argument("--scenario", choices=SCENARIOS, default="success")
        else:
            for key in ("result", "flash", "build-archive", "recorded-root"):
                cmd.add_argument("--" + key, type=Path, required=True)
            for key in ("expected-bin", "port", "location"):
                cmd.add_argument("--" + key, required=True)
            for flag in ("confirm-same-board-and-firmware", "allow-rom-reset", "allow-stub-observation",
                         "allow-original-start", "allow-exit-reset"):
                cmd.add_argument("--" + flag, action="store_true", required=True)
    cmd = sub.add_parser("status")
    cmd.add_argument("--run", type=Path, required=True)
    args = parser.parse_args()
    if args.mode == "status":
        print((args.run / "device.json").read_text(encoding="utf-8"))
        return 0
    options = dict(build=args.observer_build, first=args.baseline_first, second=args.baseline_second)
    if args.mode == "simulate":
        result = run(args.out, profile="stub-observe", observer=options,
            fixtures=dict(before=args.before_fixture.read_bytes(), after=args.after_fixture.read_bytes()),
            scenario=args.scenario, limits=LIMITS, total_seconds=900)
    else:
        capture = {key: str(getattr(args, key)) for key in
                   ("result", "flash", "build_archive", "recorded_root", "expected_bin", "port", "location")}
        capture.update(conditions_confirmed=args.confirm_same_board_and_firmware,
                       rom_reset_authorized=args.allow_rom_reset,
                       stub_observation_authorized=args.allow_stub_observation,
                       original_start_authorized=args.allow_original_start,
                       exit_reset_authorized=args.allow_exit_reset)
        result = run(args.out, profile="stub-observe", observer=options, capture=capture,
                     limits=LIMITS, total_seconds=900)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0 if result["passed"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
