"""Build the outlined WristFlow Display digits used by the 「大字」 AOD (UI-8b).

The 12/08 「大字」 AOD design draws the hour and minute as thin outlines of the
main face's Noto Sans SC Bold 700 digits. LVGL's text outline stroke only works
with vector fonts, and WristFlow uses official-Editor bitmap fonts, so this
script strokes every contour of ui/xml/fonts/WristFlowDisplay-Bold.ttf (see
scripts/generate_display_font.py) and saves the ring-shaped glyphs as new TTFs.
The official LVGL Editor then rasterises them like any other font.

A stroke width is fixed in font units, so each pixel size gets its own file:

  WristFlowDisplay-Outline.ttf       216 px resident AOD, ~2 px line
  WristFlowDisplay-OutlineThumb.ttf   80 px AOD style thumbnail, ~1.5 px line

Usage:
  uv run --no-project --with fonttools==4.60.1 --with skia-pathops==0.9.2 \
      python scripts/generate_display_outline_font.py
"""
from pathlib import Path

import fontTools
import pathops
from fontTools.pens.cu2quPen import Cu2QuPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parents[1]
FONTS = ROOT / "ui/xml/fonts"
SOURCE = FONTS / "WristFlowDisplay-Bold.ttf"
# (target file, family, stroke width in font units; unitsPerEm is 1000)
VARIANTS = [
    ("WristFlowDisplay-Outline.ttf", "WristFlow Display Outline", 10),
    ("WristFlowDisplay-OutlineThumb.ttf", "WristFlow Display Outline Thumb", 18),
]


def stroke_glyph(glyph_set, name, width):
    source = pathops.Path()
    glyph_set[name].draw(source.getPen())
    if not list(source.segments):
        return None
    source.stroke(width, pathops.LineCap.BUTT_CAP, pathops.LineJoin.MITER_JOIN, 4)
    source.convertConicsToQuads()
    source.simplify(fix_winding=True)
    pen = TTGlyphPen(None)
    source.draw(Cu2QuPen(pen, max_err=1.0, reverse_direction=False))
    return pen.glyph()


def build(target, family, width):
    font = TTFont(SOURCE)
    glyph_set = font.getGlyphSet()
    glyf = font["glyf"]
    for name in font.getGlyphOrder():
        if name == ".notdef":
            continue
        outlined = stroke_glyph(glyph_set, name, width)
        if outlined is not None:
            glyf[name] = outlined
    # A centred stroke grows each glyph by half its width; refresh the bounds.
    for name in font.getGlyphOrder():
        glyf[name].recalcBounds(glyf)
        advance, _ = font["hmtx"][name]
        font["hmtx"][name] = (advance, getattr(glyf[name], "xMin", 0))
    names = {1: family, 2: "Regular", 3: family + " subset", 4: family,
             6: family.replace(" ", "")}
    for record in font["name"].names:
        if record.nameID in names:
            record.string = names[record.nameID].encode(record.getEncoding())
    path = FONTS / target
    font.save(path)
    print(f"{path.relative_to(ROOT)}: stroke {width} units, {path.stat().st_size} bytes")


def main():
    print(f"fontTools {fontTools.version}; skia-pathops {pathops.__version__}")
    for variant in VARIANTS:
        build(*variant)


if __name__ == "__main__":
    main()
