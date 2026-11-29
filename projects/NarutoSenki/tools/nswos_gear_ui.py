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
new art generated with ChatGPT in the NSWOS gear style
(raw_assets/branding/gear_icons/gear_09_11_raw.png; fallback: old gear art).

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
    icon_r = R * 0.80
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


GENERATED = Path("/Users/zero/Projects/NARSEN/raw_assets/branding/gear_icons/gear_09_11_raw.png")


def key_white(tile: Image.Image) -> Image.Image:
    """White background connected to the tile border -> transparent (enclosed white kept)."""
    from collections import deque
    a = np.asarray(tile.convert("RGBA")).copy()
    h, w = a.shape[:2]
    light = (a[..., :3].min(axis=2) >= 235)
    seen = np.zeros((h, w), bool)
    q = deque([(y, x) for y in range(h) for x in (0, w - 1)] + [(y, x) for x in range(w) for y in (0, h - 1)])
    while q:
        y, x = q.popleft()
        if y < 0 or x < 0 or y >= h or x >= w or seen[y, x] or not light[y, x]:
            continue
        seen[y, x] = True
        q.extend(((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)))
    a[seen, 3] = 0
    img = Image.fromarray(a, "RGBA")
    return img.crop(img.getbbox()) if img.getbbox() else img


def gear_art(idx: int) -> Image.Image:
    """ChatGPT sheet (3 tiles: 09 cloak, 10 Flying Raijin kunai, 11 sage scroll), else old art."""
    if GENERATED.exists():
        sheet = Image.open(GENERATED).convert("RGBA")
        tw = sheet.width // 3
        return key_white(sheet.crop(((idx - 9) * tw, 0, (idx - 8) * tw, sheet.height)))
    art = Image.open(RES / "Gears" / f"gear_{idx:02d}.png").convert("RGBA")
    return art.crop(art.getbbox()) if art.getbbox() else art


def small_icon(idx: int) -> Image.Image:
    """HUD small gear (50x42 canvas, art in 40x40 at (5,1), like the NSWOS smallgear files)."""
    art = gear_art(idx)
    k = 40 / max(art.size)
    art = art.resize((max(1, round(art.width * k)), max(1, round(art.height * k))), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (50, 42), (0, 0, 0, 0))
    canvas.alpha_composite(art, (5 + (40 - art.width) // 2, 1 + (40 - art.height) // 2))
    return canvas


def composed_icon(idx: int) -> Image.Image:
    disc = blank_disc(6 if idx % 3 == 0 else 7)  # green discs: 500 / 1000 price plates
    art = gear_art(idx)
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
        small = OUT / "hud" / f"smallgear_{i:02d}.png"
        small_icon(i).save(small, optimize=True)
        print("[GEAR_UI]", small.relative_to(PROJECT))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
