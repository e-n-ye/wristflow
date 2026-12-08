"""Offline PPK2 checks, including independent v2 archive parsing."""
import csv
import http.client
import json
import pathlib
import random
import re
import struct
import sys
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import patch
import uuid
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "scripts"))
import ppk2_capture as cap  # noqa: E402
import ppk2_session as ps  # noqa: E402


def gui_load(path):
    """loadPPK2File + DataManager.loadData + FoldingBuffer.loadFromFile + FileData getters."""
    with zipfile.ZipFile(path) as archive:
        members = {name: archive.read(name) for name in archive.namelist()}
    metadata = json.loads(members["metadata.json"].decode())
    minimap = json.loads(members["minimap.raw"].decode())
    folding = {key: minimap[key] for key in ("lastElementFoldCount", "data", "maxNumberOfElements", "numberOfTimesToFold")}
    raw = members["session.raw"]
    length = len(raw) // 6
    currents = [struct.unpack_from("<f", raw, i * 6)[0] for i in range(length)]
    bits = [struct.unpack_from(">H", raw, i * 6 + 4)[0] for i in range(length)]
    return metadata, folding, currents, bits


def words(count, seed=7, start_counter=0):
    rng = random.Random(seed)
    result = []
    current_range = 2
    for index in range(count):
        if rng.random() < .02:
            current_range = rng.randrange(5)
        result.append(rng.randrange(0x4000) | current_range << 14 | ((start_counter + index) & 0x3f) << 18 |
                      rng.randrange(256) << 24)
    return result


def as_bytes(values):
    return b"".join(value.to_bytes(4, "little") for value in values)


METADATA = ("Calibrated: 1\nR0: 1003.5\nR1: 101.2\nR2: 10.3\nR3: 0.95\nR4: 0.044\nGS0: 0.0001\nGS1: 0\n"
            "GI0: 1.01\nO0: 12.5\nO2: -3\nS1: 0.002\nI1: -0.00001\nUG0: 1.02\nUG3: 0.99\nmode: 2\nvdd: 3900\nHW: 9173\n"
            "IA: 56\nEND\n")


