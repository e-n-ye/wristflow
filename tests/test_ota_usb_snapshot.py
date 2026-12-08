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
from lab_evidence import digest


WINDOWS = ("141257-825616-2026120315", "142745-880561-2026120315",
           "144726-343730-2026120402", "144858-212876-2026120402")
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
    def worker(self, first, *, subsequent=clean, phase="before", cache_tail=b"", cache_error=None):
        token = int(re.search(rb"\[record-snapshot\].*?token=(\d+)", first)[1])
        self.tokens = []
        self.wire = Wire()

        def export(client, nonce, deadline):
            self.tokens.append(nonce)
            client.raw.write(first if len(self.tokens) == 1 else subsequent(nonce))
            client.raw.flush()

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
                    path = ROOT / "artifacts/ota-usb-install" / f"20261204-{window}" / "app-before/before-uart.bin"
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
        for fragment in (b"token=6570606931538756419", f"token={token} offsex".encode(), b"garbage=1 "):
            with self.subTest(fragment=fragment):
                raw = b"[record-data] " + fragment + power + b"\r\n"
                self.assertFalse(ota_rom_backup.power_log_splice(raw, token, ValueError("malformed field")))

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
