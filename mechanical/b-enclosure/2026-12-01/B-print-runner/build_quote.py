"""从 PR #283 打印几何生成一件一文件的 9600 树脂报价包。"""

import json
from zipfile import ZIP_DEFLATED, ZipFile

import Part

from build_runner import (App, CONTACT_Z, CUT_Z, INPUT, INPUT_HASH, LAYOUT, POST_Z,
                          TOL, V, WORKSPACE, box, digest, export_mesh, facet_volume_above_cut,
                          gate, same_volume_region, thicken_guide, valid_solid)
from wall_scan import scan

HANDLE_SIDE = 3.2
MIN_EDGE = 2.5
REFERENCES = {"Tray", "Daughter", "Bridge", "FoilGuide"}
ZIP_NAME = "WristFlow-B-R2-STL-quote-JLC9600-single.zip"
PAPER_NAME = "13-tray-cut-guide-A4-1to1.svg"


def thicken_cap(original, stem, stationary_parts):
    # 只在帽外端加中央圆台。盲孔、内裙、外圆与装配侧均沿用原实体。
    boss = Part.makeCylinder(1.90, 0.74, V(22.68, 0, 7.75), V(1, 0, 0))
    thickened = original.fuse(boss).removeSplitter()
    assert valid_solid(thickened) and same_volume_region(thickened.cut(boss), original)
    # 覆盖 0–0.25 mm 向内按压的整段扫掠。圆台绕轴旋转时占位相同。
    sweep = Part.makeCylinder(1.90, 0.99, V(22.43, 0, 7.75), V(1, 0, 0))
    # 轴与冠帽一同移动，二者的相对距离取静止位置。
    clearance = min(boss.distToShape(stem)[0],
                    *(sweep.distToShape(s)[0] for s in stationary_parts))
    assert clearance > 0.1, clearance
    return thickened, {"added_outer_boss_diameter_mm": 3.80, "added_outer_height_mm": 0.74,
                       "swept_clearance_mm": round(clearance, 5)}


def add_handle(key, body, other_bodies, normal, point, narrow, width):
    diameter = 0.60 if key == "Stem" else 0.80
    center = V(0, 0, CONTACT_Z)
    rotation = App.Rotation(V(*normal), V(0, 0, -1))
    placement = App.Placement(center - rotation.multVec(V(*point)), rotation)
    upright = body.copy()
    upright.Placement = placement.multiply(upright.Placement)
    post = box(-HANDLE_SIDE / 2, -HANDLE_SIDE / 2, POST_Z - HANDLE_SIDE,
               HANDLE_SIDE, HANDLE_SIDE, HANDLE_SIDE)
    axis = rotation.multVec(V(*narrow)) if narrow else None
    rod = gate(center, axis, width, diameter, 0.56 if key in {"Sleeve", "Rotor"} else 1.0)
    assert valid_solid(rod) and rod.common(post).Volume > 0.02, key
    target, = (f for f in upright.Faces if f.optimalBoundingBox(False).ZLength < TOL
               and Part.Vertex(center).distToShape(f)[0] < TOL)
    patch = rod.common(target)
    other_face_gap = min(rod.distToShape(f)[0] for f in upright.Faces if not f.isSame(target))
    assert patch.Area > 0.08 and other_face_gap > 0.01, (key, patch.Area, other_face_gap)
    assert rod.common(upright).Volume > 0.008, key

    fit_patch = patch.copy()
    fit_patch.Placement = placement.inverse().multiply(fit_patch.Placement)
    fit_gap = min(fit_patch.distToShape(other)[0] for other in other_bodies)
    assert fit_gap > 0.05, (key, fit_gap)
    assert post.distToShape(upright)[0] >= 1.5 and upright.optimalBoundingBox(False).ZMin > CUT_Z + 0.05, key
    printable = post.fuse([rod, upright]).removeSplitter()
    assert valid_solid(printable) and upright.cut(printable).Volume < TOL, key
    upper = box(-20, -20, CUT_Z, 40, 40, 30)
    gate_above_cut = printable.common(upper).Volume - body.Volume

    restored = printable.copy()
    restored.Placement = placement.inverse().multiply(restored.Placement)
    return printable, restored, {
        "source_xyz_mm": point, "source_outward_normal": normal, "handle_square_mm": HANDLE_SIDE,
        "gate_diameter_mm": diameter, "gate_tip_width_mm": width,
        "source_to_other_part_mm": round(fit_gap, 5), "gate_to_other_face_mm": round(other_face_gap, 5),
        "patch_area_mm2": round(patch.Area, 5), "free_gate_length_mm": CONTACT_Z - POST_Z,
        "gate_above_cut_mm3": gate_above_cut,
    }


