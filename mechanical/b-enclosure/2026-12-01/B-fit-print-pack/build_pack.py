"""由批准的名义装配构建光固化试装件。坐标和 STL 均使用 mm。"""

import json
import sys

import Mesh
import MeshPart

from workspace import SOURCE, WORKSPACE

sys.path.insert(0, str(SOURCE / "2026-12-01/B-fit-print"))

from build_nominal import (AXIS_Z, GROUPS, Y_CHARGE, Dimensions, bbox, charge_tools, read_shapes,
                           same_shape, sha256, source_hashes)
from open_check import OPENINGS, thin_flex
from review_revision import App, Part, V, block, cylinder, gap, hit, section, shaft

INPUT = WORKSPACE / "2026-12-01/B-fit-print-watch4/WristFlow-B-R2-fit-nominal.FCStd"
INPUT_HASH = "aff7bd7e5daa773579db1e8f710ac3e75e1b3b3e93cb12952fe1a0ad68f40f93"
TOL = 1e-5
LUGS = ("LugShortL", "LugShortR", "LugLongL", "LugLongR")
CLAMPS = ((5.15, -9.8), (14.55, 9.7), (-15.5, 8.4))
COVER = ((-19, -14), (-19, 14), (19, -14), (19, 14))
TRAY = ((12.5, -21.45), (-17.5, 10.96))
BACK_Z = -0.50
CHARGE_DEPTH = 0.35


def join(parts):
    first, *rest = parts
    return first.fuse(rest).removeSplitter()


def clip_z(shape, bottom, top):
    return shape.common(block(-60, -60, bottom, 120, 120, top - bottom))


def rectangle(bounds, bottom, height):
    return block(bounds.XMin, bounds.YMin, bottom, bounds.XLength, bounds.YLength, height)


def lateral_copies(shape, allowance):
    return [shape.translated(V(x, y, 0)) for x, y in (
        (-allowance, 0), (allowance, 0), (0, -allowance), (0, allowance))]


def stadium(length, width, z, depth):
    radius = width / 2
    side = (length - width) / 2
    return join([block(-side, Y_CHARGE - radius, z, 2 * side, width, depth),
                 *(cylinder(radius, depth, (x, Y_CHARGE, z)) for x in (-side, side))])


def build_frame(s):
    frame = join([s["Frame"], *(s[n] for n in LUGS)])
    # 保留轴向座和配合底面，只对屏玻璃、主板板边和电机杯横向让位。
    glass = section(s["Screen"], 13.1).translated(V(0, 0, 12.88 - 13.1)).extrude(V(0, 0, 3))
    guards = [cylinder(1.12, 0.81, (x, y, 8.405)) for x, y in CLAMPS]
    board_sweep = join(lateral_copies(s["Board"], 0.13)).cut(guards)
    motor = s["Motor"]
    motor_sweep = cylinder(5.15, 2.70, (13.10, -16.0, bbox(motor).ZMin))
    cuts = [*lateral_copies(glass, 0.15), board_sweep, motor_sweep,
            shaft(20.49, 0.05, 1.40, z=AXIS_Z), shaft(20.54, 0.02, 1.64, z=AXIS_Z)]
    for y in (-26.15, 26.15):
        cuts.append(shaft(-15, 30, 0.75, y, 4.6))
    # 旧后盖柱为 Ø1.28，缩为 Ø1.00 自攻导孔。只补回原柱内筒，声道保持原轮廓。
    for i, (x, y) in enumerate(COVER):
        # 声口一侧的柱上段留通口，避免封成滞留树脂的内腔。
        patch = cylinder(0.64, 2.25 if i == 1 else 3.10, (x, y, 0.90))
        frame = frame.fuse(patch).removeSplitter()
        cuts.append(cylinder(0.50, 3.18, (x, y, 0.82)))
    for (x, y), depth in zip(TRAY, (1.90, 1.05)):
        frame = frame.fuse(cylinder(0.60, depth, (x, y, 2.65))).removeSplitter()
        cuts.append(cylinder(0.425, depth + 0.02, (x, y, 2.63)))
    return frame.cut(cuts).removeSplitter()


