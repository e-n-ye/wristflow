"""Render the R5 component card icons with Pillow; C is exported by LVGL Pro.

UI batch 6b (12/09). Each card app gets two opaque 56 x 56 RGB565 tiles:

* card_icon_<app>.png        neutral card: the finished UI-3 icon (#1A1A1A
                             plate) baked onto the card surface #191C20;
* card_icon_<app>_white.png  colour card: the same UI-3 outline in white,
                             plate removed, longest side 35 px, baked onto
                             the app's card colour.
12/10 round fix: the component editor's 126 px cards use the same two styles
at 28 x 28 (card_icon_<app>_28 / card_icon_<app>_white_28) instead of glyphs.

CARD_COLORS mirrors the `color` field of ui/runtime/app_registry.c; keep
both in sync when a card colour changes.
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw

from generate_menu_icons import DATA, EDGE, PALETTE, PLATE, draw_breathing

ROOT = Path(__file__).resolve().parents[1]
SURFACE = '#191C20'
SIZE, SCALE, WHITE_EDGE = 56, 8, 35
CARD_COLORS = {
    'heart_rate': '#EF4770', 'battery': '#10B981', 'blood_oxygen': '#EF4770',
    'stress': '#38BDF8', 'steps': '#E2DB48', 'standing': '#10D6B0',
    'calories': '#F97316', 'active_minutes': '#38BDF8', 'weather': '#38BDF8',
    'sleep': '#388BFA', 'alarm': '#38BDF8', 'countdown': '#008CFF',
    'breathing': '#0867C6',
}


def mask(name, size=SIZE):
    if name == 'breathing':
        # Breathing is drawn, not a mask: its three closed ripples become the shape.
        tile = Image.new('RGB', (EDGE, EDGE))
        draw_breathing(tile, '#000000')
        shape = tile.convert('L').point(lambda v: 255 if v else 0)
        return shape.resize((size * SCALE,) * 2, Image.Resampling.BICUBIC)
    with Image.open(DATA / f'{name}.png') as source:
        return source.convert('L').resize((size * SCALE,) * 2, Image.Resampling.BICUBIC)


def neutral(name, size=SIZE):
    edge = size * SCALE
    tile = Image.new('RGB', (edge, edge), SURFACE)
    ImageDraw.Draw(tile).ellipse((0, 0, edge - 1, edge - 1), fill=PLATE)
    if name == 'breathing':
        art = Image.new('RGB', (EDGE, EDGE), PLATE)
        draw_breathing(art, PLATE)
        tile.paste(art.resize((edge, edge), Image.Resampling.BICUBIC), (0, 0), mask(name, size))
    else:
        tile.paste(PALETTE[name], (0, 0), mask(name, size))
    return tile.resize((size, size), Image.Resampling.LANCZOS)


def white(name, size=SIZE):
    edge = size * SCALE
    shape = mask(name, size)
    shape = shape.crop(shape.getbbox())
    factor = WHITE_EDGE * size / SIZE * SCALE / max(shape.size)
    shape = shape.resize((round(shape.width * factor), round(shape.height * factor)),
                         Image.Resampling.BICUBIC)
    tile = Image.new('RGB', (edge, edge), CARD_COLORS[name])
    tile.paste('#FFFFFF', ((edge - shape.width) // 2, (edge - shape.height) // 2), shape)
    return tile.resize((size, size), Image.Resampling.LANCZOS)


def match_lvgl_rgb565(tile):
    """Pre-quantise so the editor's RGB565 export equals LVGL's own fill colour.

    The LVGL Pro converter rounds each channel as floor(v * max / 255), while
    LVGL fills the card with v >> shift. For a few surfaces (#191C20, the card
    colours) the two differ by one step, which shows as a faint square around
    the baked icon. Store ceil(q * 255 / max) with q = v >> shift instead.
    """
    five = [-(-(v >> 3) * 255 // 31) for v in range(256)]
    six = [-(-(v >> 2) * 255 // 63) for v in range(256)]
    return tile.point(five + six + five)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'ui/xml/images')
    args = parser.parse_args()
    for name in sorted(CARD_COLORS):
        match_lvgl_rgb565(neutral(name)).save(args.output / f'card_icon_{name}.png')
        match_lvgl_rgb565(white(name)).save(args.output / f'card_icon_{name}_white.png')
        match_lvgl_rgb565(neutral(name, 28)).save(args.output / f'card_icon_{name}_28.png')
        match_lvgl_rgb565(white(name, 28)).save(args.output / f'card_icon_{name}_white_28.png')
        print(f'card_icon_{name}[_white][_28].png')


if __name__ == '__main__':
    main()