class FormatTests(unittest.TestCase):
    def test_bit_conversion_matches_gui_examples(self):
        self.assertEqual(ps.convert_bits16(0), 0b0101010101010101)
        self.assertEqual(ps.convert_bits16(0xff), 0b1010101010101010)
        self.assertEqual(ps.MISSING_LOGIC, 0x5555)

    def test_metadata_follows_gui_fallbacks(self):
        meta = ps.parse_metadata(METADATA)
        modifiers, reset = ps.modifiers_from_metadata(meta)
        self.assertEqual(meta["vdd"], 3900)
        self.assertEqual(modifiers["gs"][1], 1)  # GUI `0 || 1`
        self.assertEqual(modifiers["o"][2], -3)
        self.assertEqual(modifiers["r"][4], 0.044)
        self.assertFalse(reset)
        _, reset = ps.modifiers_from_metadata(ps.parse_metadata(METADATA.replace("UG3: 0.99", "UG3: 1.3")))
        self.assertTrue(reset)
        with self.assertRaises(ValueError):
            ps.parse_metadata("R0: 1\n")

    def test_decoder_matches_reference_vector_across_chunk_splits(self):
        modifiers, _ = ps.modifiers_from_metadata(ps.parse_metadata(METADATA))
        data = bytes.fromhex("64400000774004158a40082a9d000d3fb0001154c3001569"
                             "d600197ee9001c93fc0020a80f0124bd220128d235812ce7")
        expected = [7833.426107500986, 7841.677494274588, 7849.929017193062,
                    7834.881660296542, 7834.881660296542, 21326.079039389362,
                    259416.25114314808, 70775.82999809954, 58038.2016179444,
                    47593.50063801266, 12.942239409665975, 32241.975146693574]
        expected_logic = [21845, 22118, 22937, 23210, 26213, 27030, 27305,
                          38490, 39317, 39590, 42585, 43370]
        for size in (1, 3, 4, 15, len(data)):
            decoder = ps.Decoder(modifiers, 3900)
            values, logic = [], []
            for offset in range(0, len(data), size):
                part_values, part_logic = decoder.feed(data[offset:offset + size])
                values.extend(part_values)
                logic.extend(part_logic)
            self.assertEqual(values, expected)
            self.assertEqual(logic, expected_logic)
            self.assertEqual(decoder.missing, 0)

    def test_snapshot_replays_identically(self):
        stream = as_bytes(words(5000))
        first = ps.Decoder(ps.DEFAULT_MODIFIERS, 3900)
        first.feed(stream[:6001])
        state = first.snapshot()
        expected = first.feed(stream[6001:])
        again = ps.Decoder(ps.DEFAULT_MODIFIERS, 3900, json.loads(json.dumps(state)))
        self.assertEqual(again.feed(stream[6001:]), expected)

    def test_counter_gap_and_range_error_keep_timeline_and_are_counted(self):
        stream = words(300)
        del stream[100:110]
        stream[200] = (stream[200] & ~(7 << 14)) | 6 << 14
        decoder = ps.Decoder(ps.DEFAULT_MODIFIERS, 3900)
        values, logic = decoder.feed(as_bytes(stream))
        self.assertEqual(len(values), 300)
        self.assertEqual(decoder.discontinuities, 1)
        self.assertEqual(decoder.missing, 11)
        self.assertEqual(decoder.range_errors, 1)
        self.assertEqual(values[100:110], [ps.MISSING_UA] * 10)
        self.assertEqual(logic[100], 0x5555)
        self.assertEqual([e["kind"] for e in decoder.events], ["counter_gap", "range_error"])

    def test_frame_layout_is_float_le_and_logic_be(self):
        frames = ps.pack_frames([1.5, 0.0], [0x1234, 0xabcd])
        self.assertEqual(bytes(frames), struct.pack("<f", 1.5) + b"\x12\x34" + struct.pack("<f", 0.0) + b"\xab\xcd")
        values, logic = ps.unpack_frames(frames)
        self.assertEqual((list(values), list(logic)), ([1.5, 0.0], [0x1234, 0xabcd]))

    def test_minimap_reference_after_two_folds(self):
        values = list(range(23))
        folding = ps.FoldingBuffer(maximum=8)
        for offset in range(0, len(values), 3):
            folding.add(values[offset:offset + 3], offset)
        result = json.loads(folding.to_json())
        self.assertEqual((result["numberOfTimesToFold"], result["lastElementFoldCount"]), (4, 1))
        data = result["data"]
        self.assertEqual(data["length"], 6)
        self.assertEqual([p["x"] for p in data["min"][:6]], [15, 55, 95, 153.125, 195, 220])
        self.assertEqual([p["y"] for p in data["min"][:6]], [200, 4000, 8000, 12000, 18000, 22000])
        self.assertEqual([p["y"] for p in data["max"][:6]], [3000, 7000, 11000, 17000, 21000, 22000])

    def test_archive_reads_back_with_gui_loader_and_statistics(self):
        directory = ROOT / "artifacts/ppk2-capture-tests" / uuid.uuid4().hex
        directory.mkdir(parents=True)
        decoder = ps.Decoder(ps.DEFAULT_MODIFIERS, 3900)
        writer = ps.SessionWriter(directory / ".work", 1796461583493.4)
        stream = as_bytes(words(25_000, seed=5))
        for offset in range(0, len(stream), 4096):
            writer.add(*decoder.feed(stream[offset:offset + 4096]))
        info = writer.finish(directory / "w.ppk2")
        self.assertFalse((directory / ".work").exists())
        metadata, folding, currents, bits = gui_load(directory / "w.ppk2")
        self.assertEqual(metadata, {"metadata": {"samplesPerSecond": 100000, "startSystemTime": 1796461583493},
                                    "formatVersion": 2})
        self.assertEqual(len(currents), 25_000)
        self.assertEqual(folding["data"]["length"], writer.folding.length)
        mean = sum(currents) / len(currents)
        stats = ps.archive_statistics(directory / "w.ppk2")
        self.assertAlmostEqual(stats["mean_mA"], mean / 1000, delta=1e-12)
        self.assertEqual(stats["max_mA"], max(currents) / 1000)
        self.assertAlmostEqual(stats["charge_mC"], sum(currents) / ps.RATE / 1000, delta=1e-12)
        self.assertEqual(stats["session_sha256"], info["session_sha256"])
        self.assertTrue(all(b in ps.BITS16 for b in bits))


