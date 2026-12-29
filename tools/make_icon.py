#!/usr/bin/env python3
"""Draws the application icon and compiles it for macOS.

Writes assets/icon/RoyalCheckers.icon (an Icon Composer document: a full-bleed checkerboard layer
and a red crowned piece layer, which macOS masks, shades and lights itself) and compiles it with
Xcode's `actool` into assets/icon/Assets.car (used by macOS 26 and later) and
assets/icon/RoyalCheckers.icns (the fallback for older releases). The compiled files are
committed so building the app needs only the Command Line Tools, not Xcode.

The icon is drawn here from basic shapes, so it is original work dedicated to the public domain
(CC0 1.0). Needs Pillow (`python3 -m pip install pillow`) and Xcode. Output is deterministic.

Usage: python3 tools/make_icon.py
"""
import json
import math
import shutil
import subprocess
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

SIZE = 1024
SCALE = 2  # drawn at twice the size, then reduced, for smooth edges
NAME = "RoyalCheckers"
OUT = Path(__file__).resolve().parent.parent / "assets" / "icon"


def lerp(a, b, t):
    return tuple(int(round(a[i] + (b[i] - a[i]) * t)) for i in range(3))


def board_layer():
    """A full-bleed maple and walnut board. macOS rounds the corners, so none are drawn."""
    s = SIZE * SCALE
    image = Image.new("RGB", (s, s))
    draw = ImageDraw.Draw(image)
    cells = 4
    cell = s // cells
    for row in range(cells):
        for col in range(cells):
            light = (row + col) % 2 == 0
            top, bottom = ((0xF2, 0xD6, 0x9E), (0xE0, 0xBC, 0x78)) if light else (
                (0x6D, 0x3F, 0x24), (0x52, 0x2D, 0x19))
            for y in range(cell):
                draw.line((col * cell, row * cell + y, (col + 1) * cell, row * cell + y),
                          fill=lerp(top, bottom, y / cell))
    # The mask is the share of the board kept: 100% at the centre, about 72% at the edges.
    vignette = Image.new("L", (s, s), 0)
    vdraw = ImageDraw.Draw(vignette)
    for i in range(60):
        r = s * (0.95 - i * 0.008)
        vdraw.ellipse((s / 2 - r, s / 2 - r, s / 2 + r, s / 2 + r), fill=int(185 + i * 1.2))
    vignette = vignette.filter(ImageFilter.GaussianBlur(s * 0.03))
    image = Image.composite(image, Image.new("RGB", (s, s), (0x12, 0x09, 0x04)), vignette)
    return image.resize((SIZE, SIZE), Image.LANCZOS).convert("RGBA")


def piece_layer():
    """The red crowned piece on a transparent background, centred in the safe area."""
    s = SIZE * SCALE
    unit = s / 1024
    image = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    cx, cy = s / 2, s / 2
    radius = 300 * unit

    # Turned-wood body: a radial gradient lit from the upper left.
    body = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    bdraw = ImageDraw.Draw(body)
    light, dark = (0xCF, 0x45, 0x38), (0x6E, 0x15, 0x10)
    steps = 120
    for i in range(steps):
        t = i / (steps - 1)
        r = radius * (1 - t)
        ox, oy = cx - 0.32 * radius * t, cy - 0.36 * radius * t
        bdraw.ellipse((ox - r, oy - r, ox + r, oy + r), fill=lerp(dark, light, t ** 0.8) + (255,))
    mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask).ellipse((cx - radius, cy - radius, cx + radius, cy + radius), fill=255)
    image.paste(body, (0, 0), mask)

    draw = ImageDraw.Draw(image)
    for frac, colour, width in ((0.84, (255, 255, 255, 230), 5), (0.60, (0, 0, 0, 150), 5)):
        r = radius * frac
        draw.ellipse((cx - r, cy - r, cx + r, cy + r), outline=colour, width=int(width * unit))
    rim = radius * 0.93  # dotted rim: the Red piece's mark in the game
    for i in range(48):
        a = 2 * math.pi * i / 48
        x, y, d = cx + rim * math.cos(a), cy + rim * math.sin(a), 6 * unit
        draw.ellipse((x - d, y - d, x + d, y + d), fill=(255, 235, 215, 255))

    def pt(x, y):
        return (cx + x * unit, cy + y * unit)

    crown = [pt(-185, 105), pt(-205, -105), pt(-98, -18), pt(0, -145), pt(98, -18),
             pt(205, -105), pt(185, 105)]
    gold, edge = (0xF0, 0xD7, 0x9C, 255), (0xB0, 0x86, 0x32, 255)
    draw.polygon(crown, fill=gold)
    draw.line(crown + [crown[0]], fill=edge, width=int(9 * unit), joint="curve")
    for x in (-205, 0, 205):
        y = -105 if x else -145
        r = 20 * unit
        draw.ellipse((cx + x * unit - r, cy + y * unit - r, cx + x * unit + r, cy + y * unit + r),
                     fill=(0xFF, 0xE9, 0xB0, 255), outline=edge, width=int(5 * unit))
    return image.resize((SIZE, SIZE), Image.LANCZOS)


def write_icon_document(directory):
    assets = directory / "Assets"
    if directory.exists():
        shutil.rmtree(directory)
    assets.mkdir(parents=True)
    board_layer().save(assets / "board.png")
    piece_layer().save(assets / "piece.png")
    document = {
        "fill": {"solid": "srgb:0.32157,0.17647,0.09804,1.00000"},
        # Topmost group first: the piece sits over the board.
        "groups": [
            {"layers": [{"image-name": "piece.png", "name": "piece", "glass": False}],
             "shadow": {"kind": "neutral", "opacity": 0.55},
             "translucency": {"enabled": False, "value": 0.5}},
            {"layers": [{"image-name": "board.png", "name": "board", "glass": False}],
             "shadow": {"kind": "none", "opacity": 0.0}},
        ],
        "supported-platforms": {"squares": ["macOS"]},
    }
    (directory / "icon.json").write_text(json.dumps(document, indent=2) + "\n")


def main():
    icon_dir = OUT / f"{NAME}.icon"
    write_icon_document(icon_dir)
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(
            ["xcrun", "actool", str(icon_dir), "--compile", tmp, "--output-format",
             "human-readable-text", "--notices", "--warnings", "--errors",
             "--output-partial-info-plist", f"{tmp}/partial.plist", "--app-icon", NAME,
             "--include-all-app-icons", "--enable-on-demand-resources", "NO",
             "--development-region", "en", "--target-device", "mac",
             "--minimum-deployment-target", "26.0", "--platform", "macosx"],
            check=True)
        for produced in ("Assets.car", f"{NAME}.icns"):
            shutil.copy(Path(tmp) / produced, OUT / produced)
    print(f"wrote {icon_dir}, {OUT / 'Assets.car'}, {OUT / (NAME + '.icns')}")


if __name__ == "__main__":
    main()
