"""R08 无源试装件，沿用 R07 的正面原点和向后盖递增的深度，单位 mm。"""
from pathlib import Path
import sys

import cadquery as cq

import fit_r07 as previous
from fit_r07 import block, rod, lid, rail


speaker_x, speaker_y = 0.70, 16.45
motor_x, motor_y = -12.20, 15.85
speaker_seat = lid + 0.75
motor_seat = lid + 0.65
tape = 0.17
speaker_face = speaker_seat - tape - 4.97
guide_top = speaker_face - tape
guide_bottom = 7.65
channel_floor = 8.50
outlet_x = 1.65


def ramp_channel(track):
    """只延长两端导入段，中心弧面和锁止窗保持原尺寸。"""
    end = track.width / 2
    run = end - 1.40
    core = cq.Solid.extrudeLinear(track.profile(-run), [], (2 * run, 0, 0))
    ramp = cq.Solid.makeLoft([track.profile(run), track.profile(end + 0.10, 0.28)], True)
    return core.fuse(ramp, ramp.mirror('YZ')).clean()


def build_gauge():
    """三边独立从侧面滑入，沿背面的 1/2/3 点辨认槽宽。"""
    centre = 16.0
    shift = centre - rail.y
    gauge = rod(0, 0, 7.0, 11.6, 7.3)
    for index, width in enumerate((2.80, 2.85, 2.90)):
        track = previous.Rail(gap=width)
        blank = track.blank().fuse(block(0, 22.1, 7.0, 24, 4.2, 7.3))
        section = blank.cut(ramp_channel(track), track.window())
        for mark in range(index + 1):
            section = section.cut(rod((mark - index / 2) * 2.30, 22.65, 13.65, 0.60, 1.0))
        side = section.translate((0, shift, 0)).rotate((0, 0, 0), (0, 0, 1), 120 * index)
        gauge = gauge.fuse(side)
    return gauge.clean()


def build_frame():
    # 用原中框与表耳的毛坯形状只补回旧声孔，再开与独立导音件齐平的孔。
    shell = previous.slab(0, lid, previous.outer).cut(previous.slab(2.75, 14, previous.cavity))
    blank = shell.fuse(rail.blank())
    patch = blank.intersect(block(outlet_x, 25.5, 7.38, 4.0, 7.0, 1.55))
    frame = previous.build_frame().fuse(patch).clean()
    opening = block(outlet_x, 25.5, 8.45, 3.60, 7.0, 0.95)
    # 保留螺柱和孔轴。止挡远端沿柱内侧落座，增厚负 Y 侧导轨、底座与槽壁。
    ledge = block(16.55, 5.90, 3.00, 4.60, 3.30, 0.87, 0.15)
    anchor = block(18.10, 5.90, 3.85, 3.40, 3.30, 0.90, 0.15)
    guide = block(19.11, -4.56, 3.55, 1.22, 0.92, 2.70, 0.06)
    floor = block(19.26, -0.175, 2.78, 0.92, 8.01, 0.87, 0.08)
    wall = block(16.79, 0, 2.65, 0.64, 4.8, 0.90, 0.10)
    rim = block(19.25, 0, 2.65, 0.90, 4.80, 0.90, 0.10)
    upper = block(19.11, 4.21, 3.55, 1.22, 0.92, 6.05, 0.06)
    channel = ramp_channel(rail)
    frame = frame.cut(opening, channel, channel.mirror('XZ')).fuse(
        ledge, anchor, guide, floor, wall, rim, upper)
    # 已焊 SW1 随板从后盖面落位。柱塞前缘到 X18.85，避开后导轨中段。
    plunger_path = block(18.15, 0, 9.40, 2.0, 2.40, 1.10, 0.12)
    return frame.cut(plunger_path).clean()


def build_stop():
    # 跨过 SW1 正下方时保持原止挡高度，握持段向上表带延伸。
    stop = previous.build_stop().fuse(block(17.55, 2.95, 4.83, 0.90, 0.96, 1.40, 0.06))
    land = block(17.60, -0.15, 3.55, 2.10, 4.40, 1.30, 0.10)
    neck = block(16.15, 2.25, 3.55, 3.30, 1.80, 1.30, 0.14)
    end = block(15.10, 5.00, 3.87, 1.20, 5.80, 0.98, 0.14)
    return stop.fuse(land, neck, end).clean()


def build_cover():
    cover = previous.build_cover()
    # 浅沉台定位，双面胶只落在两端实面。背孔下方加深并贯通到长边。
    seat = block(speaker_x, speaker_y, lid - 0.1, 15.67, 11.0, 0.85, 0.83)
    vent = block(-2.45, speaker_y, lid - 0.1, 3.90, 11.60, 1.10, 0.36)
    # 长边网缝对应区域放宽，角部保留定位面。
    breathing = block(speaker_x, speaker_y, lid - 0.1, 9.8, 11.56, 0.85, 0.45)
    # 合并磁吸座沉头与喇叭台之间最表层的窄唇，不动磁吸通孔或挡肩深度。
    relief = block(9.19, 19.86, lid - 0.1, 2.06, 4.05, 0.20, 0.28)
    cover = cover.cut(seat.fuse(vent, breathing, relief))
    # 圆沉台沿用马达中心，朝电池端子侧敞开，不用盖筋压紧马达。
    pocket = rod(motor_x, motor_y, lid - 0.1, 5.25, 0.75)
    exit_slot = block(-13.4, 11.3, lid - 0.1, 2.75, 2.35, 0.75, 0.42)
    # 两沉台最接近处连通，消除夹在马达和喇叭间的薄刃。
    passage = block(-7.15, motor_y, lid - 0.1, 2.5, 6.6, 0.75, 0.26)
    return cover.cut(pocket.fuse(exit_slot, passage)).clean()


def build_guide():
    # 开口朝喇叭，槽底和侧墙为一件，免清理封闭细孔。+Y 端距中框 0.35。
    outer = block(2.40, 17.20, guide_bottom, 6.20, 10.30, guide_top - guide_bottom, 0.30)
    bore = block(2.30, 18.65, channel_floor, 4.20, 9.10, 2.0, 0.28)
    return outer.cut(bore).clean()


def speaker_tapes():
    for x in (-5.52, 6.45):
        yield block(x, speaker_y, speaker_seat - tape, 1.4, 7.0, tape)


def guide_tape():
    outside = block(2.40, 16.90, guide_top, 6.15, 9.0, tape)
    inside = block(2.30, 18.23, guide_top - 0.1, 4.30, 8.5, tape + 0.2)
    return outside.cut(inside)


def print_parts():
    yield '01-frame', build_frame()
    yield '02-cover', build_cover()
    yield '03-button', previous.build_button()
    yield '04-key-stop', build_stop()
    yield '05-sound-guide', build_guide()
    yield '06-rail-gauge', build_gauge()


def export(output):
    output.mkdir(parents=True, exist_ok=False)
    for name, shape in print_parts():
        previous.export_stl(shape, output / f'{name}.stl')
        print(name, round(shape.Volume(), 3))


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('python -B mechanical/v1/fit_r08.py <新输出目录>')
    export(Path(sys.argv[1]))
