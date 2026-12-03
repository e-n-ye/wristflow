import io
from pathlib import Path
import sys
import threading
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from lab_serial import ProtocolError, SessionChanged
from serial_awake import AwakeClient


class Replies:
    def __init__(self, response=b"", before=b""):
        self.response = response
        self.buffer = before
        self.writes = []

    def write(self, wire):
        self.writes.append(wire)
        self.buffer = self.response
        return len(wire)

    def read(self, count):
        chunk, self.buffer = self.buffer[:count], self.buffer[count:]
        return chunk

    def event(self, *args, **kwargs):
        pass


class AwakeReceiptTest(unittest.TestCase):
    def client(self, response=b"", before=b""):
        self.io = Replies(response, before)
        return AwakeClient(self.io, io.BytesIO(), self.io, threading.Event(), timeout=0.05)

    def test_start_requires_fresh_matching_token(self):
        client = self.client(b"msh />[wf-awake] token=01020304 result=active\r\n")
        self.assertEqual(client.start("01020304", 300), "active")
        self.assertEqual(self.io.writes, [b"wf_awake start 01020304 300\r\n"])
        for receipt in (b"[wf-awake] token=01020304 result=active\n", b""):
            client = self.client(b"[wf-awake] token=01020305 result=active\n", before=receipt)
            with self.assertRaises(TimeoutError):
                client.start("01020304", 300)
            self.assertEqual(len(self.io.writes), 1)

    def test_stop_does_not_claim_another_owner(self):
        client = self.client(b"[wf-awake] token=01020304 result=other_owner\n")
        with self.assertRaisesRegex(ProtocolError, "other_owner"):
            client.stop("01020304")
        client = self.client(b"[wf-awake] token=01020304 result=inactive\n")
        self.assertEqual(client.stop("01020304"), "inactive")

    def test_bad_duration_and_boot_do_not_send_control(self):
        client = self.client()
        with self.assertRaises(ValueError):
            client.start("01020304", 1201)
        self.assertEqual(self.io.writes, [])
        client = self.client(before=b"[product] storage=ready\r\n")
        with self.assertRaises(SessionChanged):
            client.start("01020304", 300)
        self.assertEqual(self.io.writes, [])


class WakeTransport(Replies):
    # Excerpts from the 2026120314 KEY1 UART recording, before the first request.
    WAKE_LOG = (b'[product] wake event=KEY1\r\n'
                b'[pm-p1] tick=826540 allow=1 off=0 own_idle=1 sdk_idle=1\r\n'
                b'[I/DBG] Power on\r\n')

    def __init__(self, respond=True, renewable=True, synchronize=True, residual=b''):
        super().__init__()
        self.now = 10.0
        self.respond = respond
        self.renewable = renewable
        self.synchronize = synchronize
        self.line = residual
        self.awake = False
        self.events = []
        self.split_prompt = False

    def write(self, wire):
        self.writes.append(wire)
        if not self.awake:
            return len(wire)
        self.split_prompt = wire == b'\r\n'
        for byte in wire:
            if byte not in (ord('\r'), ord('\n')):
                self.line += bytes([byte])
                continue
            fields = self.line.decode('ascii').split()
            self.line = b''
            if fields and fields[0] == 'wf_awake':
                action, token = fields[1:3]
                result = {'start': 'active', 'renew': 'renewed', 'stop': 'stopped'}[action]
                marker = f'[wf-awake] token={token} renew=1\n' if self.renewable else ''
                self.buffer += (marker + f'[wf-awake] token={token} result={result}\n').encode()
            elif fields:
                self.buffer += f'{fields[0]}: command not found.\r\n'.encode()
            if self.synchronize:
                self.buffer += b'msh />'
        return len(wire)

    def read(self, count):
        self.now += .025
        if self.respond and not self.awake and self.now >= 12.5:
            self.awake = True
            self.buffer += self.WAKE_LOG + b'msh />'  # Pre-sync prompt must not satisfy the guard.
            return super().read(count)
        return super().read(min(count, 4) if self.split_prompt else count)

    def event(self, event, **fields):
        self.events.append((event, fields))


class WakeLeaseTest(unittest.TestCase):
    def run_lease(self, transport, test):
        from unittest.mock import patch
        from serial_awake import AwakeLease

        source = AwakeClient(transport, io.BytesIO(), transport, threading.Event())
        lease = AwakeLease(source, lambda: None, seconds=30)
        prompts = []
        with patch('serial_awake.time.monotonic', side_effect=lambda: transport.now):
            test(lease, lambda: prompts.append(transport.now))
        self.assertEqual(len(prompts), 1)

    def test_silent_wake_bridges_first_bytes_and_renews_same_token(self):
        transport = WakeTransport()

        def test(lease, prompt):
            lease.start(prompt)
            self.assertTrue(lease.client.can_renew)
            self.assertEqual(transport.writes[-2:], [b'\r\n',
                f'wf_awake start {lease.token} 30\r\n'.encode()])
            transport.now = lease.deadline - 3
            lease.ensure(10)
            self.assertEqual(transport.writes[-1], f'wf_awake renew {lease.token} 120\r\n'.encode())
            transport.now = lease.started + 1195
            with self.assertRaises(TimeoutError):
                lease.ensure(10)
            lease.close()
            self.assertEqual(transport.writes[-1], f'wf_awake stop {lease.token}\r\n'.encode())

        self.run_lease(transport, test)

    def test_recorded_probe_fragment_is_flushed_before_start(self):
        # The actual failure was "wwwwf_awake: command not found.".
        # Its leading three characters were already buffered in MSH when start arrived.
        transport = WakeTransport(residual=b'www')

        def test(lease, prompt):
            lease.start(prompt)
            self.assertIn(b'www: command not found.\r\n', lease.client.raw.getvalue())
            self.assertNotIn(b'wwwwf_awake', lease.client.raw.getvalue())
            events = [name for name, _ in transport.events]
            self.assertLess(events.index('wake_bytes'), events.index('wake_sync'))
            self.assertLess(events.index('wake_sync_ready'), events.index('tx'))
            lease.close()

        self.run_lease(transport, test)

    def test_wake_log_and_old_prompt_alone_never_send_control(self):
        transport = WakeTransport(synchronize=False)

        def test(lease, prompt):
            with self.assertRaisesRegex(TimeoutError, 'MSH'):
                lease.start(prompt)
            lease.close()
            self.assertEqual(set(transport.writes), {b'\r\n'})
            self.assertTrue(any(name == 'wake_sync' for name, _ in transport.events))

        self.run_lease(transport, test)

    def test_silence_stops_without_control_commands(self):
        transport = WakeTransport(respond=False)

        def test(lease, prompt):
            with self.assertRaises(TimeoutError):
                lease.start(prompt)
            lease.close()
            self.assertTrue(transport.writes)
            self.assertEqual(set(transport.writes), {b'\r\n'})
            self.assertLessEqual(len(transport.writes), 34)

        self.run_lease(transport, test)

    def test_legacy_stops_at_budget_without_attempting_renewal(self):
        transport = WakeTransport(renewable=False)

        def test(lease, prompt):
            lease.start(prompt)
            transport.now = lease.deadline - 2
            with self.assertRaises(TimeoutError):
                lease.ensure(10)
            lease.close()
            self.assertFalse(any(b'wf_awake renew ' in wire for wire in transport.writes))

        self.run_lease(transport, test)
