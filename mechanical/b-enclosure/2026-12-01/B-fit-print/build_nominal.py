"""从第二轮居中装配生成名义试装模型和独立的充电位试片。单位为 mm。"""

import json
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
GROOVE_DEPTH = 0.25
HOLE_RADIUS = 1.08
BACK_THICKNESS = 0.90
POCKET_FLOOR = 0.65
TRIALS = ((3.1, 5.8, 3.7), (3.3, 6.0, 3.9), (3.5, 6.2, 4.1))


def bbox(shape):
    return shape.optimalBoundingBox(False)


def entry_fill():
    # 原通道与排线缺口的局部轮廓。各台阶顶面分别避开截短立板、焊盘与竖向承压面。
    return Part.makeCompound([
        block(15.90, -1.98, 0.90, 0.41, 3.96, 0.71),
        block(15.90, -3.62, 1.61, 0.56, 7.24, 2.25),
        block(16.45, -3.28, 3.86, 0.35, 6.56, 0.50),
        block(16.45, -3.28, 1.61, 0.36, 6.56, 2.25),
        block(15.90, -5.0, 1.60, 0.01, 10.0, 2.26),
    ])


def entry_lip():
    # 旧导轨有一条 0.01 mm 的内缘伸进现立板的轴向装入路径，按 7.78 mm 槽宽修齐。
    return block(15.899, -3.89, 7.40, 0.011, 7.78, 0.78)


def rebuild_frame(old):
    return old.fuse(entry_fill().Solids).cut(entry_lip()).removeSplitter()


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


def ellipse(width, height, y, z, depth):
    curve = Part.Ellipse(V(0, y, z), width / 2, height / 2)
    return Part.Face(Part.Wire([curve.toShape()])).extrude(V(0, 0, depth))


def charge_tools(pitch, width, height, y):
    groove = ellipse(width, height, y, -0.01, GROOVE_DEPTH + 0.01)
    holes = [cylinder(HOLE_RADIUS, 1.5, (x, y, -0.01)) for x in (-pitch / 2, pitch / 2)]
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
    groove, holes = charge_tools(*TRIALS[1], Y_CHARGE)
    back = s["Back"].fuse(restored).cut([groove, *holes, iron_outline(Y_CHARGE, pocket=True)]).removeSplitter()
    new_x = (-TRIALS[1][0] / 2, TRIALS[1][0] / 2)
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
    if group:
        group.addObject(obj)
    obj.ViewObject.ShapeColor = color
    return obj


def same_shape(a, b):
    return a.exportBrepToString() == b.exportBrepToString() or a.cut(b).Volume + b.cut(a).Volume < TOL


def check_frame(before, after, sweeps):
    old, new = before["Frame"], after["Frame"]
    restored = new.cut(old)
    removed = old.cut(new)
    assert removed.cut(entry_lip()).Volume < TOL and restored.cut(entry_fill()).Volume < TOL
    assert spans(bbox(old)) == spans(bbox(new)) and len(new.Solids) == 1
    assert restored.Volume > 1
    ligament = seat_ligament(new, AXIS_Z)
    assert ligament == seat_ligament(old, AXIS_Z)
    journal = shaft(19.75, 0.74, 1.48, z=AXIS_Z).cut(shaft(19.75, 0.74, 1.18, z=AXIS_Z))
    assert journal.cut(new).Volume < TOL
    fixed = ("Frame", "MotorSeat")
    seated = ("CrownBridge", "CrownJoints", "Daughter", "EncoderBody")
    pairs = [(n, sh, k, after[k]) for n, sh in sweeps.items() for k in fixed]
    pairs.extend((n, sh, k, after[k]) for n, sh in sweeps.items()
                 if n.startswith(("压片", "Retainer")) for k in seated)
    blocked = collisions(pairs)
    assert not blocked, blocked
    prior = after["Daughter"].translated(V(0, 0, -2.24))
    negative = hit(prior, new)
    assert negative > 0.1 and hit(prior, old) < negative - 0.1
    old_lip_hit = hit(sweeps["Daughter轴向就位"], old)
    assert old_lip_hit > TOL and removed.Volume > TOL
    return {"refilled_mm3": round(restored.Volume, 5), "refill_xyz_mm": spans(bbox(restored)),
            "trimmed_internal_lip_mm3": round(removed.Volume, 6), "old_lip_overlap_mm3": round(old_lip_hit, 6),
            "guide_radial_ligament_mm": ligament, "guide_axial_seat_mm": 0.74,
            "insert_axial_travel_mm": ENTRY_OFFSET, "retainer_axial_travel_mm": RETAINER_OFFSET,
            "insert_collisions_mm3": blocked, "negative_low_daughter_overlap_mm3": round(negative, 5),
            "negative_low_daughter_in_input_mm3": round(hit(prior, old), 5)}


