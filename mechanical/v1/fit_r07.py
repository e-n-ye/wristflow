"""R07 局部审查候选；R06 外形、带槽及板框保持。禁止直接送打/投板。单位 mm。"""
from dataclasses import dataclass
import math
from pathlib import Path
import sys

import cadquery as cq


def block(x, y, z, width, length, height, radius=0):
    """XY 以中心定位，Z 以起始面定位。"""
    solid = cq.Workplane("XY").box(width, length, height)
    if radius:
        solid = solid.edges("|Z").fillet(radius)
    return solid.val().translate((x, y, z + height / 2))


def rod(x, y, z, radius, length, axis=(0, 0, 1)):
    return cq.Solid.makeCylinder(radius, length, (x, y, z), axis)


def slot(length, width, z, depth):
    return cq.Workplane("XY", origin=(0, 0, z)).slot2D(length, width).extrude(depth).val()


@dataclass(frozen=True)
class Rail:
    gap: float = 2.80
    radius: float = 1.62

    y = 26.25
    z = 11.86
    angle = 19.5
    width = 30.60
    end = 28.25
    rear = 16.05
    lid_y = 24.00
    rear_start = lid_y + 0.20
    window_width = 6.00
    exit_u = 1.65
    front = 6.00
    seat = 14.30

    def yz(self, u, v):
        """u 沿出带方向，v 沿细颈法线向腕侧。"""
        angle = math.radians(self.angle)
        return (self.y + u * math.cos(angle) - v * math.sin(angle),
                self.z + u * math.sin(angle) + v * math.cos(angle))

    def profile(self, x, extra=0):
        # 圆弧与直喉之间用相切圆角。喉宽沿斜面法线量取。
        radius = self.radius + extra
        half = self.gap / 2 + extra
        fillet = 0.20
        v = half + fillet
        u = math.sqrt((radius + fillet) ** 2 - v ** 2)
        a = math.atan2(v, u)
        mid = (math.pi / 2 + a) / 2

        def side(sign):
            tangent = self.yz(radius * math.cos(a), sign * radius * math.sin(a))
            turn = self.yz(u - fillet * math.cos(mid), sign * (v - fillet * math.sin(mid)))
            return tangent, turn, self.yz(u, sign * half)

        top, top_mid, top_land = side(-1)
        bottom, bottom_mid, bottom_land = side(1)
        return (cq.Workplane("YZ", origin=(x, 0, 0))
                .moveTo(*self.yz(6, -half - 0.7))
                .lineTo(*self.yz(1.25, -half))
                .lineTo(*top_land)
                .threePointArc(top_mid, top)
                .threePointArc(self.yz(-radius, 0), bottom)
                .threePointArc(bottom_mid, bottom_land)
                .lineTo(*self.yz(1.25, half))
                .lineTo(*self.yz(6, half + 0.7))
                .close().val())

    def channel(self):
        # 两侧入口各 0.50 长的小导角。中段用直拉伸保证圆柱面。
        end = self.width / 2
        run = end - 0.50
        core = cq.Solid.extrudeLinear(self.profile(-run), [], (2 * run, 0, 0))
        entry = cq.Solid.makeLoft([self.profile(run), self.profile(end + 0.10, 0.18)], True)
        return core.fuse(entry, entry.mirror("YZ")).clean()

    def blank(self):
        # 包住内腔外壁并与中框重合，避开后盖的整个装拆区域。
        root = block(0, (20 + self.end) / 2, self.front,
                     self.width, self.end - 20, self.rear - self.front, 0.90)
        root = cq.Workplane(obj=root).edges("not |Z").fillet(0.40).val()
        cavity = block(0, 0, 0, 39.0, 45.4, 20, 10.76)
        lid_space = block(0, 0, self.seat, 50, self.rear_start * 2, 5)
        # 腕侧外壁随出带方向退让。为回折织带留空，不把硬接头总深当细颈直段。
        relief = (cq.Workplane("YZ", origin=(-20, 0, 0))
                  .polyline([self.yz(u, v) for u, v in
                             [(self.exit_u, 0), (8, 0), (8, 8), (self.exit_u, 8)]])
                  .close().extrude(40).val())
        root = root.cut(cavity).cut(lid_space).cut(relief).clean()
        rear_edge = cq.selectors.NearestToPointSelector((0, self.y + 0.25, self.rear))
        return cq.Workplane(obj=root).edges(rear_edge).fillet(0.35).val()

    def window(self):
        # 背面开口直通出带面，避免在后盖边缘留孤立的薄唇。
        opening = block(0, self.rear_start + 3.0, self.z - 0.1,
                        self.window_width, 6, 6)
        # 在槽底过渡。侧壁贯通到盖边，避免平面圆角同后盖台阶相切形成薄尖。
        return cq.Workplane(obj=opening).edges("<Z").fillet(0.30).val()

    def sound(self):
        return block(1.65, 26, 7.56, 3.60, 8, 1.17)

    def integrate(self, original):
        root = self.blank()
        frame = original.fuse(root, root.mirror("XZ"))
        for cut in (self.channel(), self.window()):
            frame = frame.cut(cut, cut.mirror("XZ"))
        return frame.cut(self.sound()).clean()


