"""PPK2 sample decoding and Power Profiler 4.4.1 compatible .ppk2 archives.

Pure standard library; never opens a device.  The decoding mirrors nRF Connect
Power Profiler 4.4.1 (``serialDevice.ts`` getAdcResult/parseMeta,
``deviceActions.ts`` capping and ``bitConversion.ts`` convertBits16).  The
archive mirrors ``saveFileHandler.ts`` (zip of metadata.json, minimap.raw and
session.raw), ``foldingBuffer.ts`` (minimap) and ``loadFileHandler.ts`` (load).
Sample continuity uses the 6-bit counter of every 32-bit PPK2 word.
"""
from __future__ import annotations

from array import array
import hashlib
import json
import math
import os
from pathlib import Path
import sys
import zipfile

RATE = 100_000
FRAME = 6
FORMAT_VERSION = 2
MISSING_UA = 0.2  # GUI `value ?? 0.2` for an emitted-but-missing sample
ARCHIVE_MEMBERS = ("metadata.json", "minimap.raw", "session.raw")
DEFAULT_MODIFIERS = {
    "r": [1031.64, 101.65, 10.15, 0.94, 0.043],
    "gs": [1, 1, 1, 1, 1],
    "gi": [1, 1, 1, 1, 1],
    "o": [0, 0, 0, 0, 0],
    "s": [0, 0, 0, 0, 0],
    "i": [0, 0, 0, 0, 0],
    "ug": [1, 1, 1, 1, 1],
}
ADC_MULT = 1.8 / 163840
SPIKE_FILTER = {"alpha": 0.18, "alpha5": 0.06, "samples": 3}

if sys.byteorder != "little":  # array('I').frombytes relies on host order
    raise RuntimeError("PPK2 decoding requires a little-endian host")


def convert_bits16(b8):
    return sum((1 + ((b8 >> channel) & 1)) << (2 * channel) for channel in range(8))


BITS16 = tuple(convert_bits16(value) for value in range(256))
MISSING_LOGIC = BITS16[0]  # GUI convertBits16(undefined)


def parse_metadata(text):
    """Parse the GET_META_DATA reply the way the GUI does (lower-case keys)."""
    if "END" not in text:
        raise ValueError("Incomplete PPK2 metadata")
    body = text.replace("END", "", 1).strip().lower()
    values = {}
    for line in body.splitlines():
        line = line.strip()
        if not line:
            continue
        key, separator, raw = line.partition(": ")
        if not separator:
            raise ValueError(f"Malformed metadata line: {line!r}")
        raw = raw.strip()
        values[key.strip()] = None if raw in ("-nan", "nan") else float(raw)
    for key in ("mode", "vdd"):
        if values.get(key) is None or not math.isfinite(values[key]):
            raise ValueError(f"Metadata misses a finite {key}")
    return values


def modifiers_from_metadata(meta):
    """GUI parseMeta (`meta[key] || default`) followed by initGains' range check."""
    modifiers = {}
    for key, defaults in DEFAULT_MODIFIERS.items():
        row = []
        for index, default in enumerate(defaults):
            value = meta.get(f"{key}{index}")
            row.append(value if value else default)
        modifiers[key] = row
    reset = any(abs(gain - 1) > .1 for gain in modifiers["ug"])
    if reset:
        modifiers["ug"] = [1, 1, 1, 1, 1]
    return modifiers, reset


