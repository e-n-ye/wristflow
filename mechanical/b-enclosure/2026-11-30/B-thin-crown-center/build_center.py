"""从保存的减薄装配生成表冠居中研究模型。所有长度单位为 mm。"""

import hashlib
import json
import math
import os
import sys
from workspace import SOURCE

sys.path[:0] = [
    str(SOURCE / "2026-11-25/B-thin-assembly"),
    str(SOURCE / "2026-11-30/B-thin-service"),
]

from model import Dimensions, GROUPS, bom_rows, join
from open_check import THIN, run as check_open
from review_revision import App, Part, block, hit, shifted
from center_fit import shaft
from thin_checks import verify
from crown_checks import compare, verify_crown
from section_view import draw

INPUT_SHA256 = "cb054a27f965303eed06da9c6d1f22d86142cf567e5a215baed790df08ebf4bf"
MOVED = (
    "Crown", "CrownShaft", "GuideSleeve", "EncoderBody", "EncoderRotor",
    "EncoderPins", "EncoderPads", "SwitchFollower",
)
NAME = "WristFlow-B-R2-thin-crown-center"


def axis(shapes):
    cap = shapes["Crown"].BoundBox
    return (cap.ZMin + cap.ZMax) / 2


def rebuild(stock, old_z, lift):
    # 重用减薄保存模型的实际开槽尺寸。外侧沉孔在减薄前已由 X=20.55 外壁截短。
    cavity = block(16.8, -2.52, old_z - 2.27, 2.95, 5.04, 4.17)
    bore = (
        shaft(19.75, 0.74, 1.18, z=old_z),
        shaft(20.49, 0.05, 1.29, z=old_z),
        shaft(20.54, 0.01, 1.55, z=old_z),
    )
    # 板边导轨、压片窝与螺钉孔留在原处。仅补回旧编码器槽和旧轴的贯通开口。
    refill = join([cavity, *bore])
    # 立板背面的间隔槽仍供定位柱和焊盘使用。此延伸只进入立板外侧，
    # 保留 X=16.45 的承压面，在 Y=±3.28 外侧保留原导轨。
    terminal_relief = block(16.45, -3.28, old_z - 3.49, 0.35, 6.56, 5.57)
    # 推件全行程在壳体槽内。方榫旋转及其按压空间由同一编码器槽覆盖。
    new_void = join([shifted(s, lift) for s in (cavity, *bore, terminal_relief)])
    return stock.fuse(refill).cut(new_void).removeSplitter()


def relocate_peg_holes(board, old_z, lift):
    holes = [shaft(15.91, 0.54, 0.30, y, old_z - 1.37) for y in (-1.5, 1.5)]
    return board.fuse(Part.makeCompound(holes)).cut(
        Part.makeCompound([shifted(h, lift) for h in holes])
    ).removeSplitter()


def read_shapes(doc, groups):
    return {o.Name: o.Shape.copy() for g in groups for o in doc.getObject(g).Group}


def run(out):
    digest = hashlib.sha256(THIN.read_bytes()).hexdigest()
    if digest != INPUT_SHA256:
        raise ValueError(f"减薄装配输入哈希不匹配：{digest}")
    groups = GROUPS + ["Candidates", "References"]
    doc = App.openDocument(str(THIN))
    try:
        before = read_shapes(doc, groups)
        old_z = axis(before)
        middle = (before["Frame"].optimalBoundingBox(False).ZMax
                  + before["Back"].optimalBoundingBox(False).ZMin) / 2
        lift = float(os.getenv("WRISTFLOW_B_CROWN_LIFT_MM", str(round(middle, 2) - old_z)))
        if not math.isfinite(lift) or lift <= 0:
            raise ValueError("表冠上移量应为有限正数")
        for key in MOVED:
            doc.getObject(key).Shape = shifted(before[key], lift)
        doc.Frame.Shape = rebuild(before["Frame"], old_z, lift)
        doc.Daughter.Shape = relocate_peg_holes(before["Daughter"], old_z, lift)
        doc.Frame.Label = "薄型中框 · 居中表冠与原压片螺位"
        doc.Daughter.Label = "表冠立板 · 居中样件定位孔"
        doc.Label = "WristFlow B · R2 减薄装配 · 表冠居中"
        doc.recompute()
        model = out / (NAME + ".FCStd")
        doc.saveAs(str(model))
    finally:
        App.closeDocument(doc.Name)

    doc = App.openDocument(str(model))
    try:
        after = read_shapes(doc, groups)
        installed = {o.Name: after[o.Name] for g in groups if g != "References"
                     for o in doc.getObject(g).Group}
        crown = verify_crown(before, installed, old_z, lift, MOVED)
        report = verify(after, Dimensions.read(), bom_rows(), crown_lift=lift)
        report.update(
            input_sha256=digest,
            fcstd_sha256=hashlib.sha256(model.read_bytes()).hexdigest(),
            freecad=App.Version()[:3],
            lift_mm=round(lift, 5),
            body_midline_z_mm=round(middle, 5),
            before=compare(before),
            after=compare(after),
            crown_checks=crown,
        )
        import Import

        step = out / (NAME + ".step")
        Import.export([doc.getObject(n) for n in installed], str(step))
        exchange = Part.read(str(step))
        volume = sum(s.Volume for s in installed.values())
        report["step_solids"] = len(exchange.Solids)
        report["step_volume_error_ppm"] = round(abs(exchange.Volume - volume) / volume * 1e6, 3)
        assert len(exchange.Solids) == sum(len(s.Solids) for s in installed.values())
        assert abs(exchange.BoundBox.ZLength - report["total_mm"]) < 0.001
        assert report["step_volume_error_ppm"] < 10
        draw(before, after, report, out)
    finally:
        App.closeDocument(doc.Name)
    service_dir = out / "service"
    service_dir.mkdir()
    report["service"] = check_open(service_dir, assembly=model)
    (out / "geometry.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