def build_back(s):
    face = max(section(s["Back"], 0.40).Faces, key=lambda f: f.Area)
    skin = Part.Face(face.OuterWire).translated(V(0, 0, BACK_Z - 0.40)).extrude(V(0, 0, 0.02 - BACK_Z))
    # 留出光学凸台内的芯片和周边零件腔。外圈仍与名义凸台相接。
    skin = skin.cut(cylinder(7.0, 0.10 - BACK_Z, (0, 0, BACK_Z - 0.05)))
    # 0.50 从外侧加料。用原槽切刀补原槽，保留朝电池的一整侧台阶。
    groove, _ = charge_tools()
    plug = clip_z(groove, 0, 0.25)
    light_windows = [cylinder(0.96, 0.59, (x, 0, -1.32)) for x in (-1.45, 1.45)]
    back = join([s["Back"], s["Baffle"], skin, plug, *light_windows])
    cuts = [stadium(6.25, 3.25, BACK_Z - 0.01, CHARGE_DEPTH + 0.01)]
    for x in (-1.625, 1.625):
        cuts.append(cylinder(1.20, 0.96 - BACK_Z, (x, Y_CHARGE, BACK_Z - 0.01)))
    for x, y in COVER:
        cuts.extend([cylinder(1.20, 0.45 - BACK_Z, (x, y, BACK_Z - 0.01)),
                     cylinder(0.75, 1.01 - BACK_Z, (x, y, BACK_Z - 0.01))])
    return back.cut(cuts).removeSplitter()


def build_board(s):
    board = s["Board"].cut([cylinder(1.32, 1.0, (x, y, 8.30)) for x, y in CLAMPS])
    # 屏尾的样件座保留插入口并放大。J1、J2 为带可达插入口的机械占位。
    socket = s["CN1"].cut(lateral_copies(s["FlexPlug"], 0.12)).removeSplitter()
    landmarks = ["ModuleParts", "ModuleSubstrate", "BatHeader", "RearSocket", "AmbientALS", "U4", "U15", "U21", "D19"]
    leaves = [rectangle(bbox(s[f"CrownLeaf{i}"]), 9.20, 0.86) for i in range(4)]
    return join([board, socket, *(s[n] for n in landmarks), *leaves])


def build_crown(s, *, retainer=None):
    daughter = s["Daughter"].common(block(15.8, -3.70, 3.8, 0.8, 7.40, 6.6))
    daughter = daughter.cut([shaft(15.8, 0.8, 0.40, y, 6.38) for y in (-1.5, 1.5)]).removeSplitter()
    if retainer is None:
        # 历史试装版的薄头压片。
        matrix = App.Matrix()
        matrix.A11 = 0.60 / 0.44
        matrix.A14 = 15.91 * (1 - matrix.A11)
        retainer = s["Retainer"].transformGeometry(matrix)
        for y in (-4.42, 4.42):
            retainer = retainer.cut([shaft(15.25, 0.8, 0.60, y, 5.83),
                                     shaft(15.25, 0.32, 0.85, y, 5.83)]).removeSplitter()
    sleeve = s["GuideSleeve"].cut(shaft(20.48, 0.72, 0.99, z=AXIS_Z)).removeSplitter()
    cap = s["Crown"].cut([block(20.90, -3.4, 4.3, 0.17, 6.8, 7),
                          shaft(21.05, 0.61, 1.68, z=AXIS_Z),
                          shaft(21.65, 0.94, 0.75, z=AXIS_Z)]).removeSplitter()
    stem = join([block(17.35, -0.37, 7.38, 2.66, 0.74, 0.74),
                 shaft(20.00, 0.14, 1.0, z=AXIS_Z), shaft(20.14, 1.51, 0.80, z=AXIS_Z),
                 shaft(21.65, 0.81, 0.60, z=AXIS_Z)])
    body = s["EncoderBody"].cut(shaft(16.63, 3.35, 1.16, z=AXIS_Z)).removeSplitter()
    # 让开轴肩的轴向行程，仍有超过 2 mm 的方榫有效搭接。
    rotor = s["EncoderRotor"].cut([block(16.64, -0.51, 7.24, 3.32, 1.02, 1.02),
                                    block(19.48, -1.0, 6.7, 0.5, 2.0, 2.1)]).removeSplitter()
    return daughter, s["CrownBridge"], retainer, sleeve, cap, stem, body, rotor