class OperatorBot(threading.Thread):
    """Answers the shared page over HTTP exactly like the browser script does."""

    def __init__(self, runner, answers=None, cancel_on=None):
        super().__init__(daemon=True)
        self.runner = runner
        self.answers = answers or {}
        self.cancel_on = cancel_on
        self.seen = set()
        self.cancelled = False

    def request(self, method, path, body=None, token=None):
        connection = http.client.HTTPConnection("127.0.0.1", self.port, timeout=5)
        headers = {}
        if body is not None:
            headers = {"Content-Type": "application/json", "Origin": f"http://127.0.0.1:{self.port}",
                       "X-Workflow-Token": token}
        connection.request(method, path, body=json.dumps(body) if body is not None else None, headers=headers)
        response = connection.getresponse()
        payload = response.read()
        connection.close()
        return response.status, payload

    def run(self):
        while not hasattr(self.runner, "console"):
            time.sleep(.02)
        self.port = self.runner.console.server.server_port
        _, page = self.request("GET", "/")
        token = re.search(rb'const token="([^"]+)"', page).group(1).decode()
        while True:
            _, raw = self.request("GET", "/state")
            state = json.loads(raw)
            if state["result"]:
                self.request("POST", "/seen", {}, token)
                return
            if self.cancel_on and not self.cancelled and self.cancel_on(state):
                self.cancelled = True
                self.request("POST", "/cancel", {}, token)
            prompt = state["prompt"]
            if prompt and not prompt.get("automatic") and prompt["id"] not in self.seen:
                self.seen.add(prompt["id"])
                answer = self.answers.get(prompt["phase"], prompt.get("choices", ["continue"])[0])
                self.request("POST", "/reply", {"id": prompt["id"], "answer": answer}, token)
            time.sleep(.05)


def run_plan(steps, device, answers=None, cancel_on=None, **plan):
    out = ROOT / "artifacts/ppk2-capture-tests" / uuid.uuid4().hex
    validated = cap.validate_plan(dict({"name": "test", "steps": steps}, **plan))
    runner = cap.Runner(validated, out, device_factory=lambda: device, simulate=True, page_port=0, linger_s=0)
    bot = OperatorBot(runner, answers, cancel_on)
    bot.start()
    code = runner.run()
    bot.join(5)
    result = json.loads((out / "result.json").read_text(encoding="utf-8"))
    return code, result, out


READY = {"id": "ready", "kind": "prompt", "message": "ready"}


def power_commands(device):
    return [c for c in device.commands if c[0] in ("power", "voltage", "mode")]


