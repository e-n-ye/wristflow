"""Replay charge-log splice shapes without publishing device runtime data."""
import json
import os
from pathlib import Path
import re
import sys
import tempfile
import unittest
from unittest.mock import patch

from test_runtime_record_decode import capture, decoder


ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import ota_usb_install as installer
from lab_evidence import digest, write_json
from ota_rom_process import ReaderCleanupError


WINDOWS = ("141257-825616-2026120315", "142745-880561-2026120315",
           "144726-343730-2026120402", "144858-212876-2026120402")
LATER_WINDOWS = ("20261208-220259-995215-2026120809", "20261208-220959-629825-2026120810")
POWER = b"[power] USB OK voltage_valid=1 VBAT=4000mV; estimate_valid=1 SOC~90%\r\n"


def clean(token):
    lines = capture().splitlines(keepends=True)
    crc = decoder.snapshot_crc(token, 1, 1, 0)
    lines[0] = f"[record-snapshot] schema=1 token=7 samples=1 saved=1 failed=0 bytes=512 crc={crc:08x}\r\n".encode()
    saved = b"".join(lines[1:19]).replace(b"kind=current", b"kind=saved")
    raw = b"".join(lines[:19]) + saved + b"".join(lines[19:])
    return raw.replace(b"token=7 ", f"token={token} ".encode()).replace(b"token=7\r", f"token={token}\r".encode())


def synthetic(index, token=7):
    raw = clean(token)
    if index < 3:
        marker = (b"offset=384 hex=", b"index=0 hex=", b"offset=192 hex=")[index]
        start = raw.index(marker) + len(marker) + (4, 10, 30)[index]
        return raw[:start] + POWER + raw[start:]
    start = raw.index(b"[record-sample]")
    end = raw.index(b"[record-sample-data]", start)
    return raw[:start] + b"[r" + POWER + b"ower] USB OK voltage_valid=1 VBAT=4000mV; estimate_valid=1 SO" + raw[end:]


def early_splice(cut, token=7):
    """A charge message cut a data line before its hex payload (12/08 shapes)."""
    raw = clean(token)
    marker = f"[record-data] token={token} offset=192 hex=".encode()
    start = raw.index(marker)
    end = raw.index(b"\r\n", start)
    prefix = raw[start:start + len(b"[record-data] ") + cut]
    return (raw[:start] + prefix + POWER + b" estimate_valid=1 SOC~90%\r\n\x00"
            + raw[end - 20:end] + raw[end:])


class Wire:
    def __init__(self):
        self.closed = False

    def open(self):
        pass

    def close(self):
        self.closed = True