class Decoder:
    """Stateful word decoder; snapshot() makes a window independently replayable."""

    def __init__(self, modifiers, vdd_mV, state=None):
        self.modifiers = {key: list(values) for key, values in modifiers.items()}
        self.set_decode_voltage(vdd_mV)
        self.avg = None
        self.avg4 = None
        self.prev_range = None
        self.range_age = SPIKE_FILTER["samples"]
        self.expected = None
        self.remainder = b""
        self.words = 0
        self.missing = 0
        self.range_errors = 0
        self.discontinuities = 0
        self.events = []  # bounded list of continuity/range anomalies
        if state:
            self.avg = state["avg"]
            self.avg4 = state["avg4"]
            self.prev_range = state["prev_range"]
            self.range_age = state["range_age"]
            self.expected = state["expected"]
            self.remainder = bytes.fromhex(state["remainder"])

    def set_decode_voltage(self, vdd_mV):
        self.vdd_mV = float(vdd_mV)
        m = self.modifiers
        self.ranges = tuple(
            (m["o"][r], ADC_MULT / m["r"][r], m["gs"][r], m["gi"][r], m["ug"][r],
             m["s"][r] * (self.vdd_mV / 1000) + m["i"][r]) for r in range(5))

    def snapshot(self):
        return {"avg": self.avg, "avg4": self.avg4, "prev_range": self.prev_range,
                "range_age": self.range_age,
                "expected": self.expected, "remainder": self.remainder.hex()}

    def _event(self, kind, **values):
        if len(self.events) < 1000:
            self.events.append({"kind": kind, **values})

    def feed(self, data, position=0):
        """Return (values_uA, logic16) for whole words; `position` labels events."""
        buffer = self.remainder + bytes(data) if self.remainder else bytes(data)
        end = len(buffer) - len(buffer) % 4
        self.remainder = buffer[end:]
        words = array("I")
        words.frombytes(buffer[:end])
        values = []
        logic = []
        put_value = values.append
        put_logic = logic.append
        ranges = self.ranges
        bits16 = BITS16
        alpha = SPIKE_FILTER["alpha"]
        alpha5 = SPIKE_FILTER["alpha5"]
        spike_samples = SPIKE_FILTER["samples"]
        avg, avg4 = self.avg, self.avg4
        prev_range, age = self.prev_range, self.range_age
        expected = self.expected
        for word in words:
            counter = (word >> 18) & 0x3f
            if expected is not None and counter != expected:
                gap = (counter - expected) & 0x3f
                self.discontinuities += 1
                self.missing += gap
                self._event("counter_gap", position=position + len(values), expected=expected,
                            counter=counter, inferred_missing=gap)
                for _ in range(gap):
                    put_value(MISSING_UA)
                    put_logic(MISSING_LOGIC)
            expected = (counter + 1) & 0x3f
            measurement_range = (word >> 14) & 7
            if measurement_range > 4:
                # The GUI would produce NaN here; keep the timeline and invalidate.
                self.range_errors += 1
                self.missing += 1
                self._event("range_error", position=position + len(values), range=measurement_range)
                put_value(MISSING_UA)
                put_logic(MISSING_LOGIC)
                continue
            o, k, gs, gi, ug, add = ranges[measurement_range]
            plain = ((word & 0x3fff) * 4 - o) * k
            adc = ug * (plain * (gs * plain + gi) + add)
            if measurement_range != prev_range and prev_range is not None:
                age = 0
            # Ignore the first two readings entering the highest hardware range.
            if measurement_range != 4 or age >= 2:
                avg = adc if avg is None else alpha * adc + (1.0 - alpha) * avg
                avg4 = adc if avg4 is None else alpha5 * adc + (1.0 - alpha5) * avg4
            if age < spike_samples:
                adc = avg4 if measurement_range == 4 else avg
                age += 1
            prev_range = measurement_range
            value = adc * 1e6
            put_value(value if value >= 0.2 else 0.0)
            put_logic(bits16[word >> 24])
        self.words += len(words)
        self.avg, self.avg4 = avg, avg4
        self.prev_range, self.range_age = prev_range, age
        self.expected = expected
        return values, logic


def pack_frames(values, logic):
    """Frames are float32 LE current (uA) followed by uint16 BE logic."""
    currents = array("f", values).tobytes()
    bits = array("H", logic)
    bits.byteswap()
    bits = bits.tobytes()
    frames = bytearray(len(values) * FRAME)
    for offset in range(4):
        frames[offset::FRAME] = currents[offset::4]
    frames[4::FRAME] = bits[0::2]
    frames[5::FRAME] = bits[1::2]
    return frames


