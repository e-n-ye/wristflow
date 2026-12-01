"""从第二轮居中装配生成名义试装模型。单位为 mm。"""

import json
import math
import sys

from workspace import SOURCE, WORKSPACE

sys.path.insert(0, str(SOURCE / "2026-12-01/B-crown-retainer"))

from build_retainer import (DAUGHTER_BOTTOM, GROUPS, MOVED, PRESS, TOL, Dimensions,
                            bearing, bom_rows, check_open, collisions, export_step, outlines,
                            read_shapes, seat_ligament, sha256, source_hashes, spans, verify,
                            verify_closed, verify_contacts, verify_press, verify_removal,
                            verify_rotation)
from crown_checks import axial_sections
from rear import form_strip
from open_check import lid_profile
from one_rear_flex import rounded
from review_revision import App, Part, V, block, cylinder, gap, hit, shaft

INPUT = WORKSPACE / "2026-12-01/B-crown-retainer/WristFlow-B-R2-crown-retainer.FCStd"
INPUT_SHA256 = "035671f3ee99c7554d2679b5fa018494fbba5b91d25d98db41a2252b79df817e"
NAME = "WristFlow-B-R2-fit-nominal"
AXIS_Z = 7.75
ENTRY_OFFSET = 4.2
RETAINER_OFFSET = 1.2
Y_CHARGE = -15.0
OLD_CONTACT_X = (-1.75, 1.75)
CHARGE_PITCH = 3.25
GROOVE_LENGTH = 6.00
GROOVE_WIDTH = 3.00
GROOVE_DEPTH = 0.25
HOLE_RADIUS = 1.08
BACK_THICKNESS = 0.90
POCKET_FLOOR = 0.65


def bbox(shape):
    return shape.optimalBoundingBox(False)


def entry_lip():
    # 旧导轨有一条 0.01 mm 的内缘伸进现立板的轴向装入路径，按 7.78 mm 槽宽修齐。
    return block(15.899, -3.89, 7.40, 0.011, 7.78, 0.78)


def axial_insertion(shape, travel):
    return Part.makeCompound([face.translated(V(-travel, 0, 0)).extrude(V(length + travel, 0, 0))
                              for face, length in axial_sections(shape)])


def rear_entry(shape, offset):
    b = bbox(shape)
    return block(b.XMin - offset, b.YMin, -11, b.XLength, b.YLength, b.ZMax + 11)


def crown_entry(s):
    sweeps = {}
    # 冠轴与导套从外侧安装。立板与编码器先由背面进入电池仓，再沿 +X 进槽。
    cartridge = ("Daughter", "EncoderBody", "EncoderPins", "EncoderPads", "EncoderRotor", "SwitchFollower",
                 "CrownBridge", "CrownJoints", *(f"CrownPad{i}" for i in range(4)))
    for name in cartridge:
        item = s[name]
        sweeps[name + "背面进入"] = rear_entry(item, ENTRY_OFFSET)
        if name == "CrownJoints":
            # 每个楔形焊端用独立外包络，保守覆盖整个轴向行程。
            sweeps[name + "轴向就位"] = Part.makeCompound([
                block(b.XMin - ENTRY_OFFSET, b.YMin, b.ZMin, b.XLength + ENTRY_OFFSET, b.YLength, b.ZLength)
                for b in map(bbox, item.Solids)])
        else:
            sweeps[name + "轴向就位"] = axial_insertion(item, ENTRY_OFFSET)
    # 压片从背面单独进入，随后沿轴向安装两颗螺钉。
    sweeps["压片背面进入"] = rear_entry(s["Retainer"], RETAINER_OFFSET)
    for name in ("Retainer", "RetainerScrews"):
        # 压片沉孔附近有非常短的 BRep 分面，直接扫掠各个垂直于 X 的端面。
        item = s[name]
        faces = (f for f in item.Faces if f.BoundBox.XLength < TOL)
        sweeps[name + "轴向就位"] = Part.makeCompound(
            [item, *(face.extrude(V(-RETAINER_OFFSET, 0, 0)) for face in faces)])
    return sweeps


def charge_tools():
    radius = GROOVE_WIDTH / 2
    half_straight = (GROOVE_LENGTH - GROOVE_WIDTH) / 2
    z = -0.01
    height = GROOVE_DEPTH - z
    strip = block(-half_straight, Y_CHARGE - radius, z, 2 * half_straight, GROOVE_WIDTH, height)
    ends = [cylinder(radius, height, (x, Y_CHARGE, z)) for x in (-half_straight, half_straight)]
    groove = strip.fuse(ends).removeSplitter()
    holes = [cylinder(HOLE_RADIUS, 1.5, (x, Y_CHARGE, z)) for x in (-CHARGE_PITCH / 2, CHARGE_PITCH / 2)]
    return groove, holes


