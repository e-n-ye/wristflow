"""历史料架试验。放弃整架上传后的报价入口是 build_quote.py。"""

from hashlib import sha256
from itertools import combinations
import json
from math import atan2, degrees
from zipfile import ZIP_DEFLATED, ZipFile

import FreeCAD as App
import Mesh
import MeshPart
import Part

from workspace import WORKSPACE

V = App.Vector
INPUT = "2026-12-01/B-retainer-fastening/print/WristFlow-B-R2-resin-pack.FCStd"
INPUT_HASH = "3fdd2f111bcc73eb6b8da3140fb8d75a0db3218b46956289be0d63c16adb1021"
RUNNER = "16-small-parts-runner"
QUOTE = ("01-midframe", "02-back", "04-dummy-mainboard", "13-tray-cut-guide", RUNNER)
PITCH_X, PITCH_Y = 16.0, 14.0
BEAM = 3.2
CONTACT_Z, CUT_Z, POST_Z = 6.0, 5.1, 3.95
MIN_QUOTE_EDGE = 2.5
MIN_TOOL_GAP = 1.5
TOL = 1e-5

# 顺序为料架上 Y=7、21 的两排，每排从 X=8 到 72。
# 每项为 CAD 键、接触面外法向、原装配坐标落点、收窄方向及宽度。
LAYOUT = (
    ("Daughter", (0, 0, -1), [(16.18, -1.65, 3.98), (16.18, 1.65, 3.98)], (1, 0, 0), 0.42),
    ("Bridge", (-1, 0, 0), [(11.77, -2, 10.535), (11.77, 2, 10.535)], (0, 0, 1), 0.48),
    ("Retainer", (0, 0, 1), [(15.61, -1.55, 9.80), (15.61, 1.55, 9.80)], (1, 0, 0), 0.46),
    ("Sleeve", (1, 0, 0), [(21.15, 1.102, 7.75)], (0, 1, 0), 0.16),
    ("Cap", (1, 0, 0), [(22.68, 0, 9.25)], None, None),
    ("Stem", (-1, 0, 0), [(17.35, 0, 7.75)], None, None),
    ("Encoder", (0, 0, 1), [(18.2, 0, 9.50)], None, None),
    ("Rotor", (1, 0, 0), [(19.48, 0.735, 7.75)], (0, 1, 0), 0.26),
    ("Ear1", (0, 1, 0), [(12.5, -20.50, 2.075)], (0, 0, 1), 0.28),
    ("Ear2", (-1, 0, 0), [(-18.375, 10.65, 2.10)], (0, 0, 1), 0.34),
)


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def box(x, y, z, dx, dy, dz):
    return Part.makeBox(dx, dy, dz, V(x, y, z))


def valid_solid(shape):
    return shape.isValid() and len(shape.Solids) == 1 and len(shape.Shells) == 1


def same_volume_region(a, b):
    return a.cut(b).Volume < TOL and b.cut(a).Volume < TOL


def thicken_guide(original):
    bottom = original.optimalBoundingBox(False).ZMin
    face, = (f for f in original.Faces if f.BoundBox.ZLength < TOL
             and abs(f.CenterOfMass.z - bottom) < TOL)
    old_depth = original.optimalBoundingBox(False).ZLength
    assert same_volume_region(original, face.extrude(V(0, 0, old_depth)))
    return face.extrude(V(0, 0, 2.70))


def gate(center, narrow, width, diameter, tip_span=1.0):
    start = POST_Z - 0.10
    rod = Part.makeCylinder(diameter / 2, center.z + 0.10 - start,
                            V(center.x, center.y, start))
    if narrow is None:
        return rod

    # 圆杆末端收窄到落点所在面的宽度，保留横向长度；斜面用于减小突变。
    def profile(z, half_width, half_span):
        side = V(-narrow.y, narrow.x, 0) * half_span
        mid = V(center.x, center.y, z)
        edge = narrow * half_width
        points = [mid - edge - side, mid + edge - side, mid + edge + side, mid - edge + side]
        return Part.makePolygon(points + points[:1])

    shoulder = CONTACT_Z - 0.45
    tip_profile = profile(CONTACT_Z - 0.08, width / 2, tip_span / 2)
    taper = Part.makeLoft([profile(shoulder, 0.49, 0.5), tip_profile], True, True)
    tip = Part.Face(tip_profile).extrude(V(0, 0, 0.20))
    mask = box(center.x - 0.5, center.y - 0.5, start - 0.01, 1, 1, shoulder - start + 0.01)
    return rod.common(mask.fuse([taper, tip])).removeSplitter()


