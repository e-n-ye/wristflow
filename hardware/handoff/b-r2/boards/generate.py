"""用 KiCad 10 的 Python 生成并重开验证 B-R2 四板布局起点。"""

import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
from zipfile import ZIP_DEFLATED, ZipFile

import pcbnew as pcb


MAIN = "WristFlow-B-R2"
CROWN = "WristFlow-B-Crown"
CONTACTS = "WristFlow-B-Crown-Contacts"
REAR = "WristFlow-B-Rear-FPC"
BOARDS = (MAIN, CROWN, CONTACTS, REAR)
HASHES = {
    MAIN: "37a970bf29a8f18cbb02fb26e0c9204a8e140ebacceb61e190a14b76d56916a0",
    CONTACTS: "fd621e6eda5b0d8d6fe40e57d7405370bcc3159a226957ef9859ea3f18841813",
}
FIXED = {
    MAIN: {
        "U1": "模组定位，天线朝整机−Y",
        "J201": "屏尾和配合座原位",
        "U9": "顶部进音口对正独立声道",
        "U16": "前向光感对正光窗",
        "J2": "后盖柔板插接",
        **{f"K{i}": "与水平触点板金面压合" for i in range(1, 5)},
    },
    CROWN: {
        "ENC1": "第二轮装配沿+Z上移2.64 mm，轴线Z 7.75 mm",
        **{f"JC{i}": "与水平触点板的直角焊接界面，沿用原装配坐标" for i in range(1, 5)},
    },
    CONTACTS: {
        **{f"JC{i}": "与立板的直角焊接界面" for i in range(11, 15)},
        **{f"P{i}": "与主板表冠弹片压合的金面" for i in range(1, 5)},
    },
    REAR: {
        "U301": "MAX30102对正后盖双光窗",
        "JF1": "与主板J2配合的10P尾指",
        "CH1": "12/01 后盖负 X 侧触点中心",
        "CH2": "12/01 后盖正 X 侧触点中心",
    },
}
SUGGESTED = {
    "J1": "出线沿+Y，插头上方名义净空1.18 mm",
    "MT1": "受电机引线和托架约束",
    "MT2": "受电机引线和托架约束",
    "U4": "屏侧候选位，包络高度1.45 mm",
    "U15": "屏侧候选位，包络高度1.45 mm",
    "U21": "屏侧候选位，包络高度1.45 mm",
    "D19": "屏侧候选位，包络高度1.35 mm",
    **{f"TP{i}": "受表带端探针和接触空间约束" for i in range(11, 16)},
}
REAR_SUGGESTED = {ref: "受喇叭位置和引线长度约束" for ref in ("SP1", "SP2")}
CHARGE_REFS = ("CH1", "CH2")
RULES = (
    "Module antenna /", "Battery projection /", "Clamp 1 /", "Clamp 2 /", "Clamp 3 /",
)
ORIGIN = (150, 110)
OLD_AXIS_Z = 5.11
AXIS_LIFT = 2.64


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def point(x, y):
    return pcb.VECTOR2I(pcb.FromMM(x), pcb.FromMM(y))


def xy(vector):
    return [pcb.ToMM(vector.x), pcb.ToMM(vector.y)]


def pose(fp):
    return [*xy(fp.GetPosition()), fp.GetLayer(), fp.GetOrientationDegrees()]


def pad_geometry(fp):
    return sorted(
        (p.GetNumber(), xy(p.GetPosition()), p.GetOrientationDegrees(), xy(p.GetSize()),
         xy(p.GetDrillSize()), p.GetShape(), list(p.GetLayerSet().Seq()))
        for p in fp.Pads()
    )


def edge_geometry(board):
    return sorted(
        (s.GetShape(), xy(s.GetStart()), xy(s.GetEnd()))
        for s in board.GetDrawings() if s.GetLayer() == pcb.Edge_Cuts
    )


def footprints(board):
    result = {f.GetReference(): f for f in board.GetFootprints()}
    if len(result) != len(board.GetFootprints()):
        raise ValueError("保存板存在重复位号")
    return result


def note(board, text, x, y):
    item = pcb.PCB_TEXT(board)
    item.SetLayer(pcb.Cmts_User)
    item.SetText(text)
    item.SetPosition(point(x, y))
    item.SetTextSize(point(0.85, 0.85))
    item.SetTextThickness(pcb.FromMM(0.12))
    item.SetLocked(True)
    board.Add(item)


