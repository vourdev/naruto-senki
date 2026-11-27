#!/usr/bin/env python3
"""Skill icons (UI/<Hero>_skill1..5.png, 44x44) from a generated sheet of 5 square tiles.

The sheet is a row of 5 square illustrations on a white background (ChatGPT, effect-only per the
user's rule). Each tile is cut out, masked to the icon circle with a soft inner vignette, and
framed with the ring of an official icon (UI.plist Jiraiya_skill3) so every icon matches.

Usage: python3 tools/make_skill_icons.py <Hero> <sheet.png> [--slots 1,2,3,4,5]
"""

from __future__ import annotations

import argparse
import math
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import import_lib as L  # noqa: E402

RES = TOOLS_DIR.parent / "Resources"
S = 44
C = (S - 1) / 2


def official_ring() -> Image.Image:
    f = L.read_sheet(RES / "UI.plist")["Jiraiya_skill3"]
    icon = Image.new("RGBA", (f.src_w, f.src_h))
    icon.alpha_composite(f.img, (int(f.place_x), int(f.place_y)))
    px = icon.load()
    for y in range(S):
        for x in range(S):
            r = math.hypot(x - C, y - C)
            k = min(1.0, max(0.0, (r - 16.1) / 1.0))
            px[x, y] = px[x, y][:3] + (int(px[x, y][3] * k),)
    return icon


def tiles(sheet: Image.Image, n: int) -> list[Image.Image]:
    im = sheet.convert("RGB")
    w, h = im.size
    px = im.load()
    cols = [any(sum(px[x, y]) < 700 for y in range(0, h, 4)) for x in range(w)]
    segs, x = [], 0
    while x < w:
        if cols[x]:
            s = x
            while x < w and cols[x]:
                x += 1
            if x - s > 50:
                segs.append((s, x))
        x += 1
    out = []
    for s, e in segs[:n]:
        rows = [any(sum(px[xx, y]) < 700 for xx in range(s, e, 4)) for y in range(h)]
        top, bot = rows.index(True), h - rows[::-1].index(True)
        side = min(e - s, bot - top)
        cx, cy = (s + e) // 2, (top + bot) // 2
        inset = int(side * 0.02)
        out.append(im.crop((cx - side // 2 + inset, cy - side // 2 + inset, cx + side // 2 - inset, cy + side // 2 - inset)))
    return out


def icon(art: Image.Image, ring: Image.Image) -> Image.Image:
    big = art.resize((S * 8, S * 8), Image.Resampling.LANCZOS).convert("RGBA")
    box = lambda r: (8 * (C - r), 8 * (C - r), 8 * (C + r) + 8, 8 * (C + r) + 8)
    mask = Image.new("L", big.size, 0)
    ImageDraw.Draw(mask).ellipse(box(16.9), fill=255)
    vig = Image.new("L", big.size, 0)
    ImageDraw.Draw(vig).ellipse(box(14), fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(20))
    shaded = Image.composite(big, Image.blend(big, Image.new("RGBA", big.size, (0, 0, 0, 255)), 0.45), vig)
    shaded.putalpha(mask)
    out = Image.new("RGBA", (S, S))
    out.alpha_composite(shaded.resize((S, S), Image.Resampling.LANCZOS))
    out.alpha_composite(ring)
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("hero")
    ap.add_argument("sheet", type=Path)
    ap.add_argument("--slots", default="1,2,3,4,5", help="skill slot of each tile, left to right")
    a = ap.parse_args()
    slots = [int(x) for x in a.slots.split(",")]
    ring = official_ring()
    parts = tiles(Image.open(a.sheet), len(slots))
    if len(parts) != len(slots):
        print(f"[SKILL_ICONS] expected {len(slots)} tiles, found {len(parts)}")
        return 1
    for slot, part in zip(slots, parts):
        dst = RES / "UI" / f"{a.hero}_skill{slot}.png"
        icon(part, ring).save(dst)
        print(f"[SKILL_ICONS] {dst.relative_to(RES.parent)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
