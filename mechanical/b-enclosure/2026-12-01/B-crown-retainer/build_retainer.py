"""从已保存的居中装配生成第二轮表冠机械样件并重开验收。"""

import hashlib
import json
import sys

from workspace import ROOT, SOURCE, WORKSPACE

sys.path[:0] = [str(SOURCE / study) for study in (
    "2026-11-25/B-thin-assembly", "2026-11-30/B-thin-service",
    "2026-11-30/B-thin-crown-center",
)]

from build_center import MOVED, read_shapes
from crown_checks import (PRESS, TOL, collisions, compare, seat_ligament, verify_closed,
                          verify_contacts, verify_press, verify_removal, verify_rotation)
from model import Dimensions, GROUPS, bom_rows
from open_check import run as check_open
from review_revision import App, Part, V, block, gap, hit, shaft
from section_view import draw
from thin_checks import verify
from front_view import draw_front

NAME = "WristFlow-B-R2-crown-retainer"
INPUT = WORKSPACE / "2026-11-30/B-thin-crown-center/WristFlow-B-R2-thin-crown-center.FCStd"
INPUT_SHA256 = "da726581591aa5ed85631ac3ba59a1a81f7557156905558fedab363762525b65"
DAUGHTER_BOTTOM = 3.98
DAUGHTER_HALF_WIDTH = 3.77
SLOT_HALF_WIDTH = 3.89
RETAINER_BOTTOM = 4.65
RETAINER_TOP = 9.80
RETAINER_HALF_RISE_WIDTH = 3.50


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_hashes():
    root = ROOT / "hardware/boards"
    return {p.relative_to(ROOT).as_posix(): sha256(p)
            for board in ("b-r2-main", "b-crown-contacts", "b-crown")
            for p in sorted((root / board).iterdir()) if p.is_file()}


def yz_box(x0, x1, half_width, z0, z1):
    return block(x0, -half_width, z0, x1 - x0, 2 * half_width, z1 - z0)


def yz_plane(x):
    return Part.Face(Part.makePolygon([V(x, y, z) for y, z in
                    ((-8, 0), (8, 0), (8, 12), (-8, 12), (-8, 0))]))


def rebuild(before):
    daughter = before["Daughter"]
    b = daughter.optimalBoundingBox(False)
    blank = yz_box(b.XMin, b.XMax, DAUGHTER_HALF_WIDTH, DAUGHTER_BOTTOM, b.ZMax)
    # 仅从原立板外廓的内侧取孔。原上部台阶由新宽度补齐，端面 Z 保留。
    old_core = yz_box(b.XMin, b.XMax, b.YMax - 0.16, DAUGHTER_BOTTOM, b.ZMax)
    daughter = blank.cut(old_core.cut(daughter)).removeSplitter()
    # 只进入立板的 X 厚度范围，完整保留其外侧的轴孔承座和中框外壁。
    slot = yz_box(b.XMin, b.XMax, SLOT_HALF_WIDTH, DAUGHTER_BOTTOM, b.ZMax)
    frame = before["Frame"].cut(slot).removeSplitter()
    retainer = before["Retainer"]
    r = retainer.optimalBoundingBox(False)
    rise = yz_box(r.XMin, r.XMax, RETAINER_HALF_RISE_WIDTH, r.ZMax, RETAINER_TOP)
    clip = yz_box(r.XMin, r.XMax, r.YMax, RETAINER_BOTTOM, RETAINER_TOP)
    retainer = retainer.fuse(rise).common(clip).removeSplitter()
    return {"Frame": frame, "Daughter": daughter, "Retainer": retainer}, slot


def outlines(daughter, pads):
    plane = yz_plane(daughter.optimalBoundingBox(False).XMax)
    face, = daughter.common(plane).Faces
    holes = [w for w in face.Wires if not w.isSame(face.OuterWire)]
    assert len(holes) == 2
    lands = sorted(pads.common(plane).Faces, key=lambda f: (f.CenterOfMass.z, f.CenterOfMass.y))
    names = ("A", "GND", "B", "S1", "S2", "MP左", "MP右")
    assert len(lands) == len(names)
    return face, {name: {"outline_mm": round(gap(f, face.OuterWire), 5),
                         "locating_hole_mm": round(min(gap(f, w) for w in holes), 5)}
                  for name, f in zip(names, lands)}


