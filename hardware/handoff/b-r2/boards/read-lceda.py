"""回读嘉立创 V2 EPRO，逐项与重开的 KiCad 起点板对照。"""

import argparse
from collections import Counter
import json
import math
from pathlib import Path
from zipfile import ZipFile

from generate import BOARDS, FIXED, digest, footprints, pcb, pose, xy


MIL = 0.0254
# 嘉立创文档源码将坐标序列化到 0.0001 mil。
TOLERANCE = 0.000002


def path_points(path):
    if len(path) < 7 or path[2] != "L":
        raise ValueError("归档轮廓包含本轮未用的路径类型")
    values = path[:2] + path[3:]
    vertices = [(x * MIL, -y * MIL) for x, y in zip(values[::2], values[1::2])]
    if vertices[0] != vertices[-1]:
        raise ValueError("归档轮廓未闭合")
    return vertices


def segments(vertices):
    return [tuple(v for point in sorted((a, b)) for v in point)
            for a, b in zip(vertices, vertices[1:])]


def matched_delta(expected, actual):
    if len(expected) != len(actual):
        raise ValueError(f"几何对象数不一致：预期 {len(expected)}，实际 {len(actual)}")
    pending = list(actual)
    maximum = 0.0
    for item in expected:
        deltas = [max(abs(a - b) for a, b in zip(item, other)) for other in pending]
        index = min(range(len(deltas)), key=deltas.__getitem__)
        if deltas[index] > TOLERANCE:
            raise ValueError(f"点位或尺寸超出序列化精度：{item} → {pending[index]}")
        maximum = max(maximum, deltas[index])
        pending.pop(index)
    return round(maximum, 12)


def read_outline(board, rows):
    source_lines, source_holes = [], []
    for edge in board.GetDrawings():
        if edge.GetLayer() != pcb.Edge_Cuts:
            continue
        if edge.GetShape() == pcb.SHAPE_T_CIRCLE:
            source_holes.append((*xy(edge.GetStart()), pcb.ToMM(edge.GetRadius())))
        elif edge.GetShape() == pcb.SHAPE_T_SEGMENT:
            source_lines.extend(segments([tuple(xy(edge.GetStart())), tuple(xy(edge.GetEnd()))]))
        else:
            raise ValueError("KiCad 边界图元类型不符")
    outline, = [r for r in rows if r[0] == "POLY" and r[4] == 11]
    if not outline[-1]:
        raise ValueError("外轮廓未锁定")
    vertices = path_points(outline[6])
    target_lines = segments(vertices)
    target_holes = []
    slot_count = 0
    for record in (r for r in rows if r[0] == "FILL" and r[4] == 12):
        if not record[-1]:
            raise ValueError("孔或内部槽未锁定")
        path, = record[7]
        if path[0] == "CIRCLE":
            _, x, y, radius = path
            target_holes.append((x * MIL, -y * MIL, radius * MIL))
        else:
            target_lines.extend(segments(path_points(path)))
            slot_count += 1
    xs, ys = zip(*vertices)
    return {
        "外形宽高_mm": [round(max(xs) - min(xs), 5), round(max(ys) - min(ys), 5)],
        "板框及槽线段数": len(target_lines),
        "板框及槽最大坐标差_mm": matched_delta(source_lines, target_lines),
        "圆孔数": len(target_holes),
        "圆孔中心与半径最大差_mm": matched_delta(source_holes, target_holes),
        "内部槽数": slot_count,
    }


