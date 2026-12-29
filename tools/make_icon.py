#!/usr/bin/env python3
"""Draws the application icon and writes assets/icon/RoyalCheckers.icns.

The icon is drawn here from basic shapes (a walnut tile, a maple-and-walnut checker corner, and a
red king), so it is original work dedicated to the public domain (CC0 1.0). Needs Pillow
(`python3 -m pip install pillow`) and macOS's `iconutil`. Output is deterministic.

Usage: python3 tools/make_icon.py [output.icns]   (default: assets/icon/RoyalCheckers.icns)
"""
import math
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw

SIZE = 1024
SCALE = 3  # drawn 3x larger, then reduced, for smooth edges


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def rounded_mask(size, radius):
    mask = Image.new("L", (size, size), 0)
    ImageDraw.Draw(mask).rounded_rectangle((0, 0, size - 1, size - 1), radius, fill=255)
    return mask


def gradient_disc(image, cx, cy, radius, light, dark, highlight=(-0.3, -0.35)):
    """A disc shaded like turned wood: light toward the upper left, dark at the rim."""
    draw = ImageDraw.Draw(image)
    steps = 90
    for i in range(steps):
        t = i / (steps - 1)
        r = radius * (1 - t)
        ox = cx + highlight[0] * radius * t
        oy = cy + highlight[1] * radius * t
        draw.ellipse((ox - r, oy - r, ox + r, oy + r), fill=lerp(dark, light, t ** 0.8))


def draw_icon():
    s = SIZE * SCALE
    unit = s / 1024
    base = Image.new("RGB", (s, s), (0x2F, 0x1A, 0x0E))
    draw = ImageDraw.Draw(base)

    # Walnut tile with a subtle diagonal sheen.
    for y in range(s):
        draw.line((0, y, s, y), fill=lerp((0x6D, 0x3F, 0x24), (0x2F, 0x1A, 0x0E), y / s))

    # A checkerboard corner in maple and walnut behind the piece.
    board = 4
    cell = 256 * unit
    for row in range(board):
        for col in range(board):
            x0, y0 = col * cell, row * cell
            if (row + col) % 2 == 0:
                draw.rectangle((x0, y0, x0 + cell, y0 + cell), fill=(0xD9, 0xB5, 0x74))
            else:
                draw.rectangle((x0, y0, x0 + cell, y0 + cell), fill=(0x57, 0x30, 0x1B))
    # Darken toward the bottom so the piece stands out.
    shade = Image.new("L", (s, s))
    shade_draw = ImageDraw.Draw(shade)
    for y in range(s):
        shade_draw.line((0, y, s, y), fill=int(150 * (y / s) ** 1.2))
    base = Image.composite(Image.new("RGB", (s, s), (0x1C, 0x0F, 0x08)), base, shade)

    cx, cy = s / 2, s * 0.52
    radius = 330 * unit

    # Shadow, then the red piece with its rings.
    shadow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse((cx - radius, cy - radius + 36 * unit, cx + radius, cy + radius + 36 * unit),
                                   fill=(0, 0, 0, 120))
    base = Image.alpha_composite(base.convert("RGBA"), shadow).convert("RGB")
    gradient_disc(base, cx, cy, radius, (0xC9, 0x3E, 0x33), (0x6E, 0x15, 0x10))
    draw = ImageDraw.Draw(base)
    for r_frac, colour, width in ((0.83, (255, 255, 255), 5), (0.58, (0, 0, 0), 5)):
        r = radius * r_frac
        draw.ellipse((cx - r, cy - r, cx + r, cy + r), outline=colour, width=int(width * unit))
    # Dotted rim: the Red piece's mark in the game.
    rim = radius * 0.93
    for i in range(48):
        a = 2 * math.pi * i / 48
        dx, dy = cx + rim * math.cos(a), cy + rim * math.sin(a)
        d = 6 * unit
        draw.ellipse((dx - d, dy - d, dx + d, dy + d), fill=(255, 235, 215))

    # Gold crown on the piece.
    def pt(x, y):
        return (cx + x * unit, cy + y * unit)

    crown = [pt(-190, 110), pt(-210, -110), pt(-100, -20), pt(0, -150), pt(100, -20),
             pt(210, -110), pt(190, 110)]
    draw.polygon(crown, fill=(0xF0, 0xD7, 0x9C), outline=(0xB0, 0x86, 0x32))
    draw.line(crown + [crown[0]], fill=(0xB0, 0x86, 0x32), width=int(9 * unit), joint="curve")
    for x in (-210, 0, 210):
        y = -110 if x else -150
        r = 20 * unit
        draw.ellipse((cx + x * unit - r, cy + y * unit - r, cx + x * unit + r, cy + y * unit + r),
                     fill=(0xFF, 0xE9, 0xB0), outline=(0xB0, 0x86, 0x32), width=int(5 * unit))

    # Rounded-square tile with a transparent margin, as macOS icons have.
    icon = base.resize((SIZE, SIZE), Image.LANCZOS).convert("RGBA")
    margin = 40
    tile = icon.resize((SIZE - 2 * margin, SIZE - 2 * margin), Image.LANCZOS)
    mask = rounded_mask((SIZE - 2 * margin) * SCALE, 185 * SCALE).resize(tile.size, Image.LANCZOS)
    out = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    out.paste(tile, (margin, margin), mask)
    return out


def main():
    target = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/icon/RoyalCheckers.icns")
    target.parent.mkdir(parents=True, exist_ok=True)
    master = draw_icon()
    with tempfile.TemporaryDirectory() as tmp:
        iconset = Path(tmp) / "RoyalCheckers.iconset"
        iconset.mkdir()
        for base_size in (16, 32, 128, 256, 512):
            master.resize((base_size, base_size), Image.LANCZOS).save(iconset / f"icon_{base_size}x{base_size}.png")
            master.resize((base_size * 2, base_size * 2), Image.LANCZOS).save(
                iconset / f"icon_{base_size}x{base_size}@2x.png")
        subprocess.run(["iconutil", "-c", "icns", str(iconset), "-o", str(target)], check=True)
    print(f"wrote {target}")


if __name__ == "__main__":
    main()
