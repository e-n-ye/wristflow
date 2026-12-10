"""Prepare, rehearse or exchange the display receiver and its bound boot."""
import argparse
import hashlib
import json
import os
from pathlib import Path
from types import SimpleNamespace

from battery_console import Console
from battery_device import port_identity
from battery_lab import Journal
from lab_evidence import digest, file_record, verify_files, write_json
from ota_first_install import ROOT, read_json, require, save, sha
from ota_first_window import (DISPLAY_PAIR_SCOPE, SCOPE, STUB, app_phase, owned_endpoint, review_transfers,
                              review_trial_commands, run_owned)
from ota_health_evidence import STABLE, STABLE_DISPLAY_B, boot_result, display_b_reference
from ota_health_media import STABLE_06
from ota_rollback_evidence import verify_passive_wire
from ota_usb_install import HEADER_BYTES, signed_payload

INSTALL = "install-display-pair"
RESTORE = "restore-display-pair"
INSTALL_CURRENT = "install-display-pair-2026112001"
RESTORE_CURRENT = "restore-display-pair-2026112001"
STABLE_CURRENT = "df93ea035e8ff9527caa98d1d320017e716cb46a468c703813089497d551685e"
INSTALL_LIVE = "install-display-pair-current"
RESTORE_LIVE = "restore-display-pair-current"
LIVE_ACTIONS = (INSTALL_LIVE, RESTORE_LIVE)
INSTALLED_MODEL = "3d2236baf4fff74c0f52f13929694d1588e03daa6b764db13eee78092c9bf1ef"
BOOT = (0x10000, 0x1F000)
RECEIVER = (0x820000, 0x8A0000)
CHUNK = 0x10000
PROTECTED = ((0, 0x10000), (0xDA0000, 0xDA4000), (0x81F000, 0x820000))
A_SIGNATURE = (0x41F000, 0x420000)
B_SIGNATURE = PROTECTED[2]


def frozen_build(path, kind):
    record = read_json(path)
    lock = read_json(ROOT / "sdk.lock.json")
    require(record["kind"] == kind and record["artifact_validation_passed"] is True and
            record["sdk_commit"] == lock["sdk"]["commit"] and record["board"] == lock["board"] and
            not record["sdk_changes"], "Unexpected firmware build")
    [binary] = [item for item in record["artifacts"] if Path(item["path"]).name == "main.bin"]
    data = (path.parent / "frozen/main.bin").read_bytes()
    require(len(data) == binary["bytes"] and sha(data) == binary["sha256"], "Frozen binary differs from build")
    return data


def prepare(receiver_result, boot_result_path, model, out, *, installed_readback=None):
    receiver = frozen_build(receiver_result, "standalone-ota-android-receiver")
    boot = frozen_build(boot_result_path, "ota-ab-boot")
    check = read_json(boot_result_path.parent / "elf-check.json")
    require(check["passed"] and check["receiver_bytes"] == len(receiver) and check["receiver_sha256"] == sha(receiver)
            and check["bin_bytes"] == len(boot) and check["bin_sha256"] == sha(boot)
            and len(boot) <= 58496 and 0x60000 < len(receiver) <= RECEIVER[1] - RECEIVER[0],
            "Boot does not bind the expanded receiver")
    known = model.read_bytes()
    known_sha = sha(known)
    require(len(known) == 0x1000000 and known_sha in (STABLE_06, STABLE_CURRENT), "Wrong stable display model")
    model_name = "stable-b-2026112001.bin" if known_sha == STABLE_CURRENT else "stable-b.bin"
    if installed_readback:
        require(known_sha == STABLE_CURRENT and read_json(boot_result_path)["startup_trace"] is False,
                "Expected the historical B13 model and a new ordinary receiver-bound boot")
        known = bytearray(known)
        for start, end in chunks(BOOT) + chunks(RECEIVER):
            original = (installed_readback / f"pair-{start:08x}.bin").read_bytes()
            require(len(original) == end - start, "Incomplete historical installed-pair readback")
            known[start:end] = original
        require(sha(known) == INSTALLED_MODEL, "Historical installed-pair reference changed")
        model_name = "installed-pair-reference.bin"
    out.mkdir(parents=True)
    save(out / "boot.bin", boot.ljust(BOOT[1] - BOOT[0], b"\xff"))
    save(out / "receiver.bin", receiver.ljust(RECEIVER[1] - RECEIVER[0], b"\xff"))
    save(out / model_name, known)
    records = [file_record(out / name) for name in ("boot.bin", "receiver.bin", model_name)]
    write_json(out / "pair.json", {"files": records, "receiver_bytes": len(receiver), "boot_bytes": len(boot),
                                  "receiver_sha256": sha(receiver), "boot_sha256": sha(boot)})