def check_charge(s):
    back, iron = s["Back"], s["ChargeIron"]
    groove, holes = charge_tools(*TRIALS[1], Y_CHARGE)
    assert all(hit(back, tool) < TOL for tool in (groove, *holes))
    groove_floor = cylinder(0.10, 0.02, (0, Y_CHARGE, GROOVE_DEPTH))
    iron_floor = cylinder(0.10, 0.02, (-5, Y_CHARGE, POCKET_FLOOR - 0.02))
    assert groove_floor.cut(back).Volume < TOL and iron_floor.cut(back).Volume < TOL
    assert iron.cut(iron_outline(Y_CHARGE, pocket=True)).Volume < TOL
    iron_clearance = min(gap(iron, s[n]) for n in ("LidBond", "LidFlexNew", "ChargeTab0", "ChargeTab1"))
    assert iron_clearance > 0.1
    contact_dims = [bbox(s[f"Contact{i}"]) for i in range(2)]
    assert all(abs(b.XLength - 2) < TOL and abs(b.ZMin - GROOVE_DEPTH) < TOL for b in contact_dims)
    pitch = (contact_dims[1].Center - contact_dims[0].Center).Length
    assert abs(pitch - 3.3) < TOL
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
            "groove_mm": [6.0, 3.9, GROOVE_DEPTH], "contact_center_y_mm": Y_CHARGE,
            "iron_bounds_mm": spans(bbox(iron)), "iron_pocket_floor_z_mm": POCKET_FLOOR,
            "tab_to_flex_contact_area_mm2": tab_bond_area, "iron_to_flex_and_tabs_min_mm": round(iron_clearance, 5),
            "iron_to_antenna_mm": round(gap(iron, s["Antenna"]), 5),
            "head_projection_to_optical_bump_mm": round(optical_xy_gap, 5)}


def make_coupon(out):
    directory = out / "coupon"
    directory.mkdir()
    model = directory / "WristFlow-B-R2-charge-coupon.FCStd"
    doc = App.newDocument("ChargeCoupon")
    doc.Label = "B-R2 充电位试片 · 三档名义几何"
    blank = rounded(36, 38, 2.4, 1.5, 0, 0, 0)
    tools = []
    refs = doc.addObject("App::DocumentObjectGroup", "ReferenceIrons")
    refs.Label = "三处铁片占位 · 逐档单独试"
    for i, (y, trial) in enumerate(zip((-12, 0, 12), TRIALS), 1):
        groove, holes = charge_tools(*trial, y)
        access = rounded(16, 7, 1.6, 0.8, 0, y - 0.3, BACK_THICKNESS)
        tools.extend([access, groove, *holes, iron_outline(y, pocket=True)])
        obj = feature(doc, refs, f"IronTrial{i}", f"{trial[0]:.1f} mm 档铁片", iron_outline(y, pocket=False), (0.5, 0.5, 0.5))
        obj.Visibility = False
    # −Y 端的一孔识别 3.1 mm 档，+Y 端的两孔识别 3.5 mm 档。
    for x, y in ((13, -12), (13, 11), (13, 13)):
        tools.append(cylinder(0.50, 2.6, (x, y, -0.1)))
    shape = blank.cut(tools).removeSplitter()
    feature(doc, None, "Coupon", "充电位试片 · 一孔 3.1／中间 3.3／两孔 3.5", shape, (0.78, 0.82, 0.85))
    doc.recompute()
    doc.saveAs(str(model))
    App.closeDocument(doc.Name)
    doc = App.openDocument(str(model))
    try:
        saved = doc.Coupon.Shape
        assert saved.isValid() and len(saved.Solids) == 1 and same_shape(saved, shape)
        for y, (pitch, width, height) in zip((-12, 0, 12), TRIALS):
            groove, holes = charge_tools(pitch, width, height, y)
            assert all(hit(saved, tool) < TOL for tool in (groove, *holes, iron_outline(y, pocket=True)))
        return {"xyz_mm": spans(bbox(saved)), "pitch_groove_sizes_mm": TRIALS, "sha256": sha256(model)}
    finally:
        App.closeDocument(doc.Name)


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
        changes["Frame"] = rebuild_frame(before["Frame"])
        for name, shape in changes.items():
            doc.getObject(name).Shape = shape
        doc.Frame.Label = "减薄中框 · 表冠背面装入通道"
        doc.Back.Label = "后盖 · 3.3 mm 双触点与充电线定位"
        doc.removeObject("OptionalNTC")
        feature(doc, doc.Lid, "ChargeIron", "U 形吸附铁片 · 0.20 mm 名义占位", iron_outline(Y_CHARGE, pocket=False), (0.45, 0.5, 0.55))
        review = doc.addObject("App::DocumentObjectGroup", "FitReview")
        review.Label = "看模辅助 · 表冠补回材料与装入扫掠"
        feature(doc, review, "CrownChannelFill", "本轮补回的中框材料", changes["Frame"].cut(before["Frame"]), (0.12, 0.65, 0.32)).Visibility = False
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
    report["coupon"] = make_coupon(out)
    (out / "geometry.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