def unpack_frames(frames):
    if len(frames) % FRAME:
        raise ValueError("Frame bytes are not a multiple of 6")
    currents = bytearray(len(frames) // FRAME * 4)
    bits = bytearray(len(frames) // FRAME * 2)
    for offset in range(4):
        currents[offset::4] = frames[offset::FRAME]
    bits[0::2] = frames[4::FRAME]
    bits[1::2] = frames[5::FRAME]
    values = array("f")
    values.frombytes(bytes(currents))
    logic = array("H")
    logic.frombytes(bytes(bits))
    logic.byteswap()
    return values, logic


class FoldingBuffer:
    """Port of foldingBuffer.ts, processed per bucket instead of per sample.

    Min/max are exact; the bucket x (timestamp running mean) may differ from the
    GUI only by floating-point rounding.  It is used only for the overview chart.
    """

    def __init__(self, maximum=10_000):
        self.maximum = maximum
        self.times_to_fold = 1
        self.count = 0
        self.length = 0
        self.min = [None] * maximum
        self.max = [None] * maximum

    def add(self, values, first_index):
        position = 0
        total = len(values)
        while position < total:
            if self.count == 0:
                timestamp = 1e6 * (first_index + position) / RATE
                self.min[self.length] = [timestamp, sys.float_info.max]
                self.max[self.length] = [timestamp, -sys.float_info.max]
                self.length += 1
            take = min(self.times_to_fold - self.count, total - position)
            if self.length == self.maximum:
                take = 1
            part = values[position:position + take]
            first = first_index + position
            timestamps = 1e6 * (first + first + take - 1) / 2 / RATE * take
            low, high = self.min[self.length - 1], self.max[self.length - 1]
            x = (low[0] * self.count + timestamps) / (self.count + take)
            low[0] = high[0] = x
            low[1] = min(low[1], max(min(part) * 1000, 200))
            high[1] = max(high[1], max(max(part) * 1000, 200))
            self.count += take
            position += take
            if self.count == self.times_to_fold:
                self.count = 0
            if self.length == self.maximum:
                self._fold()

    def _fold(self):
        self.times_to_fold *= 2
        for data, select in ((self.min, min), (self.max, max)):
            for index in range(len(data) // 2):
                a, b = data[index * 2], data[index * 2 + 1]
                data[index] = [(a[0] + b[0]) / 2, select(a[1], b[1])]
        self.length //= 2

    def to_json(self):
        def points(data):
            return [None if item is None else {"x": item[0], "y": item[1]} for item in data]
        return json.dumps({"lastElementFoldCount": self.count,
                           "data": {"length": self.length, "min": points(self.min), "max": points(self.max)},
                           "maxNumberOfElements": self.maximum, "numberOfTimesToFold": self.times_to_fold},
                          separators=(",", ":"))


class Statistics:
    """Exact statistics over the float32 values actually written to session.raw."""

    def __init__(self):
        self.samples = 0
        self.sum = 0.0
        self.minimum = math.inf
        self.maximum = -math.inf
        self.peak_index = None
        self.zero = 0
        self.at_or_above_600_mA = 0

    def add(self, stored):
        if not stored:
            return
        peak = max(stored)
        if peak > self.maximum:
            self.maximum = peak
            self.peak_index = self.samples + stored.index(peak)
        self.minimum = min(self.minimum, min(stored))
        self.sum += math.fsum(stored)
        self.zero += stored.count(0.0)
        if peak >= 600_000:
            self.at_or_above_600_mA += sum(value >= 600_000 for value in stored)
        self.samples += len(stored)

    def summary(self):
        if not self.samples:
            return {"sample_count": 0}
        mean = self.sum / self.samples
        duration = self.samples / RATE
        return {"sample_count": self.samples, "duration_s": duration, "mean_mA": mean / 1000,
                "max_mA": self.maximum / 1000, "min_mA": self.minimum / 1000,
                "peak_time_s": self.peak_index / RATE, "zero_capped_samples": self.zero,
                "samples_at_or_above_600_mA": self.at_or_above_600_mA,
                "charge_mC": self.sum / RATE / 1000, "charge_mAh": mean / 1000 * duration / 3600}


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as stream:
        while chunk := stream.read(4 * 1024 * 1024):
            digest.update(chunk)
    return digest.hexdigest()


class SessionWriter:
    """Writes frames, statistics and minimap; finish() zips a GUI-loadable .ppk2."""

    def __init__(self, work, start_system_time_ms=None):
        self.work = Path(work)
        self.work.mkdir(parents=True, exist_ok=False)
        self.raw_path = self.work / "session.raw"
        self.stream = self.raw_path.open("xb")
        self.digest = hashlib.sha256()
        self.stats = Statistics()
        self.folding = FoldingBuffer()
        self.start_system_time_ms = start_system_time_ms

    @property
    def samples(self):
        return self.stats.samples

    def add(self, values, logic):
        stored = array("f", values)
        frames = pack_frames(stored, logic)
        self.folding.add(values, self.stats.samples)
        self.stats.add(stored)
        self.digest.update(frames)
        self.stream.write(frames)

    def finish(self, target):
        self.stream.close()
        metadata = {"samplesPerSecond": RATE}
        if self.start_system_time_ms is not None:
            metadata["startSystemTime"] = int(self.start_system_time_ms)
        files = {"metadata.json": json.dumps({"metadata": metadata, "formatVersion": FORMAT_VERSION},
                                             separators=(",", ":")),
                 "minimap.raw": self.folding.to_json()}
        for name, text in files.items():
            (self.work / name).write_text(text, encoding="utf-8")
        target = Path(target)
        partial = target.with_suffix(target.suffix + ".partial")
        with zipfile.ZipFile(partial, "x", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
            for name in ARCHIVE_MEMBERS:
                archive.write(self.work / name, name)
        session_sha = self.digest.hexdigest()
        loaded = load_ppk2(partial)
        if loaded["session_sha256"] != session_sha or loaded["samples"] != self.stats.samples:
            raise ValueError("Archive readback differs from the written session")
        os.replace(partial, target)
        for name in ARCHIVE_MEMBERS:
            (self.work / name).unlink()
        self.work.rmdir()
        return {"path": str(target), "bytes": target.stat().st_size, "sha256": sha256_file(target),
                "session_sha256": session_sha, "session_bytes": self.stats.samples * FRAME,
                "minimap_buckets": self.folding.length, "start_system_time_ms": metadata.get("startSystemTime")}


def load_ppk2(path, frames=None):
    """Read a .ppk2 with the GUI 4.4.1 loader's expectations.

    The GUI extracts every member, JSON-parses metadata.json and minimap.raw
    (FoldingBuffer.loadFromFile, which throws when minimap.raw is missing),
    reads samplesPerSecond/startSystemTime and indexes session.raw by 6-byte
    frames.  `frames(values, logic)` receives decoded batches when supplied.
    """
    with zipfile.ZipFile(path) as archive:
        names = set(archive.namelist())
        missing = set(ARCHIVE_MEMBERS) - names
        if missing:
            raise ValueError(f"Archive misses {sorted(missing)}")
        document = json.loads(archive.read("metadata.json"))
        rate = document["metadata"]["samplesPerSecond"]
        minimap = json.loads(archive.read("minimap.raw"))
        for key in ("lastElementFoldCount", "data", "maxNumberOfElements", "numberOfTimesToFold"):
            minimap[key]  # noqa: B018 - GUI dereferences each field
        size = archive.getinfo("session.raw").file_size
        if size % FRAME:
            raise ValueError("session.raw is not a whole number of frames")
        digest = hashlib.sha256()
        with archive.open("session.raw") as stream:
            while chunk := stream.read(FRAME * 400_000):
                digest.update(chunk)
                if frames is not None:
                    frames(*unpack_frames(chunk))
    return {"format_version": document.get("formatVersion"), "samples_per_second": rate,
            "start_system_time_ms": document["metadata"].get("startSystemTime"),
            "samples": size // FRAME, "session_sha256": digest.hexdigest(),
            "minimap_length": minimap["data"]["length"], "members": sorted(names)}


def archive_statistics(path):
    stats = Statistics()
    info = load_ppk2(path, lambda values, logic: stats.add(values))
    info.update(stats.summary())
    return info
