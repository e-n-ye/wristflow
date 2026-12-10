"""Build the README media from host LVGL renders.

Every screen is pasted pixel-for-pixel (390x450) onto a plain background; nothing
is scaled, retouched or redrawn. The boot animation GIF is assembled from frames
dumped by `boot_splash_ui <renders> <frames>`.

    uv run --no-project --with pillow==11.3.0 python scripts/readme_media.py \
        --renders <host build>/renders --frames <frame dir> --ota <ota png dir> --out docs/media
"""
import argparse
import hashlib
import json
from pathlib import Path

from PIL import Image

W, H, GAP, PAD = 390, 450, 24, 24
BACKGROUND = (28, 30, 33)

SHEETS = {
    "watchfaces.png": (4, ["apps_large", "apps_stack", "apps_mark", "apps_simple"]),
    "home-cards.png": (3, ["home_cards_steps_countdown_breathing", "product_cards_1", "product_cards_3"]),
    "control-notify.png": (3, ["navigation_control_center", "notify_grouped_list", "notify_detail"]),
    "menus.png": (3, ["product_grid", "product_list", "settings_root"]),
    "apps.png": (4, ["weather_current_sunny", "activity-overview", "breathing_inhale_large", "countdown_running",
                     "stopwatch_paused_laps", "alarm_list", "compass_north", "2048-play"]),
    "aod.png": (3, ["aod_resident_large", "aod_resident_stack", "aod_resident_mark"]),
    "ota.png": (3, ["ota:wait-i", "ota:receive-i", "ota:success-i"]),
}


def source(name, renders, ota):
    if name.startswith("ota:"):
        return ota / (name[4:] + ".png")
    return renders / (name + ".ppm")


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def sheet(columns, paths, out):
    rows = (len(paths) + columns - 1) // columns
    image = Image.new("RGB", (PAD * 2 + columns * W + (columns - 1) * GAP,
                              PAD * 2 + rows * H + (rows - 1) * GAP), BACKGROUND)
    for i, path in enumerate(paths):
        screen = Image.open(path).convert("RGB")
        if screen.size != (W, H):
            raise SystemExit(f"{path}: expected {W}x{H}, got {screen.size}")
        image.paste(screen, (PAD + (i % columns) * (W + GAP), PAD + (i // columns) * (H + GAP)))
    image.save(out, optimize=True)
    return image.size


def boot_gif(frames_dir, out):
    paths = sorted(frames_dir.glob("frame_*.ppm"))
    if not paths:
        raise SystemExit(f"no frame_*.ppm in {frames_dir}")
    frames = [Image.open(p).convert("RGB") for p in paths]
    black = Image.new("RGB", (W, H), (0, 0, 0))
    frames.append(black)
    durations = [40] * len(paths) + [700]
    palette = [f.quantize(colors=128, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE) for f in frames]
    palette[0].save(out, save_all=True, append_images=palette[1:], duration=durations, loop=0, optimize=True,
                    disposal=1)
    return paths


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--renders", type=Path, required=True)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--ota", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    record = {}
    for name, (columns, screens) in SHEETS.items():
        paths = [source(s, args.renders, args.ota) for s in screens]
        size = sheet(columns, paths, args.out / name)
        record[name] = {"size": list(size), "sources": [{"name": p.name, "sha256": sha(p)} for p in paths]}
    frames = boot_gif(args.frames, args.out / "boot-splash.gif")
    record["boot-splash.gif"] = {"size": [W, H], "frames": len(frames), "frame_ms": 40, "tail_black_ms": 700,
                                 "first": frames[0].name, "last": frames[-1].name}
    for name in record:
        path = args.out / name
        record[name].update(bytes=path.stat().st_size, sha256=sha(path))
    print(json.dumps(record, indent=1, ensure_ascii=False))


if __name__ == "__main__":
    main()
