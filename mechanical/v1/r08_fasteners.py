"""R08 后盖紧固对照 S04。沿用 S03 底座，六孔共用整盖。单位 mm，柱口朝 +Z。"""
import csv
import math
from pathlib import Path
import sys

import cadquery as cq

from fit_r07 import block, lid, rod, total, wall_post


height = lid - 4.0
row_y = 8.45
columns = (("A", -13, 1.78), ("B", 0, 2.25), ("C", 13, 2.95))
rows = ((1, row_y), (2, -row_y))
side_clearance = 0.10
insert_diameter = 2.30
nut_flats = 2.60
base_width, base_length = 39, 24


def alignment_notch():
    return rod(-base_width / 2, 3.5, -1, 1.50, 4)


def hex_prism(x, y, z, flats, depth):
    # 上下两条平边平行于长墙。对边距与对角径不可混用。
    diameter = 2 * flats / math.sqrt(3)
    return cq.Workplane("XY", origin=(x, y, z)).polygon(6, diameter).extrude(depth).val()


def build_base():
    base = block(0, 0, 0, base_width, base_length, 1.8)
    for row, y in rows:
        direction = 1 if row == 1 else -1
        base = base.fuse(block(0, direction * 11.1, 0, base_width, 1.8, height))
        for group, x, radius in columns:
            # 复用 R08 右上盖柱的靠墙方式，轴到外壁 3.55。
            post = wall_post(17.75, 0, radius, 0, height).translate((-17.75, 0, 0))
            post = post.rotate((0, 0, 0), (0, 0, 1), direction * 90)
            base = base.fuse(post.translate((x, y, 0)))
            if group == "A":
                base = base.cut(rod(x, y, height - 5.30, 0.60, 6))
            elif group == "B":
                # 胶装无头嵌件，螺钉尾部另留空腔。
                base = base.cut(rod(x, y, height - 5.30, 0.85, 6))
                seat_radius = insert_diameter / 2 + side_clearance
                base = base.cut(rod(x, y, height - 2.20, seat_radius, 3))
            else:
                # 从底部送入螺母。拧紧时螺母抵住柱口下的 1.20 厚肩面。
                slot_flats = nut_flats + 2 * side_clearance
                base = base.cut(hex_prism(x, y, -1, slot_flats, height - 1.20 + 1))
                base = base.cut(rod(x, y, height - 1.30, 0.85, 2))

    # 中央一、二、三点标出三列，侧边缺口标出第 1 排。
    for count, (_, x, _) in enumerate(columns, 1):
        for i in range(count):
            offset = (i - (count - 1) / 2) * 2.6
            base = base.cut(rod(x + offset, 0, 1.20, 0.80, 1))
    return base.cut(alignment_notch()).clean()


def build_cap():
    # 从柱轴生成六个独立头座。缺口对齐底座，测试时一次只锁一颗。
    cap = block(0, 0, 0, base_width, base_length, total - lid, 0.8)
    for _, y in rows:
        for _, x, _ in columns:
            cap = cap.cut(rod(x, y, -1, 0.85, 4))
            cap = cap.cut(rod(x, y, 15.52 - lid, 1.50, 2))
    return cap.cut(alignment_notch()).clean()


def export_part(part, path):
    if len(part.Solids()) != 1 or not part.isValid():
        raise ValueError(f"打印件无效或存在分离实体 {path}")
    if not part.exportStl(str(path), tolerance=0.006, angularTolerance=0.035, relative=False):
        raise OSError(f"STL 写入失败 {path}")


def write_log(path):
    # 0 是初装。后续数字是同一孔累计的完整拆下、复装次数。
    with path.open("x", encoding="utf-8-sig", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["孔号", "累计目标", "实际完成", "首次异常轮次", "材料与批次",
                         "实测孔槽及整盖平整度", "螺丝及金属件实测", "胶与固化条件", "工具与锁紧标准",
                         "滑牙或空转", "裂纹或白化", "松动或翘缝", "转动或拔出",
                         "结果", "照片与备注"])
        for target in (0, 10, 20, 30):
            for row, _ in rows:
                for group, _, _ in columns:
                    writer.writerow([f"{group}{row}", target] + [""] * 11 + ["未测", ""])


def main(output):
    output.mkdir(parents=True, exist_ok=False)
    base, cap = build_base(), build_cap()
    export_part(base, output / "01-base-x1.stl")
    export_part(cap, output / "02-lid-6holes-x1.stl")
    parts = [base, cap.translate((0, 0, height))]
    cq.exporters.export(cq.Compound.makeCompound(parts), str(output / "fit.step"))
    write_log(output / "cycles.csv")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("python -B mechanical/v1/r08_fasteners.py <新输出目录>")
    main(Path(sys.argv[1]))