def chunks(region):
    start, end = region
    return [(off, min(off + CHUNK, end)) for off in range(start, end, CHUNK)]


def pair_transfers(directory, action, old, boot, receiver, *, receipt=None):
    """Rebuild the expected transaction from the same-window preflight files."""
    restoring = action in (RESTORE, RESTORE_CURRENT, RESTORE_LIVE)
    protected = PROTECTED + ((A_SIGNATURE,) if action not in (INSTALL, RESTORE) else ())
    reads, writes, final = [], [], []
    current = {}
    for region in (protected[0], BOOT, RECEIVER, *protected[1:]):
        for start, end in chunks(region):
            key = f"key-{start:08x}"
            incoming = (directory / (key + ".bin")).read_bytes()
            require(len(incoming) == end - start, "Short live NOR block")
            if receipt is not None and region in protected:
                require(sha(incoming) == receipt["protected_sha256"][protected.index(region)],
                        f"Current protected readback differs at {start:#x}")
            elif not restoring or region in protected:
                require(incoming == old[start:end], f"Stable display preflight changed at {start:#x}")
            current[start] = incoming
            reads.append((key, start, incoming))
    if receipt is not None:
        slot, release = receipt["pair_stable"]
        stable_start = (0x20000, 0x420000)[slot]
        stable_tail = current[(A_SIGNATURE, B_SIGNATURE)[slot][0]]
        header = stable_tail[-HEADER_BYTES:]
        length = receipt["body_bytes"]
        require(8 <= length <= 0x400000 - HEADER_BYTES and
                int.from_bytes(header[40:44], "little") == length and
                int.from_bytes(header[44:48], "little") == release and sha(header) == receipt["stable_header_sha256"],
                "Stable receipt differs from physical signed header")
        digest_body = hashlib.sha256()
        for start, end in chunks((stable_start, stable_start + length)):
            name = f"stable-{start:08x}"
            data = (directory / (name + ".bin")).read_bytes()
            require(len(data) == end - start, "Short stable body readback")
            digest_body.update(data)
            reads.append((name, start, data))
        require(digest_body.hexdigest() == header[48:80].hex() == receipt["body_sha256"],
                "Independent stable body SHA-256 differs")
    regions = [("receiver", RECEIVER, receiver), ("boot", BOOT, boot)]
    if restoring:
        regions = [(role, region, old[region[0]:region[1]]) for role, region, _ in reversed(regions)]
    for role, region, data in regions:
        for start, end in chunks(region):
            target = data[start - region[0]:end - region[0]]
            if target != current[start]:
                writes.append((role, start, target))
                reads.append((f"{role}-{start:08x}", start, target))
            final.append((f"pair-{start:08x}", start, target))
    reads.extend(final)
    if receipt is not None:
        reads.extend((f"guard-{start:08x}", start, current[start]) for start, _ in protected)
    require(all((directory / (name + ".bin")).read_bytes() == expected for name, _, expected in reads),
            "Independent display-pair readback differs")
    return reads, writes


def media_events(directory):
    return [json.loads(line) for line in (directory / "media-events.jsonl").read_text(encoding="utf-8").splitlines()]


def stable_receipt(events):
    receipts = [event for event in events if "pair_stable" in event]
    require(len(receipts) == 1, "Missing unique protected stable preflight receipt")
    return receipts[0]


