"""Whole-hour white/gray artwork. Bitmap generation only; C is exported by LVGL Editor."""
from pathlib import Path
import argparse
import math
import random
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ui/xml/images"
SCALE = 4
SIZE = (342, 282)
PRISM_SAMPLE_SHIFT = 60


def contour(start, commands):
    points = [start]
    current = start
    for command in commands:
        if len(command) == 2:
            current = command
            points.append(current)
            continue
        a, b, end = command
        origin = current
        for step in range(1, 33):
            t = step / 32
            points.append(tuple((1-t)**3 * origin[i] + 3*(1-t)**2*t*a[i]
                                + 3*(1-t)*t*t*b[i] + t**3*end[i] for i in (0, 1)))
        current = end
    return [(round(x*SCALE), round(y*SCALE)) for x, y in points]


def silhouette(digit):
    mask = Image.new("L", (SIZE[0]*SCALE, SIZE[1]*SCALE))
    draw = ImageDraw.Draw(mask)
    if digit == 9:
        return silhouette(6).transpose(Image.Transpose.ROTATE_180)
    if digit == 7:
        outer = contour((30, 11), [(312, 11), (312, 53),
            ((249, 121), (204, 198), (178, 272)), (119, 272),
            ((145, 190), (187, 119), (247, 55)), (30, 55)])
    elif digit == 6:
        outer = contour((283, 40), [((257, 17), (226, 8), (184, 8)),
            ((90, 8), (39, 65), (39, 154)), ((39, 232), (82, 274), (174, 274)),
            ((260, 274), (303, 233), (303, 174)), ((303, 117), (262, 88), (202, 88)),
            ((156, 88), (124, 100), (102, 119)), ((109, 73), (133, 49), (181, 49)),
            ((212, 49), (238, 59), (254, 75)), (283, 40)])
    elif digit == 1:
        outer = contour((105, 54), [(158, 10), (212, 10), (212, 273),
            (156, 273), (156, 72), (105, 110)])
    elif digit == 0:
        outer = contour((174, 8), [((91, 8), (48, 55), (48, 141)),
            ((48, 228), (91, 274), (174, 274)), ((257, 274), (300, 228), (300, 141)),
            ((300, 55), (257, 8), (174, 8))])
    elif digit == 2:
        outer = contour((46, 71), [((65, 26), (111, 8), (175, 8)),
            ((252, 8), (296, 41), (296, 91)), ((296, 132), (269, 156), (222, 180)),
            (128, 228), (298, 228), (298, 273), (46, 273), (46, 230),
            (193, 150), ((223, 134), (239, 119), (239, 96)),
            ((239, 68), (215, 51), (174, 51)), ((133, 51), (109, 67), (96, 90)), (46, 71)])
    elif digit == 3:
        outer = contour((48, 46), [((86, 19), (126, 8), (176, 8)),
            ((251, 8), (293, 37), (293, 80)), ((293, 106), (278, 124), (255, 136)),
            ((286, 147), (302, 168), (302, 199)), ((302, 247), (252, 274), (177, 274)),
            ((121, 274), (73, 260), (41, 229)), (77, 194),
            ((104, 218), (134, 230), (177, 230)), ((220, 230), (244, 219), (244, 195)),
            ((244, 171), (221, 159), (174, 159)), (128, 159), (128, 115), (174, 115),
            ((215, 115), (237, 105), (237, 83)), ((237, 62), (216, 51), (177, 51)),
            ((139, 51), (105, 62), (80, 80)), (48, 46)])
    elif digit == 4:
        outer = contour((207, 10), [(267, 10), (267, 176), (311, 176),
            (311, 222), (267, 222), (267, 273), (211, 273), (211, 222),
            (30, 222), (30, 179), (207, 10)])
    elif digit == 5:
        outer = contour((65, 11), [(291, 11), (291, 55), (117, 55), (110, 113),
            ((134, 103), (158, 99), (188, 99)), ((262, 99), (304, 130), (304, 185)),
            ((304, 241), (254, 274), (175, 274)), ((119, 274), (74, 260), (41, 232)),
            (75, 194), ((102, 218), (136, 230), (174, 230)),
            ((223, 230), (246, 214), (246, 186)), ((246, 158), (223, 141), (180, 141)),
            ((149, 141), (127, 147), (104, 161)), (51, 151), (65, 11)])
    elif digit == 8:
        outer = contour((174, 8), [((100, 8), (49, 37), (49, 80)),
            ((49, 107), (64, 124), (86, 136)), ((58, 148), (39, 170), (39, 201)),
            ((39, 249), (93, 274), (174, 274)), ((253, 274), (308, 249), (308, 201)),
            ((308, 170), (289, 148), (261, 136)), ((285, 124), (299, 107), (299, 80)),
            ((299, 37), (248, 8), (174, 8))])
    else:
        raise ValueError(digit)
    draw.polygon(outer, fill=255)
    if digit == 6:
        hole = contour((101, 178), [((101, 147), (126, 132), (173, 132)),
            ((222, 132), (245, 148), (245, 179)), ((245, 212), (222, 232), (174, 232)),
            ((128, 232), (101, 212), (101, 178))])
        draw.polygon(hole, fill=0)
    elif digit == 0:
        hole = contour((174, 52), [((127, 52), (107, 88), (107, 141)),
            ((107, 195), (127, 230), (174, 230)), ((222, 230), (242, 195), (242, 141)),
            ((242, 88), (222, 52), (174, 52))])
        draw.polygon(hole, fill=0)
    elif digit == 4:
        draw.polygon(contour((211, 77), [(211, 176), (107, 176)]), fill=0)
    elif digit == 8:
        for bounds in ((105, 50, 243, 119), (97, 157, 251, 232)):
            draw.ellipse(tuple(v*SCALE for v in bounds), fill=0)
    return mask


