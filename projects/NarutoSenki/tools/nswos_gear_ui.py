#!/usr/bin/env python3
"""Install the official NSWOS gear UI art (HUD gold button, gear slots, gear icons, item buttons).

The earlier pipeline (build_nswos_ui.py sections 4-6) redrew these as custom gold medallions,
a coin pill and gold-rimmed slots. The user wants the NSWOS originals (2026-11-29):
  - HUD gold button  = NSWOS InGame/shop_icon.png (dark pill, white money bag)
  - HUD gear slots   = NSWOS UI/gearbg.png (dark parallelograms under the chakra bar)
  - shop gear icons  = NSWOS GearUI/gear_00..08.png (price baked in)
  - item buttons 2-4 = NSWOS UI/item2..4.png (176 px)
Gears 09-11 (Akatsuki Cloak, Flying Raijin Kunai, Sage Scroll) do not exist in NSWOS: their
shop icon is composed on an official NSWOS disc (icon painted over, price plate kept) with the
existing gear art.

Usage: python3 tools/nswos_gear_ui.py
"""
from __future__ import annotations

import shutil
from pathlib import Path

import numpy as np
from PIL import Image

TOOLS = Path(__file__).resolve().parent
PROJECT = TOOLS.parent
RES = PROJECT / "Resources"
NSWOS = RES.parents[3] / "raw_assets" / "nswos_1.0.2_extracted"
if not NSWOS.exists():
    NSWOS = Path("/Users/zero/Projects/NARSEN/raw_assets/nswos_1.0.2_extracted")
GEAR_UI = NSWOS / "Standalone_PNG" / "UI" / "GearUI"
IN_GAME = NSWOS / "Standalone_PNG" / "UI" / "InGame"
SLICED_UI = NSWOS / "Sliced_Sprites" / "UI" / "Plist" / "UI"
OUT = RES / "UI" / "NSWOS"


def copy(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)
    print("[GEAR_UI]", dst.relative_to(PROJECT))


def blank_disc(template: int) -> Image.Image:
    """Official NSWOS disc `template` with its icon painted over by the disc's own radial
    colour (sampled just outside the icon); rim and the baked price plate are kept."""
    img = Image.open(GEAR_UI / f"gear_{template:02d}.png").convert("RGBA")
    a = np.asarray(img).astype(np.float32)
    h, w = a.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    cx, cy = (w - 1) / 2, (h - 1) / 2
    r = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
    R = min(w, h) / 2
    icon_r = R * 0.70
    price_top = h * 0.74  # the price plate starts here: keep it
    ring = a[(r > icon_r) & (r < icon_r + 4) & (yy < price_top)]
    outer = np.median(ring, axis=0)
    centre = outer * 0.55 + np.array([255, 255, 255, 255]) * 0.0
    centre[3] = 255
    out = a.copy()
    mask = (r <= icon_r) & (yy < price_top)
    t = (r / icon_r)[..., None]
    grad = centre * (1 - t) + outer * t
    out[mask] = grad[mask]
    return Image.fromarray(out.clip(0, 255).astype(np.uint8), "RGBA")


def composed_icon(idx: int) -> Image.Image:
    disc = blank_disc(6 if idx % 3 == 0 else 7)  # green discs: 500 / 1000 price plates
    art = Image.open(RES / "Gears" / f"gear_{idx:02d}.png").convert("RGBA")
    if art.getbbox():
        art = art.crop(art.getbbox())
    k = 70 / max(art.size)
    art = art.resize((round(art.width * k), round(art.height * k)), Image.Resampling.LANCZOS)
    disc.alpha_composite(art, ((124 - art.width) // 2, 14 + (72 - art.height) // 2))
    return disc


def main() -> int:
    copy(IN_GAME / "shop_icon.png", OUT / "hud" / "shop_icon.png")
    copy(SLICED_UI / "gearbg.png", OUT / "hud" / "gear_slot.png")
    for n in (2, 3, 4):
        copy(SLICED_UI / f"item{n}.png", OUT / "hud" / f"item{n}.png")
    for i in range(9):
        copy(GEAR_UI / f"gear_{i:02d}.png", OUT / "shop" / f"gear_{i:02d}.png")
    for i in (9, 10, 11):
        dst = OUT / "shop" / f"gear_{i:02d}.png"
        composed_icon(i).save(dst, optimize=True)
        print("[GEAR_UI]", dst.relative_to(PROJECT), "(composed)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
