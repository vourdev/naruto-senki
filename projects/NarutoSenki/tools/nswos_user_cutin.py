#!/usr/bin/env python3
"""NSWOS-style ougi CutIn (Resources/OugisNSWOS/<Hero>_CutIn.png, 467x360) from user art.

Uses raw_assets/branding/heroes/<Hero>.png and its eye point / scale in tools/user_hero_faces.json
(same data nswos_heroes.py uses). The face is placed where the official NSWOS CutIns put it and
clipped by the NSWOS CutIn silhouette (diagonal left edge, open top).

Usage: python3 tools/nswos_user_cutin.py <Hero> [<Hero> ...]
"""

from __future__ import annotations

import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
OUT = PROJECT_ROOT / "Resources" / "OugisNSWOS"
USER_HEROES = PROJECT_ROOT.parent.parent.parent / "raw_assets" / "branding" / "heroes"
SIZE = (467, 360)
EYES = (300.0, 135.0)   # eye centre in the official NSWOS CutIns
SCALE = 1.6             # CutIn px per avatar px (official face width ~75 px)


def silhouette() -> Image.Image:
    """Diagonal left edge from (30, 70) to (205, 360), everything right of it, soft edge."""
    m = Image.new("L", SIZE, 0)
    ImageDraw.Draw(m).polygon([(30, 0), (467, 0), (467, 360), (205, 360), (30, 70)], fill=255)
    return m.filter(ImageFilter.GaussianBlur(1.2))


def build(hero: str) -> Path:
    faces = json.loads((TOOLS_DIR / "user_hero_faces.json").read_text(encoding="utf-8"))
    ex, ey, s = faces[hero][:3]
    art = Image.open(USER_HEROES / f"{hero}.png").convert("RGBA")
    if art.getbbox():
        art = art.crop(art.getbbox())
    k = SCALE / s
    art = art.resize((max(1, round(art.width * k)), max(1, round(art.height * k))), Image.Resampling.LANCZOS)
    layer = Image.new("RGBA", SIZE, (0, 0, 0, 0))
    layer.paste(art, (round(EYES[0] - ex * k), round(EYES[1] - ey * k)), art)
    alpha = Image.composite(layer.getchannel("A"), Image.new("L", SIZE, 0), silhouette())
    layer.putalpha(alpha)
    dst = OUT / f"{hero}_CutIn.png"
    layer.save(dst, optimize=True)
    return dst


if __name__ == "__main__":
    for h in sys.argv[1:]:
        print("[NSWOS_CUTIN]", build(h).relative_to(PROJECT_ROOT))