def crown_outline(board, geometry):
    _, (y0, y1), (z0, z1) = geometry["daughter_x_y_z_span_mm"]
    x0, x1 = ORIGIN[0] + y0, ORIGIN[0] + y1
    top, bottom = (ORIGIN[1] + OLD_AXIS_Z - z for z in (z1, z0))
    holes = []
    for edge in list(board.GetDrawings()):
        if edge.GetLayer() != pcb.Edge_Cuts:
            continue
        if edge.GetShape() == pcb.SHAPE_T_CIRCLE:
            holes.append(edge)
            edge.Move(point(0, -AXIS_LIFT))
        else:
            board.Delete(edge)
    if len(holes) != 2 or any(h.GetRadius() != pcb.FromMM(0.30) for h in holes):
        raise ValueError("表冠立板源定位孔数量或直径异常")
    corners = [(x0, top), (x1, top), (x1, bottom), (x0, bottom)]
    for start, end in zip(corners, corners[1:] + corners[:1]):
        edge = pcb.PCB_SHAPE(board)
        edge.SetShape(pcb.SHAPE_T_SEGMENT)
        edge.SetLayer(pcb.Edge_Cuts)
        edge.SetStart(point(*start))
        edge.SetEnd(point(*end))
        edge.SetWidth(pcb.FromMM(0.05))
        board.Add(edge)


def charge_positions(geometry):
    charge = geometry["charge"]
    pitch = charge["pitch_mm"]
    y = charge["contact_center_y_mm"]
    if (pitch, y, charge["contact_diameter_mm"], charge["groove_mm"]) != (
        3.25, -15.0, 2.0, [6.0, 3.0, 0.25]
    ):
        raise ValueError("后盖几何与 12/01 已确认的充电接口不符")
    # 贴背充电尾端沿 X 对称内移，Y 保持在平直段的原装配基准。
    return dict(zip(CHARGE_REFS, [(ORIGIN[0] - pitch / 2, ORIGIN[1] - y),
                                 (ORIGIN[0] + pitch / 2, ORIGIN[1] - y)]))


def suggestions(name):
    return {MAIN: SUGGESTED, REAR: REAR_SUGGESTED}.get(name, {})


def clean_board(board, name, geometry, charge_xy):
    fixed = FIXED[name]
    suggested = suggestions(name)
    by_ref = footprints(board)
    expected = fixed | suggested
    if not expected.keys() <= by_ref.keys() or (name == CONTACTS and expected.keys() != by_ref.keys()):
        raise ValueError(f"{name} 源位号与分类表不符")
    original = {ref: pose(by_ref[ref]) for ref in expected}
    original_edges = edge_geometry(board)
    for group in list(board.Groups()):
        group.RemoveAll()
        board.Delete(group)
    for track in list(board.GetTracks()):
        board.Delete(track)
    for zone in list(board.Zones()):
        if name == MAIN and zone.GetIsRuleArea() and zone.GetZoneName().startswith(RULES):
            zone.SetLocked(True)
            continue
        board.Delete(zone)
    for item in list(board.GetDrawings()):
        if name == MAIN and item.GetLayer() == pcb.Dwgs_User:
            item.SetLocked(True)
        elif item.GetLayer() != pcb.Edge_Cuts:
            board.Delete(item)
    for ref, fp in by_ref.items():
        if ref not in expected:
            board.Delete(fp)
            continue
        fp.SetLocked(ref in fixed)
        fp.SetPath(pcb.KIID_PATH())
        for pad in fp.Pads():
            pad.SetNetCode(0)
            pad.SetPinFunction("")
            pad.SetPinType("")

    board.RemoveUnusedNets(None)
    if name == CROWN:
        crown_outline(board, geometry)
        by_ref["ENC1"].Move(point(0, -AXIS_LIFT))
        note(board, "新外形 7.54 × 6.255 mm；定位孔 Ø0.60 mm", 150, 103)
        note(board, "JC1–JC4 到板边 0.075 mm；S1/S2 到定位孔边 0.2385 mm，交工程师处理", 150, 114)
    if name == MAIN:
        note(board, "建议位置：可小范围移动，受结构限制", 150, 84)
        note(board, "J1、MT1/MT2、U4/U15/U21/D19、TP11–TP15", 150, 85.5)
        note(board, "背面电芯投影限高 0.96 mm（1.66 减 0.70）；含 J201 插合", 150, 120)
        note(board, "屏侧模组区名义高度 3.10 mm 至罩顶；天线朝 −Y", 150, 133)
        note(board, "U9 顶部进音，对正独立声道", 165.5, 94.5)
    if name == CONTACTS:
        note(board, "水平触点板整体固定；底面金面对正 K1–K4", 150, 103.5)
    if name == REAR:
        for ref, source_x in zip(CHARGE_REFS, (148.25, 151.75)):
            fp = by_ref[ref]
            pads = list(fp.Pads())
            if (original[ref][:2] != [source_x, 125.0] or len(pads) != 1
                    or xy(pads[0].GetPosition()) != original[ref][:2]):
                raise ValueError(f"{ref} 源焊盘与贴背尾端的装配基准不符")
            fp.SetPosition(point(*charge_xy[ref]))
        note(board, "候选外形（展开）；U301 对正双光窗，JF1 配合主板 J2", 150, 130)
        note(board, "CH1/CH2 固定（按 12/01 后盖触点），针距 3.25 mm", 150, 131.5)
        note(board, "端子形式与触点装配方式由工程师设计；防呆磁铁位置待线头极性实测后确定", 150, 133)
        note(board, "SP1/SP2 建议位置，受喇叭位置和引线长度约束", 150, 134.5)

    for item in board.GetDrawings():
        if item.GetLayer() == pcb.Edge_Cuts:
            item.SetLocked(True)
    if name != CROWN and edge_geometry(board) != original_edges:
        raise ValueError(f"{name} 原板框或孔已改变")
    return original


