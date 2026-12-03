"""Render round-seven prism font comparisons from local font and reference inputs."""
import argparse
from pathlib import Path
import runpy

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[1]
HOURS = (1, 2, 8, 10, 11, 12)
FONT_CASES = (
    ("manrope", "Manrope 600", (600,)),
    ("sans", "DM Sans 600", (18, 600)),
    ("urbanist", "Urbanist 600", (600,)),
)
# Ink coordinates in the unprojected 390 px screen. The first part of a 1
# ends at the stem's left edge. Digits in a pair have independent ink bounds.
POSITIONS = {
    1: (("1", 92, 286, 220),),
    2: (("2", 78, 312, None),),
    8: (("8", 85, 305, None),),
    10: (("1", 88, 152, 127), ("0", 162, 306, None)),
    11: (("1", 88, 181, 129), ("1", 189, 279, 216)),
    12: (("1", 88, 151, 127), ("2", 162, 306, None)),
}


def load_outline(font, digit, silhouette):
    if font is None:
        image = silhouette(int(digit))
        return image.crop(image.getbbox())
    left, top, right, bottom = font.getbbox(digit)
    image = Image.new("L", (right - left, bottom - top))
    ImageDraw.Draw(image).text((-left, -top), digit, font=font, fill=255)
    return image.crop(image.getbbox())


def typeset(hour, font, diffusion):
    scale = diffusion["SCALE"]
    width = diffusion["SIZE"][0] * scale
    height = diffusion["FITTED_HEIGHT"] * scale
    mask = Image.new("L", (width, height))
    for digit, left, right, stem in POSITIONS[hour]:
        glyph = load_outline(font, digit, diffusion["silhouette"])
        if stem is None:
            pieces = ((glyph, left, right),)
        else:
            # The lower half of a 1 contains only its vertical stroke.
            stem_box = glyph.crop((0, glyph.height // 2, glyph.width, glyph.height)).getbbox()
            split = stem_box[0]
            flag = glyph.crop((0, 0, split, glyph.height))
            stroke = glyph.crop((split, 0, glyph.width, glyph.height))
            pieces = ((flag, left, stem), (stroke, stem, right))
        for piece, start, end in pieces:
            resized = piece.resize(((end - start) * scale, height), Image.Resampling.LANCZOS)
            mask.paste(resized, ((start - 24) * scale, 0))
    return mask


def compare(args):
    diffusion = runpy.run_path(str(ROOT / "scripts/Generate-Diffusion.py"))
    fonts = [("project", "项目轮廓", None)]
    for key, title, axes in FONT_CASES:
        font = ImageFont.truetype(str(args.font_dir / f"{key}.ttf"), 1600)
        font.set_variation_by_axes(list(axes))
        fonts.append((key, title, font))
    references = {}
    for hour in HOURS:
        with Image.open(args.reference_dir / f"{hour}-gray.png") as photo:
            if photo.size != (390, 450):
                raise ValueError(f"Expected a 390x450 rectified photo for {hour}")
            references[hour] = photo.convert("RGB")
    args.output.mkdir(parents=True)
    labels = ImageFont.truetype(str(ROOT / "ui/xml/fonts/WristFlowMessages-Regular.ttf"), 21)
    gap, row_height = 12, 490
    summaries = []
    for hour in HOURS:
        panel = Image.new("RGB", (5 * 390 + 6 * gap, row_height), (17, 17, 17))
        titles = ImageDraw.Draw(panel)
        titles.text((gap + 195, 17), f"{hour} 点 · 校正照片", font=labels, anchor="mm", fill="white")
        panel.paste(references[hour], (gap, 32))
        for index, (key, title, font) in enumerate(fonts, 1):
            r6_round = hour not in diffusion["PROJECT_PRISM_LAYOUTS"]
            panes = diffusion["FITTED_PANES"] if r6_round else diffusion["STRAIGHT_PANES"]
            glyph = (diffusion["project_prism_mask"](hour) if key == "project" and hour == 8
                     else typeset(hour, font, diffusion))
            art = diffusion["fitted_prism_art"](glyph, panes)
            art.save(args.output / f"{hour:02d}-{key}.png")
            screen = Image.new("RGB", (390, 450))
            screen.paste(art, (24, 66))
            x = gap + index * (390 + gap)
            titles.text((x + 195, 17), title, font=labels, anchor="mm", fill="white")
            panel.paste(screen, (x, 32))
        panel.save(args.output / f"compare-{hour:02d}.png")
        summaries.append(panel.resize((1300, 315), Image.Resampling.LANCZOS))

    overview = Image.new("RGB", (1300, 315 * len(summaries)), (17, 17, 17))
    for index, panel in enumerate(summaries):
        overview.paste(panel, (0, index * panel.height))
    overview.save(args.output / "comparison.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--font-dir", type=Path, required=True)
    parser.add_argument("--reference-dir", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.output.exists() or args.output.resolve().is_relative_to((ROOT / "ui").resolve()):
        parser.error("Sample output must be a new directory outside ui")
    compare(args)
