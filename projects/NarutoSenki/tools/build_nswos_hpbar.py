#!/usr/bin/env python3
"""NSWOS overhead HP bars (level circle + bar) for heroes, towers, summons and minions.

Writes Resources/UI/NSWOS/hpbar/<frame>.png under the BlackSoul frame names. HPBar registers
them over the BlackSoul hpBar/flogBar frames (nswos::registerHpBarFrames) and draws its art
node at kHpBarArtScale, so the NSWOS art keeps its full resolution.

Geometry (art px, bottom-left origin), mirrored in Classes/HPBar.cpp:
  hp_bottom1..6  290 x 74  level circle + trough, bar at (79, 23)
  hp_bottom      215 x 74  trough only (towers, monsters), bar at (4, 23)
  hp_bar[_b|_r]  206 x 26
  flog_bar_buttom 80 x 34  (BlackSoul spelling), flog_bar[_r] 72 x 26 at (4, 4)

Run:  python3 tools/build_nswos_hpbar.py      (from projects/NarutoSenki)
"""

from __future__ import annotations

import sys
from pathlib import Path

from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
SRC = (PROJECT_ROOT.parent.parent.parent / "raw_assets" / "nswos_1.0.2_extracted" / "Sliced_Sprites" / "UI"
       / "Plist" / "hpBar")
OUT = PROJECT_ROOT / "Resources" / "UI" / "NSWOS" / "hpbar"

# output name -> (source name, crop box or None)
FRAMES = {
    "hp_bottom.png": ("hp_bottom.png", (75, 0, 290, 74)),
    **{f"hp_bottom{n}.png": (f"hp_bottom{n}.png", None) for n in range(1, 7)},
    "hp_bar.png": ("hp_bar.png", None),
    "hp_bar_b.png": ("hp_bar_b.png", None),
    "hp_bar_r.png": ("hp_bar_r.png", None),
    "flog_bar_buttom.png": ("flog_bar_bottom.png", (0, 21, 80, 55)),
    "flog_bar.png": ("flog_bar.png", (4, 25, 76, 51)),
    "flog_bar_r.png": ("flog_bar_r.png", (4, 25, 76, 51)),
}


def main() -> int:
    if not SRC.exists():
        print(f"[NSWOS_HPBAR] source missing: {SRC}")
        return 1
    OUT.mkdir(parents=True, exist_ok=True)
    for out, (src, box) in FRAMES.items():
        im = Image.open(SRC / src).convert("RGBA")
        if box:
            im = im.crop(box)
        im.save(OUT / out, optimize=True)
        print(f"[NSWOS_HPBAR] {out} {im.size}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