def iron_outline(y, *, pocket):
    # 单片 U 形铁片。U 口朝心率凸台，中央留给触点尾部、柔板和胶。
    room = 0.10 if pocket else 0
    start = POCKET_FLOOR if pocket else 0.69
    height = 0.35 if pocket else 0.20
    blank = rounded(14 + 2 * room, 5 + 2 * room, height, 0.65 + room, 0, y - 0.35, start)
    slot = block(-3.25 + room, y - 1.10 + room, start - 0.01, 6.50 - 2 * room, 5, height + 0.02)
    return blank.cut(slot).removeSplitter()


def rebuild_charge(s, p):
    # 补回旧孔时仍按原柔板胶槽的分段坡面去料。
    old_holes = [cylinder(1.13, BACK_THICKNESS, (x, Y_CHARGE, 0)) for x in OLD_CONTACT_X]
    glue_track = form_strip(block(-2.64, -15.8, 0.90, 5.28, 3.4, 0.65), lid_profile(p))
    restored = [hole.cut(glue_track) for hole in old_holes]
    groove, holes = charge_tools()
    back = s["Back"].fuse(restored).cut([groove, *holes, iron_outline(Y_CHARGE, pocket=True)]).removeSplitter()
    new_x = (-CHARGE_PITCH / 2, CHARGE_PITCH / 2)
    # 尾端移动后，贴背胶的两个孔也沿 X 移动。此处在坡段以外，胶层上下表面平直。
    old_glue_holes = [cylinder(0.51, 0.12, (x, Y_CHARGE, 0.90)) for x in OLD_CONTACT_X]
    new_glue_holes = [cylinder(0.51, 0.14, (x, Y_CHARGE, 0.89)) for x in new_x]
    bond = s["LidBond"].fuse(old_glue_holes).cut(new_glue_holes).removeSplitter()
    changes = {"Back": back, "LidBond": bond}
    for i, x in enumerate(new_x):
        changes[f"Contact{i}"] = cylinder(1.0, 0.89 - GROOVE_DEPTH, (x, Y_CHARGE, GROOVE_DEPTH))
        changes[f"ChargeTab{i}"] = s[f"ChargeTab{i}"].translated(V(x - OLD_CONTACT_X[i], 0, 0))
    return changes


def feature(doc, group, name, label, shape, color):
    obj = doc.addObject("Part::Feature", name)
    obj.Label = label
    obj.Shape = shape
    group.addObject(obj)
    obj.ViewObject.ShapeColor = color
    return obj


def same_shape(a, b):
    return a.exportBrepToString() == b.exportBrepToString() or a.cut(b).Volume + b.cut(a).Volume < TOL


def check_frame(before, after, sweeps):
    old, new = before["Frame"], after["Frame"]
    removed = old.cut(new)
    assert removed.cut(entry_lip()).Volume < TOL and new.cut(old).Volume < TOL
    assert spans(bbox(old)) == spans(bbox(new)) and len(new.Solids) == 1
    ligament = seat_ligament(new, AXIS_Z)
    assert ligament == seat_ligament(old, AXIS_Z) == 5.299
    journal = shaft(19.75, 0.74, 1.48, z=AXIS_Z).cut(shaft(19.75, 0.74, 1.18, z=AXIS_Z))
    assert journal.cut(new).Volume < TOL
    # 在第二轮的立板槽两侧回读导向面，并确认内唇修整未切到它们。
    guide_areas = []
    for y in (-3.89, 3.89):
        corners = [V(x, y, z) for x, z in ((15.91, 3.98), (16.45, 3.98),
                                           (16.45, 8.18), (15.91, 8.18), (15.91, 3.98))]
        face = Part.Face(Part.makePolygon(corners))
        area = face.common(new).Area
        assert area > TOL and abs(area - face.common(old).Area) < TOL
        guide_areas.append(round(area, 5))
    fixed = ("Frame", "MotorSeat")
    seated = ("CrownBridge", "CrownJoints", "Daughter", "EncoderBody")
    pairs = [(n, sh, k, after[k]) for n, sh in sweeps.items() for k in fixed]
    pairs.extend((n, sh, k, after[k]) for n, sh in sweeps.items()
                 if n.startswith(("压片", "Retainer")) for k in seated)
    blocked = collisions(pairs)
    assert not blocked, blocked
    old_lip_hit = hit(sweeps["Daughter轴向就位"], old)
    assert old_lip_hit > TOL and removed.Volume > TOL
    return {"trimmed_internal_lip_mm3": round(removed.Volume, 6), "old_lip_overlap_mm3": round(old_lip_hit, 6),
            "daughter_guide_areas_mm2": guide_areas,
            "guide_radial_ligament_mm": ligament, "guide_axial_seat_mm": 0.74,
            "insert_axial_travel_mm": ENTRY_OFFSET, "retainer_axial_travel_mm": RETAINER_OFFSET,
            "insert_collisions_mm3": blocked}