def material(index):
    if index == 2:
        return Image.new("L", (SIZE[0]*SCALE, SIZE[1]*SCALE), 249)
    base = 135 if index in (0, 4) else 185
    rng = random.Random(20260924 + index)
    pixels = []
    for y in range(SIZE[1]):
        for x in range(SIZE[0]):
            haze = 5 * math.sin(x/59 + math.cos(y/74)) + 4 * math.cos(y/91 + x/153)
            pixels.append(round(base + haze + rng.uniform(-2, 2)))
    surface = Image.new("L", SIZE)
    surface.putdata(pixels)
    return surface.resize((SIZE[0]*SCALE, SIZE[1]*SCALE), Image.Resampling.BICUBIC)


def hour_mask(hour):
    if hour < 10:
        return silhouette(hour)
    pieces = [silhouette(int(d)).crop(silhouette(int(d)).getbbox()) for d in str(hour)]
    gap = 18 * SCALE
    pair = Image.new("L", (sum(p.width for p in pieces)+gap, max(p.height for p in pieces)))
    x = 0
    for piece in pieces:
        pair.paste(piece, (x, (pair.height-piece.height)//2))
        x += piece.width+gap
    ratio = min(1, 310*SCALE/pair.width, 266*SCALE/pair.height)
    pair = pair.resize((round(pair.width*ratio), round(pair.height*ratio)), Image.Resampling.LANCZOS)
    result = Image.new("L", (SIZE[0]*SCALE, SIZE[1]*SCALE))
    result.paste(pair, ((result.width-pair.width)//2, (result.height-pair.height)//2))
    return result


def hour_art(hour):
    return diffusion_art(hour_mask(hour), .18 if hour >= 10 else .27)


def unknown_mask():
    mask = Image.new("L", (SIZE[0]*SCALE, SIZE[1]*SCALE))
    draw = ImageDraw.Draw(mask)
    for bounds in ((30, 112, 146, 170), (196, 112, 312, 170)):
        draw.rectangle(tuple(v*SCALE for v in bounds), fill=255)
    return mask


def unknown_art():
    return diffusion_art(unknown_mask(), .27)


def diffusion_art(mask, side):
    left, _, right, _ = mask.getbbox()
    width = right-left
    # Whole-hour coverage; each outer pane is half the width of the inner pane.
    cuts = [left+round(width*f) for f in (0, side/3, side, 1-side, 1-side/3, 1)]
    result = ImageChops.multiply(mask, material(2))
    for index in (0, 1, 3, 4):
        a, b = cuts[index:index+2]
        clip = Image.new("L", mask.size)
        ImageDraw.Draw(clip).rectangle((a, 0, b-1, mask.height), fill=255)
        clip = clip.filter(ImageFilter.GaussianBlur(.24*SCALE))
        blur = (1.8 if index in (0, 4) else .8) * SCALE
        glass = ImageChops.multiply(mask.filter(ImageFilter.GaussianBlur(blur)), material(index))
        result = Image.composite(glass, result, clip)
    return result.resize(SIZE, Image.Resampling.LANCZOS).convert("RGB")


def prism_art(silhouette_mask, seam, vertical_scales):
    """Project shifted copies of one silhouette through five fixed panes."""
    max_shift = PRISM_SAMPLE_SHIFT
    # Leave three black pixels inside each edge of the artwork.
    glyph_width = SIZE[0] - 2 * max_shift - 6
    glyph_left = (SIZE[0] - glyph_width) * SCALE // 2
    glyph_right = glyph_left + glyph_width * SCALE
    left, _, right, _ = silhouette_mask.getbbox()
    silhouette_strip = silhouette_mask.crop((left, 0, right, silhouette_mask.height))
    silhouette_strip = silhouette_strip.resize((glyph_width * SCALE, silhouette_mask.height),
                                               Image.Resampling.LANCZOS)
    mask = Image.new("L", silhouette_mask.size)
    mask.paste(silhouette_strip, (glyph_left, 0))

    expanded_width = glyph_width + 2 * max_shift
    lit_width = expanded_width - 4 * seam
    outer = round(lit_width * .12)
    inner = round(lit_width * .18)
    center = lit_width - 2 * (outer + inner)
    inner_shift = round(max_shift * .45)
    start = (SIZE[0] - expanded_width) // 2
    result = Image.new("L", mask.size)
    center_scale, inner_scale, outer_scale = vertical_scales
    for pane_width, shift, y_scale in zip(
        (outer, inner, center, inner, outer),
        (-max_shift, -inner_shift, 0, inner_shift, max_shift),
        (outer_scale, inner_scale, center_scale, inner_scale, outer_scale),
    ):
        # Choose each pane's visible interval first. Then look up the entire
        # translated mask behind it, so the outer pane includes the outer arc.
        width = pane_width * SCALE
        source_width = round(width * glyph_width / lit_width)
        source_start = round((start - shift) * SCALE + (width - source_width) / 2)
        # Stretch the narrower source interval to the projected pane width.
        # Pin outer intervals to the glyph edge so the full contour moves by
        # max_shift, without revealing a second copy of an entire stroke.
        if shift == -max_shift:
            source_start = glyph_left
        elif shift == max_shift:
            source_start = glyph_right - source_width
        # Inverse-map this pane into the full glyph. Vertical scaling is
        # centered on the artwork; the horizontal projection is unchanged.
        y_origin = (mask.height / 2) * (1 - 1 / y_scale)
        piece = mask.transform(
            (width, mask.height), Image.Transform.AFFINE,
            (source_width / width, 0, source_start, 0, 1 / y_scale, y_origin),
            resample=Image.Resampling.BILINEAR,
        )

        # A flat face with a small bevel at each edge.
        profile = Image.new("L", (width, 1))
        bevel_width = .08 * width
        for x in range(width):
            edge_distance = min(x + .5, width - x - .5)
            falloff = max(0, 1 - edge_distance / bevel_width)
            profile.putpixel((x, 0), round(236 - 24 * falloff**2))
        shading = profile.resize(piece.size, Image.Resampling.NEAREST)
        result.paste(ImageChops.multiply(piece, shading), (start * SCALE, 0))
        start += pane_width + seam

    # Pane edges are aligned to whole output pixels. Area averaging keeps
    # the requested black columns intact while antialiasing glyph contours.
    return result.resize(SIZE, Image.Resampling.BOX).convert("RGB")


def write_prism_samples(output):
    output.mkdir(parents=True)
    gradients = (("mild", (1.0, .94, .86)), ("strong", (1.0, .90, .78)))
    seams = (2, 6)
    hours = (10, 7, 9)
    masks = {hour: hour_mask(hour) for hour in hours}
    gap, label_height = 12, 36
    width, height = SIZE
    variant_count = len(gradients) * len(seams)
    sheet = Image.new("RGB", (gap + variant_count * (width + gap),
                              label_height + len(hours) * (height + gap)))
    labels = ImageDraw.Draw(sheet)
    for gradient_index, (name, scales) in enumerate(gradients):
        scale_label = " / ".join(f"{scale:.2f}" for scale in scales)
        for seam_index, seam in enumerate(seams):
            column = gradient_index * len(seams) + seam_index
            x = gap + column * (width + gap)
            labels.text((x + width // 2, label_height // 2),
                        f"{seam} px  |  {scale_label}",
                        fill="white", anchor="mm", font_size=18)
            for row, hour in enumerate(hours):
                art = prism_art(masks[hour], seam, scales)
                art.save(output / f"prism-{name}-{seam}-{hour:02d}.png")
                sheet.paste(art, (x, label_height + row * (height + gap)))
    sheet.save(output / "comparison.png")
    print(f"Generated {variant_count * len(hours)} prism samples in {output}")


# Pane intervals are in the 342 px artwork, placed at screen x=24. Two-pixel
# seams sit around the four observed boundaries at screen x=65/130/262/326.
# The center pane is the reference frame for both silhouette variants.
FITTED_PANES = (
    (0, 40, -59, .93, .91),
    (42, 105, -22, .95, .96),
    (107, 237, 0, 1.0, 1.0),
    (239, 301, 22, .95, .96),
    (303, 342, 59, .93, .91),
)
FITTED_WIDTH = 220
FITTED_HEIGHT = 274


def fitted_glyph(digit):
    """Draw independent test contours on a 220 x 274 design grid."""
    mask = Image.new("L", (FITTED_WIDTH * SCALE, FITTED_HEIGHT * SCALE))
    draw = ImageDraw.Draw(mask)
    if digit == 9:
        outer = contour((117, 0), [((47, 0), (1, 39), (1, 94)),
            ((1, 151), (47, 184), (109, 184)), ((151, 184), (185, 167), (197, 144)),
            ((190, 204), (160, 234), (107, 234)), ((78, 234), (51, 224), (31, 199)),
            (0, 220), ((24, 255), (68, 274), (108, 274)),
            ((187, 274), (220, 216), (220, 137)), ((220, 58), (191, 0), (117, 0))])
        holes = [(60, 44, 164, 140)]
    elif digit == 8:
        outer = contour((110, 0), [((51, 0), (10, 30), (10, 68)),
            ((10, 97), (27, 119), (61, 131)), ((23, 142), (0, 164), (0, 190)),
            ((0, 243), (43, 274), (110, 274)), ((177, 274), (220, 243), (220, 190)),
            ((220, 164), (197, 142), (159, 131)), ((193, 119), (210, 97), (210, 68)),
            ((210, 30), (169, 0), (110, 0))])
        holes = [(40, 40, 180, 106), (32, 145, 188, 228)]
    elif digit == 7:
        outer = contour((0, 0), [(220, 0), (220, 42),
            ((166, 100), (134, 184), (123, 274)), (78, 274),
            ((90, 181), (122, 100), (174, 42)), (0, 42)])
        holes = []
    elif digit == 1:
        outer = contour((47, 42), [(121, 0), (173, 0), (173, 274),
                                  (120, 274), (120, 55), (47, 91)])
        holes = []
    elif digit == 0:
        outer = contour((110, 0), [((42, 0), (0, 52), (0, 137)),
            ((0, 222), (42, 274), (110, 274)), ((178, 274), (220, 222), (220, 137)),
            ((220, 52), (178, 0), (110, 0))])
        holes = [(48, 45, 172, 229)]
    else:
        raise ValueError(digit)
    draw.polygon(outer, fill=255)
    for box in holes:
        draw.ellipse(tuple(value * SCALE for value in box), fill=0)
    return mask.crop(mask.getbbox())


def fitted_mask(hour, use_project_glyphs):
    if use_project_glyphs:
        mask = hour_mask(hour)
        mask = mask.crop(mask.getbbox())
    else:
        pieces = [fitted_glyph(int(digit)) for digit in str(hour)]
        gap = 24 * SCALE
        mask = Image.new("L", (sum(piece.width for piece in pieces) + gap * (len(pieces) - 1),
                               max(piece.height for piece in pieces)))
        x = 0
        for piece in pieces:
            mask.paste(piece, (x, (mask.height - piece.height) // 2))
            x += piece.width + gap
    return mask.resize((FITTED_WIDTH * SCALE, FITTED_HEIGHT * SCALE), Image.Resampling.LANCZOS)


def fitted_prism_art(glyph, panes=FITTED_PANES):
    width, height = (length * SCALE for length in SIZE)
    result = Image.new("L", (width, height))
    for left, right, shift, x_scale, y_scale in panes:
        pane_width = (right - left) * SCALE
        source_x = glyph.width / 2 + ((left - shift) * SCALE - width / 2) / x_scale
        source_y = glyph.height / 2 - height / (2 * y_scale)
        piece = glyph.transform(
            (pane_width, height), Image.Transform.AFFINE,
            (1 / x_scale, 0, source_x, 0, 1 / y_scale, source_y),
            resample=Image.Resampling.BILINEAR,
        )
        profile = Image.new("L", (pane_width, 1))
        shades = []
        for x in range(pane_width):
            edge_distance = min(x + .5, pane_width - x - .5)
            falloff = max(0, 1 - edge_distance / (.08 * pane_width))
            shades.append(round(236 - 18 * falloff**2))
        profile.putdata(shades)
        shading = profile.resize(piece.size, Image.Resampling.NEAREST)
        result.paste(ImageChops.multiply(piece, shading), (left * SCALE, 0))
    return result.resize(SIZE, Image.Resampling.BOX).convert("RGB")


def write_fitted_prism_samples(output):
    output.mkdir(parents=True)
    width, height = SIZE
    gap, label_height = 12, 44
    sheet = Image.new("RGB", (gap + 4 * (width + gap), gap + 2 * (height + label_height + gap)))
    labels = ImageDraw.Draw(sheet)
    label_font = ImageFont.truetype(str(ROOT / "ui/xml/fonts/WristFlowMessages-Regular.ttf"), 20)
    for row, (tag, title) in enumerate((("fit", "几何拟合"), ("project", "项目字形"))):
        y = gap + row * (height + label_height + gap)
        for column, hour in enumerate((9, 8, 10, 7)):
            x = gap + column * (width + gap)
            art = fitted_prism_art(fitted_mask(hour, use_project_glyphs=(tag == "project")))
            art.save(output / f"prism-{tag}-{hour:02d}.png")
            labels.text((x + width // 2, y + label_height // 2), f"{title} / {hour}",
                        fill="white", anchor="mm", font=label_font)
            sheet.paste(art, (x, y + label_height))
    sheet.save(output / "comparison.png")
    print(f"Generated eight fitted prism samples in {output}")


# Fixed screen apertures. The flatter profile keeps long stems and baseline
# strokes close to equal height across neighboring panes.
STRAIGHT_PANES = tuple(
    (left, right, shift, x_scale, y_scale)
    for (left, right, _, x_scale, _), shift, y_scale in zip(
        FITTED_PANES, (-67, -17, 0, 17, 67), (.98, .99, 1, .99, .98)
    )
)
# Widths of the original project contours after typesetting, then signed
# inter-glyph spacing and whole-hour offset from screen center, in pixels.
PROJECT_PRISM_LAYOUTS = {
    1: ((180,), 0, -1),
    4: ((202,), 0, -4),
    7: ((220,), 0, 2),
    10: ((90, 142), -16, -3),
    11: ((131, 112), -46, -12.5),
    12: ((90, 139), -16, -3),
}


def project_prism_mask(hour):
    if hour == "unknown":
        mask = unknown_mask()
        return mask.crop(mask.getbbox()).resize((220 * SCALE, 54 * SCALE), Image.Resampling.LANCZOS)
    if hour not in PROJECT_PRISM_LAYOUTS:
        return fitted_mask(hour, use_project_glyphs=True)

    widths, spacing, offset = PROJECT_PRISM_LAYOUTS[hour]
    height = FITTED_HEIGHT * SCALE
    mask = Image.new("L", (SIZE[0] * SCALE, height))
    run_width = sum(widths) + spacing * (len(widths) - 1)
    x = round(((SIZE[0] - run_width) / 2 + offset) * SCALE)
    for digit, width in zip(str(hour), widths):
        original = silhouette(int(digit))
        left, top, right, bottom = original.getbbox()
        glyph = original.crop((left, top, right, bottom))
        if hour == 1:
            # Keep the project's flag contour and put more of the advance to
            # its left of the stem. The stem stays to the right of screen center.
            stem_start = 156 * SCALE - left
            flag_width = round(width * .64 * SCALE)
            pieces = (
                (0, stem_start, flag_width),
                (stem_start, glyph.width, width * SCALE - flag_width),
            )
            for start, end, part_width in pieces:
                part = glyph.crop((start, 0, end, glyph.height))
                mask.paste(part.resize((part_width, height), Image.Resampling.LANCZOS), (x, 0))
                x += part_width
        else:
            piece = glyph.resize((width * SCALE, height), Image.Resampling.LANCZOS)
            layer = Image.new("L", mask.size)
            layer.paste(piece, (x, 0))
            mask = ImageChops.lighter(mask, layer)
            x += (width + spacing) * SCALE

    if hour == 7:
        # Move the diagonal foot left within the center pane while keeping
        # the upper bar and its two short outer fragments in view.
        mask = mask.transform(mask.size, Image.Transform.AFFINE,
                              (1, 12 / FITTED_HEIGHT, -3 * SCALE, 0, 1, 0),
                              Image.Resampling.BILINEAR)
    return mask


def write_project_prism_samples(output):
    output.mkdir(parents=True)
    width, height = SIZE
    columns, rows, gap, label_height = 4, 4, 12, 32
    sheet = Image.new("RGB", (columns * (width + gap) + gap,
                              rows * (height + label_height + gap) + gap))
    labels = ImageDraw.Draw(sheet)
    label_font = ImageFont.truetype(str(ROOT / "ui/xml/fonts/WristFlowMessages-Regular.ttf"), 20)
    for index, hour in enumerate((*range(1, 13), "unknown")):
        panes = STRAIGHT_PANES if hour in PROJECT_PRISM_LAYOUTS else FITTED_PANES
        art = fitted_prism_art(project_prism_mask(hour), panes)
        suffix = "unknown" if hour == "unknown" else f"{hour:02d}"
        art.save(output / f"prism-project-{suffix}.png")
        row, column = divmod(index, columns)
        x = gap + column * (width + gap)
        y = gap + row * (height + label_height + gap)
        label = "未校时" if hour == "unknown" else str(hour)
        labels.text((x + width // 2, y + label_height // 2), label,
                    fill="white", anchor="mm", font=label_font)
        sheet.paste(art, (x, y + label_height))
    sheet.save(output / "comparison.png")
    print(f"Generated 13 project prism samples in {output}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    output_mode = parser.add_mutually_exclusive_group()
    output_mode.add_argument("--missing-only", action="store_true")
    output_mode.add_argument("--prism-samples", type=Path, metavar="NEW_DIR")
    output_mode.add_argument("--prism-fit-samples", type=Path, metavar="NEW_DIR")
    output_mode.add_argument("--prism-project-samples", type=Path, metavar="NEW_DIR")
    args = parser.parse_args()
    sample_modes = (
        (args.prism_samples, write_prism_samples, False),
        (args.prism_fit_samples, write_fitted_prism_samples, True),
        (args.prism_project_samples, write_project_prism_samples, True),
    )
    for output, write_samples, protect_resources in sample_modes:
        if output is None:
            continue
        if protect_resources and output.resolve().is_relative_to((ROOT / "ui").resolve()):
            parser.error("Sample output must be outside the ui directory")
        if output.exists():
            parser.error("Sample output requires a new directory")
        write_samples(output)
        raise SystemExit(0)
    OUT.mkdir(parents=True, exist_ok=True)
    unknown_art().save(OUT / "hour_unknown.png")
    if args.missing_only:
        print("Generated missing-time diffusion bitmap")
        raise SystemExit(0)
    sheet = Image.new("RGB", (342*4, 282*3))
    for hour in range(1, 13):
        art = hour_art(hour)
        art.save(OUT / f"hour_{hour}.png")
        sheet.paste(art, (((hour-1)%4)*342, ((hour-1)//4)*282))
    proof = ROOT / "artifacts/hour-resource-sheet.png"
    proof.parent.mkdir(exist_ok=True)
    sheet.save(proof)
    print("Generated grayscale hours 1-12; sheet is a bitmap asset proof, not an LVGL screenshot")