def verify_piece(mesh, report, body):
    # STL 平移至正坐标后，切平面也作同量 Z 平移。
    cut_z = CUT_Z - (POST_Z - HANDLE_SIDE)
    above_cut = sum(facet_volume_above_cut([V(*point) for point in facet.Points], V(0, 0, cut_z))
                    for facet in mesh.Facets)
    body_volume = above_cut - report["gate_above_cut_mm3"]
    error = abs(body_volume / body.Volume - 1) * 100
    assert error < 1.0, (body_volume, body.Volume, error)
    report.update(mesh_body_volume_mm3=round(body_volume, 6), cad_body_volume_mm3=round(body.Volume, 6),
                  body_volume_error_percent=round(error, 5))


def export_paper_guide(guide, path):
    def page(x, y):
        return 105 + x, 140 - y

    def line(a, b):
        return f"M {a[0]:.4f},{a[1]:.4f} L {b[0]:.4f},{b[1]:.4f}"

    top = guide.optimalBoundingBox(False).ZMax
    face, = (f for f in guide.Faces if f.BoundBox.ZLength < TOL
             and abs(f.CenterOfMass.z - top) < TOL)
    assert len(face.Wires) == 3
    contour = []
    for edge in face.Edges:
        a, *tail = [page(p.x, p.y) for p in edge.discretize(Deflection=0.005)]
        contour.append(f"M {a[0]:.4f},{a[1]:.4f} " + " ".join(f"L {x:.4f},{y:.4f}" for x, y in tail))
    marks = []
    for x, y in ((12.5, -21.45), (-17.5, 10.96)):
        u, v = page(x, y)
        marks.extend([line((u - 0.65, v), (u + 0.65, v)), line((u, v - 0.65), (u, v + 0.65))])
    outlines, hole_centers = " ".join(contour), " ".join(marks)
    path.write_text(f'''<svg xmlns="http://www.w3.org/2000/svg" width="210mm" height="297mm" viewBox="0 0 210 297">
  <title>WristFlow B-R2 托板裁片纸样 1:1</title>
  <g font-family="sans-serif" fill="black">
    <text x="105" y="108" font-size="4" text-anchor="middle">WristFlow B-R2 托板裁片纸样</text>
    <text x="105" y="115" font-size="3" text-anchor="middle">A4 · 实际大小／100% · 沿黑色实线裁切</text>
    <text x="84" y="126" font-size="2.8" text-anchor="end">耳 2 孔中心</text>
    <text x="125" y="167" font-size="2.8">耳 1 孔中心</text>
    <text x="123" y="140" font-size="2.8">心率开窗</text>
    <text x="84" y="155" font-size="2.8" text-anchor="end">充电位开窗</text>
    <text x="105" y="186" font-size="2.8" text-anchor="middle">10 mm 比例校验线</text>
  </g>
  <path id="cut-contours" fill="none" stroke="black" stroke-width="0.15" d="{outlines}"/>
  <path id="ear-hole-centers" fill="none" stroke="#333" stroke-width="0.15" d="{hole_centers}"/>
  <path fill="none" stroke="#555" stroke-width="0.11" stroke-dasharray="0.6 0.4"
        d="M 85,125 L 87.5,128.4 M 125,166 L 118,162 M 122,139.5 L 112,139.5
           M 85,154 L 101.5,154"/>
  <path id="scale-10mm" fill="none" stroke="black" stroke-width="0.18"
        d="M 100,181 L 110,181 M 100,179.8 L 100,182.2 M 110,179.8 L 110,182.2"/>
</svg>
''', encoding="utf-8")


