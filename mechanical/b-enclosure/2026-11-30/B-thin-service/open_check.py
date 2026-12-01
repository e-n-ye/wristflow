"""Re-run the rear-lid service opening on the saved thin assembly.

The 11/22 R2 study opened the lid 0-6 mm with an equal-length rolling U-fold.
The 11/25 thin build shortened only the vertical tangent of that fold. This
check rebuilds the opened flex with the same R2 fold law and the same thin
transforms, verifies the closed state against the saved thin FPC, then checks
every opening for new interference. Lengths in mm.
"""

import json
import math
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
THIN_SRC = HERE.parents[1] / "2026-11-25/B-thin-assembly"
sys.path.insert(0, str(THIN_SRC))

from model import Dimensions, slab_map  # noqa: E402  (also puts B-crown on sys.path)
from workspace import WORKSPACE  # noqa: E402
from rear import form_strip  # noqa: E402
from one_rear_flex import assembled, fixed_flex  # noqa: E402
from routing_review import routed_flex  # noqa: E402
from review_revision import App, block, shifted  # noqa: E402

THIN = WORKSPACE / "2026-11-25/B-thin-assembly/WristFlow-B-R2-thin.FCStd"
OPENINGS = (0.0, 1.5, 3.0, 4.5, 6.0)
# The fold terminal stays in the board socket while the lid moves.
STAYS_WITH_BOARD = {"RearFingers", "LidEnd"}
TOL = 1e-4  # mm^3, same threshold as the R2 study


def lid_profile(p):
    """Copy of the groove profile in rear.rear(); keep in sync if that changes."""
    window_bottom = -p.bump + 0.02
    island = window_bottom + 0.50 + 0.10 + 1.55
    dz = island - 1.02
    return [(-20, 0), (-14.0, 0), (-12.5, -0.15), (-6.4, -0.15), (-5.0, dz),
            (5.05, dz), (6.15, -0.15), (10.15, -0.15), (11.55, 0), (22, 0)]


def thin_flex(opening, p):
    region, spk = fixed_flex()
    body, length = assembled(region, spk, opening)
    s = p.board_shift
    # Same stations as rear.rear(), extended below -1 so the lowered lid run is kept.
    body = slab_map(body, [(-20, -20), (-1, -1), (4.20, 4.20), (9.75, 9.75 + s), (12, 12 + s)])
    return form_strip(body, lid_profile(p)), length + s


def overlap(a, b):
    if not a.BoundBox.intersect(b.BoundBox):
        return 0.0
    return a.common(b).Volume


def near(a, b, margin):
    box = a.BoundBox
    box.enlarge(margin)
    return box.intersect(b.BoundBox)


def run(out, *, assembly=THIN, exclude=()):
    out = Path(out)
    p = Dimensions.read()
    doc = App.openDocument(str(assembly))
    lid_names = [o.Name for o in doc.getObject("Lid").Group if hasattr(o, "Shape") and o.Name not in exclude]
    moving = [n for n in lid_names if n not in STAYS_WITH_BOARD and n != "LidFlexNew"]
    fixed = [
        o.Name for g in ("Fixed", "Display", "Circuit", "Fasteners", "Cell", "Mated", "Links",
                         "CrownAssembly", "Candidates")
        if doc.getObject(g) for o in doc.getObject(g).Group if hasattr(o, "Shape")
    ] + sorted(STAYS_WITH_BOARD & set(lid_names))
    shape = {n: doc.getObject(n).Shape for n in moving + fixed + ["LidFlexNew"]}

    saved = shape["LidFlexNew"]
    closed, _ = thin_flex(0.0, p)
    rebuilt = {
        "volume_delta_mm3": round(abs(closed.Volume - saved.Volume), 6),
        "xor_volume_mm3": round(closed.cut(saved).Volume + saved.cut(closed).Volume, 6),
    }
    assert rebuilt["xor_volume_mm3"] < 1e-3, rebuilt

    baseline = {n: overlap(saved, shape[n]) for n in moving + fixed}
    lid_base = {(m, f): overlap(shape[m], shape[f]) for m in moving for f in fixed}
    # Parts that touch the closed flex by design (socket stiffener, terminal) are not clearance targets.
    touching = {f for f in fixed if saved.distToShape(shape[f])[0] < 1e-6}
    touching |= {"RearSocket", "RearContactTips"} & set(fixed)  # mated ZIF around the fingers
    # Negative control: a block that only the opened rise sweeps must be reported.
    probe = block(1.0, 12.3, -2.0, 4.0, 1.0, 1.5)
    assert overlap(saved, probe) <= TOL and overlap(thin_flex(6.0, p)[0], probe) > TOL, "probe not detected"
    states, failures, lengths = [], [], set()
    service = doc.addObject("App::DocumentObjectGroup", "LidService")
    service.Label = "后盖打开检查 · 减薄后"
    for d in OPENINGS:
        flex, length = thin_flex(d, p)
        lengths.add(round(length, 6))
        hits = {}
        for n in moving + fixed:
            other = shifted(shape[n], -d) if n in moving else shape[n]
            v = overlap(flex, other)
            if v - baseline[n] > TOL:
                hits["LidFlexNew/" + n] = round(v - baseline[n], 6)
        for m in moving:
            lowered = shifted(shape[m], -d)
            for f in fixed:
                v = overlap(lowered, shape[f])
                if v - lid_base[(m, f)] > TOL:
                    hits[m + "/" + f] = round(v - lid_base[(m, f)], 6)
        clear = [(flex.distToShape(shape[f])[0], f) for f in fixed
                 if f not in touching and near(flex, shape[f], 3.0)]
        gap, who = min(clear) if clear else (math.inf, None)
        states.append({"opening_mm": d, "flex_to_board_side_min_mm": round(gap, 4),
                       "nearest_board_side_part": who, "new_overlap_mm3": hits})
        failures += [f"{d}:{k}" for k in hits]
        if d:
            o = doc.addObject("Part::Feature", f"Open{int(d * 10):02d}LidFlexNew")
            o.Shape = flex
            o.Label = f"开盖 {d:g} mm · 后盖 FPC"
            service.addObject(o)
            o.ViewObject.ShapeColor = (0.84, 0.51, 0.22)
            o.Visibility = False
    for n in moving:
        o = doc.addObject("Part::Feature", "Open60" + n)
        o.Shape = shifted(shape[n], -6.0)
        o.Label = "开盖 6 mm · " + doc.getObject(n).Label
        service.addObject(o)
        o.ViewObject.ShapeColor = doc.getObject(n).ViewObject.ShapeColor
        o.Visibility = False
    service.Visibility = False
    doc.saveAs(str(out / "WristFlow-B-R2-thin-service.FCStd"))
    App.closeDocument(doc.Name)

    # The rolling loop needs a non-negative upper run: 18.5 - d/2 - 13.8 >= 0 (R2 fold law).
    report = {
        "input": str(assembly.relative_to(WORKSPACE)),
        "board_shift_mm": round(p.board_shift, 4),
        "closed_rebuild_vs_saved": rebuilt,
        "free_length_mm": sorted(lengths),
        "fold_law_opening_limit_mm": round(2 * (18.5 - 13.8), 3),
        "moving_with_lid": moving,
        "designed_contacts_closed": sorted(touching),
        "negative_control": "probe block in the opened rise path detected",
        "states": states,
        "passed": not failures and len(lengths) == 1,
    }
    (out / "service-check.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    assert report["passed"], failures
    return report