def place_parts(originals):
    rail_length = 5 * PITCH_X
    rails = [box(0, y - BEAM / 2, 0, rail_length, BEAM, BEAM) for y in (7, 21)]
    for x in (0, 23.9, 47.9, rail_length - BEAM):
        rails.append(box(x, 7 - BEAM / 2, 0, BEAM, PITCH_Y + BEAM, BEAM))
    posts, all_gates, placed, report = [], {}, {}, {}

    for index, (key, normal, points, narrow, width) in enumerate(LAYOUT):
        x, y = PITCH_X * (index % 5 + 0.5), PITCH_Y * (index // 5 + 0.5)
        original = originals[key]
        normal, points = V(*normal), [V(*point) for point in points]
        rotation = App.Rotation(normal, V(0, 0, -1))
        if len(points) == 2:
            line = rotation.multVec(points[1] - points[0])
            align = App.Rotation(V(0, 0, 1), -degrees(atan2(line.y, line.x)))
            rotation = align.multiply(rotation)
        midpoint = (points[0] + points[-1]) * 0.5
        placement = App.Placement(V(x, y, CONTACT_Z) - rotation.multVec(midpoint), rotation)
        shape = original.copy()
        shape.Placement = placement.multiply(shape.Placement)
        placed[key] = shape
        bounds = shape.optimalBoundingBox(False)
        assert bounds.ZMin > CUT_Z + 0.05, key
        assert x - PITCH_X / 2 < bounds.XMin <= bounds.XMax < x + PITCH_X / 2, key
        assert y - PITCH_Y / 2 < bounds.YMin <= bounds.YMax < y + PITCH_Y / 2, key

        diameter = 0.60 if key == "Stem" else 0.80
        tip_span = 1.0
        gates, patches = [], []
        for point in points:
            center = placement.multVec(point)
            post = box(center.x - BEAM / 2, center.y - BEAM / 2, 0, BEAM, BEAM, POST_Z)
            posts.append(post)
            axis = rotation.multVec(V(*narrow)) if narrow else None
            link = gate(center, axis, width, diameter, tip_span)
            assert valid_solid(link) and link.common(post).Volume > 0.02, key
            # 只允许碰到指定平面，防止搭到孔壁、外圆或邻接配合面。
            vertex = Part.Vertex(center)
            targets = [f for f in shape.Faces if f.optimalBoundingBox(False).ZLength < TOL
                       and vertex.distToShape(f)[0] < TOL]
            assert len(targets) == 1, (key, point, len(targets))
            target = targets[0]
            patch = link.common(target)
            assert patch.Area > 0.08, (key, point, patch.Area)
            other_face_gap = min(link.distToShape(f)[0] for f in shape.Faces if not f.isSame(target))
            assert other_face_gap > 0.01, (key, point, other_face_gap)
            assert link.common(shape).Volume > 0.008, (key, point)
            fit_patch = patch.copy()
            fit_patch.Placement = placement.inverse().multiply(fit_patch.Placement)
            # Tray 是含两耳的一体方案，FoilGuide 只在表外使用。
            excluded = {key, "FoilGuide", "Tray"}
            fit_gap = min(fit_patch.distToShape(other)[0] for name, other in originals.items()
                          if name not in excluded)
            assert fit_gap > 0.05, (key, point, fit_gap)
            gates.append(link)
            patches.append({
                "source_xyz_mm": list(point), "runner_xyz_mm": list(center),
                "diameter_mm": diameter, "tip_width_mm": width, "tip_span_mm": tip_span,
                "face_contact_mm2": round(patch.Area, 5),
                "nearest_other_face_mm": round(other_face_gap, 5),
                "nearest_other_installed_part_mm": round(fit_gap, 5),
            })
        all_gates[key] = gates
        report[key] = {"gates": patches, "cell_xy_mm": [x, y],
                       "source_volume_mm3": original.Volume}

    framework = rails[0].fuse([*rails[1:], *posts]).removeSplitter()
    assert valid_solid(framework)
    min_gap = min(a.distToShape(b)[0] for a, b in combinations(placed.values(), 2))
    assert min_gap >= MIN_TOOL_GAP, min_gap
    for key, shape in placed.items():
        framework_gap = shape.distToShape(framework)[0]
        assert framework_gap >= MIN_TOOL_GAP, (key, framework_gap)
        report[key]["framework_gap_mm"] = round(framework_gap, 5)
        for other, gates in all_gates.items():
            if other != key:
                assert all(shape.distToShape(link)[0] >= MIN_TOOL_GAP for link in gates), (key, other)
        joined = shape.fuse(all_gates[key]).removeSplitter()
        x, y = report[key]["cell_xy_mm"]
        # 在空隙中水平切开浇口，以同一平面计算 CAD 浇口扣除量与 STL 零件体积。
        upper_cell = box(x - PITCH_X / 2, y - PITCH_Y / 2, CUT_Z, PITCH_X, PITCH_Y, 20)
        report[key]["gate_above_cut_mm3"] = joined.common(upper_cell).Volume - shape.Volume
    runner = framework.fuse([*placed.values(), *(g for gates in all_gates.values() for g in gates)]).removeSplitter()
    assert valid_solid(runner)
    assert all(shape.cut(runner).Volume < TOL for shape in placed.values())
    return runner, placed, framework, report, min_gap


def export_mesh(shape, path, *, normalize=True):
    if normalize:
        b = shape.optimalBoundingBox(False)
        shape = shape.translated(V(-b.XMin, -b.YMin, -b.ZMin))
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=0.012, AngularDeflection=0.13, Relative=False)
    mesh.write(str(path))
    readback = Mesh.Mesh(str(path))
    assert readback.isSolid() and readback.countComponents() == 1, path.name
    b = readback.BoundBox
    error = abs(readback.Volume - shape.Volume) / shape.Volume * 100
    assert error < 1.0, (path.name, error)
    return readback, {"file": f"{path.parent.name}/{path.name}", "sha256": digest(path),
                      "xyz_mm": [round(n, 5) for n in (b.XLength, b.YLength, b.ZLength)],
                      "triangles": readback.CountFacets, "mesh_volume_error_percent": round(error, 5)}


