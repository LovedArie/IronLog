#!/usr/bin/env python3
"""Make the Android launcher icon: a white barbell on the app's blue.

Output: android/res/mipmap-<density>/ic_launcher.png (48, 72, 96, 144, 192 px)

Drawn 4x too big and scaled down, so the edges are smooth.
Needs Pillow:  pip install pillow

Usage: python3 tools/make_android_icon.py       (run from the repo root)
"""
from pathlib import Path

from PIL import Image, ImageDraw

BLUE = (47, 91, 208, 255)      # Theme.primary (light)
WHITE = (255, 255, 255, 255)
SIZES = {"mdpi": 48, "hdpi": 72, "xhdpi": 96, "xxhdpi": 144, "xxxhdpi": 192}
BIG = 768                      # drawing size


def draw_icon() -> Image.Image:
    img = Image.new("RGBA", (BIG, BIG), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    u = BIG / 48               # one unit = 1 px of the 48 px icon
    d.rounded_rectangle([2 * u, 2 * u, 46 * u, 46 * u], radius=10 * u, fill=BLUE)

    def bar(x0, y0, x1, y1, r):
        d.rounded_rectangle([x0 * u, y0 * u, x1 * u, y1 * u], radius=r * u, fill=WHITE)

    bar(9, 22.5, 39, 25.5, 1.5)        # the bar
    bar(12, 13, 16.5, 35, 1.8)         # big plates
    bar(31.5, 13, 36, 35, 1.8)
    bar(8, 17, 11, 31, 1.4)            # small plates
    bar(37, 17, 40, 31, 1.4)
    return img


def main() -> None:
    icon = draw_icon()
    for density, px in SIZES.items():
        folder = Path("android/res") / f"mipmap-{density}"
        folder.mkdir(parents=True, exist_ok=True)
        icon.resize((px, px), Image.LANCZOS).save(folder / "ic_launcher.png", optimize=True)
        print(f"{folder / 'ic_launcher.png'}  {px} x {px}")


if __name__ == "__main__":
    main()