def build_tray(s):
    tray = s["Tray"]
    # 0.20 mm 的实际薄片轮廓用 1 mm 辅助样板传递。两固定耳从同一名义位置切出。
    sheet = max(section(tray, 1.15).Faces, key=lambda f: f.Area).extrude(V(0, 0, 1.0))
    # 圆缺口给固定耳的底片让位，二者同平面拼接，避免 0.20 mm 片叠到耳底。
    cut_sheet = sheet.cut([cylinder(1.35, 1.2, (x, y, 1.10)) for x, y in TRAY]).removeSplitter()
    sheet = max(cut_sheet.Solids, key=lambda solid: solid.Volume)
    assert cut_sheet.Volume - sheet.Volume < 2.0, "托板裁片缺口切掉了有效连片"
    ears = []
    for x, y in TRAY:
        cropped = tray.common(cylinder(1.33, 1.60, (x, y, 1.06)))
        ear = max(cropped.Solids, key=lambda solid: solid.Volume)
        ears.append(ear)
    return tray, sheet, *ears


def nominal_screws(s):
    pairs = [(f"Clamp{i}", "Board", "Frame") for i in (1, 2, 3)]
    pairs += [(f"CoverScrew{i}", "Back", "Frame") for i in range(4)]
    pairs += [(f"TrayScrew{i}", "Tray", "Frame") for i in (1, 2)]
    result = {}
    for name, member, anchor in pairs:
        shank, head = sorted((f for f in s[name].Faces if isinstance(f.Surface, Part.Cylinder)),
                             key=lambda f: f.Surface.Radius)
        xy = shank.Surface.Center
        result[name] = {"xy_mm": [round(xy.x, 5), round(xy.y, 5)],
                        "head_and_shank_mm_diameter_length": [[round(f.Surface.Radius * 2, 5),
                                                               round(f.BoundBox.ZLength, 5)] for f in (head, shank)]}
        for key in (member, anchor):
            holes = set()
            for f in s[key].Faces:
                c = f.Surface
                if (isinstance(c, Part.Cylinder) and abs(c.Axis.z) > 0.99 and
                        abs(c.Center.x - xy.x) < TOL and abs(c.Center.y - xy.y) < TOL):
                    b = bbox(f)
                    holes.add(tuple(round(v, 5) for v in (c.Radius * 2, b.ZMin, b.ZMax)))
            result[name][key + "_diameter_zmin_zmax_mm"] = sorted(holes)
    result["RetainerScrews"] = {"axes_yz_mm": [[-4.42, 5.83], [4.42, 5.83]],
                                "head_mm": [1.44, 0.20], "shank_mm": [0.85, 1.80],
                                "counterbore_mm": [1.48, 0.19], "through_diameter_mm": 1.04,
                                "frame_pilot_mm": [0.86, 2.08]}
    result["CrownCap"] = {"nominal_thread": "M1.2", "plain_model_diameter_mm": 1.20,
                          "engagement_mm": 0.98, "cap_blind_depth_mm": 1.09}
    return result