def signed_tails(paths):
    tails = {}
    for path in paths:
        payload, release, _ = signed_payload(path)
        body, header = payload[HEADER_BYTES:], payload[:HEADER_BYTES]
        # Same sector layout as the wired installer, including any body bytes
        # that reach the signature sector.
        shared = body[0x3ff000:]
        require(release not in tails and len(shared) <= 0x1000 - HEADER_BYTES, "Duplicate or oversized package")
        tails[release] = sha(shared.ljust(0x1000 - HEADER_BYTES, b"\xff") + header)
    require(0 < len(tails) <= 4, "Supply one to four signed packages per slot")
    return tails


def current_recovery(prior, cfg, old, boot, receiver):
    previous = read_json(prior / "media-request.json")
    require(previous["action"] == INSTALL_LIVE and
            all(previous[key] == cfg[key] for key in ("port", "simulation", "before_sha256", "display_pair_sha256")) and
            previous["out"] == str(prior / "media") and
            previous["pair_guard"]["tail_sha256"] == cfg["pair_guard"]["tail_sha256"], "Wrong installation window")
    media = prior / "media"
    events = media_events(media)
    receipt = stable_receipt(events)
    require(any(e.get("display_pair_preflight") is True for e in events), "Incomplete installation preflight")
    protected = [(media / f"key-{start:08x}.bin").read_bytes() for start, _ in (*PROTECTED, A_SIGNATURE)]
    require([sha(data) for data in protected] == receipt["protected_sha256"], "Protected preimage changed")
    # An interrupted write may lack an ACK or readback; its synced intent still
    # owns that block. Only a prefix of the intended plan is eligible.
    intended, preimages = [], {}
    for role, region, image in (("receiver", RECEIVER, receiver), ("boot", BOOT, boot)):
        for start, end in chunks(region):
            data = (media / f"key-{start:08x}.bin").read_bytes()
            require(data == old[start:end], f"Installation preimage changed at {start:#x}")
            preimages[start] = data
            target = image[start - region[0]:end - region[0]]
            if data != target:
                intended.append(dict(intent=role, offset=start, bytes=len(target), sha256=sha(target)))
    writes = [event for event in events if event.get("intent") in ("boot", "receiver")]
    require(writes and writes == intended[:len(writes)], "Missing or unexpected same-window write intent")
    cfg["pair_guard"]["running"] = receipt["pair_stable"]
    cfg["pair_guard"]["restore"] = dict(keys=str(Path(cfg["out"]).parent / "restore-preimage.bin"),
                                        protected_sha256=receipt["protected_sha256"],
                                        attempted=[event["offset"] for event in writes])
    save(Path(cfg["pair_guard"]["restore"]["keys"]), b"".join(preimages[start] for start in sorted(preimages)))