def write_json(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def run(out):
    source = WORKSPACE / INPUT
    assert digest(source) == INPUT_HASH, "PR #283 打印输入哈希不匹配"
    doc = App.openDocument(str(source))
    originals = {obj.Name: obj.Shape for obj in doc.Objects}
    names = {obj.Name: obj.Label.split(" · ")[0] for obj in doc.Objects}
    App.closeDocument(doc.Name)
    assert len(originals) == 15 and all(valid_solid(shape) for shape in originals.values())

    parts = dict(originals, FoilGuide=thicken_guide(originals["FoilGuide"]))
    stationary = (s for key, s in originals.items() if key not in {"Cap", "Stem", *REFERENCES, "FoilGuide"})
    parts["Cap"], cap_note = thicken_cap(originals["Cap"], originals["Stem"], stationary)
    layout = {key: (normal, points[0], narrow, width) for key, normal, points, narrow, width in LAYOUT}
    layout.update(Retainer=((0, 0, 1), (15.61, 0, 9.80), (1, 0, 0), 0.46),
                  Sleeve=((1, 0, 0), (21.15, 1.114, 7.75), (0, 1, 0), 0.16),
                  Cap=((1, 0, 0), (23.42, 0, 7.75), None, None),
                  Rotor=((1, 0, 0), (19.48, 0.718, 7.75), (0, 1, 0), 0.24))
    printable, scan_shapes, handles = {}, dict(parts), {}
    for key, body in parts.items():
        if key in REFERENCES:
            continue
        if key == "Back":
            # 保留后盖装配几何，仅把报价姿态绕 X 改 1°。
            rotated = body.rotated(V(), V(1, 0, 0), 1)
            assert same_volume_region(body, rotated.rotated(V(), V(1, 0, 0), -1))
            printable[key] = rotated
        else:
            bounds = body.optimalBoundingBox(False)
            if min(bounds.XLength, bounds.YLength, bounds.ZLength) >= MIN_EDGE:
                printable[key] = body
                continue
            neighbors = (s for k, s in parts.items() if k not in {key, "Tray", "FoilGuide"})
            printable[key], scan_shapes[key], handles[key] = add_handle(key, body, neighbors, *layout[key])

    model = out / "WristFlow-B-R2-JLC9600-single.FCStd"
    doc = App.newDocument("SingleQuote")
    doc.Label = "WristFlow B-R2 · 9600 树脂单件报价"
    for key, shape in parts.items():
        obj = doc.addObject("Part::Feature", key)
        obj.Label, obj.Shape = names[key], shape
        obj.Visibility = False
    for key, shape in printable.items():
        obj = doc.addObject("Part::Feature", "Upload" + key)
        obj.Label, obj.Shape = names[key] + " · 报价", shape
        obj.Visibility = key == "Frame"
    doc.recompute()
    doc.saveAs(str(model))
    App.closeDocument(doc.Name)

    stl = out / "stl"
    stl.mkdir()
    ref_stl = out / "reference-stl"
    ref_stl.mkdir()
    doc = App.openDocument(str(model))
    meshes, ref_meshes = {}, {}
    for key, body in parts.items():
        name = names[key]
        saved = doc.getObject(key).Shape
        assert valid_solid(saved) and same_volume_region(saved, body), name
        if key in REFERENCES:
            _, ref_meshes[name] = export_mesh(saved, ref_stl / (name + ".stl"))
            continue
        shape = doc.getObject("Upload" + key).Shape
        assert valid_solid(shape) and same_volume_region(shape, printable[key]), name
        mesh, meshes[name] = export_mesh(shape, stl / (name + ".stl"))
        assert not (mesh.hasNonManifolds() or mesh.hasNonUniformOrientedFacets()
                    or mesh.hasSelfIntersections()), name
        assert min(meshes[name]["xyz_mm"]) >= MIN_EDGE, (name, meshes[name]["xyz_mm"])
        if key in handles:
            verify_piece(mesh, handles[key], body)
    App.closeDocument(doc.Name)

    # 扫描最终报价形状。逐件还原装配坐标后记录，便于在模型中定位。
    scans = {names[key]: scan(scan_shapes[key]) for key in printable}
    for key in REFERENCES:
        scans[names[key]] = scan(parts[key])
    scan_path = out / "wall-thickness.json"
    write_json(scan_path, {"coordinates": "原装配坐标，单位 mm", "quote": list(meshes), "samples": scans})
    paper = out / PAPER_NAME
    export_paper_guide(parts["FoilGuide"], paper)

    archive = out / ZIP_NAME
    assert len(meshes) <= 20
    with ZipFile(archive, "w", ZIP_DEFLATED) as zip_out:
        for name in meshes:
            filename = name + ".stl"
            zip_out.write(stl / filename, filename)
    with ZipFile(archive) as zip_in:
        assert zip_in.namelist() == [name + ".stl" for name in meshes] and zip_in.testzip() is None
        for name in meshes:
            assert zip_in.read(name + ".stl") == (stl / (name + ".stl")).read_bytes()
    assert digest(source) == INPUT_HASH
    write_json(out / "pack.json", {
        "input": INPUT, "input_sha256": INPUT_HASH, "freecad": App.Version()[:3],
        "fcstd_sha256": digest(model), "zip_sha256": digest(archive), "zip_stl": list(meshes),
        "wall_scan_sha256": digest(scan_path), "minimum_quote_edge_mm": MIN_EDGE,
        "paper_guide": {"file": paper.name, "sha256": digest(paper), "scale_check_mm": 10.0},
        "back_upload_rotation_x_deg": 1, "tray_cut_guide_thickness_mm": 2.70, "cap": cap_note,
        "handles": {names[key]: data for key, data in handles.items()},
        "stl": meshes, "reference_stl": ref_meshes,
    })
