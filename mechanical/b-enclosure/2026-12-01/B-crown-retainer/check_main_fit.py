"""用同版保存 KiCad 工程复验新装配并比较横向净距。"""

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import sys

ROOT = Path(__file__).resolve().parents[4]
sys.path.insert(0, str(ROOT / "hardware/generator"))

from kicad_fit import run as check_fit

MAIN = "WristFlow-B-R2"
CONTACTS = "WristFlow-B-Crown-Contacts"
EXPECTED = {
    MAIN: "37a970bf29a8f18cbb02fb26e0c9204a8e140ebacceb61e190a14b76d56916a0",
    CONTACTS: "fd621e6eda5b0d8d6fe40e57d7405370bcc3159a226957ef9859ea3f18841813",
}


def pcb_hashes(root):
    return {n: hashlib.sha256((root / n / f"{n}.kicad_pcb").read_bytes()).hexdigest()
            for n in EXPECTED}


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))


def run(saved_projects, assembly, cli):
    geometry = assembly / "geometry.json"
    report = read_json(geometry)
    before = pcb_hashes(saved_projects)
    if before != EXPECTED:
        raise ValueError(f"保存板与第三轮基线不符：{before}")
    reference = read_json(saved_projects / MAIN / "fit.json")
    assert not reference["collisions"]
    copy = assembly / "pcb-fit"
    shutil.copytree(saved_projects, copy, ignore=shutil.ignore_patterns("fit.json"))
    assert pcb_hashes(copy) == before
    check_fit(copy / MAIN, assembly, str(cli))
    fit = read_json(copy / MAIN / "fit.json")
    assert not fit["collisions"]
    lateral = fit["lateral_near_mm"]
    assert lateral == reference["lateral_near_mm"]
    distance, ref, obstacle = min((d, r, n) for r, distances in lateral.items() for n, d in distances.items())
    assert (distance, ref, obstacle) == (0.31999, "U3", "Frame")
    after = pcb_hashes(copy)
    assert after == pcb_hashes(saved_projects) == before
    report["kicad_main_fit"] = {
        "report": f"pcb-fit/{MAIN}/fit.json",
        "collisions": fit["collisions"],
        "lateral_min_mm": distance,
        "lateral_min_pair": [ref, obstacle],
        "unchanged_lateral_values_count": sum(len(d) for d in lateral.values()),
        "saved_pcb_sha256_before_after": {"before": before, "after": after},
    }
    if "charge" in report:
        distance = fit["charge_iron_to_magnetometer_u14_mm"]
        assert distance > 0
        report["charge"]["iron_to_magnetometer_u14_mm"] = distance
        if "charge_magnets_to_magnetometer_u14_mm" in fit:
            report["charge"]["magnets_to_magnetometer_u14_mm"] = fit["charge_magnets_to_magnetometer_u14_mm"]
    geometry.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("saved_projects", type=Path)
    parser.add_argument("assembly", type=Path)
    parser.add_argument("--cli", type=Path, required=True)
    args = parser.parse_args()
    run(args.saved_projects, args.assembly, args.cli)
