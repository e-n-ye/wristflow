"""Render the approved 12/09 R6 "Y" settings icons with Pillow 13.0.0.

Each icon is a 56 x 56 opaque RGB bitmap: a colored symbol (longest side
38 px) baked onto the list row surface, so the round plate disappears into
the row. Two variants per icon: normal (#191C20) and pressed (#30353C).
The watch face and battery symbols reuse the UI-3 menu drawings from
generate_menu_icons.py; the other six are drawn here.
"""

import argparse
from math import cos, radians, sin
from pathlib import Path

from PIL import Image, ImageDraw

from generate_menu_icons import render_icon

PLATE = '#1A1A1A'
BACKGROUNDS = {'': '#191C20', '_pressed': '#30353C'}
PALETTE = {
    'watchfaces': '#DBDFE7', 'display': '#F2CB63', 'sound': '#50C7AD',
    'notifications': '#79A5FF', 'layout': '#B58AF4', 'battery': '#46D88D',
    'system': '#A8AFBF', 'about': '#9CB0D4',
    # Added in UI batch 2: the R6 mockups never showed these two rows.
    'dnd': '#8077EB', 'keys': '#FF884A',
}
FROM_MENU = {'watchfaces', 'battery'}


def rgb(color):
    return tuple(bytes.fromhex(color.lstrip('#')))


def draw_symbol(name):
    """Draw at 4x on the dark plate, then downsample to 56 px."""
    n = 4
    image = Image.new('RGB', (56 * n, 56 * n))
    draw = ImageDraw.Draw(image)

    def box(x, y, r, b):
        return tuple(v * n for v in (x, y, r, b))

    def poly(points, fill):
        draw.polygon([(x * n, y * n) for x, y in points], fill=fill)

    def oval(x, y, r, b, fill):
        draw.ellipse(box(x, y, r, b), fill=fill)

    color = PALETTE[name]
    oval(0, 0, 56, 56, PLATE)
    if name == 'display':
        oval(18, 18, 38, 38, color)
        for angle in range(0, 360, 45):
            dx, dy = cos(radians(angle)), sin(radians(angle))
            draw.line([(round(n * (28 + r * dx)), round(n * (28 + r * dy))) for r in (13, 16)], color, 3 * n)
    elif name == 'sound':
        poly([(12, 24), (18, 24), (27, 16), (27, 40), (18, 32), (12, 32)], color)
        draw.arc(box(22, 18, 37, 38), 300, 60, fill=color, width=3 * n)
        draw.arc(box(17, 13, 44, 43), 310, 50, fill=color, width=3 * n)
    elif name == 'notifications':
        oval(17, 14, 39, 38, color)
        oval(24, 12, 32, 20, color)
        poly([(17, 26), (39, 26), (43, 39), (13, 39)], color)
        oval(24, 39, 32, 45, color)
    elif name == 'layout':
        for a in (13, 24, 35):
            for b in (13, 24, 35):
                draw.rectangle(box(a, b, a + 8, b + 8), fill=color)
    elif name == 'system':
        draw.arc(box(13, 13, 43, 43), 300, 240, fill=color, width=5 * n)
        draw.rectangle(box(26, 11, 30, 28), fill=color)
    elif name == 'dnd':
        oval(12, 12, 44, 44, color)
        oval(22, 6, 50, 34, PLATE)
    elif name == 'keys':
        draw.ellipse(box(12, 12, 44, 44), outline=color, width=4 * n)
        oval(21, 21, 35, 35, color)
    elif name == 'about':
        oval(12, 12, 44, 44, color)
        oval(25, 18, 31, 24, PLATE)
        draw.rectangle(box(26, 27, 30, 37), fill=PLATE)
    return image.resize((56, 56), Image.Resampling.LANCZOS)


def source(name):
    if name in FROM_MENU:
        return render_icon(name, 56)
    return draw_symbol(name)


def symbol_mask(name):
    """Recover symbol coverage from the plate image and scale it to 38 px."""
    src = source(name)
    plate = 26
    channels = rgb(PALETTE[name])
    channel = max(range(3), key=channels.__getitem__)
    peak = channels[channel]
    mask = Image.new('L', (56, 56))
    for y in range(8, 48):
        for x in range(8, 48):
            value = max(0, min(255, round(255 * (src.getpixel((x, y))[channel] - plate) / (peak - plate))))
            mask.putpixel((x, y), value if value >= 6 else 0)
    mask = mask.crop(mask.getbbox())
    factor = 38 / max(mask.size)
    return mask.resize(tuple(round(d * factor) for d in mask.size), Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--output', required=True, type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for name in PALETTE:
        mask = symbol_mask(name)
        for suffix, background in BACKGROUNDS.items():
            image = Image.new('RGB', (56, 56), background)
            image.paste(PALETTE[name], ((56 - mask.width) // 2, (56 - mask.height) // 2), mask)
            image.save(args.output / f'settings_{name}_56{suffix}.png', optimize=False)


if __name__ == '__main__':
    main()