class UsbSnapshot(unittest.TestCase):
    def worker(self, first, *, subsequent=clean, phase="before", export_error=None, cache_tail=b"", cache_error=None):
        token = int(re.search(rb"\[record-snapshot\].*?token=(\d+)", first)[1])
        self.tokens = []
        self.wire = Wire()

        def export(client, nonce, deadline):
            self.tokens.append(nonce)
            client.raw.write(first if len(self.tokens) == 1 else subsequent(nonce))
            client.raw.flush()
            if len(self.tokens) == 1 and export_error is not None:
                raise export_error

        def cache_query(client, command, *args, **kwargs):
            if command == "show_date":
                client.raw.write(cache_tail)
                client.raw.flush()
                if cache_error is not None:
                    raise cache_error
            return ["Fri Dec  4 06:30:14 2026"]

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            config = root / "binding.json"
            config.write_text(json.dumps(dict(root=str(root), port="SIM", location="SIM", endpoint="SIM", legacy=False)))
            with (patch.object(installer, "BoundedSerial", return_value=self.wire),
                  patch.object(installer, "InstallAwake"), patch.object(installer, "port_identity", return_value="SIM"),
                  patch.object(installer, "clock_sync"), patch("ota_rom_backup.secrets.randbits", return_value=token),
                  patch("ota_rom_backup.request_snapshot", side_effect=export),
                  patch("ota_rom_backup.Observer.request", autospec=True, side_effect=cache_query)):
                installer.snapshot_worker(config, digest(config), phase)
            app = root / f"app-{phase}"
            return (json.loads((app / f"{phase}-snapshot.json").read_text()),
                    (app / f"{phase}-uart.bin").read_bytes())

    def test_four_captures_require_a_fresh_snapshot(self):
        for index, window in enumerate(WINDOWS):
            with self.subTest(window=window):
                if os.environ.get("WF_USB_REPLAY_LOCAL") == "1":
                    replay = Path(os.environ.get("WF_USB_REPLAY_ROOT", ROOT))
                    path = replay / "artifacts/ota-usb-install" / f"20261204-{window}" / "app-before/before-uart.bin"
                    first = path.read_bytes()
                else:
                    first = synthetic(index)
                with self.assertRaisesRegex(ValueError, "malformed field|sample wire data"):
                    decoder.decode_capture(first, int(re.search(rb"\[record-snapshot\].*?token=(\d+)", first)[1]))
                result, raw = self.worker(first)
                self.assertEqual(len(set(self.tokens)), 2)
                self.assertEqual(result["records"]["token"], self.tokens[-1])
                self.assertEqual(result["decode_start"], len(first))
                self.assertTrue(raw.startswith(first) and self.wire.closed)

    @unittest.skipUnless(os.environ.get("WF_USB_REPLAY_ROOT"), "Local 12/08 UART artifacts")
    def test_replay_december_8(self):
        replay = Path(os.environ["WF_USB_REPLAY_ROOT"])
        for base, window in zip((replay, replay.with_name("wristflow-ui")), LATER_WINDOWS):
            with self.subTest(window=window):
                raw = (base / "artifacts/ota-usb-install" / window / "app-before/before-uart.bin").read_bytes()
                result, _ = self.worker(raw)
                self.assertEqual(result["decode_start"], len(raw))
                self.assertEqual(len(set(self.tokens)), 2)

    def test_power_splice_before_hex_requires_a_fresh_snapshot(self):
        token = 6570606931538756418
        for cut in (len("token=657060693153"), len(f"token={token} off"), len(f"token={token} offset=19")):
            with self.subTest(cut=cut):
                first = early_splice(cut, token)
                with self.assertRaisesRegex(ValueError, "malformed field|sample wire data"):
                    decoder.decode_capture(first, token)
                result, raw = self.worker(first)
                self.assertEqual(len(set(self.tokens)), 2)
                self.assertEqual(result["records"]["token"], self.tokens[-1])

    def test_foreign_prefix_before_power_is_not_a_splice(self):
        import ota_rom_backup
        token = 6570606931538756418
        power = POWER.rstrip(b"\r\n")
        for fragment in (b"token=6570606931538756419", b"garbage=1 "):
            with self.subTest(fragment=fragment):
                raw = b"[record-data] " + fragment + power + b"\r\n"
                self.assertFalse(ota_rom_backup.power_log_splice(raw, token))

    def test_truncated_snapshot_without_splice_is_rejected(self):
        raw = clean(7)
        end = raw.index(b"\r\n", raw.index(b"offset=192 hex="))
        damaged = raw[:end-1] + raw[end:]
        with self.assertRaisesRegex(ValueError, "chunk hex"):
            self.worker(POWER + damaged)
        self.assertEqual(self.tokens, [7])

    def test_charger_splice_in_completion_marker_rereads_on_request_timeout(self):
        raw = clean(7)
        cut = raw.index(b"[record-samples-end]") + len(b"[record-samp")
        first = raw[:cut] + b"[charger] entry_fault=20 input_qualified=1\r\n"
        result, _ = self.worker(first, export_error=TimeoutError("No complete response before deadline"))
        self.assertEqual(self.tokens, [7, 8])
        self.assertEqual(result["decode_start"], len(first))

    def test_standalone_power_line_and_corrupted_crc(self):
        raw = POWER + clean(7)
        self.worker(raw)
        self.assertEqual(len(self.tokens), 1)
        damaged = raw.replace(b"hex=5746524e", b"hex=5846524e", 1)
        self.assertNotEqual(damaged, raw)
        with self.assertRaises(ValueError):
            self.worker(damaged)
        self.assertEqual(len(self.tokens), 1)
        self.assertTrue(self.wire.closed)

    def test_corrupt_reread_rejected(self):
        with self.assertRaises(ValueError):
            self.worker(synthetic(0), subsequent=lambda token: clean(token).replace(b"hex=5746524e", b"hex=5846524e", 1))
        self.assertEqual(len(self.tokens), 2)
        self.assertTrue(self.wire.closed)

    def test_post_boot_snapshot_does_not_retry(self):
        with self.assertRaisesRegex(ValueError, "malformed field"):
            self.worker(synthetic(0), phase="after")
        self.assertEqual(len(self.tokens), 1)
        self.assertTrue(self.wire.closed)

    def test_persistent_interleave_is_bounded(self):
        with self.assertRaisesRegex(ValueError, "bounded read retries exhausted"):
            self.worker(synthetic(0), subsequent=lambda token: synthetic(0, token))
        self.assertEqual(len(set(self.tokens)), 3)
        self.assertTrue(self.wire.closed)

    def test_charge_log_in_cache_tail_does_not_change_decoded_records(self):
        clean_snapshot = clean(7)
        tail = b"[steps-ho" + POWER + b"urs] valid=1\r\n[pm-p1] phone=" + POWER + b"0\r\n"
        result, raw = self.worker(clean_snapshot, cache_tail=tail)
        self.assertEqual(self.tokens, [7])
        self.assertEqual(raw, clean_snapshot + tail)
        records = result["records"]
        intact = decoder.decode_capture(clean_snapshot, 7)
        self.assertNotEqual(records.pop("capture_sha256"), intact.pop("capture_sha256"))
        self.assertEqual(records, intact)

    def test_cache_query_failure_and_boot_tail_are_still_rejected(self):
        with self.assertRaisesRegex(TimeoutError, "cache reply incomplete"):
            self.worker(clean(7), cache_tail=POWER, cache_error=TimeoutError("cache reply incomplete"))
        self.assertEqual(self.tokens, [7])
        self.assertTrue(self.wire.closed)
        with self.assertRaisesRegex(ValueError, "boot/reset marker"):
            self.worker(clean(7), cache_tail=POWER + b"SFBL reboot\r\n")
        self.assertEqual(self.tokens, [7])
        self.assertTrue(self.wire.closed)