def bearing(daughter, retainer, axis_z):
    plane = yz_plane(daughter.optimalBoundingBox(False).XMin)
    face = daughter.common(plane).common(retainer.common(plane))
    b = face.optimalBoundingBox(False)
    midline = Part.makeLine(V(b.XMin, 0, 0), V(b.XMin, 0, 12))
    center = face.common(midline).BoundBox
    centroid_z = sum(f.Area * f.CenterOfMass.z for f in face.Faces) / face.Area
    return face, {
        "area_mm2": round(face.Area, 5),
        "centroid_z_mm": round(centroid_z, 5),
        "centroid_minus_axis_z_mm": round(centroid_z - axis_z, 5),
        "contact_z_mm": [round(b.ZMin, 5), round(b.ZMax, 5)],
        "contact_z_at_y0_mm": [round(center.ZMin, 5), round(center.ZMax, 5)],
        "below_above_axis_at_y0_mm": [round(axis_z - center.ZMin, 5), round(center.ZMax - axis_z, 5)],
    }


def check_changes(before, after, slot, axis_z):
    frame, old_frame = after["Frame"], before["Frame"]
    removed = old_frame.cut(frame)
    assert frame.cut(old_frame).Volume < TOL and removed.cut(slot).Volume < TOL
    assert len(frame.Solids) == 1
    bounds = (old_frame.optimalBoundingBox(False), frame.optimalBoundingBox(False))
    for axis in "XYZ":
        for edge in ("Min", "Max"):
            assert abs(getattr(bounds[0], axis + edge) - getattr(bounds[1], axis + edge)) < TOL
    ligament = [seat_ligament(s, axis_z) for s in (old_frame, frame)]
    assert ligament[0] == ligament[1] > 0
    seat = shaft(19.75, 0.74, 1.48, z=axis_z).cut(shaft(19.75, 0.74, 1.18, z=axis_z))
    assert abs(hit(seat, frame) - seat.Volume) < TOL

    retainer = after["Retainer"]
    r = retainer.optimalBoundingBox(False)
    ears = []
    for shank in after["RetainerScrews"].Solids:
        b = shank.BoundBox
        if b.XMin < 15.60:
            continue
        y, z = shank.CenterOfMass.y, shank.CenterOfMass.z
        ring = shaft(r.XMin, r.XLength, 1.12, y, z).cut(
            shaft(r.XMin, r.XLength, 0.52, y, z)).cut(shaft(r.XMin, 0.19, 0.74, y, z))
        assert ring.cut(retainer).Volume < TOL, (y, z)
        ears.append([round(y, 5), round(z, 5), round(ring.Volume, 5)])
    assert len(ears) == 2
    b = after["Daughter"].optimalBoundingBox(False)
    old_b = before["Daughter"].optimalBoundingBox(False)
    assert abs(b.ZMax - old_b.ZMax) < TOL
    rise = retainer.cut(before["Retainer"])
    # 验证加高中段的整幅 XY 投影都与主板轮廓分离。
    rb = rise.optimalBoundingBox(False)
    board = after["Board"]
    bb = board.optimalBoundingBox(False)
    rise_projection = yz_box(rb.XMin, rb.XMax, rb.YMax, bb.ZMin, bb.ZMax)
    assert hit(board, rise_projection) < TOL
    joint_gap = gap(retainer, after["CrownJoints"])
    assert joint_gap >= 0.15 - TOL
    for name in ("Board", "CrownBridge", "CrownJoints", "RetainerScrews", *MOVED):
        a, q = before[name], after[name]
        assert abs(a.Volume - q.Volume) < TOL and abs(hit(a, q) - a.Volume) < TOL, name
    return {
        "frame_slot_width_mm": round(slot.BoundBox.YLength, 5),
        "frame_removed_mm3": round(removed.Volume, 5),
        "guide_mouth_radial_ligament_before_after_mm": ligament,
        "guide_bore_support_axial_mm": 0.74,
        "daughter_x_y_z_span_mm": spans(b),
        "retainer_x_y_z_span_mm": spans(r),
        "retainer_rise_y_z_span_mm": spans(rb)[1:],
        "retainer_to_joints_mm": round(joint_gap, 5),
        "retainer_rise_to_main_board_projection_mm": round(gap(rise_projection, board), 5),
        "retainer_ear_y_z_and_ring_volume_mm_mm_mm3": ears,
    }


def spans(bounds):
    return [[round(getattr(bounds, axis + edge), 5) for edge in ("Min", "Max")] for axis in "XYZ"]