def facet_volume_above_cut(triangle, origin):
    polygon = []
    for a, b in zip(triangle, triangle[1:] + triangle[:1]):
        if a.z >= origin.z:
            polygon.append(a)
        if (a.z > origin.z) != (b.z > origin.z):
            polygon.append(a + (b - a) * ((origin.z - a.z) / (b.z - a.z)))
    relative = [p - origin for p in polygon]
    # 截口的封口三角形与原点共面，有向体积为零。
    return sum(relative[0].dot(relative[i].cross(relative[i + 1])) / 6
               for i in range(1, len(relative) - 1))


def volume_above_cut(mesh):
    volumes = [0.0] * len(LAYOUT)
    for facet in mesh.Facets:
        triangle = [V(*point) for point in facet.Points]
        if max(point.z for point in triangle) <= CUT_Z:
            continue
        cells = {(int(p.x // PITCH_X), int(p.y // PITCH_Y)) for p in triangle}
        col, row = cells.pop()
        assert not cells and 0 <= col < 5 and 0 <= row < 2, triangle
        origin = V((col + 0.5) * PITCH_X, (row + 0.5) * PITCH_Y, CUT_Z)
        volumes[row * 5 + col] += facet_volume_above_cut(triangle, origin)
    return volumes


def run(out):
    source = WORKSPACE / INPUT
    assert digest(source) == INPUT_HASH, "PR #283 打印输入哈希不匹配"
    document = App.openDocument(str(source))
    originals = {obj.Name: obj.Shape for obj in document.Objects}
    names = {obj.Name: obj.Label.split(" · ")[0] for obj in document.Objects}
    App.closeDocument(document.Name)
    assert len(originals) == 15 and all(valid_solid(s) for s in originals.values())

    runner, placed, framework, details, min_gap = place_parts(originals)
    parts = dict(originals, FoilGuide=thicken_guide(originals["FoilGuide"]))
    # 后盖仅改变报价坐标姿态。FCStd 保留原装配姿态。
    upload_back = parts["Back"].rotated(V(), V(1, 0, 0), 1)
    assert same_volume_region(parts["Back"], upload_back.rotated(V(), V(1, 0, 0), -1))
    model = out / "WristFlow-B-R2-runner-pack.FCStd"
    document = App.newDocument("RunnerPack")
    document.Label = "WristFlow B-R2 · 嘉立创光固化报价包"
    for key, shape in {**parts, "Runner": runner, "RunnerFramework": framework, **{
            "Runner" + key: shape for key, shape in placed.items()}}.items():
        obj = document.addObject("Part::Feature", key)
        obj.Label = names.get(key, key)
        obj.Shape = shape
        obj.Visibility = key == "Runner"
    document.recompute()
    document.saveAs(str(model))
    App.closeDocument(document.Name)

    stl = out / "stl"
    stl.mkdir()
    document = App.openDocument(str(model))
    meshes = {}
    for key, expected in parts.items():
        shape = document.getObject(key).Shape
        assert valid_solid(shape) and same_volume_region(shape, expected), key
        if key == "Back":
            shape = upload_back
        _, meshes[names[key]] = export_mesh(shape, stl / (names[key] + ".stl"))
    saved_runner = document.Runner.Shape
    assert valid_solid(saved_runner) and same_volume_region(saved_runner, runner)
    readback, meshes[RUNNER] = export_mesh(saved_runner, stl / (RUNNER + ".stl"), normalize=False)
    App.closeDocument(document.Name)

    for (key, *_), volume in zip(LAYOUT, volume_above_cut(readback)):
        entry = details[key]
        part_volume = volume - entry["gate_above_cut_mm3"]
        error = abs(part_volume / entry["source_volume_mm3"] - 1) * 100
        assert error < 1.0, (key, error, part_volume)
        entry.update(stl=names[key], mesh_piece_volume_mm3=round(part_volume, 6),
                     mesh_piece_volume_error_percent=round(error, 5))

    for name in QUOTE:
        assert min(meshes[name]["xyz_mm"]) >= MIN_QUOTE_EDGE, (name, meshes[name]["xyz_mm"])
    archive = out / "WristFlow-B-R2-STL-quote-JLC9600.zip"
    with ZipFile(archive, "w", ZIP_DEFLATED) as zip_out:
        for name in QUOTE:
            filename = name + ".stl"
            zip_out.write(stl / filename, filename)
    with ZipFile(archive) as zip_in:
        assert zip_in.namelist() == [name + ".stl" for name in QUOTE] and zip_in.testzip() is None
        for name in QUOTE:
            assert sha256(zip_in.read(name + ".stl")).hexdigest() == meshes[name]["sha256"]
    assert digest(source) == INPUT_HASH
    report = {
        "input": INPUT, "input_sha256": INPUT_HASH, "freecad": App.Version()[:3],
        "fcstd_sha256": digest(model), "zip_sha256": digest(archive), "zip_stl": QUOTE,
        "minimum_quote_edge_mm": MIN_QUOTE_EDGE, "back_upload_rotation_x_deg": 1,
        "tray_cut_guide_thickness_mm": 2.70, "runner_beam_square_mm": BEAM,
        "minimum_piece_to_piece_gap_mm": round(min_gap, 5), "runner_cut_z_mm": CUT_Z,
        "runner_parts": details, "stl": meshes,
    }
    (out / "pack.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