def readback(path, before, original, name, charge_xy):
    after = pcb.LoadBoard(str(path))
    by_ref = footprints(after)
    before_refs = footprints(before)
    if by_ref.keys() != original.keys() or edge_geometry(after) != edge_geometry(before):
        raise ValueError(f"{name} 位号、板框或孔重开不一致")
    outline = pcb.SHAPE_POLY_SET()
    if not after.GetBoardPolygonOutlines(outline, False) or outline.OutlineCount() != 1:
        raise ValueError(f"{name} 板框无法闭合")
    if (after.GetTracks() or after.GetNetCount() > 1
            or any(not z.GetIsRuleArea() for z in after.Zones())):
        raise ValueError(f"{name} 残留走线、过孔、网络或铜皮")
    if name == MAIN and len(after.Zones()) != len(RULES):
        raise ValueError("主板机械规则区数量异常")
    for ref, fp in by_ref.items():
        expected = original[ref].copy()
        if name == CROWN and ref == "ENC1":
            expected[1] -= AXIS_LIFT
        if name == REAR and ref in charge_xy:
            expected[:2] = charge_xy[ref]
        if max(abs(a - b) for a, b in zip(pose(fp), expected)) > 1e-9:
            raise ValueError(f"{name} {ref} 坐标、面别或角度异常")
        if (fp.IsLocked() != (ref in FIXED[name])
                or pad_geometry(fp) != pad_geometry(before_refs[ref])
                or any(p.GetNetCode() != 0 for p in fp.Pads())):
            raise ValueError(f"{name} {ref} 锁定、焊盘或网络重开异常")
    return after


def coordinate_rows(board, name):
    for ref, fp in sorted(footprints(board).items()):
        x, y, layer, angle = pose(fp)
        fixed = ref in FIXED[name]
        layer = {pcb.F_Cu: "F.Cu", pcb.B_Cu: "B.Cu"}[layer]
        yield row(name, ref, fixed, x, y, layer, angle,
                  FIXED[name][ref] if fixed else suggestions(name)[ref])
    circles = sorted(
        (xy(s.GetStart()), pcb.ToMM(s.GetRadius()) * 2)
        for s in board.GetDrawings()
        if s.GetLayer() == pcb.Edge_Cuts and s.GetShape() == pcb.SHAPE_T_CIRCLE
    )
    for index, ((x, y), diameter) in enumerate(circles, 1):
        reason = "机械定位孔" if name == CROWN else "压紧螺钉孔"
        yield row(name, f"孔{index}", True, x, y, "Edge.Cuts", "",
                  f"{reason}，直径 {diameter:.3f} mm")
    if name == MAIN:
        outline = pcb.SHAPE_POLY_SET()
        board.GetBoardPolygonOutlines(outline, False)
        for index in range(outline.HoleCount(0)):
            bounds = outline.Hole(0, index).BBox()
            width, height = xy(bounds.GetSize())
            if width > 5:
                x, y = xy(bounds.Centre())
                yield row(name, "屏尾槽", True, x, y, "Edge.Cuts", "",
                          f"穿板屏尾窗口，外接尺寸 {width:g} × {height:g} mm")


