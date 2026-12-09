"""Generate the baked countdown preset dials; C is exported by LVGL Pro.

UI batch 6 (12/09): the dashed preset ring stays (R5 decision) but is baked
into two opaque 104x104 RGB565 tiles instead of an lv_scale drawn at runtime.
Geometry follows the previous XML: a 90 px inner-round scale inset by 7 px,
30 ticks, every 5th one longer, 2 px wide.
"""
from pathlib import Path
import math

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ui/xml/images"
SIZE, SCALE = 104, 4
SURFACE, PRESSED = (0x19, 0x1C, 0x20), (0x30, 0x35, 0x3C)
TICK, ACCENT = (0x73, 0x79, 0x80), (0x00, 0x8C, 0xFF)
VARIANTS = {"countdown_dial": (SURFACE, TICK), "countdown_dial_pressed": (PRESSED, ACCENT)}


def draw(fill, tick):
    big = SIZE * SCALE
    image = Image.new("RGB", (big, big), (0, 0, 0))
    canvas = ImageDraw.Draw(image)
    canvas.ellipse([0, 0, big - 1, big - 1], fill=fill)
    centre, outer = big / 2, 45 * SCALE
    for index in range(30):
        length = (6 if index % 5 == 0 else 4) * SCALE
        angle = math.radians(270 + index * 12)
        dx, dy = math.cos(angle), math.sin(angle)
        canvas.line([(centre + dx * outer, centre + dy * outer),
                     (centre + dx * (outer - length), centre + dy * (outer - length))],
                    fill=tick, width=2 * SCALE)
    return image.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


for name, (fill, tick) in VARIANTS.items():
    path = OUT / f"{name}.png"
    draw(fill, tick).save(path)
    print(f"{path.relative_to(ROOT)}: {path.stat().st_size} bytes")