class RunnerTests(unittest.TestCase):
    def test_uses_data_endpoint_when_ppk2_enumerates_two_com_ports(self):
        def port(device, position, serial="wristflow-ppk2"):
            return SimpleNamespace(device=device, location=position, serial_number=serial,
                                   vid=cap.PPK2_USB[0], pid=cap.PPK2_USB[1])

        data = port("COM13", "1-1:x.1")
        auxiliary = port("COM12", "1-1:x.3")
        other = port("COM3", "1-2:x.1", serial="other")
        candidates = (auxiliary, other, data)
        self.assertIs(cap.select_ppk2_port(candidates, "WRISTFLOW-PPK2"), data)
        self.assertIs(cap.select_ppk2_port(candidates, "wristflow-ppk2", "com13"), data)
        with self.assertRaises(cap.DeviceLost):
            cap.select_ppk2_port(candidates, "wristflow-ppk2", "COM12")
        with self.assertRaises(cap.DeviceLost):
            cap.select_ppk2_port((port("COM1", None), port("COM2", None)), "wristflow-ppk2")
        single = port("COM15", None)
        self.assertIs(cap.select_ppk2_port((single,), "wristflow-ppk2"), single)

    def test_builtin_plan_matches_first_round(self):
        plan = cap.validate_plan(cap.builtin_plan("first-retest"))
        captures = [s for s in plan["steps"] if s["kind"] == "capture"]
        self.assertEqual([s["seconds"] for s in captures], [60, 60, 60, 360, 360, 360, 1200])
        self.assertEqual(plan["voltage_mV"], 3900)
        self.assertTrue(all(s["timeout_s"] >= 600 for s in plan["steps"] if s["kind"] == "prompt"))
        self.assertFalse(any(s["kind"] == "power" for s in plan["steps"]))
        with self.assertRaises(ValueError):
            cap.validate_plan({"voltage_mV": 4201, "steps": [READY]})
        with self.assertRaises(ValueError):
            cap.validate_plan({"steps": [dict(READY, timeout_s=300)]})

    def test_second_window_gates_ota_and_includes_endurance(self):
        plan = cap.validate_plan(cap.builtin_plan("second-window"))
        captures = [s for s in plan["steps"] if s["kind"] == "capture"]
        self.assertEqual([s["seconds"] for s in captures], [360, 620, 60, 60, 60, 360, 360, 360, 1200, 360, 360])
        self.assertEqual(captures[0]["expect_mean_mA"], [.653, .663])
        self.assertEqual(captures[1]["timeout_s"], 600)
        self.assertEqual(plan["steps"][-1]["id"], "endurance-exit")
        self.assertFalse(any(s["kind"] == "power" for s in plan["steps"]))

    def test_cold_start_ota_and_endurance_share_one_open_stream(self):
        class UnpoweredWatch(cap.SimulatedWatch):
            powered = False

            def current(self, t):
                return super().current(t) if self.powered else 0

        class ColdDevice(cap.FakePpk2):
            def power(self, on):
                super().power(on)
                self.watch.powered = on

        device = ColdDevice(UnpoweredWatch())
        plan = cap.builtin_plan("baseline-from-cold")
        steps = plan["steps"]
        self.assertFalse(any(s["id"] == "compare" for s in steps))
        self.assertEqual([s["id"] for s in steps if s.get("cold_start")], ["cold-start"])
        with self.assertRaises(ValueError):
            cap.validate_plan({"steps": [dict(steps[0], cold_start="false")]})
        with self.assertRaises(ValueError):
            cap.validate_plan({"steps": [dict(steps[0], id="before", cold_start=False), steps[0]]})
        # Retain the operator gates but use short windows so the test finishes offline.
        short_steps = []
        for step in steps:
            if step["kind"] == "settle":
                continue
            if step["kind"] == "capture" and "message" not in step:
                step = dict(step, seconds=.8, expect_mean_mA=[0, 60])
            short_steps.append(step)
        code, result, out = run_plan(short_steps, device)
        self.assertEqual((code, result["outcome"], result["output_state"]), (0, "passed", "on_sent"))
        self.assertEqual(device.commands, [("metadata",), ("start", 3900), ("power", True), ("stop",), ("close",)])
        self.assertEqual([w["window"] for w in result["windows"]],
                         [step["id"] for step in short_steps if step["kind"] == "capture"])
        self.assertTrue(all(w["valid"] for w in result["windows"]))
        boot = out / result["windows"][0]["directory"]
        self.assertTrue(cap.replay_window(boot)["match"])
        events = [json.loads(line) for line in (out / "events.jsonl").read_text(encoding="utf-8").splitlines()]
        start_command = next(e for e in events if e["kind"] == "cold_start_command")
        self.assertGreaterEqual(start_command["samples_before_command"], cap.COLD_START_PRETRIGGER)
        self.assertLess(start_command["sequence"], next(e["sequence"] for e in events
                                                         if e["kind"] == "prompt" and e["phase"] == "ota-ready"))

    @patch.object(ps, "RATE", 10_000)
    @patch.object(cap, "COLD_START_PRETRIGGER", 2_500)
    def test_power_breakdown_uses_one_stream_and_preserves_experiment_order(self):
        plan = cap.validate_plan(cap.builtin_plan("power-breakdown"))
        steps = plan["steps"]
        windows = {s["id"]: s["seconds"] for s in steps if s["kind"] == "capture"}
        self.assertEqual(list(windows)[:4], ["cold-start", "hibernate-entry", "hibernate", "hibernate-wake"])
        self.assertEqual(windows["hibernate"], 600)
        self.assertEqual([key for key in windows if key.startswith("ota-")],
                         [f"ota-{version}" for version in range(2026120640, 2026120646)])
        self.assertEqual([windows[key] for key in ("connected", "uart", "sensor", "minimum", "advertising-slow")],
                         [360] * 5)
        self.assertEqual([s["mV"] for s in steps if s["kind"] == "voltage"], [3900, 3700, 4150, 3900])
        running = cap.validate_plan(cap.builtin_plan("power-breakdown-running"))
        self.assertEqual([s["id"] for s in running["steps"]], [s["id"] for s in steps if not s.get("cold_start")])
        shortened = []
        for step in steps:
            if step["kind"] == "settle":
                continue
            if step["kind"] == "capture" and "message" not in step:
                step = dict(step, seconds=.5, expect_mean_mA=[0, 60])
            shortened.append(step)
        device = cap.FakePpk2(output_on=False)
        code, result, out = run_plan(shortened, device, answers={"ring": "缺测"})
        self.assertEqual(code, 0, result)
        self.assertEqual(device.commands, [("metadata",), ("start", 3900), ("power", True),
                                          ("voltage", 3700), ("voltage", 4150), ("voltage", 3900),
                                          ("stop",), ("close",)])
        self.assertEqual([w["window"] for w in result["windows"]], [key for key in windows if key != "ring"])
        for name, voltage in (("voltage-3700", 3700), ("voltage-4150", 4150), ("voltage-3900-return", 3900)):
            window = next(w for w in result["windows"] if w["window"] == name)
            folder = out / window["directory"]
            summary = json.loads((folder / "summary.json").read_text(encoding="utf-8"))
            self.assertEqual(summary["decoder"]["vdd_mV"], voltage)
            self.assertTrue(cap.replay_window(folder)["match"])

    def test_cn3_uses_passive_meter_with_nominal_voltage_and_no_output_commands(self):
        for branch, voltage in (("5-6", 3900), ("7-8", 3900), ("11-12", 3300)):
            plan = cap.validate_plan(cap.builtin_plan("cn3-" + branch))
            self.assertEqual(plan["meter_mode"], "ampere")
            self.assertEqual(plan["voltage_mV"], voltage)
            captures = [s for s in plan["steps"] if s["kind"] == "capture"]
            self.assertTrue(captures[0]["external_start"])
            self.assertEqual(captures[1]["seconds"], 360)
        steps = [READY, captures[0], dict(captures[1], seconds=.3, expect_mean_mA=[0, 60])]
        device = cap.FakePpk2(mode=cap.AMPERE_METER, output_on=False)
        code, result, _ = run_plan(steps, device, meter_mode="ampere", voltage_mV=3300)
        self.assertEqual(code, 0, result)
        self.assertEqual(device.commands, [("metadata",), ("power", True), ("start", 3300), ("stop",), ("close",)])
        switched = cap.FakePpk2(mode=cap.SOURCE_METER, output_on=False)
        code, result, _ = run_plan(steps, switched, meter_mode="ampere", voltage_mV=3300, allow_mode_change=True)
        self.assertEqual(code, 0, result)
        self.assertEqual(switched.commands[:3], [("metadata",), ("mode", 1), ("power", True)])
        fixed = cap.FakePpk2(mode=cap.SOURCE_METER, output_on=False)
        code, _, _ = run_plan(steps, fixed, meter_mode="ampere", voltage_mV=3300)
        self.assertEqual(code, 1)
        self.assertEqual(fixed.commands, [("metadata",), ("close",)])
        self.assertEqual(result["metadata"]["vdd_mV"], 3900)
        self.assertEqual(result["metadata"]["decode_voltage_mV"], 3300)
        wrong = cap.FakePpk2(vdd=4500, output_on=False)
        code, _, _ = run_plan(steps, wrong, meter_mode="ampere", voltage_mV=3300)
        self.assertEqual(code, 1)
        self.assertEqual(wrong.commands, [("metadata",), ("close",)])
        with self.assertRaises(ValueError):
            cap.validate_plan({"meter_mode": "ampere", "steps": steps + [{"id": "off", "kind": "power", "state": "off"}]})
        with self.assertRaises(ValueError):
            cap.validate_plan({"meter_mode": "ampere", "steps": steps + [{"id": "voltage", "kind": "voltage", "mV": 4150}]})

    def test_prompted_capture_has_raw_evidence_before_operator_can_start(self):
        device = cap.FakePpk2()
        observed = []

        def inspect_prompt(state):
            if state["prompt"] and state["prompt"]["phase"] == "ota":
                observed.append(state["live"])
            return False

        step = {"id": "ota", "kind": "capture", "seconds": 620, "message": "do it"}
        code, result, out = run_plan([READY, step], device, cancel_on=inspect_prompt)
        self.assertEqual(code, 0)
        directory = out / result["windows"][0]["directory"]
        with (out / "monitor.csv").open(encoding="utf-8") as stream:
            self.assertGreaterEqual(len(list(csv.DictReader(stream))), 1)
        self.assertTrue(observed)
        self.assertGreater(result["windows"][0]["samples"], 0)
        self.assertLess(result["windows"][0]["samples"], 620 * ps.RATE)
        self.assertTrue(cap.replay_window(directory)["match"])
        self.assertEqual(power_commands(device), [])

    def test_low_current_at_takeover_does_not_cold_start(self):
        class Unpowered(cap.SimulatedWatch):
            def current(self, t):
                return 0

        device = cap.FakePpk2(Unpowered())
        code, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .2}], device)
        self.assertEqual((code, result["outcome"], result["windows"]), (1, "error", []))
        self.assertEqual(power_commands(device), [])

    def test_plan_passes_with_valid_windows_and_untouched_output(self):
        device = cap.FakePpk2()
        steps = [READY,
                 {"id": "lit", "kind": "settle", "seconds": 1, "min_mA": 5, "timeout_s": 10},
                 {"id": "w1", "kind": "capture", "seconds": .3, "expect_mean_mA": [5, 40]},
                 {"id": "dark", "kind": "prompt", "message": "dark", "simulate_scene": "black"},
                 {"id": "dark-settle", "kind": "settle", "seconds": 2, "max_mA": 3, "timeout_s": 15},
                 {"id": "w2", "kind": "capture", "seconds": 1.2, "expect_mean_mA": [.05, 3]}]
        code, result, out = run_plan(steps, device)
        self.assertEqual((code, result["outcome"], result["output_state"]), (0, "passed", "assumed_on"))
        self.assertEqual(power_commands(device), [])
        self.assertEqual([w["valid"] for w in result["windows"]], [True, True])
        for row in result["windows"]:
            directory = out / row["directory"]
            summary = json.loads((directory / "summary.json").read_text(encoding="utf-8"))
            self.assertEqual(summary["stats"]["sample_count"], summary["target_samples"])
            self.assertEqual(summary["stats"]["missing_samples"], 0)
            self.assertTrue(cap.replay_window(directory)["match"])
            _, _, currents, _ = gui_load(next(directory.glob("*.ppk2")))
            self.assertAlmostEqual(sum(currents) / len(currents) / 1000, summary["stats"]["mean_mA"], delta=1e-9)
            self.assertGreater(summary["usb"]["chunks_in_window"], 0)
            self.assertEqual(summary["files"]["ppk2"]["sha256"], ps.sha256_file(next(directory.glob("*.ppk2"))))
        self.assertGreater(result["windows"][0]["mean_mA"], 10)
        self.assertLess(result["windows"][1]["mean_mA"], 1)
        with (out / "monitor.csv").open(encoding="utf-8") as stream:
            self.assertGreaterEqual(len(list(csv.DictReader(stream))), 4)

    def test_counter_gap_marks_window_invalid(self):
        device = cap.FakePpk2(drop=(200_000, 10))
        code, result, out = run_plan([READY, {"id": "w", "kind": "capture", "seconds": 2.5}], device)
        self.assertEqual((code, result["outcome"]), (1, "error"))
        window = result["windows"][0]
        self.assertFalse(window["valid"])
        self.assertIn("counter_gap", window["invalid_reasons"])
        summary = json.loads((out / window["directory"] / "summary.json").read_text(encoding="utf-8"))
        self.assertEqual(summary["stats"]["missing_samples"], 10)
        self.assertEqual(power_commands(device), [])

    def test_overcurrent_switches_output_off(self):
        class LateSurge(cap.SimulatedWatch):
            def current(self, t):
                return 500_000.0 if t > 1.6 else super().current(t)

        device = cap.FakePpk2(LateSurge())
        salvage = cap.Runner._salvage
        power_before_salvage = []

        def inspect_salvage(runner, reason):
            power_before_salvage.extend(power_commands(device))
            salvage(runner, reason)

        with patch.object(cap.Runner, "_salvage", inspect_salvage):
            code, result, out = run_plan([READY, {"id": "w", "kind": "capture", "seconds": 3}], device)
        self.assertEqual((code, result["outcome"], result["output_state"]), (1, "error", "off_by_safety"))
        self.assertEqual(power_commands(device), [("power", False)])
        self.assertEqual(power_before_salvage, [("power", False)])
        self.assertIn("安全停止", result["detail"])
        self.assertGreater(result["session"]["safety"]["longest_over_run_samples"], 10_000)
        self.assertIn("safety", result["windows"][0]["invalid_reasons"])
        summary = json.loads((out / result["windows"][0]["directory"] / "summary.json").read_text(encoding="utf-8"))
        self.assertTrue(cap.replay_window(out / result["windows"][0]["directory"])["match"])
        self.assertGreater(summary["stats"]["max_mA"], 400)

    def test_overcurrent_before_any_window(self):
        device = cap.FakePpk2()
        steps = [READY, {"id": "boom", "kind": "prompt", "message": "x", "simulate_scene": "overcurrent"},
                 {"id": "w", "kind": "capture", "seconds": 1}]
        _, result, _ = run_plan(steps, device)
        self.assertEqual((result["outcome"], result["output_state"], result["windows"]), ("error", "off_by_safety", []))

    def test_disconnect_attempts_output_off(self):
        device = cap.FakePpk2(disconnect_after_s=2.0, fail_power=True)
        code, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": 3}], device)
        self.assertEqual((code, result["output_state"]), (1, "off_failed"))
        self.assertTrue(result["power_continuity_lost"])
        self.assertEqual(power_commands(device), [("power", False)])
        self.assertIn("设备断开", result["detail"])

    def test_voltage_and_mode_guards_send_no_unplanned_commands(self):
        device = cap.FakePpk2(vdd=4300)
        _, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .2}], device)
        self.assertEqual((result["outcome"], result["output_state"]), ("error", "off_by_safety"))
        self.assertEqual(power_commands(device), [("power", False)])
        for fake in (cap.FakePpk2(mode=1), cap.FakePpk2(vdd=3700)):
            _, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .2}], fake)
            self.assertEqual((result["outcome"], result["output_state"]), ("error", "assumed_on"))
            self.assertEqual(power_commands(fake), [])
            self.assertFalse(any(c[0] == "start" for c in fake.commands))
        fake = cap.FakePpk2(vdd=3700)
        _, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .2}], fake, allow_voltage_change=True)
        self.assertEqual(result["outcome"], "passed")
        self.assertEqual(power_commands(fake), [("voltage", 3900)])

    def test_operator_may_switch_output_off_at_the_end(self):
        device = cap.FakePpk2()
        _, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .2}], device,
                                answers={"finish": cap.OUTPUT_OFF})
        self.assertEqual((result["outcome"], result["output_state"]), ("passed", "off_by_operator"))
        self.assertEqual(power_commands(device), [("power", False)])

    def test_cancel_during_capture_keeps_partial_evidence_and_output(self):
        device = cap.FakePpk2()

        def during_capture(state):
            return any(p["id"] == "w" and p["state"] == "running" for p in state["phases"])

        _, result, out = run_plan([READY, {"id": "w", "kind": "capture", "seconds": 5}], device,
                                  cancel_on=during_capture)
        self.assertEqual((result["outcome"], result["output_state"]), ("cancelled", "assumed_on"))
        self.assertEqual(power_commands(device), [])
        window = result["windows"][0]
        self.assertIn("cancelled", window["invalid_reasons"])
        self.assertTrue((out / window["directory"] / "raw-usb.bin").stat().st_size > 0)

    def test_condition_mismatch_stops_the_plan(self):
        device = cap.FakePpk2()
        _, result, _ = run_plan([READY, {"id": "w", "kind": "capture", "seconds": .3, "expect_mean_mA": [.05, 3]},
                                 {"id": "w2", "kind": "capture", "seconds": .3}], device)
        self.assertEqual(result["outcome"], "error")
        self.assertEqual(len(result["windows"]), 1)
        self.assertIn("condition", result["windows"][0]["invalid_reasons"])


if __name__ == "__main__":
    unittest.main()
