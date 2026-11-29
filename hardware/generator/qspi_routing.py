"""Native pad order and approved copper budgets for the R3 rebuild."""
import csv
from pathlib import Path

QSPI_PADS = {name: (ref + ".1", ref + ".2") for name, ref in
             zip(("CLK", "D0", "D1", "D2", "D3"), ("R18", "R19", "R20", "R16", "R17"))}


def check_scheme3_leg(name, source, layers, via_count):
    allowed = {"F", "B"} if source else ({"B", "L4"} if name in ("D0", "D1") else {"B"})
    limit = 1 if source else 2
    if not layers or layers - allowed or via_count > limit:
        raise ValueError(f"{name} {'source' if source else 'display'} leg: {layers}, {via_count} vias")


def scheme3_budgets():
    reviews = Path(__file__).resolve().parents[1] / "reviews"
    plan = reviews / "2026-11-28-scheme3-plan" / "layer-budget.csv"
    revisions = reviews / "2026-11-28-scheme3-routing" / "r3-layer-revisions.csv"
    result = {}
    for file, layers, limit in ((plan, "三_预计用层", "三_单网孔预算上限"),
                                (revisions, "R3允许层", "R3孔上限")):
        with file.open(encoding="utf-8") as stream:
            for row in csv.DictReader(stream):
                result[row["网名"]] = (set(row[layers].split("/")), int(row[limit]))
    return result
