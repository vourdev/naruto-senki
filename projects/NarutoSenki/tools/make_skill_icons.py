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


def _find_workspace() -> Path:
    # the workspace raw_assets holds the NSWOS extract; a project-local raw_assets folder does not
    for parent in TOOLS_DIR.parents:
        if (parent / "raw_assets" / "nswos_1.0.2_extracted").is_dir():
            return parent
    for parent in TOOLS_DIR.parents:
        if (parent / "raw_assets").is_dir():
            return parent
    return TOOLS_DIR.parent.parent.parent.parent


WORKSPACE = _find_workspace()
NSWOS_RING_SRC = (
    WORKSPACE
    / "raw_assets"
    / "nswos_1.0.2_extracted"
    / "Standalone_PNG"
    / "UI"
    / "SkillButton"
    / "BijuuNaruto_skill1.png"
)
S = 176
C = (S - 1) / 2.0


def official_ring() -> Image.Image:
    if NSWOS_RING_SRC.exists():
        icon = Image.open(NSWOS_RING_SRC).convert("RGBA").resize((S, S), Image.Resampling.LANCZOS)
        px = icon.load()
        for y in range(S):
            for x in range(S):
                r = math.hypot(x - C, y - C)
                k = min(1.0, max(0.0, (r - 64.4) / 4.0))
                px[x, y] = px[x, y][:3] + (int(px[x, y][3] * k),)
        return icon

    f = L.read_sheet(RES / "UI" / "HUD.plist")["Jiraiya_skill3"]
    small = Image.new("RGBA", (f.src_w, f.src_h))
    small.alpha_composite(f.img, (int(f.place_x), int(f.place_y)))
    icon = small.resize((S, S), Image.Resampling.LANCZOS)
    px = icon.load()
    for y in range(S):
        for x in range(S):
            r = math.hypot(x - C, y - C)
            k = min(1.0, max(0.0, (r - 64.4) / 4.0))
            px[x, y] = px[x, y][:3] + (int(px[x, y][3] * k),)
    return icon


def glass_overlay() -> Image.Image | None:
    """Glass dome (white gloss on the upper half, dark rim under the ring) as an RGBA layer.

    The empty official button is that layer composited over an 80% black disc, so the layer is
    recovered as alpha g = (A - 0.8) / 0.2 and colour = RGB * A / g, kept inside the ring.
    Official icons draw it on top of the jutsu art; drawing the art over it looks flat."""
    import numpy as np

    if not NSWOS_RING_SRC.exists():
        return None
    t = np.asarray(Image.open(NSWOS_RING_SRC).convert("RGBA").resize((S, S), Image.Resampling.LANCZOS)).astype(float) / 255
    a = t[..., 3]
    g = np.clip((a - 0.8) / 0.2, 0, 1)
    rgb = np.clip(t[..., :3] * a[..., None] / np.maximum(g, 1e-3)[..., None], 0, 1)
    yy, xx = np.mgrid[0:S, 0:S]
    g = g * np.clip((65.5 - np.hypot(xx - C, yy - C)) / 1.5, 0, 1)
    return Image.fromarray((np.dstack([rgb, g]) * 255).round().astype("uint8"), "RGBA")


def tiles(sheet: Image.Image, n: int) -> list[Image.Image]:
    import numpy as np

    im = sheet.convert("RGB")
    arr = np.asarray(im)
    h, w, _ = arr.shape
    nonwhite = (arr[:, :, 0] < 245) | (arr[:, :, 1] < 245) | (arr[:, :, 2] < 245)

    def find_segs(col_mask):
        res, x = [], 0
        while x < len(col_mask):
            if col_mask[x]:
                s = x
                while x < len(col_mask) and col_mask[x]:
                    x += 1
                if x - s > 40:
                    res.append((s, x))
            x += 1
        return res

    segs = find_segs(nonwhite.any(axis=0))
    if len(segs) != n:
        # Handle connected horizontal grid borders by scanning interior middle band or equal buckets
        segs = find_segs(nonwhite[h // 3 : (2 * h) // 3, :].any(axis=0))
    if len(segs) != n:
        step = w / n
        segs = [(int(round(i * step)), int(round((i + 1) * step))) for i in range(n)]

    out = []
    for s, e in segs[:n]:
        sub = nonwhite[:, s:e]
        rows = sub.any(axis=1)
        if not rows.any():
            continue
        top = int(np.argmax(rows))
        bot = int(h - np.argmax(rows[::-1]))
        # Strip square black grid outline inside tile if continuous dark frame borders all 4 edges
        cw = e - s
        ch = bot - top
        tile_arr = arr[top:bot, s:e]
        dark = (tile_arr[:, :, 0] < 80) & (tile_arr[:, :, 1] < 80) & (tile_arr[:, :, 2] < 80)
        if ch > 80 and cw > 80 and dark[2:8, cw // 4 : (3 * cw) // 4].mean() > 0.65:
            margin = max(10, int(min(cw, ch) * 0.03))
            top = min(bot - 20, top + margin)
            bot = max(top + 20, bot - margin)
            s = min(e - 20, s + margin)
            e = max(s + 20, e - margin)
            sub2 = nonwhite[top:bot, s:e]
            r2 = sub2.any(axis=1)
            c2 = sub2.any(axis=0)
            if r2.any() and c2.any():
                top2, bot2 = top + int(np.argmax(r2)), bot - int(np.argmax(r2[::-1]))
                s2, e2 = s + int(np.argmax(c2)), e - int(np.argmax(c2[::-1]))
                top, bot, s, e = top2, bot2, s2, e2
        crop = im.crop((s, top, e, bot))
        side = max(crop.width, crop.height)
        pad = int(side * 0.04)
        canvas = Image.new("RGB", (side + 2 * pad, side + 2 * pad), (255, 255, 255))
        canvas.paste(crop, (pad + (side - crop.width) // 2, pad + (side - crop.height) // 2))
        out.append(canvas)
    return out


def icon(art: Image.Image, ring: Image.Image) -> Image.Image:
    ss = 2
    big = art.resize((S * ss, S * ss), Image.Resampling.LANCZOS).convert("RGBA")
    box = lambda r: (ss * (C - r), ss * (C - r), ss * (C + r) + ss, ss * (C + r) + ss)
    mask = Image.new("L", big.size, 0)
    ImageDraw.Draw(mask).ellipse(box(68.2), fill=255)
    vig = Image.new("L", big.size, 0)
    ImageDraw.Draw(vig).ellipse(box(56.0), fill=255)
    vig = vig.filter(ImageFilter.GaussianBlur(20))
    shaded = Image.composite(big, Image.blend(big, Image.new("RGBA", big.size, (0, 0, 0, 255)), 0.45), vig)
    shaded.putalpha(mask)
    out = Image.new("RGBA", (S, S))
    out.alpha_composite(shaded.resize((S, S), Image.Resampling.LANCZOS))
    glass = glass_overlay()
    if glass is not None:
        out.alpha_composite(glass)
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