def check_groove(back):
    # 从保存的后盖取槽内水平薄层，回读跑道轮廓。该层低于双触点孔的起始平面。
    sample = block(-3.2, Y_CHARGE - 2.1, 0.10, 6.4, 4.2, 0.05).cut(back).removeSplitter()
    bounds = bbox(sample)
    area = sample.Volume / 0.05
    straight = GROOVE_LENGTH - GROOVE_WIDTH
    expected = straight * GROOVE_WIDTH + math.pi * (GROOVE_WIDTH / 2) ** 2
    assert abs(area - expected) < TOL, ("定位槽平面面积", area, expected)
    assert abs(bounds.XLength - GROOVE_LENGTH) < TOL and abs(bounds.YLength - GROOVE_WIDTH) < TOL
    planar = max((f for f in sample.Faces if f.BoundBox.ZLength < TOL), key=lambda f: f.Area)
    lines = [e for e in planar.OuterWire.Edges if isinstance(e.Curve, Part.Line)]
    arcs = [e for e in planar.OuterWire.Edges if isinstance(e.Curve, Part.Circle)]
    assert len(lines) == len(arcs) == 2
    for line, arc in zip(lines, arcs):
        assert abs(line.Length - straight) < TOL
        assert abs(arc.Curve.Radius - GROOVE_WIDTH / 2) < TOL
        assert abs(arc.Length - math.pi * arc.Curve.Radius) < TOL
    # 中央探针远离两孔，直接回读槽底深度。
    depth = bbox(cylinder(0.10, 0.40, (0, Y_CHARGE, 0)).cut(back)).ZMax
    assert abs(depth - GROOVE_DEPTH) < TOL
    return {"groove_mm": [round(v, 5) for v in (bounds.XLength, bounds.YLength, depth)],
            "groove_straight_mm": round(lines[0].Length, 5),
            "groove_end_radius_mm": round(arcs[0].Curve.Radius, 5), "groove_profile_area_mm2": round(area, 5)}


def check_charge(s, *, iron_floor_probe_x=-5):
    back, iron = s["Back"], s["ChargeIron"]
    groove_readback = check_groove(back)
    groove, holes = charge_tools()
    assert all(hit(back, tool) < TOL for tool in (groove, *holes))
    groove_floor = cylinder(0.10, 0.02, (0, Y_CHARGE, GROOVE_DEPTH))
    iron_floor = cylinder(0.10, 0.02, (iron_floor_probe_x, Y_CHARGE, POCKET_FLOOR - 0.02))
    assert groove_floor.cut(back).Volume < TOL and iron_floor.cut(back).Volume < TOL
    assert iron.cut(iron_outline(Y_CHARGE, pocket=True)).Volume < TOL
    iron_clearance = min(gap(iron, s[n]) for n in ("LidBond", "LidFlexNew", "ChargeTab0", "ChargeTab1"))
    assert iron_clearance > 0.1
    contact_dims = [bbox(s[f"Contact{i}"]) for i in range(2)]
    assert all(abs(b.XLength - 2) < TOL and abs(b.ZMin - GROOVE_DEPTH) < TOL for b in contact_dims)
    pitch = (contact_dims[1].Center - contact_dims[0].Center).Length
    assert abs(pitch - CHARGE_PITCH) < TOL
    tab_bond_area = []
    for i in range(2):
        tab = s[f"ChargeTab{i}"]
        assert gap(s[f"Contact{i}"], tab) < TOL
        face = max(tab.Faces, key=lambda f: f.CenterOfMass.z)
        bond_area = face.common(s["LidFlexNew"]).Area
        assert abs(bond_area - face.Area) < TOL
        tab_bond_area.append(round(bond_area, 5))
    # 用旧孔外缘探针确认旧孔已补实。
    negative_probe = cylinder(0.02, 0.1, (-2.83, Y_CHARGE, 0.40))
    assert negative_probe.cut(back).Volume < TOL
    # 17 × 11 是照片估测的线头上界；只检查其平面投影是否跨上凸台。
    head_xy = block(-8.5, Y_CHARGE - 5.5, -1.34, 17, 11, 1.34)
    optical_xy_gap = gap(head_xy, s["Baffle"])
    assert optical_xy_gap > 0
    return {"pitch_mm": round(pitch, 5), "contact_diameter_mm": 2.0, "bore_diameter_mm": 2 * HOLE_RADIUS,
            **groove_readback, "contact_center_y_mm": Y_CHARGE,
            "iron_bounds_mm": spans(bbox(iron)), "iron_pocket_floor_z_mm": POCKET_FLOOR,
            "tab_to_flex_contact_area_mm2": tab_bond_area, "iron_to_flex_and_tabs_min_mm": round(iron_clearance, 5),
            "iron_to_antenna_mm": round(gap(iron, s["Antenna"]), 5),
            "head_projection_to_optical_bump_mm": round(optical_xy_gap, 5)}