@dataclass(frozen=True)
class Dock:
    recess: float = 0.10

    lid = 14.30
    rear = 16.30
    face_length = 13.16
    flange_length = 15.19
    body_width = 3.99
    body_depth = 4.05
    shoulder_depth = 1.90
    flange_depth = 0.98
    pin_length = 1.21

    @property
    def shoulder(self):
        return self.lid + self.recess

    @property
    def face(self):
        return self.shoulder + self.shoulder_depth

    @property
    def back(self):
        return self.face - self.body_depth

    def cutout(self):
        opening = slot(13.60, 4.40, self.lid - 0.1, 2.2)
        if self.recess:
            counterbore = slot(15.55, 4.40, self.lid - 0.1, self.recess + 0.1)
            opening = opening.fuse(counterbore)
        return opening.clean()

    def body(self):
        barrel = slot(self.face_length, self.body_width, self.back, self.body_depth)
        flange = slot(self.flange_length, self.body_width, self.shoulder - self.flange_depth,
                      self.flange_depth)
        return barrel.fuse(flange).clean()


rail = Rail()
receiver = Dock()
outer = (42.60, 49.00, 12.56)
cavity = (39.00, 45.40, 10.76)
front = 6.53
lid = receiver.lid
total = receiver.rear
fixings = [(-17.75, 4.55), (17.75, 5.70), (-17.55, -15.40), (17.55, -15.40)]
posts = [(-17.32, -7), (17.32, -7), (-17.46, 8.82), (17.32, 10.1)]
dock_x, dock_y, dock_angle = 14.14, 15.33, -57
key_lift = 0.0


def dock(shape):
    return shape.rotate((0, 0, 0), (0, 0, 1), dock_angle).translate((dock_x, dock_y, 0))


def slab(z, height, dims):
    width, length, radius = dims
    return block(0, 0, z, width, length, height, radius)


def wall_post(x, y, radius, z, height):
    """柱体整个高度接到侧壁，避免细臂悬空。"""
    edge = math.copysign(19.95 if abs(y) < 12 else 19.15, x)
    web = block((x + edge) / 2, y, z, abs(edge - x), 2 * radius, height)
    return rod(x, y, z, radius, height).fuse(web)


def tool_relief(sign, x, y, depth):
    # 沿上方两处内圆角的法线，只放宽线端退出位置。
    cx, cy = sign * 8.74, 11.94
    angle = math.atan2(y - cy, x - cx)
    offset = 10.76 + depth - 5
    cutter = rod(cx + offset * math.cos(angle), cy + offset * math.sin(angle), 7.05, 5, 8)
    return cq.Workplane(obj=cutter).edges('<Z').fillet(0.22).val()


def build_button():
    # 键面、内挡肩和伸到主板屏侧的定位脚连成一件。无胶缝、无可剪柄。
    shoulder = block(19.70, -0.175, 3.85, 1.00, 7.45, 5.45, 0.15)
    face = block(21.10, 0, 4.55, 2.90, 5.20, 2.60, 0.50)
    foot = block(18.45, -3.275, 3.95, 2.50, 1.25, 2.28, 0.18)
    return shoulder.fuse(face, foot).clean()


def build_stop():
    # 加载位置；止挡 x=18.65 不变，板只防抬起，不承担 X 按压力。
    load = block(17.90, 0, 3.55, 1.50, 4.20, 1.30, .12)
    tongue = block(17.825, 0, 2.75, .95, 2.70, .82, .06)
    bridge = block(17.575, 2.425, 3.55, .85, 1.85, 1.30, .08)
    tab = block(17.55, 2.95, 4.83, .90, .80, 1.40, .06)
    return load.fuse(tongue, bridge, tab).clean()


