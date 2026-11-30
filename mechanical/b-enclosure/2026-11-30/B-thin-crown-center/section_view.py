"""以相同比例画减薄版和居中版的 Y=0 实体截面。"""

from PIL import Image, ImageDraw, ImageFont
from review_revision import Part, V

COLORS = (
    ("Frame Back", "#a2aeb5", "中框、后盖"),
    ("Board Daughter CrownBridge", "#44806d", "主板、立板、水平板"),
    ("Battery", "#e0c77c", "电池"),
    ("Screen", "#577495", "屏"),
    ("Crown EncoderBody", "#bd775a", "冠帽、编码器"),
    ("GuideSleeve CrownShaft EncoderRotor SwitchFollower", "#77558b", "导套、轴、转子、推件"),
    ("Retainer", "#658a92", "压片"),
)


def draw(before, after, report, out, *, title="减薄装配表冠轴线对比", captions=("居中前", "居中后")):
    image = Image.new("RGB", (1280, 1030), "white")
    pen = ImageDraw.Draw(image)

    def label(x, y, text, size):
        pen.text((x, y), text, font=ImageFont.truetype("msyh.ttc", size), fill="#182e3d")

    plane = Part.Face(Part.makePolygon([
        V(x, 0, z) for x, z in [(-30, -3), (30, -3), (30, 20), (-30, 20), (-30, -3)]
    ]))
    label(40, 23, f"{title}  ·  Y = 0", 34)
    for shapes, key, title, baseline in (
        (before, "before", captions[0], 440),
        (after, "after", captions[1], 845),
    ):
        for names, color, _ in COLORS:
            for name in names.split():
                for face in shapes[name].common(plane).Faces:
                    mask = Image.new("1", image.size)
                    brush = ImageDraw.Draw(mask)
                    wires = [face.OuterWire, *(w for w in face.Wires if not w.isSame(face.OuterWire))]
                    for wire in wires:
                        points = [(520 + 20 * p.x, baseline - 20 * p.z)
                                  for p in wire.discretize(Deflection=0.018)]
                        if len(points) >= 3:
                            brush.polygon(points, fill=int(wire.isSame(face.OuterWire)))
                    image.paste(color, mask=mask)
        label(40, baseline - 351, title, 25)
        for z, name, color in (
            (0, "平背 Z 0", "#7d8d96"),
            (report["body_midline_z_mm"], "", "#698b9c"),
            (report[key]["axis_z_mm"], f"轴 Z {report[key]['axis_z_mm']:.2f}", "#a65f3e"),
        ):
            y = baseline - 20 * z
            for x in range(88, 1021, 12):
                pen.line((x, y, x + 5, y), fill=color)
            if name:
                label(1037, y - 15, name, 21)
    for i, (_, color, name) in enumerate(COLORS):
        x, y = 40 + i % 4 * 300, 931 + i // 4 * 42
        pen.rectangle((x, y + 5, x + 19, y + 23), fill=color)
        label(x + 28, y, name, 18)
    image.save(out / "section-y0.png")