def verify(parts, s):
    frame, back, board = (parts[k] for k in ("Frame", "Back", "Board"))
    sleeve, cap, stem, encoder, rotor = (parts[k] for k in ("Sleeve", "Cap", "Stem", "Encoder", "Rotor"))
    foil_face = section(parts["FoilGuide"], 1.65).translated(V(0, 0, -0.60))
    foil = foil_face.extrude(V(0, 0, 0.20))
    checks = [("frame/back", frame, back), ("frame/screen", frame, s["Screen"]),
              ("frame/board", frame, board), ("frame/battery", frame, s["Battery"]),
              ("frame/motor", frame, s["Motor"]), ("back/flex", back, s["LidFlexNew"]),
              ("back/iron", back, s["ChargeIron"]), ("back/optical_chip", back, s["U301"]),
              *[(f"back/C30{i}", back, s[f"C30{i}"]) for i in range(1, 5)],
              ("back/tray", back, parts["Tray"]), ("frame/daughter", frame, parts["Daughter"]),
              ("frame/retainer", frame, parts["Retainer"]), ("battery/retainer", s["Battery"], parts["Retainer"]),
              ("frame/sleeve", frame, sleeve), ("encoder/rotor", encoder, rotor),
              ("foil/ear1", foil, parts["Ear1"]), ("foil/ear2", foil, parts["Ear2"]),
              ("foil/back", foil, back), ("foil/battery", foil, s["Battery"])]
    for name, item, other in checks:
        overlap = hit(item, other)
        assert overlap < TOL, (name, overlap)
    exact_gaps = {}
    for travel in (0.0, 0.25):
        for name, item, obstacle in (("cap/frame", cap, frame), ("cap/sleeve", cap, sleeve),
                                      ("stem/sleeve", stem, sleeve), ("stem/rotor", stem, rotor)):
            moved = item.translated(V(-travel, 0, 0))
            assert hit(moved, obstacle) < TOL, (name, travel)
            exact_gaps[f"{travel:g}:{name}"] = round(gap(moved, obstacle), 5)
    assert min(exact_gaps[f"{travel:g}:stem/sleeve"] for travel in (0, 0.25)) >= 0.18
    for travel in (0, 0.125, 0.25):
        # 帽、轴和旋转套同转。45° 覆盖方榫对静止圆孔的斜对角姿态。
        turned_stem = stem.translated(V(-travel, 0, 0))
        turned_rotor = rotor.copy()
        for item in (turned_stem, turned_rotor):
            item.rotate(V(0, 0, AXIS_Z), V(1, 0, 0), 45)
        for name, item, obstacle in (("stem/frame", turned_stem, frame), ("stem/sleeve", turned_stem, sleeve),
                                      ("stem/rotor", turned_stem, turned_rotor), ("rotor/encoder", turned_rotor, encoder)):
            assert hit(item, obstacle) < TOL, (name, travel, 45)
    p = Dimensions.read()
    openings = {}
    for travel in OPENINGS:
        flex, length = thin_flex(travel, p)
        for name, item in (("Frame", frame), ("Back", back.translated(V(0, 0, -travel))),
                           ("Tray", parts["Tray"]), ("Battery", s["Battery"])):
            overlap = hit(flex, item)
            assert overlap < TOL, (name, travel, overlap)
        openings[travel] = round(length, 6)
    return {"checked_pairs": [name for name, _, _ in checks], "crown_endpoint_gaps_mm": exact_gaps,
            "fpc_free_length_by_opening_mm": openings,
            "flat_back_to_rim_mm": round(bbox(frame).ZMax - BACK_Z, 5),
            "overall_to_bump_mm": round(bbox(frame).ZMax - bbox(back).ZMin, 5)}


