"""Generate the seven weather condition bitmaps (UI batch 4, weather A).

Drawn at 4x on opaque black and downsampled, matching the R5 reference sheet
(artifacts/ui-mockups-r5/weather-icons-sheet.png). Outputs
ui/xml/images/weather_icon_{kind}_{size}.png; C is exported by LVGL Pro.
"""
import argparse
from math import cos, radians, sin
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
BLACK = '#000000'
SUN, SKY, ICE, GRAY = '#F5B048', '#59B8FF', '#DBDFE7', '#A3A3A3'
# kind -> OpenWeatherMap codes, documented in core/weather.c forecast_icon().
KINDS = ('sun', 'part', 'cloud', 'rain', 'storm', 'snow', 'fog')
SIZES = (48, 32)


def weather_icon(kind, size):
    n = 4
    image = Image.new('RGB', (48 * n, 48 * n), BLACK)
    draw = ImageDraw.Draw(image)

    def xy(points):
        return [(round(n * x), round(n * y)) for x, y in points]

    def line(points, color, width=3):
        draw.line(xy(points), fill=color, width=round(width * n))

    def ellipse(x, y, r, b, color):
        draw.ellipse((x * n, y * n, r * n, b * n), fill=color)

    def cloud(y, color, x=0):
        ellipse(5 + x, 17 + y, 20 + x, 33 + y, color)
        ellipse(12 + x, 9 + y, 35 + x, 33 + y, color)
        ellipse(26 + x, 16 + y, 43 + x, 33 + y, color)
        draw.rectangle(((12 + x) * n, (22 + y) * n, (36 + x) * n, (33 + y) * n), fill=color)

    def sun(cx, cy, r):
        ellipse(cx - r, cy - r, cx + r, cy + r, SUN)
        for degrees in range(0, 360, 45):
            a = radians(degrees)
            line([(cx + q * cos(a), cy + q * sin(a)) for q in (r + 3, r + 7)], SUN, 2)

    if kind == 'sun':
        sun(24, 24, 11)
    elif kind == 'part':
        sun(17, 17, 7)
        cloud(6, SKY, x=1)
    elif kind == 'cloud':
        cloud(4, GRAY)
    elif kind == 'rain':
        cloud(-7, SKY)
        for x, y in [(13, 30), (24, 33), (35, 30)]:
            ellipse(x - 4, y + 5, x + 3, y + 13, SKY)
            draw.polygon(xy([(x + 4, y), (x + 3, y + 10), (x - 4, y + 9), (x - 3, y + 6)]), fill=SKY)
    elif kind == 'storm':
        cloud(-6, GRAY)
        draw.polygon(xy([(23, 22), (34, 22), (28, 30), (36, 30), (17, 46), (21, 36), (13, 36)]), fill=SUN)
    elif kind == 'snow':
        cloud(-8, ICE)
        for x in (15, 33):
            for angle in (0, 60, 120):
                dx, dy = cos(radians(angle)) * 5.5, sin(radians(angle)) * 5.5
                line([(x - dx, 37 - dy), (x + dx, 37 + dy)], ICE, 2.5)
    elif kind == 'fog':
        cloud(-4, GRAY)
        draw.rectangle((0, 22 * n, 48 * n - 1, 48 * n - 1), fill=BLACK)
        line([(6, 29), (42, 29)], ICE, 6)
        line([(10, 39), (38, 39)], GRAY, 6)
    else:
        raise ValueError(kind)
    return image.resize((size, size), Image.Resampling.LANCZOS)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'ui/xml/images')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for kind in KINDS:
        for size in SIZES:
            path = args.output / f'weather_icon_{kind}_{size}.png'
            weather_icon(kind, size).save(path)
            print(f'{path.name}: {path.stat().st_size} bytes')


if __name__ == '__main__':
    main()