def row(name, ref, fixed, x, y, layer, angle, reason):
    # 立板的板面对应整机 Y/Z，柔板坐标是在展平状态下的基准。
    a, b = x - ORIGIN[0], ORIGIN[1] - y
    if name == CROWN:
        assembly = ("16.4500", f"{a:.4f}", f"{b + OLD_AXIS_Z:.4f}")
    else:
        assembly = (f"{a:.4f}", f"{b:.4f}", "")
    category = "固定" if fixed else "建议位置"
    if name == REAR and ref in CHARGE_REFS:
        category = "固定（按 12/01 后盖触点）"
    return (ref, category, *assembly, f"{x:.4f}", f"{y:.4f}",
            layer, angle, reason)


def generate(args):
    paths = {name: args.source / name / f"{name}.kicad_pcb" for name in BOARDS}
    hashes = {name: digest(path) for name, path in paths.items()}
    for name, expected in HASHES.items():
        if hashes[name] != expected:
            raise ValueError(f"{name} SHA-256 不匹配：{hashes[name]}")
    geometry = json.loads(args.geometry.read_text(encoding="utf-8"))
    if geometry["daughter_x_y_z_span_mm"] != [[15.91, 16.45], [-3.77, 3.77], [3.98, 10.235]]:
        raise ValueError("输入几何不是确认的第二轮外形")
    charge_xy = charge_positions(json.loads(args.rear_geometry.read_text(encoding="utf-8")))
    args.out.mkdir(parents=True)
    report = {}
    for name, source in paths.items():
        board = pcb.LoadBoard(str(source))
        original = clean_board(board, name, geometry, charge_xy)
        folder = args.out / name
        folder.mkdir()
        path = folder / source.name
        if not pcb.SaveBoard(str(path), board):
            raise OSError(f"保存失败：{path}")
        path.with_suffix(".kicad_pro").write_text("{}\n", encoding="utf-8")
        after = readback(path, board, original, name, charge_xy)
        with (args.out / f"{name}.csv").open("w", encoding="utf-8", newline="") as stream:
            writer = csv.writer(stream, lineterminator="\n")
            writer.writerow(("位号", "分类", "装配X_mm", "装配Y_mm", "装配Z_mm",
                             "KiCad_X_mm", "KiCad_Y_mm", "层", "KiCad角度_deg", "依据"))
            writer.writerows(coordinate_rows(after, name))
        subprocess.run(
            [str(args.cli), "pcb", "export", "dxf", "-l", "Edge.Cuts", "--mode-single",
             "--use-drill-origin", "--output-units", "mm", "--drill-shape-opt", "0",
             "-o", str(args.out / f"{name}.dxf"), str(path)], check=True,
        )
        report[name] = {
            "源板SHA256": hashes[name], "生成板SHA256": digest(path),
            "板框及孔图元数": len(edge_geometry(after)), "规则区数": len(after.Zones()),
            "KiCad原件位置与重开位置": {
                ref: {"源": original[ref], "重开": pose(fp), "锁定": fp.IsLocked()}
                for ref, fp in sorted(footprints(after).items())
            },
        }
    (args.out / "KiCad回读.json").write_text(
        json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8",
    )
    with ZipFile(args.out / "WristFlow-B-R2-起点-KiCad.zip", "x", ZIP_DEFLATED) as archive:
        for name in BOARDS:
            for extension in ("kicad_pcb", "kicad_pro"):
                path = args.out / name / f"{name}.{extension}"
                archive.write(path, path.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True, help="四板源工程的父目录")
    parser.add_argument("--geometry", type=Path, required=True, help="第二轮表冠机械回读 JSON")
    parser.add_argument("--rear-geometry", type=Path, required=True, help="12/01 双磁铁后盖机械回读 JSON")
    parser.add_argument("--cli", type=Path, required=True, help="KiCad 10 的 kicad-cli.exe")
    parser.add_argument("--out", type=Path, required=True, help="尚不存在的本机输出目录")
    generate(parser.parse_args())