def run(out):
    digest = sha256(INPUT)
    if digest != INPUT_SHA256:
        raise ValueError(f"居中装配输入哈希不符：{digest}")
    pcb_sources = source_hashes()
    groups = GROUPS + ["Candidates", "References"]
    model = out / (NAME + ".FCStd")
    doc = App.openDocument(str(INPUT))
    try:
        before = read_shapes(doc, groups)
        changes, slot = rebuild(before)
        for name, label in {
            "Daughter": "表冠立板 · 第二轮机械样件",
            "Retainer": "表冠压片 · 加高中段与原螺孔耳",
            "Frame": "薄型中框 · 第二轮表冠立板槽",
        }.items():
            obj = doc.getObject(name)
            obj.Shape = changes[name]
            obj.Label = label
        doc.Label = "WristFlow B · R2 居中表冠第二轮"
        doc.recompute()
        doc.saveAs(str(model))
    finally:
        App.closeDocument(doc.Name)

    doc = App.openDocument(str(model))
    try:
        after = read_shapes(doc, groups)
        installed = {n: s for n, s in after.items()
                     if n not in {o.Name for o in doc.References.Group}}
        axis_z = compare(after)["axis_z_mm"]
        assert axis_z == compare(before)["axis_z_mm"] == 7.75
        report = verify(after, Dimensions.read(), bom_rows(), crown_lift=2.64,
                        daughter_bottom=DAUGHTER_BOTTOM)
        report.update(verify_closed(before, installed))
        report.update(verify_press(installed))
        report["full_revolution_clearance_mm"] = verify_rotation(installed, axis_z)
        report["full_revolution_through_press_clearance_mm"] = verify_rotation(installed, axis_z, PRESS)
        report.update(verify_contacts(before, installed))
        crown_parts = tuple(dict.fromkeys((*MOVED, *(o.Name for o in doc.CrownAssembly.Group))))
        report.update(verify_removal(before, installed, crown_parts))
        report.update(check_changes(before, after, slot, axis_z))
        daughter, retainer = after["Daughter"], after["Retainer"]
        face, edge = outlines(daughter, after["EncoderPads"])
        _, old_edge = outlines(before["Daughter"], before["EncoderPads"])
        contact, support = bearing(daughter, retainer, axis_z)
        _, old_support = bearing(before["Daughter"], before["Retainer"], axis_z)
        _, old_plate = bearing(daughter, before["Retainer"], axis_z)
        old_slot = collisions([("Daughter", daughter, "Frame旧槽", before["Frame"])])
        assert old_slot and old_plate["below_above_axis_at_y0_mm"][1] < 0
        assert min(support["below_above_axis_at_y0_mm"]) > 0
        assert all(x["outline_mm"] >= 0.50 for x in edge.values()), edge
        assert min(old_edge[n]["outline_mm"] for n in ("MP左", "MP右")) < 0.50
        for n in ("S1", "S2"):
            assert edge[n]["locating_hole_mm"] == old_edge[n]["locating_hole_mm"] < 0.50
        assert abs(support["area_mm2"] - report["axial_bearing_area_mm2"]["Daughter/Retainer"]) < 0.001
        report.update(
            before=compare(before), after=compare(after), body_midline_z_mm=report["body_mm"] / 2,
            daughter_pads_before_mm=old_edge, daughter_pads_after_mm=edge,
            bearing_before=old_support, bearing_after=support, negative_old_retainer=old_plate,
            negative_old_frame_slot_overlap_mm3=old_slot,
            input_sha256=digest, fcstd_sha256=sha256(model), freecad=App.Version()[:3],
            pcb_source_sha256_before_after={"before": pcb_sources, "after": source_hashes()},
        )
        assert report["pcb_source_sha256_before_after"]["after"] == pcb_sources
        export_step(doc, installed, out, report)
        draw(before, after, report, out, title="表冠立板与压片对比", captions=("居中首轮", "第二轮"))
        draw_front(face, contact, after, axis_z, out)
    finally:
        App.closeDocument(doc.Name)
    directory = out / "service"
    directory.mkdir()
    report["service"] = check_open(directory, assembly=model)
    (out / "geometry.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def export_step(doc, installed, out, report):
    import Import

    step = out / (NAME + ".step")
    Import.export([doc.getObject(n) for n in installed], str(step))
    exchange = Part.read(str(step))
    volume = sum(s.Volume for s in installed.values())
    report["step_sha256"] = sha256(step)
    report["step_solids"] = len(exchange.Solids)
    report["step_volume_error_ppm"] = round(abs(exchange.Volume - volume) / volume * 1e6, 3)
    assert len(exchange.Solids) == sum(len(s.Solids) for s in installed.values())
    assert abs(exchange.BoundBox.ZLength - report["total_mm"]) < 0.001
    assert report["step_volume_error_ppm"] < 10
