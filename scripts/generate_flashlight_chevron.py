"""Generate the flashlight hint chevron; C is exported by LVGL Pro.

UI batch 7 (12/09): R5 flashlight entry hint is a #262626 capsule with a white
up chevron before 「上滑到闪屏」.  The icon font has no chevron, so the 20x12
glyph is baked as an opaque RGB565 tile on the capsule colour.  Pixels are
pre-quantised so the Editor's floor-rounded RGB565 matches LVGL's fill of the
capsule (see generate_card_icons.match_lvgl_rgb565).
"""
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ui/xml/images/flashlight_hint_chevron.png"
WIDTH, HEIGHT, SCALE = 20, 12, 8
CAPSULE, STROKE = (0x26, 0x26, 0x26), (0xFF, 0xFF, 0xFF)


def match_lvgl_rgb565(tile):
    five = [-(-(v >> 3) * 255 // 31) for v in range(256)]
    six = [-(-(v >> 2) * 255 // 63) for v in range(256)]
    return tile.point(five + six + five)


def draw():
    big = Image.new("RGB", (WIDTH * SCALE, HEIGHT * SCALE), CAPSULE)
    canvas = ImageDraw.Draw(big)
    width = 3 * SCALE
    inset = width / 2 + SCALE
    apex = (WIDTH * SCALE / 2, inset)
    left = (inset, HEIGHT * SCALE - inset)
    right = (WIDTH * SCALE - inset, HEIGHT * SCALE - inset)
    canvas.line([left, apex, right], fill=STROKE, width=width, joint="curve")
    for x, y in (left, right, apex):
        r = width / 2
        canvas.ellipse([x - r, y - r, x + r, y + r], fill=STROKE)
    return match_lvgl_rgb565(big.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS))


if __name__ == "__main__":
    draw().save(OUT)
    print(f"{OUT.relative_to(ROOT)}: {OUT.stat().st_size} bytes")