class UsbAwakeCleanup(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name)
        self.app = self.root / "app-before"
        self.app.mkdir()
        self.media = self.root / "media"
        self.media.mkdir()
        self.config = self.root / "binding.json"
        write_json(self.config, dict(root=str(self.root), port="SIM", location="SIM", endpoint="SIM"))
        write_json(self.app / "awake-intent.json", {"token": "01234567"})

    def test_failed_prepare_releases_only_the_owned_token_even_after_cancel(self):
        from test_serial_awake import WakeTransport

        wire = WakeTransport()
        wire.awake = True
        wire.open = lambda: None
        wire.close = lambda: None
        (self.root / "cancel").touch()
        report = {}

        def run_cleanup(argv, job, observer, cancel, seconds):
            self.assertFalse(observer.cancelled.is_set())
            self.assertEqual(argv[-4], "_release")
            installer.release_worker(Path(argv[-3]), argv[-2], argv[-1])
            return 0

        with (patch.object(installer, "run_owned", side_effect=run_cleanup),
              patch.object(installer, "port_identity", return_value="SIM"),
              patch.object(installer, "BoundedSerial", return_value=wire),
              self.assertRaisesRegex(ValueError, "prepare failed"),
              installer.owned_awake_cleanup(self.root, self.config, report)):
            raise ValueError("prepare failed")
        self.assertEqual(wire.writes, [b"\r\n", b"wf_awake stop 01234567\r\n"])
        self.assertEqual(report["awake_cleanup"]["before"], {"receipt": "stopped"})

    def test_cleanup_respects_rom_intent_and_unknown_worker_ownership(self):
        report = {}
        with (patch.object(installer, "run_owned") as worker, self.assertRaises(ReaderCleanupError),
              installer.owned_awake_cleanup(self.root, self.config, report)):
            raise ReaderCleanupError(None, "exit unconfirmed")
        self.assertEqual(report["awake_cleanup"]["before"]["state"], "worker_exit_unconfirmed")
        worker.assert_not_called()

        (self.media / "rom-entry-intent").touch()
        with (patch.object(installer, "run_owned") as worker,
              installer.owned_awake_cleanup(self.root, self.config, report)):
            pass
        self.assertEqual(report["awake_cleanup"]["before"]["state"], "rom_entry_attempted")
        worker.assert_not_called()

    def test_failed_cleanup_stays_unconfirmed(self):
        report = {}
        with (patch.object(installer, "run_owned", return_value=1),
              installer.owned_awake_cleanup(self.root, self.config, report)):
            pass
        self.assertEqual(report["awake_cleanup"]["before"]["state"], "release_unconfirmed")
