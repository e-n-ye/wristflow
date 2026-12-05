"""Render the approved UI-3 drawings with Pillow 13.0.0."""

import argparse
from math import cos, pi, radians, sin
from pathlib import Path

from PIL import Image, ImageDraw

DATA = Path(__file__).resolve().parent / 'data/menu-icons'
SIZES = (56, 88)
PLATE = '#1A1A1A'
PRESSED_PLATE = '#303030'
UNIT = 12
EDGE = 56 * UNIT

# Only these four masks were rendered at 8x the target size in the samples.
ORIGINAL_MASKS = {'standing', 'steps', 'battery', 'blood_oxygen'}
PALETTE = {
    'countdown': '#F5B048', 'stopwatch': '#79A5FF', 'heart_rate': '#FF597D',
    'battery': '#46D88D', 'flashlight': '#FFDA66', 'settings': '#A8AFBF',
    'blood_oxygen': '#E85BC6', 'stress': '#B58AF4', 'steps': '#4BC9B4',
    'weather': '#59B8FF', 'sleep': '#8077EB', 'alarm': '#FF884A',
    'watchfaces': '#DBDFE7', 'calories': '#F4584C', 'standing': '#9BCF7A',
    'active_minutes': '#E887AE',
}
# These six designs sit outside the Product launcher. Generate them on demand.
OTHER = {'watchfaces', 'battery', 'steps', 'standing', 'calories', 'active_minutes'}


def scale(*coords):
    return tuple(round(value * UNIT) for value in coords)


def draw_breathing(tile, background):
    draw = ImageDraw.Draw(tile)
    rings = ((16.45, 2.15, '#2E5F6D'), (12.0, 2.8, '#3C7C8E'), (6.9, 3.6, '#4B9AAF'))
    for i, (radius, weight, color) in enumerate(rings):
        outer, inner = [], []
        for step in range(180):
            angle = step * 2 * pi / 180
            offset = (.31 * cos(4 * angle + .58 * i) + .32 * sin(3 * angle - .4 * i)
                      + .17 * cos(2 * angle + .23 * i))
            x, y = cos(angle), sin(angle)
            outer.append(scale(28 + (radius + offset) * x, 28 + (radius + offset) * y))
            inner.append(scale(28 + (radius + offset - weight) * x, 28 + (radius + offset - weight) * y))
        draw.polygon(outer, fill=color)
        draw.polygon(inner, fill=background)


def draw_compass(tile, _background):
    draw = ImageDraw.Draw(tile)
    blue = '#4878DA'
    north, left, right, south = (scale(*point) for point in ((35.4, 20.6), (24, 24), (32, 32), (20.6, 35.4)))
    draw.ellipse(scale(11.55, 11.55, 44.45, 44.45), outline=blue, width=round(3.4 * UNIT))
    draw.polygon((left, right, south), fill='#8A94A9')
    draw.polygon((north, left, right), fill=blue)


def round_arc(draw, radius, width, sweep, color):
    x, y = (EDGE - 1) / (2 * UNIT), 35.5
    outer = radius + width / 2
    draw.arc(scale(x - outer, y - outer, x + outer, y + outer), 180, 180 + sweep,
             fill=color, width=round(width * UNIT))
    for angle in (180, 180 + sweep):
        px = x + radius * cos(radians(angle))
        py = y + radius * sin(radians(angle))
        half = width / 2
        draw.ellipse(scale(px - half, py - half, px + half, py + half), fill=color)


def draw_activity(tile, _background):
    glyph = Image.new('RGBA', tile.size)
    draw = ImageDraw.Draw(glyph)
    rings = ((15.0, 82, '#F97316', '#492819'), (9.9, 57, '#E2DB48', '#3D3B1A'),
             (4.8, 36, '#38BDF8', '#163847'))
    width = 3.25
    for radius, percent, color, track in rings:
        round_arc(draw, radius, width, 180, track)
        round_arc(draw, radius, width, 180 * percent / 100, color)
    factor = .69 * 56 / (2 * rings[0][0] + width)
    enlarged = 2 * round(EDGE * factor / 2)
    inset = (enlarged - EDGE) // 2
    glyph = glyph.resize((enlarged, enlarged), Image.Resampling.BICUBIC)
    glyph = glyph.crop((inset, inset, inset + EDGE, inset + EDGE))
    tile.paste(glyph.convert('RGB'), (0, 0), glyph.getchannel('A'))


def draw_game(tile, background):
    draw = ImageDraw.Draw(tile)
    for i in range(4):
        x, y = 12 + (i % 2) * 17, 12 + (i // 2) * 17
        draw.rounded_rectangle(scale(x, y, x + 15, y + 15), radius=2 * UNIT,
                               fill='#C9A574' if i < 3 else '#5A4C38')
    with Image.open(DATA / 'game_2048_digits.png') as digits:
        tile.paste(background, (0, 0), digits)


DRAWINGS = {
    'activity': draw_activity, 'breathing': draw_breathing,
    'compass': draw_compass, 'game_2048': draw_game,
}


def render_icon(name, size, pressed=False):
    background = PRESSED_PLATE if pressed else PLATE
    edge = size * 8 if name in ORIGINAL_MASKS else EDGE
    tile = Image.new('RGB', (edge, edge))
    ImageDraw.Draw(tile).ellipse((0, 0, edge - 1, edge - 1), fill=background)
    if name in DRAWINGS:
        DRAWINGS[name](tile, background)
    else:
        with Image.open(DATA / f'{name}.png') as mask:
            tile.paste(PALETTE[name], (0, 0), mask.resize(tile.size, Image.Resampling.BICUBIC))
    return tile.resize((size, size), Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--all-icons', action='store_true', help='Include the six designs outside the Product launcher.')
    args = parser.parse_args()
    names = DRAWINGS.keys() | PALETTE.keys()
    if not args.all_icons:
        names -= OTHER
    args.output.mkdir(parents=True, exist_ok=True)
    for name in sorted(names):
        for size in SIZES:
            for pressed in (False, True):
                state = '_pressed' if pressed else ''
                render_icon(name, size, pressed).save(args.output / f'menu_{name}_{size}{state}.png')


if __name__ == '__main__':
    main()