PARTS = (
    ("Frame", "01-midframe", "中框与四个表耳"), ("Back", "02-back", "一体后盖与假光窗"),
    ("Tray", "03-tray-thin", "0.20 mm 托板参考件"), ("Board", "04-dummy-mainboard", "0.80 mm 假主板"),
    ("Daughter", "05-crown-daughter", "表冠立板机械样件"), ("Bridge", "06-crown-bridge", "表冠水平板机械样件"),
    ("Retainer", "07-crown-retainer", "表冠压片"), ("Sleeve", "08-crown-sleeve", "表冠导套"),
    ("Cap", "09-crown-cap", "冠帽"), ("Stem", "10-crown-stem", "表冠轴"),
    ("Encoder", "11-encoder-dummy", "按承认图包络的编码器替代块"),
    ("Rotor", "12-encoder-rotor", "表冠旋转检查套"), ("FoilGuide", "13-tray-cut-guide", "托板薄片切割样板"),
    ("Ear1", "14-tray-ear-1", "托板固定耳 1"), ("Ear2", "15-tray-ear-2", "托板固定耳 2"),
)


def mesh_export(shape, path):
    # STL 平移至正坐标以方便报价，原装配坐标留在 FCStd。
    b = bbox(shape)
    local = shape.translated(V(-b.XMin, -b.YMin, -b.ZMin))
    mesh = MeshPart.meshFromShape(Shape=local, LinearDeflection=0.012, AngularDeflection=0.13, Relative=False)
    mesh.write(str(path))
    readback = Mesh.Mesh(str(path))
    assert readback.isSolid() and readback.countComponents() == 1, path.name
    dims = (b.XLength, b.YLength, b.ZLength)
    actual = readback.BoundBox
    assert max(abs(x - y) for x, y in zip(dims, (actual.XLength, actual.YLength, actual.ZLength))) < 0.08, path.name
    volume_error = abs(readback.Volume - local.Volume) / local.Volume * 100
    assert volume_error < 3, (path.name, volume_error)
    return {"file": f"stl/{path.name}", "sha256": sha256(path), "xyz_mm": [round(n, 4) for n in dims],
            "triangles": readback.CountFacets, "mesh_volume_error_percent": round(volume_error, 4)}


def run(out):
    assert sha256(INPUT) == INPUT_HASH, "名义输入文件已改变"
    source_before = source_hashes()
    doc = App.openDocument(str(INPUT))
    s = read_shapes(doc, GROUPS + ["Candidates", "References"])
    App.closeDocument(doc.Name)
    tray, *tray_accessories = build_tray(s)
    parts = dict(zip((key for key, _, _ in PARTS),
                     (build_frame(s), build_back(s), tray, build_board(s),
                      *build_crown(s), *tray_accessories)))
    report = save_pack(out, parts, s)
    assert source_before == source_hashes() and sha256(INPUT) == INPUT_HASH
    report.update(nominal_input_sha256=INPUT_HASH, nominal_screws=nominal_screws(s))
    (out / "pack.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def save_pack(out, parts, s, *, verify_extra=None):
    for key, shape in parts.items():
        assert shape.isValid() and len(shape.Solids) == 1, (key, len(shape.Solids))
    print_model = out / "WristFlow-B-R2-resin-pack.FCStd"
    doc = App.newDocument("ResinPack")
    doc.Label = "WristFlow B-R2 · 光固化试装包"
    for key, name, label in PARTS:
        obj = doc.addObject("Part::Feature", key)
        obj.Label, obj.Shape = f"{name} · {label}", parts[key]
        if key in {"FoilGuide", "Ear1", "Ear2", "Rotor"}:
            obj.Visibility = False
    doc.recompute()
    doc.saveAs(str(print_model))
    App.closeDocument(doc.Name)
    doc = App.openDocument(str(print_model))
    stl = out / "stl"
    stl.mkdir()
    try:
        saved = {key: doc.getObject(key).Shape for key in parts}
        assert all(same_shape(saved[k], parts[k]) for k in parts)
        report = verify(saved, s)
        if verify_extra:
            report.update(verify_extra(saved, s))
        report["stl"] = {name: mesh_export(saved[key], stl / (name + ".stl")) for key, name, _ in PARTS}
    finally:
        App.closeDocument(doc.Name)
    report.update(print_fcstd_sha256=sha256(print_model), freecad=App.Version()[:3])
    return report
