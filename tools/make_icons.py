"""Draw the web app's icons (a white dumbbell on IronLog blue) into web/icons/.

    python tools/make_icons.py

Needs Pillow (pip install pillow). The PNGs are committed, so the build
does not need this script; run it only to change the icon.

The square is full-bleed with no transparency and the drawing stays inside
the middle 60 %: iOS and Android both cut their own corner shape out of it.
"""
from pathlib import Path

from PIL import Image, ImageDraw

BLUE = (47, 91, 208)      # Theme.primary (light)
WHITE = (255, 255, 255)
OUT = Path(__file__).resolve().parent.parent / "web" / "icons"
SIZES = {"ironlog-512.png": 512, "ironlog-192.png": 192, "apple-touch-icon.png": 180, "favicon-32.png": 32}


def draw(size: int) -> Image.Image:
    big = 1024                       # draw large, shrink once: smooth edges
    img = Image.new("RGB", (big, big), BLUE)
    d = ImageDraw.Draw(img)

    def bar(cx, half_w, half_h, r):
        d.rounded_rectangle([cx - half_w, big / 2 - half_h, cx + half_w, big / 2 + half_h], radius=r, fill=WHITE)

    bar(big / 2, 290, 34, 20)        # the handle
    for side in (-1, 1):
        bar(big / 2 + side * 190, 44, 190, 30)   # inner plate
        bar(big / 2 + side * 280, 36, 130, 26)   # outer plate
    return img.resize((size, size), Image.LANCZOS)


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for name, size in SIZES.items():
        draw(size).save(OUT / name, optimize=True)
        print("wrote", OUT / name)


if __name__ == "__main__":
    main()
