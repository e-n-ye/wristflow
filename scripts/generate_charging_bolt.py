"""Generate the insertion-charging bolt images; C is exported by LVGL Pro.

UI batch 8 (12/09): the R5 C layout uses an angular bolt that is not in the
icon font.  Its outline was measured from artifacts/ui-mockups-r5 (bolt box
x174-219, y68-124 on the 390x450 screen).  Two opaque RGB565 tiles on black are
baked: success green and danger red.  The image is placed at (172, 66).
"""
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ui/xml/images"
ORIGIN, WIDTH, HEIGHT, SCALE = (172, 66), 50, 62, 8
OUTLINE = [(192, 68), (217.5, 68), (204.8, 88), (220, 88), (185, 125.5), (190, 102), (173.5, 102)]
VARIANTS = {"charging_bolt": (0x22, 0xD3, 0xA6), "charging_bolt_fault": (0xFF, 0x4D, 0x4F)}


def match_lvgl_rgb565(tile):
    five = [-(-(v >> 3) * 255 // 31) for v in range(256)]
    six = [-(-(v >> 2) * 255 // 63) for v in range(256)]
    return tile.point(five + six + five)


def draw(colour):
    big = Image.new("RGB", (WIDTH * SCALE, HEIGHT * SCALE), (0, 0, 0))
    points = [((x - ORIGIN[0]) * SCALE, (y - ORIGIN[1]) * SCALE) for x, y in OUTLINE]
    ImageDraw.Draw(big).polygon(points, fill=colour)
    return match_lvgl_rgb565(big.resize((WIDTH, HEIGHT), Image.Resampling.BOX))


if __name__ == "__main__":
    for name, colour in VARIANTS.items():
        path = OUT / f"{name}.png"
        draw(colour).save(path)
        print(f"{path.relative_to(ROOT)}: {path.stat().st_size} bytes")
