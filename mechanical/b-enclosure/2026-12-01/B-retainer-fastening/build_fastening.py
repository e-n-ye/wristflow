"""复验压片常规盘头和后盖双磁铁位，生成名义装配与光固化包。单位为 mm。"""

import json
import sys
from zipfile import ZIP_DEFLATED, ZipFile

from workspace import SOURCE, WORKSPACE

revision = SOURCE / "2026-12-01"
sys.path[:0] = [str(revision / "B-fit-print"), str(revision / "B-fit-print-pack")]

import build_pack as pack
from build_nominal import (AXIS_Z, GROUPS, MOVED, PRESS, TOL, Y_CHARGE, Dimensions, bbox,
                           bearing, bom_rows, check_charge, check_open, collisions, crown_entry,
                           export_step, feature, outlines, read_shapes, same_shape, seat_ligament,
                           sha256, source_hashes, verify, verify_closed, verify_contacts,
                           verify_press, verify_removal, verify_rotation)
from review_revision import App, Part, V, block, cylinder, gap, hit, section, shaft

INPUT = pack.INPUT
INPUT_HASH = pack.INPUT_HASH
GROUP_NAMES = GROUPS + ["Candidates", "References"]
SCREW_Y = (-4.42, 4.42)
SCREW_Z = 5.83
HEAD_SEAT = 15.88
HEAD_DIAMETER = 2.00
HEAD_HEIGHT = 0.60
THREAD_LENGTH = 2.00
EAR_FRONT = 15.91
EAR_END = 16.35
EAR_RADIUS = 1.38
EAR_INNER_Y = 4.11
MAGNET_X = (-5.25, 5.25)
MAGNET_RADIUS = 1.00
POCKET_RADIUS = 1.15
MAGNET_TOP = 0.90
ADHESIVE = 0.02