def run(args):
    live = args.operation == "capture"
    current = args.action in (INSTALL_CURRENT, RESTORE_CURRENT)
    label = "B 2026112001" if current else "B 2026111802"
    dynamic = args.action in LIVE_ACTIONS
    if dynamic:
        label = "A/B"
    restoring = args.action in (RESTORE, RESTORE_CURRENT, RESTORE_LIVE)
    expected_model = INSTALLED_MODEL if dynamic else STABLE_CURRENT if current else STABLE_06
    install_action = INSTALL_CURRENT if current else INSTALL
    scope = DISPLAY_PAIR_SCOPE if dynamic else SCOPE
    require(args.authorize == (scope[args.action] if live else "simulation") and
            (not live or os.name == "nt" and not args.fixture) and
            args.on_site_confirmed == live and
            bool(args.prior) == restoring and
            (live or not restoring or bool(args.fixture)) and
            bool(args.stable_uart) == (live and not restoring and not dynamic) and
            (not dynamic or live or bool(args.fixture)) and
            bool(args.slot_a and args.slot_b) == dynamic and
            (dynamic or not (args.slot_a or args.slot_b)) and
            (not args.simulate_torn_boot or not live and args.action == INSTALL_LIVE),
            "Unexpected device scope or input")
    bundle, out = args.bundle.resolve(), args.out.resolve()
    pair = read_json(bundle / "pair.json")
    verify_files(pair["files"])
    model_name = ("installed-pair-reference.bin" if dynamic else
                  "stable-b-2026112001.bin" if current else "stable-b.bin")
    boot, receiver, model = [bundle / name for name in ("boot.bin", "receiver.bin", model_name)]
    require([str(p) for p in (boot, receiver, model)] == [r["path"] for r in pair["files"]],
            "Bundle must use the frozen paths")
    old = model.read_bytes()
    require(sha(old) == expected_model, f"Stable {label} model differs")
    if args.stable_uart and current:
        display_b_reference(args.stable_uart.read_bytes())
    if args.prior and not dynamic:
        prior = args.prior.resolve()
        prior_request = read_json(prior / "media-request.json")
        require(prior_request["action"] == install_action and prior_request["simulation"] == (not live)
                and prior_request["before_sha256"] == expected_model
                and prior_request["display_pair_sha256"] == [digest(boot), digest(receiver)], "Wrong installation window")
        events = (prior / "media/media-events.jsonl").read_text(encoding="utf-8").splitlines()
        require(any(json.loads(line).get("intent") in ("boot", "receiver") for line in events),
                "Installation has no Flash write intent")
        for start, end in chunks(BOOT) + chunks(RECEIVER):
            require((prior / f"media/key-{start:08x}.bin").read_bytes() == old[start:end],
                    f"Installation preimage differs from stable {label}")
    build = read_json(args.build.resolve())
    require(build["kind"] == "original-board-first-install" and not build["device_actions"], "Unexpected bridge")
    verify_files([*build["sources"], build["executable"], build["sdk_lock"]], ROOT)
    guard = None
    if dynamic:
        verify_files([build["codec"]], ROOT)
        tails = [signed_tails(paths) for paths in (args.slot_a, args.slot_b)]
        guard = dict(codec=str(ROOT / build["codec"]["path"]), codec_sha256=build["codec"]["sha256"],
                     tail_sha256=[sorted(slot.values()) for slot in tails], running=None, restore=None)
    binding = dict(action=args.action, simulation=not live, pair=pair)
    if dynamic:
        binding["packages"] = [[file_record(path.resolve()) for path in paths] for paths in (args.slot_a, args.slot_b)]
    journal = Journal(out, binding=binding, mode="ota-display-pair")
    report = {"passed": False, "simulation": not live, "hardware_verified": False}
    phases = [("preflight", f"核对同一块表及稳定 {label}"), ("pair", "写入并读回配套镜像"),
              ("normal", f"从串口核对稳定 {label} 启动")]
    with Console(journal, phases, mode="OTA 接收器和配套 boot") as console:
        try:
            with owned_endpoint("COM5" if live else "SIMULATED-DISPLAY", report):
                running = None
                if live:
                    port_identity("COM5", "1-1.1")
                    journal.event("operator_ready_in_chat", phase="preflight")
                    if not restoring:
                        snapshot = app_phase(out, "before", SimpleNamespace(action=args.action, mode="capture",
                                             authorize=args.authorize,
                                             health_boot=args.stable_uart.resolve() if args.stable_uart else None), console)
                        if dynamic:
                            running = snapshot["replies"]["pair_stable"]
                            require(running[1] in tails[running[0]], "Running release has no verified package for its slot")
                else:
                    journal.event("simulated_prompt", phase="preflight")
                console.stage("preflight", "complete")
                media, request = out / "media", out / "media-request.json"
                fixture = args.fixture.resolve() if args.fixture else model
                cfg = dict(action=args.action, simulation=not live, port="COM5" if live else "SIMULATED",
                           out=str(media), bundle=str(bundle), before=str(model), before_sha256=expected_model,
                           fixture=None if live else str(fixture), cancel=str(out / "cancel"), stub=str(STUB),
                           seconds=300 if dynamic else 180, listen_seconds=25 if live else 0, authorization=args.authorize,
                           display_pair_sha256=[digest(boot), digest(receiver)])
                if dynamic:
                    cfg.update(pair_guard=guard, simulate_torn_boot=args.simulate_torn_boot)
                    guard["running"] = running
                    if restoring:
                        current_recovery(args.prior.resolve(), cfg, old, boot.read_bytes(), receiver.read_bytes())
                write_json(request, cfg)
                code = run_owned([str(ROOT / build["executable"]["path"]), "--config", str(request), digest(request)],
                                 out, console, out / "cancel", 315 if dynamic else 195)
                require(code == 0, "Bridge did not complete. Review the recorded phase before recovery")
                receipt = stable_receipt(media_events(media)) if dynamic else None
                reads, writes = pair_transfers(media, args.action, old, boot.read_bytes(), receiver.read_bytes(),
                                              receipt=receipt)
                if receipt:
                    slot, release = receipt["pair_stable"]
                    report.update(stable_slot="AB"[slot], stable_release=release, stable_generation=receipt["generation"],
                                  stable_body_bytes=receipt["body_bytes"], stable_body_sha256=receipt["body_sha256"])
                if live:
                    trace = review_transfers(media, reads, writes)
                    review_trial_commands((media / "tx.bin").read_bytes(), reads, writes, trace["read_retries"])
                    uart = (media / "startup-uart.bin").read_bytes()
                    verify_passive_wire(media, uart)
                    marker = (f"[ota-product] slot={'AB'[slot]} release={release} trial=0 services=1".encode("ascii")
                              if dynamic else STABLE_DISPLAY_B if current else STABLE)
                    boot_result(uart, "ordinary", stable_marker=marker)
                else:
                    expected = bytearray(fixture.read_bytes())
                    for _, start, part in writes:
                        expected[start:start + len(part)] = part
                    require((media / "simulated-nor.bin").read_bytes() == expected, "Simulation touched unrelated Flash")
                report["reads"], report["writes"] = len(reads), len(writes)
                console.stage("pair", "complete")
                if live:
                    journal.event("operator_check_in_chat", phase="normal")
                console.stage("normal", "complete")
            require(console.seal("passed") == "passed", "Workflow incomplete")
            report.update(passed=True, hardware_verified=live, operator_check_pending=live)
        except (Exception, KeyboardInterrupt) as exc:
            report["error"] = repr(exc)
        finally:
            write_json(out / "window.json", report)
            console.finish("passed" if report["passed"] else "error", report.get("error", "窗口记录已保存。"))
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="operation", required=True)
    packing = modes.add_parser("prepare")
    for name in ("receiver-result", "boot-result", "model", "out"):
        packing.add_argument("--" + name, type=Path, required=True)
    packing.add_argument("--installed-readback", type=Path, help="November B13 installation media directory")
    for mode in ("simulate", "capture"):
        window = modes.add_parser(mode)
        window.add_argument("--action", choices=(INSTALL, RESTORE, INSTALL_CURRENT, RESTORE_CURRENT, *LIVE_ACTIONS), required=True)
        window.add_argument("--authorized", "--authorize", dest="authorize", required=True)
        for slot in ("a", "b"):
            window.add_argument(f"--slot-{slot}", type=Path, action="append", help="Allowed signed package for this slot")
        if mode == "simulate":
            window.add_argument("--simulate-torn-boot", action="store_true")
        else:
            window.set_defaults(simulate_torn_boot=False)
        window.add_argument("--on-site-confirmed", action="store_true",
                            help="Record the operator's existing confirmation of board, power and presence in chat")
        for name in ("build", "bundle", "out", "stable-uart", "fixture", "prior"):
            window.add_argument("--" + name, type=Path, required=name in ("build", "bundle", "out"))
    args = parser.parse_args()
    if args.operation == "prepare":
        prepare(args.receiver_result.resolve(), args.boot_result.resolve(), args.model.resolve(), args.out.resolve(),
                installed_readback=args.installed_readback)
    else:
        result = run(args)
        print(json.dumps(result, ensure_ascii=False), flush=True)
        raise SystemExit(0 if result["passed"] else 1)
