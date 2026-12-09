"""Generate the breathing W2 ripple; C is exported by LVGL Pro.

UI-4 (12/09): the 12/03 W2 direction is three closed, gently wavy water
ripples, thick and bright inside, thin and dark outside, following the UI-3
breathing icon.  One opaque 220x220 RGB565 tile on black is baked; the
training page stretches it between 140 and 220 px (inhale expands, exhale
contracts), and the home page shows it at 180 px.  The file name stays out of
the EZIP globs so the image can be scaled on the device.
"""
from pathlib import Path
import math

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "ui/xml/images/breathing_ripple.png"
SIZE, SCALE = 220, 4
# (radius, stroke width, colour, phase) from inside out.
RINGS = [(64, 7.0, (0x4B, 0x9A, 0xAF), 0.0),
         (84, 4.0, (0x2F, 0x67, 0x78), 1.9),
         (103, 2.5, (0x1D, 0x43, 0x4F), 3.7)]


def ring_points(radius, phase, offset, steps=720):
    """Wavy closed outline, shifted radially by offset px (stroke edge)."""
    centre = SIZE * SCALE / 2
    points = []
    for i in range(steps):
        angle = 2 * math.pi * i / steps
        r = radius * (1 + 0.045 * math.sin(3 * angle + phase) + 0.022 * math.sin(5 * angle + 2.3 * phase)) + offset
        points.append((centre + r * SCALE * math.cos(angle), centre + r * SCALE * math.sin(angle)))
    return points


def draw():
    big = Image.new("RGB", (SIZE * SCALE, SIZE * SCALE), (0, 0, 0))
    canvas = ImageDraw.Draw(big)
    for radius, width, colour, phase in reversed(RINGS):
        # A filled band between two offset outlines avoids polyline join seams.
        canvas.polygon(ring_points(radius, phase, width / 2), fill=colour)
        canvas.polygon(ring_points(radius, phase, -width / 2), fill=(0, 0, 0))
    return big.resize((SIZE, SIZE), Image.Resampling.LANCZOS)


if __name__ == "__main__":
    draw().save(OUT)
    print(f"{OUT.relative_to(ROOT)}: {OUT.stat().st_size} bytes")