def run(out):
    assert sha256(INPUT) == INPUT_SHA256, "第二轮输入模型哈希不符"
    sources = source_hashes()
    p = Dimensions.read()
    groups = GROUPS + ["Candidates", "References"]
    model = out / (NAME + ".FCStd")
    doc = App.openDocument(str(INPUT))
    try:
        before = read_shapes(doc, groups)
        sweeps = crown_entry(before)
        changes = rebuild_charge(before, p)
        changes["Frame"] = before["Frame"].cut(entry_lip()).removeSplitter()
        for name, shape in changes.items():
            doc.getObject(name).Shape = shape
        doc.Frame.Label = "减薄中框 · 表冠背面装入通道"
        doc.Back.Label = "后盖 · 3.25 mm 双触点与跑道形定位槽"
        doc.removeObject("OptionalNTC")
        feature(doc, doc.Lid, "ChargeIron", "U 形吸附铁片 · 0.20 mm 名义占位", iron_outline(Y_CHARGE, pocket=False), (0.45, 0.5, 0.55))
        review = doc.addObject("App::DocumentObjectGroup", "FitReview")
        review.Label = "看模辅助 · 表冠内唇修齐与装入扫掠"
        feature(doc, review, "CrownGuideLipTrim", "修齐的内唇", before["Frame"].cut(changes["Frame"]), (0.12, 0.65, 0.32)).Visibility = False
        feature(doc, review, "CrownEntryPath", "表冠组件背面装入与轴向就位包络", Part.makeCompound(list(sweeps.values())), (0.84, 0.55, 0.22)).Visibility = False
        doc.Label = "WristFlow B-R2 · 试装名义设计"
        doc.recompute()
        doc.saveAs(str(model))
    finally:
        App.closeDocument(doc.Name)

    doc = App.openDocument(str(model))
    try:
        after = read_shapes(doc, groups)
        installed = {n: sh for n, sh in after.items() if n not in {o.Name for o in doc.References.Group}}
        assert not doc.getObject("OptionalNTC")
        assert set(after) - set(before) == {"ChargeIron"}
        assert set(before) - set(after) == {"OptionalNTC"}
        for name in (after.keys() & before.keys()) - changes.keys():
            assert same_shape(before[name], after[name]), name
        assert all(same_shape(after[n], sh) for n, sh in changes.items())
        report = verify(after, p, bom_rows(), crown_lift=2.64, daughter_bottom=DAUGHTER_BOTTOM, expect_ntc=False)
        report.update(verify_closed(before, installed))
        report.update(verify_press(installed))
        report.update(verify_contacts(before, installed))
        report["full_revolution_clearance_mm"] = verify_rotation(installed, AXIS_Z)
        report["full_revolution_through_press_clearance_mm"] = verify_rotation(installed, AXIS_Z, PRESS)
        crown_parts = tuple(dict.fromkeys((*MOVED, *(o.Name for o in doc.CrownAssembly.Group))))
        report.update(verify_removal(before, installed, crown_parts))
        report["crown_entry"] = check_frame(before, after, crown_entry(after))
        _, report["bearing"] = bearing(after["Daughter"], after["Retainer"], AXIS_Z)
        _, report["daughter_pads"] = outlines(after["Daughter"], after["EncoderPads"])
        assert min(report["bearing"]["below_above_axis_at_y0_mm"]) > 0
        assert min(item["outline_mm"] for item in report["daughter_pads"].values()) >= 0.50
        report["charge"] = check_charge(after)
        old_bond_hits = [round(hit(after[f"ChargeTab{i}"], before["LidBond"]), 7) for i in range(2)]
        assert min(old_bond_hits) > TOL
        report["charge"]["negative_old_bond_overlap_mm3"] = old_bond_hits
        assert hit(before["Back"], cylinder(0.02, 0.1, (-2.83, Y_CHARGE, 0.40))) < TOL
        report.update(input_sha256=INPUT_SHA256, fcstd_sha256=sha256(model), freecad=App.Version()[:3],
                      pcb_source_sha256_before_after={"before": sources, "after": source_hashes()})
        assert report["pcb_source_sha256_before_after"]["after"] == sources
        export_step(doc, installed, out, report)
    finally:
        App.closeDocument(doc.Name)
    directory = out / "service"
    directory.mkdir()
    report["service"] = check_open(directory, assembly=model)
    (out / "geometry.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