def build_frame():
    frame = slab(0, lid, outer).cut(slab(-0.50, 2.25, (35.68, 42.02, 9.10)))
    frame = frame.cut(slab(1.70, 1.15, (33.34, 39.68, 7.93))).cut(slab(2.75, 14, cavity))
    frame = frame.cut(block(-16.36, -2.45, 2.55, 2.64, 22.5, 0.60, 0.26))
    for x, y in fixings:
        frame = frame.fuse(wall_post(x, y, 1.78, 4.0, lid - 4.0))
        frame = frame.cut(rod(x, y, 9.0, 0.60, 6))
    for x, y in posts:
        frame = frame.fuse(wall_post(x, y, 1.6, 4.0, front - 4.0))
        frame = frame.fuse(wall_post(x, y, 1.88, 3.92, 1.10))
        frame = frame.cut(rod(x, y, 5.0, 0.565, 2))
    # 装配通道与工作导向分离：键帽先沿 X 直接插入，止挡块后装。
    frame = frame.cut(block(20.3, 0, 4.35, 4, 5.60, 3.00, 0.30))
    frame = frame.cut(block(19.3, -0.175, 3.65, 1.8, 7.85, 5.85))
    # 底座低于键肩/短脚，据实物复核底肉及承力。负 X 槽面为加载基准。
    frame = frame.fuse(block(17.95, 0, 2.65, 2.60, 4.80, .90, .18))
    frame = frame.cut(block(17.975, 0, 2.75, 1.25, 3.00, .82))
    # 内侧工作导向，负 Y 导向在板屏侧截止，避开 PCB 插入路径。
    frame = frame.fuse(block(19.26, -.175, 3.05, .92, 8.01, .60, .08))
    frame = frame.fuse(block(19.26, -.135, 9.50, .92, 7.93, .80, .08))
    frame = frame.fuse(block(19.11, 4.05, 3.55, 1.22, .60, 6.05, .06))
    frame = frame.fuse(block(19.11, -4.40, 3.55, 1.22, .60, 2.70, .06))
    frame = frame.cut(block(1.65, 23.65, 7.56, 3.6, 3.1, 1.17, 0.25))
    frame = rail.integrate(frame.clean())
    return frame.cut(tool_relief(-1, -17.17, 18.73, 0.20),
                     tool_relief(1, 14.75, 21.155, 0.30)).clean()


def build_cover():
    cover = slab(lid, total - lid, outer).intersect(block(0, 0, lid - 1, 50, 2 * rail.lid_y, 4))
    cover = cq.Workplane(obj=cover).edges('|Z').fillet(1.20).val()
    for x, y in fixings:
        cover = cover.cut(rod(x, y, 14.2, 0.85, 2.5)).cut(rod(x, y, 15.52, 1.50, 1))
    # 母座由内向外落在两端挡肩上。干装用手托住，永久防退另验。
    cover = cover.cut(dock(receiver.cutout()))
    cover = cover.fuse(block(16.38, -2.0, 12.5, 1.3, 6.5, 1.8, 0.45))
    for x, y, width, length in [(-16.38, -2, 1.3, 6.5), (0, -20.55, 8, 1.3), (-18.05, 14.2, 1.2, 2.6)]:
        cover = cover.fuse(block(x, y, 13.0, width, length, 1.3, 0.4))
    # J1 开放式松导向：盖内侧 3.2 × 2.4 区，筋之间 1.6，未以实际线径冻结。
    # 单独挡筋朝左上盖柱，保留开盖自然脱出；单件盖与基线装配面不变。
    for x,y,w,h in [(-18.65,9.70,.80,2.40),(-16.25,9.70,.80,2.40),(-17.45,7.30,3.20,.80)]:
        r=block(x,y,13.10,w,h,1.25,.15)
        try:
            r=cq.Workplane(obj=r).edges('<Z').fillet(.08).val()
        except ValueError:
            # 独立审查候选；若小圆角做不出则明确标记不能送打。
            raise
        cover=cover.fuse(r)
    return cover.clean()


def print_parts():
    yield '01-frame', build_frame()
    yield '02-cover', build_cover()
    yield '03-button', build_button()
    yield '04-key-stop', build_stop()


def export_stl(shape, path):
    if not shape.isValid() or len(shape.Solids()) != 1:
        raise ValueError(f"无效或多实体打印件 {path}")
    # 转换到正面 +Z 的右手坐标。只平移至平台，保持文件按 mm 原尺寸。
    solid = shape.mirror("XY")
    bounds = solid.BoundingBox()
    solid = solid.translate((-bounds.center.x, -bounds.center.y, -bounds.zmin))
    if not solid.exportStl(str(path), tolerance=0.006, angularTolerance=0.065, relative=False):
        raise OSError(f"写入 STL 失败 {path}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("python -B mechanical/v1/fit_r06.py <新输出目录>")
    output = Path(sys.argv[1])
    output.mkdir(parents=True, exist_ok=False)
    for name, shape in print_parts():
        export_stl(shape, output / f"{name}.stl")
        print(name, round(shape.Volume(), 3))
