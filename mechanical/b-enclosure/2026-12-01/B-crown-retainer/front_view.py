"""从编码器侧沿 −X 看立板。叠画背面的压片和实际承压区域。"""

from PIL import Image, ImageDraw, ImageFont


def draw_front(daughter_face, contact, shapes, axis_z, out):
    image = Image.new("RGB", (1024, 760), "#ffffff")
    pen = ImageDraw.Draw(image)
    ink = "#233b48"
    board_color, plate_color, support_color = "#376d60", "#4b6f8e", "#9ec3dc"
    encoder_color, axis_color = "#a45b35", "#8e3249"

    def label(position, text, size=20, color=ink):
        pen.text(position, text, fill=color, font=ImageFont.truetype("msyh.ttc", size))

    def point(y, z):
        # 从 +X 朝 −X 看，图面右侧为 +Y。
        return 507 + 65 * y, 614 - 65 * (z - 3.7)

    def wire_points(wire):
        return [point(v.y, v.z) for v in wire.discretize(Deflection=0.01)]

    def draw_outline(face, color, width):
        for wire in face.Wires:
            pen.line(wire_points(wire), fill=color, width=width)

    label((39, 22), "居中表冠第二轮 · 立板正视", 32)
    label((40, 71), "从编码器一侧观察。叠画立板背面的压片与承压区域。")
    for face in contact.Faces:
        pen.polygon(wire_points(face.OuterWire), fill=support_color)
        for hole in face.Wires:
            if not hole.isSame(face.OuterWire):
                pen.polygon(wire_points(hole), fill="white")
    retainer = shapes["Retainer"]
    x = retainer.optimalBoundingBox(False).XMax
    for face in retainer.Faces:
        if abs(face.BoundBox.XMin - x) < 1e-6:
            draw_outline(face, plate_color, 3)
    draw_outline(daughter_face, board_color, 4)
    encoder = shapes["EncoderBody"]
    x = encoder.optimalBoundingBox(False).XMin
    for face in encoder.Faces:
        if abs(face.BoundBox.XMax - x) < 1e-6:
            draw_outline(face, encoder_color, 3)
    # 轴线在正视投影中为一个点，横向虚线标示其高度。
    _, y_axis = point(0, axis_z)
    for x in range(104, 899, 14):
        pen.line((x, y_axis, x + 7, y_axis), fill=axis_color, width=2)
    x, z = point(0, axis_z)
    pen.ellipse((x - 7, z - 7, x + 7, z + 7), fill=axis_color, outline="white", width=2)
    label((901, y_axis - 14), "Z 7.75", color=axis_color)
    for i, (color, name) in enumerate(((board_color, "立板外廓与定位孔"),
                                      (plate_color, "背面压片"),
                                      (support_color, "承压接触面"),
                                      (encoder_color, "编码器安装面"))):
        x = 40 + i * 244
        pen.rectangle((x, 683, x + 22, 697), fill=color)
        label((x + 33, 676), name)
    label((40, 722), "尺寸单位 mm，X 为表冠按压方向。", 15)
    image.save(out / "daughter-front.png")