def dump(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def ear_tool(y, allowance=0):
    end = EAR_END + allowance
    inner_y = EAR_INNER_Y - allowance
    start_y = inner_y if y > 0 else -6.25
    return shaft(EAR_FRONT, end - EAR_FRONT, EAR_RADIUS + allowance, y, SCREW_Z).common(
        block(EAR_FRONT, start_y, 4.65 - allowance, end - EAR_FRONT, 6.25 - inner_y, 2.75 + 2 * allowance))


def fastening(before, *, resin=False):
    old_frame = before["Frame"]
    old_retainer = before["Retainer"]
    if resin:
        matrix = App.Matrix()
        matrix.A11 = 0.60 / 0.44
        matrix.A14 = EAR_FRONT * (1 - matrix.A11)
        old_retainer = old_retainer.transformGeometry(matrix)
    ears = [ear_tool(y).common(old_frame) for y in SCREW_Y]
    bores, screws = [], []
    for y in SCREW_Y:
        # 避空延到原薄片承压面，切掉不带厚耳的薄边，免留 0.03 mm 脆弱悬边。
        inner = block(HEAD_SEAT, -EAR_INNER_Y, 4.5, EAR_FRONT - HEAD_SEAT, 2 * EAR_INNER_Y, 2.7)
        bores.extend((
            shaft(15.20, HEAD_SEAT - 15.20, 1.12, y, SCREW_Z),
            shaft(HEAD_SEAT, EAR_FRONT - HEAD_SEAT, 1.12, y, SCREW_Z).common(inner),
            shaft(HEAD_SEAT - 0.01, EAR_END - HEAD_SEAT + 0.02, 0.60, y, SCREW_Z),
        ))
        # 光杆代表导孔内的芯径，外螺纹啮合另以承力环回读。
        screws.extend((
            shaft(HEAD_SEAT - HEAD_HEIGHT, HEAD_HEIGHT, HEAD_DIAMETER / 2, y, SCREW_Z),
            shaft(HEAD_SEAT, THREAD_LENGTH, 0.42, y, SCREW_Z),
        ))
    retainer = old_retainer.fuse(ears).cut(bores).removeSplitter()
    cutters = [ear_tool(y, 0.10) for y in SCREW_Y] if resin else ears
    frame = old_frame.cut(cutters).removeSplitter()
    return frame, retainer, Part.makeCompound(screws)


def magnet_geometry(back, thickness):
    floor = MAGNET_TOP - thickness - ADHESIVE
    cutters = [cylinder(POCKET_RADIUS, 1.1 - floor, (x, Y_CHARGE, floor)) for x in MAGNET_X]
    magnets = [cylinder(MAGNET_RADIUS, thickness, (x, Y_CHARGE, floor + ADHESIVE)) for x in MAGNET_X]
    return back.cut(cutters).removeSplitter(), Part.makeCompound(magnets)


def magnet_readback(back, magnets, s, outside):
    distances = {}
    for disk in sorted(magnets.Solids, key=lambda m: m.CenterOfMass.x):
        x = disk.CenterOfMass.x
        floor = bbox(disk).ZMin - ADHESIVE
        web = cylinder(POCKET_RADIUS - 0.01, floor - outside, (x, Y_CHARGE, outside))
        bore = cylinder(POCKET_RADIUS, 1.11 - floor, (x, Y_CHARGE, floor))
        assert web.cut(back).Volume < TOL and hit(bore, back) < TOL
        nearby = ("Tray", "Battery", "HeightKeepout", "LidBond", "LidFlexNew", "Antenna", "Baffle", "U301")
        clear = {n: round(gap(disk, s[n]), 5) for n in nearby}
        assert min(clear.values()) > 0 and clear["Battery"] >= 0.20
        assert all(hit(disk, s[n]) < TOL for n in nearby)
        distances[f"{x:+.2f}"] = clear
    assert abs(floor - outside - 0.38) < TOL
    iron = s["ChargeIron"]
    assert hit(iron, back) < TOL and hit(iron, magnets) > TOL
    # 铁片和磁铁为两套试装。测量挖孔之后仍能给铁片点固的平面面积。
    iron_floor = iron.translated(V(0, 0, -0.04))
    supported = hit(iron_floor.translated(V(0, 0, -0.001)), back) / 0.001
    assert supported > 20
    result = {"pocket_centres_x_mm": MAGNET_X, "pocket_center_y_mm": Y_CHARGE,
            "pocket_diameter_mm": 2 * POCKET_RADIUS, "pocket_floor_z_mm": round(floor, 5),
            "bottom_web_mm": round(floor - outside, 5), "iron_remaining_floor_support_mm2": round(supported, 5),
            "magnets_to_parts_mm": distances}
    if outside == 0:
        thick = cylinder(MAGNET_RADIUS, 1.00, (MAGNET_X[1], Y_CHARGE, floor + ADHESIVE))
        bad = {n: round(hit(thick, s[n]), 5) for n in ("Tray", "Battery")}
        assert min(bad.values()) > TOL
        result["negative_1mm_in_nominal_lid_overlap_mm3"] = bad
    return result


def charge_orientation(s):
    # 用线头最大估算投影和 Ø4 线缆占位检查从 +X 出线；实物需核线根与弯折。
    head = block(-8.5, Y_CHARGE - 5.5, -4, 17, 11, 4)
    cable = Part.makeCylinder(2, 18.5, V(8.5, Y_CHARGE, -2), V(1, 0, 0))
    obstacles = ("Baffle", "Crown", "BandRootLong", "BandTailLong", "LugLongL", "LugLongR")
    result = {}
    for name, shape in (("head", head), ("cable", cable)):
        readings = {n: round(gap(shape, s[n]), 5) for n in obstacles}
        assert min(readings.values()) > 0
        result[name] = readings
    return result


def board_sweep(board, *, laminate=None):
    b = bbox(board if laminate is None else laminate)
    return section(board, (b.ZMin + b.ZMax) / 2).translated(V(0, 0, b.ZLength / 2)).extrude(
        V(0, 0, -(16 + b.ZLength)))


def compare(before):
    old_head = shaft(15.57 - HEAD_HEIGHT, HEAD_HEIGHT, 1.0, SCREW_Y[1], SCREW_Z)
    old_m12 = shaft(15.57 - 0.70, 0.70, 1.15, SCREW_Y[1], SCREW_Z)
    raised = shaft(15.55, 0.60, 1.0, 5.20, 8.65)
    above_board = shaft(15.55, 0.60, 1.0, 4.42, 9.80)
    below_cell = shaft(15.25, 0.60, 1.0, 4.42, 0.30)
    foot = cylinder(1.35, 0.90, (16.50, 4.42, 4.65))
    driver = cylinder(1.12, 4.65, (16.50, 4.42, 0))
    pin = cylinder(0.50, 4.65, (16.50, 4.42, 0))
    swept_board = board_sweep(before["Board"])
    old_hit = [round(hit(h, before["Battery"]), 5) for h in (old_head, old_m12)]
    assert min(old_hit) > TOL
    result = {
        "old_print_seat_pan_head_to_cell_overlap_mm3": old_hit,
        "raised_head_to_cell_keepout_mm": round(gap(raised, before["HeightKeepout"]), 5),
        "raised_head_to_board_overlap_mm3": round(hit(raised, before["Board"]), 5),
        "raised_head_to_solder_mm": round(gap(raised, before["CrownJoints"]), 5),
        "above_board_head_to_bridge_overlap_mm3": round(hit(above_board, before["CrownBridge"]), 5),
        "below_cell_head_to_lid_overlap_mm3": round(hit(below_cell, before["Back"]), 5),
        "vertical_foot_to_board_sweep_overlap_mm3": round(hit(foot, swept_board), 5),
        "vertical_foot_to_daughter_overlap_mm3": round(hit(foot, before["Daughter"]), 5),
        "vertical_driver_to_frame_overlap_mm3": round(hit(driver, before["Frame"]), 5),
        "vertical_driver_to_tray_overlap_mm3": round(hit(driver, before["Tray"]), 5),
        "rear_pin_to_frame_overlap_mm3": round(hit(pin, before["Frame"]), 5),
        "rear_pin_to_daughter_mm": round(gap(pin, before["Daughter"]), 5),
    }
    return result


def check_fastening(s, before, *, resin=False):
    frame, retainer, screw = (s[n] for n in ("Frame", "Retainer", "RetainerScrews"))
    reference = pack.build_frame(before) if resin else before["Frame"]
    # 局部耳位修改远离外壁。对切口外侧的连续区域做全实体差分。
    outer = block(17.99, -25, 0, 4, 50, 16)
    assert same_shape(frame.common(outer), reference.common(outer))
    assert seat_ligament(frame, AXIS_Z) == seat_ligament(reference, AXIS_Z)
    areas = []
    for y in (-3.89, 3.89):
        yz = ((15.91, 3.98), (16.45, 3.98), (16.45, 8.18), (15.91, 8.18), (15.91, 3.98))
        face = Part.Face(Part.makePolygon([V(x, y, z) for x, z in yz]))
        area = face.common(frame).Area
        assert abs(area - face.common(reference).Area) < TOL
        areas.append(round(area, 5))
    assert hit(screw, frame) < TOL and hit(screw, retainer) < TOL
    rings = []
    for y in SCREW_Y:
        start = EAR_END + (0.10 if resin else 0)
        length = HEAD_SEAT + THREAD_LENGTH - start
        ring = shaft(start, length, 0.53, y, SCREW_Z).cut(shaft(start, length, 0.43, y, SCREW_Z))
        assert ring.cut(frame).Volume < TOL
        rings.append(round(length, 5))
    minimum = min(gap(screw, s[n]) for n in ("Battery", "HeightKeepout"))
    assert minimum >= 0.20
    bearing_area = hit(screw.translated(V(0.001, 0, 0)), retainer) / 0.001
    assert bearing_area >= 1.55
    return {"screw_axis_yz_mm": [[y, SCREW_Z] for y in SCREW_Y], "head_seat_x_mm": HEAD_SEAT,
            "head_diameter_height_mm": [HEAD_DIAMETER, HEAD_HEIGHT], "head_counterbore_diameter_mm": 2.24,
            "shank_length_mm": THREAD_LENGTH, "pilot_mm": 0.86, "full_pilot_ring_length_mm": rings,
            "head_bearing_area_mm2": round(bearing_area, 5), "cell_and_keepout_min_mm": round(minimum, 5),
            "retainer_to_cell_mm": round(gap(retainer, s["Battery"]), 5),
            "retainer_to_board_sweep_mm": round(gap(retainer, board_sweep(s["Board"], laminate=before["Board"])), 5),
            "screws_to_board_sweep_mm": round(gap(screw, board_sweep(s["Board"], laminate=before["Board"])), 5),
            "daughter_guide_areas_mm2": areas,
            "frame_internal_relief_mm3": round(reference.cut(frame).Volume, 5)}


def check_entry(s):
    fixed = ("Frame", "MotorSeat")
    seated = ("CrownBridge", "CrownJoints", "Daughter", "EncoderBody")
    sweeps = crown_entry(s)
    pairs = [(n, shape, k, s[k]) for n, shape in sweeps.items() for k in fixed]
    pairs += [(n, shape, k, s[k]) for n, shape in sweeps.items()
              if n.startswith(("压片", "Retainer")) for k in seated]
    for y in SCREW_Y:
        driver = shaft(11.0, HEAD_SEAT - 11.0, 1.10, y, SCREW_Z)
        pairs.extend(("十字批", driver, n, s[n]) for n in (*fixed, *seated, "Retainer"))
    blocked = collisions(pairs)
    assert not blocked, blocked
    return {"rear_and_axial_insertion_checks": len(pairs), "collisions_mm3": blocked}


def run(out):
    assert sha256(INPUT) == INPUT_HASH
    sources = source_hashes()
    model = out / "WristFlow-B-R2-retainer-fastening.FCStd"
    doc = App.openDocument(str(INPUT))
    before = read_shapes(doc, GROUP_NAMES)
    frame, retainer, screw = fastening(before)
    back, magnets = magnet_geometry(before["Back"], 0.50)
    changes = {"Frame": frame, "Retainer": retainer, "RetainerScrews": screw, "Back": back}
    for name, shape in changes.items():
        doc.getObject(name).Shape = shape
    doc.Label = "WristFlow B-R2 · 常规盘头压片与双磁铁后盖"
    doc.ChargeIron.Visibility = False
    feature(doc, doc.Lid, "ChargeMagnets", "双磁铁 · 名义薄盖用 Ø2×0.5 mm", magnets, (0.4, 0.45, 0.53))
    doc.CrownEntryPath.Shape = Part.makeCompound(list(crown_entry(before | changes).values()))
    doc.recompute()
    doc.saveAs(str(model))
    App.closeDocument(doc.Name)

    doc = App.openDocument(str(model))
    try:
        s = read_shapes(doc, GROUP_NAMES)
        assert all(same_shape(s[n], sh) for n, sh in (before | changes | {"ChargeMagnets": magnets}).items())
        installed = {n: sh for n, sh in s.items() if n not in {o.Name for o in doc.References.Group}}
        magnet_variant = {n: sh for n, sh in installed.items() if n != "ChargeIron"}
        report = verify(s, Dimensions.read(), bom_rows(), crown_lift=2.64, daughter_bottom=3.98, expect_ntc=False)
        report.update(verify_closed(before, magnet_variant))
        iron_variant = {n: sh for n, sh in installed.items() if n not in ("ChargeIron", "ChargeMagnets")}
        iron_hits = collisions(("ChargeIron", s["ChargeIron"], n, sh) for n, sh in iron_variant.items())
        assert not iron_hits, iron_hits
        report["iron_variant_closed"] = {"changed_pairs": len(iron_variant), "collisions_mm3": iron_hits}
        report.update(verify_press(magnet_variant))
        report.update(verify_contacts(before, magnet_variant, engagement_start=EAR_END))
        report["full_revolution_clearance_mm"] = verify_rotation(magnet_variant, AXIS_Z)
        report["full_revolution_through_press_clearance_mm"] = verify_rotation(magnet_variant, AXIS_Z, PRESS)
        crown_parts = tuple(dict.fromkeys((*MOVED, *(o.Name for o in doc.CrownAssembly.Group), "RetainerScrews")))
        report.update(verify_removal(before, magnet_variant, crown_parts))
        report["crown_entry"] = check_entry(s)
        report["fastening"] = check_fastening(s, before)
        _, report["bearing"] = bearing(s["Daughter"], s["Retainer"], AXIS_Z)
        assert report["bearing"]["below_above_axis_at_y0_mm"] == [3.10, 2.05]
        _, report["daughter_pads"] = outlines(s["Daughter"], s["EncoderPads"])
        report["fastening_comparison"] = compare(before)
        report["charge"] = check_charge(s, iron_floor_probe_x=-6.65)
        report["charge"].update(magnet_readback(s["Back"], s["ChargeMagnets"], s, 0))
        report["charge"]["cable_exit_positive_x"] = charge_orientation(s)
        report.update(input_sha256=INPUT_HASH, fcstd_sha256=sha256(model), freecad=App.Version()[:3],
                      pcb_source_sha256_before_after={"before": sources, "after": source_hashes()})
        assert report["pcb_source_sha256_before_after"]["after"] == sources
        export_step(doc, magnet_variant, out, report)
    finally:
        App.closeDocument(doc.Name)
    for directory, excluded in (("service", "ChargeIron"), ("service-iron", "ChargeMagnets")):
        (out / directory).mkdir()
        report[directory] = check_open(out / directory, assembly=model, exclude=(excluded,))
    dump(out / "geometry.json", report)
    build_print(out / "print", before, s, report["fcstd_sha256"])


def build_print(out, before, s, model_hash):
    out.mkdir()
    frame, retainer, screw = fastening(before, resin=True)
    frame = pack.build_frame(s | {"Frame": frame})
    back, magnets = magnet_geometry(pack.build_back(s), 1.00)
    tray, *accessories = pack.build_tray(s)
    parts = dict(zip((key for key, _, _ in pack.PARTS),
                     (frame, back, tray, pack.build_board(s), *pack.build_crown(s, retainer=retainer), *accessories)))

    def verify_extra(saved, nominal):
        printed = nominal | saved | {"RetainerScrews": screw, "ChargeMagnets": magnets}
        # 退板、螺钉工具和装入位置使用实际打印实体，方榫运动由原打印检查覆盖。
        obstacles = ("Tray", "Battery", "HeightKeepout", "Daughter", "Bridge", "CrownJoints", "Board")
        assert not collisions(("M1×2", screw, n, printed[n]) for n in obstacles)
        assert not collisions(("主板退板", board_sweep(saved["Board"], laminate=nominal["Board"]), n, printed[n])
                              for n in ("Retainer", "RetainerScrews"))
        driver_pass = collisions(("十字批", shaft(11.0, HEAD_SEAT - 11.0, 1.10, y, SCREW_Z), n, printed[n])
                                 for y in SCREW_Y for n in ("Retainer", "Frame", "Daughter", "Bridge"))
        assert not driver_pass, driver_pass
        result = {"fastening": check_fastening(printed, before, resin=True),
                  "charge": magnet_readback(saved["Back"], magnets, printed, pack.BACK_Z)}
        assert gap(magnets, saved["Retainer"]) > 0
        assert hit(magnets, saved["Frame"]) < TOL
        return result

    result = pack.save_pack(out, parts, s, verify_extra=verify_extra)
    for name in ("flat_back_to_rim_mm", "overall_to_bump_mm"):
        assert result[name] == {"flat_back_to_rim_mm": 16.005, "overall_to_bump_mm": 16.845}[name]
    zip_path = out / "WristFlow-B-R2-STL-quote.zip"
    included = [n for n in result["stl"] if n != "03-tray-thin"]
    with ZipFile(zip_path, "w", compression=ZIP_DEFLATED) as archive:
        for name in included:
            archive.write(out / "stl" / (name + ".stl"), arcname=name + ".stl")
    with ZipFile(zip_path) as archive:
        assert archive.namelist() == [n + ".stl" for n in included] and archive.testzip() is None
    screws = pack.nominal_screws(s)
    screws["RetainerScrews"] = result["fastening"]
    result.update(nominal_input_sha256=model_hash, nominal_screws=screws, quote_zip_sha256=sha256(zip_path))
    dump(out / "pack.json", result)