def read_components(board, rows, name):
    refs = {r[3]: r[8] for r in rows if r[0] == "ATTR" and r[7] == "Designator"}
    components = [r for r in rows if r[0] == "COMPONENT"]
    by_ref = footprints(board)
    if Counter(refs[r[1]] for r in components) != Counter(by_ref.keys()):
        raise ValueError(f"{name} 封装位号不符")
    result = {}
    for r in components:
        ref = refs[r[1]]
        source = by_ref[ref]
        x, y, layer, angle = pose(source)
        _, _, _, target_layer, target_x, target_y, target_angle, _, lock = r
        dx, dy = target_x * MIL - x, -target_y * MIL - y
        da = (target_angle - angle + 180) % 360 - 180
        if max(abs(dx), abs(dy)) > TOLERANCE or not math.isclose(da, 0, abs_tol=1e-8):
            raise ValueError(f"{name} {ref} 坐标或角度偏差异常")
        if target_layer != {pcb.F_Cu: 1, pcb.B_Cu: 2}[layer] or bool(lock) != (ref in FIXED[name]):
            raise ValueError(f"{name} {ref} 层或锁定状态不符")
        pad_numbers = Counter(p.GetNumber() for p in source.Pads())
        if pad_numbers != Counter(p[2] for p in rows if p[0] == "PAD_NET" and p[1] == r[1]):
            raise ValueError(f"{name} {ref} 焊盘编号不符")
        result[ref] = {"X差_mm": round(dx, 12), "Y差_mm": round(dy, 12),
                       "角度差_deg": da, "嘉立创层": target_layer, "锁定": bool(lock)}
    return dict(sorted(result.items()))


def read_regions(board, rows):
    layer_ids = {pcb.F_Cu: 1, pcb.B_Cu: 2, pcb.In1_Cu: 15, pcb.In2_Cu: 16,
                 pcb.In3_Cu: 17, pcb.In4_Cu: 18}
    source, target = [], []
    counts = Counter()
    for zone in board.Zones():
        chain = zone.Outline().Outline(0)
        vertices = [tuple(xy(chain.CPoint(i))) for i in range(chain.PointCount())]
        prohibit = zone.GetDoNotAllowTracks()
        for layer in zone.GetLayerSet().Seq():
            source.extend((layer_ids[layer], int(prohibit), *s)
                          for s in segments(vertices + vertices[:1]))
    for r in (r for r in rows if r[0] == "REGION"):
        if not r[-1] or r[5] not in ([], [5, 7]):
            raise ValueError("嘉立创规则区锁定或禁止项异常")
        path, = r[6]
        target.extend((r[3], int(bool(r[5])), *s) for s in segments(path_points(path)))
        counts["禁止布线及覆铜" if r[5] else "标示限高"] += 1
    return {"区域图元数": dict(counts), "区域边界最大坐标差_mm": matched_delta(source, target)}


def verify(args):
    report = {}
    with ZipFile(args.archive) as archive:
        if archive.testzip() is not None:
            raise ValueError("归档校验失败")
        pcbs = json.loads(archive.read("project.json"))["pcbs"]
        if Counter(pcbs.values()) != Counter(BOARDS):
            raise ValueError("归档四板文档名称不符")
        for uuid, name in pcbs.items():
            board = pcb.LoadBoard(str(args.kicad / name / f"{name}.kicad_pcb"))
            rows = [json.loads(line) for line in archive.read(f"PCB/{uuid}.epcb").splitlines() if line]
            if any(r[0] in {"NET", "VIA", "LINE", "POUR"} or
                   (r[0] == "PAD_NET" and r[3]) or
                   (r[0] == "FILL" and r[4] != 12) for r in rows):
                raise ValueError(f"{name} 归档残留走线、过孔、铜区或有名网络")
            notes = [r[6] for r in rows if r[0] == "STRING"]
            expected_notes = [t.GetText() for t in board.GetDrawings() if isinstance(t, pcb.PCB_TEXT)]
            if Counter(notes) != Counter(expected_notes):
                raise ValueError(f"{name} 文档层文字不符")
            report[name] = {**read_outline(board, rows), **read_regions(board, rows),
                            "器件": read_components(board, rows, name), "文档层文字": notes}
    result = {"归档SHA256": digest(args.archive), "PCB": report}
    args.report.write_text(json.dumps(result, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", required=True, type=Path, help="嘉立创软件导出的 EPRO")
    parser.add_argument("--kicad", required=True, type=Path, help="四板 KiCad 起点文件父目录")
    parser.add_argument("--report", required=True, type=Path, help="回读结果 JSON 路径")
    verify(parser.parse_args())
