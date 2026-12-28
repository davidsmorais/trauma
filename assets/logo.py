#!/usr/bin/env python3
"""Draws logo.png and logo.txt: the wordmark in OpenMono Kinky, bleeding, in ordered dither.

Same method as app/dither.blood: a grid of blood density, turned into four inks by an 8x8 Bayer
matrix. Needs Pillow. Run it from anywhere.
"""
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

HERE = Path(__file__).parent
FONT = HERE / "fonts" / "OpenMonoKinky-Bold.ttf"
INKS = [(11, 7, 8), (122, 16, 34), (200, 20, 47), (255, 66, 88)]
W, H, PX = 184, 72, 7

BAYER = [[0]]
while len(BAYER) < 8:
    n = len(BAYER)
    BAYER = [[4 * BAYER[y % n][x % n] + [[0, 2], [3, 1]][y // n][x // n] for x in range(2 * n)] for y in range(2 * n)]


def field(w, h, size, top):
    """Blood density from 0 to 3 on a grid of w by h."""
    font = ImageFont.truetype(str(FONT), size * 4)
    big = Image.new("L", (w * 4, h * 4))
    draw = ImageDraw.Draw(big)
    box = draw.textbbox((0, 0), "TRAUMA", font=font)
    draw.text(((w * 4 - box[2] - box[0]) / 2, top * 4 - box[1]), "TRAUMA", font=font, fill=255)
    mask = big.resize((w, h), Image.BOX).load()
    d = [[0.0] * w for _ in range(h)]
    base = max(y for y in range(h) for x in range(w) if mask[x, y] > 127)

    def put(x, y, v):
        if 0 <= x < w and 0 <= y < h:
            d[y][x] = max(d[y][x], v)

    def ball(cx, cy, r, peak):
        for y in range(int(cy - r) - 1, int(cy + r) + 2):
            for x in range(int(cx - r) - 1, int(cx + r) + 2):
                dx, dy = (x - cx) / r, (y - cy) / r
                if dx * dx + dy * dy <= 1:
                    put(x, y, max(peak - math.hypot(dx + 0.35, dy + 0.4) * 1.25, 1.1))

    for y in range(h):
        for x in range(w):
            glow = 0.5 * (1 - math.hypot((x - w / 2) / (w * 0.52), (y - top - size * 0.35) / (h * 0.62)))
            put(x, y, max(glow, 0))
            if mask[x, y] > 127:
                put(x, y, 3.05 - 1.3 * (y - top) / max(base - top, 1))

    dice = random.Random(13)
    feet = [x for x in range(w) if mask[x, base - 1] > 127]
    last = -9
    for x in feet:
        if x - last < size * 0.09 or dice.random() < 0.35:
            continue
        last = x
        long = dice.uniform(0.12, 1) ** 1.5 * (h - base - 5)
        thick = size * dice.uniform(0.016, 0.034)
        for y in range(base - 1, int(base + long) + 1):
            half = thick * (0.7 + 1.5 * (1 - (y - base) / max(long, 1)) ** 3)
            for dx in range(-int(half) - 1, int(half) + 2):
                if abs(dx) <= half:
                    put(x + dx, y, 2.1 - 0.7 * abs(dx) / max(half, 0.1))
        ball(x, base + long, max(thick * 1.9, 0.9), 3.0)
    return d


def main():
    d = field(W, H, 46, 12)
    small = Image.new("RGB", (W, H))
    for y in range(H):
        for x in range(W):
            whole = min(int(d[y][x]), 3)
            up = whole < 3 and d[y][x] - whole > (BAYER[y % 8][x % 8] + 0.5) / 64
            small.putpixel((x, y), INKS[whole + up])
    small.resize((W * PX, H * PX), Image.NEAREST).quantize(4).save(HERE / "logo.png", optimize=True)

    # Letters are about twice as tall as wide, so every line covers two rows.
    w, h = 104, 44
    d = field(w, h, 27, 3)
    ramp = "  .:=+*#%@"
    lines = []
    for y in range(0, h, 2):
        cells = [max(d[y][x], d[y + 1][x]) for x in range(w)]
        lines.append("".join(" " if v < 0.8 else ramp[min(int(v / 3 * 9), 9)] for v in cells).rstrip())
    left = min(len(l) - len(l.lstrip()) for l in lines if l)
    (HERE / "logo.txt").write_text("\n".join(l[left:] for l in lines).strip("\n") + "\n")


if __name__ == "__main__":
    main()
