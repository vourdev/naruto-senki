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


def blank_disc(template: int, icon_r_frac: float = 0.80) -> Image.Image:
    """Official NSWOS disc `template` with its icon painted over by the disc's own radial
    colour (sampled just outside the icon); rim and the baked price plate are kept."""
    img = Image.open(GEAR_UI / f"gear_{template:02d}.png").convert("RGBA")
    a = np.asarray(img).astype(np.float32)
    h, w = a.shape[:2]
    yy, xx = np.mgrid[0:h, 0:w]
    cx, cy = (w - 1) / 2, (h - 1) / 2
    r = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
    R = min(w, h) / 2
    icon_r = R * icon_r_frac
    price_top = h * 0.74  # the price plate starts here: keep it
    ring = a[(r > icon_r) & (r < icon_r + 4) & (yy < price_top)]
    outer = np.median(ring, axis=0)
    centre = outer * 0.55
    centre[3] = 255
    out = a.copy()
    mask = (r <= icon_r) & (yy < price_top)
    t = (r / icon_r)[..., None]
    grad = centre * (1 - t) + outer * t
    out[mask] = grad[mask]
    return Image.fromarray(out.clip(0, 255).astype(np.uint8), "RGBA")


GENERATED_09_11 = Path("/Users/zero/Projects/NARSEN/raw_assets/branding/gear_icons/gear_09_11_raw.png")
GENERATED_12_14 = Path("/Users/zero/Projects/NARSEN/raw_assets/branding/gear_icons/gear_12_14_raw.png")


def key_white(tile: Image.Image, clean_enclosed_holes: bool = False) -> Image.Image:
    """White background connected to the tile border -> transparent (optional small pure-white ring holes)."""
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
    if clean_enclosed_holes:
        # Remove small enclosed pure-white holes (e.g. kunai ring/ribbon loops) while preserving cream/paper tones.
        pure_white = (a[..., :3].min(axis=2) >= 244) & (~seen)
        visited = np.zeros((h, w), bool)
        for sy in range(h):
            for sx in range(w):
                if not pure_white[sy, sx] or visited[sy, sx]:
                    continue
                comp = []
                cq = deque([(sy, sx)])
                visited[sy, sx] = True
                while cq:
                    y, x = cq.popleft()
                    comp.append((y, x))
                    for ny, nx in ((y + 1, x), (y - 1, x), (y, x + 1), (y, x - 1)):
                        if 0 <= ny < h and 0 <= nx < w and not visited[ny, nx] and pure_white[ny, nx]:
                            visited[ny, nx] = True
                            cq.append((ny, nx))
                if len(comp) <= (h * w) * 0.04:
                    for py, px in comp:
                        seen[py, px] = True
    a[seen, 3] = 0
    img = Image.fromarray(a, "RGBA")
    return img.crop(img.getbbox()) if img.getbbox() else img


def split_sheet_3(sheet: Image.Image) -> list[Image.Image]:
    """Split a 3-tile horizontal white-bg sheet along pure-white vertical column gaps."""
    rgb = np.asarray(sheet.convert("RGB"))
    w = sheet.width
    nonwhite = (rgb.min(axis=2) < 235).sum(axis=0)
    cuts = []
    for target in (w // 3, (2 * w) // 3):
        cand = [x for x in range(max(0, target - w // 10), min(w, target + w // 10)) if nonwhite[x] == 0]
        cuts.append(cand[len(cand) // 2] if cand else target)
    return [
        sheet.crop((0, 0, cuts[0], sheet.height)),
        sheet.crop((cuts[0], 0, cuts[1], sheet.height)),
        sheet.crop((cuts[1], 0, w, sheet.height)),
    ]


def gear_art(idx: int) -> Image.Image:
    """ChatGPT sheets (09-11 & 12-14), else old art."""
    if 9 <= idx <= 11 and GENERATED_09_11.exists():
        tiles = split_sheet_3(Image.open(GENERATED_09_11).convert("RGBA"))
        return key_white(tiles[idx - 9], clean_enclosed_holes=(idx == 10))
    if 12 <= idx <= 14 and GENERATED_12_14.exists():
        tiles = split_sheet_3(Image.open(GENERATED_12_14).convert("RGBA"))
        return key_white(tiles[idx - 12], clean_enclosed_holes=(idx == 12))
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


def legacy_small_icon(idx: int) -> Image.Image:
    """34x34 clean fallback in Resources/Gears/gear_{idx:02d}.png (no neon blur)."""
    art = gear_art(idx)
    k = 32 / max(art.size)
    art = art.resize((max(1, round(art.width * k)), max(1, round(art.height * k))), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (34, 34), (0, 0, 0, 0))
    canvas.alpha_composite(art, ((34 - art.width) // 2, (34 - art.height) // 2))
    return canvas


def composed_icon(idx: int) -> Image.Image:
    # Active gears (idx == 12) use the red active 500 disc (template 3); passives use green 500 (6) or 1000 (7)
    tmpl = 3 if idx == 12 else (6 if idx % 3 == 0 else 7)
    disc = blank_disc(tmpl, icon_r_frac=0.84 if idx >= 12 else 0.80)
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
    for i in (9, 10, 11, 12, 13, 14):
        dst = OUT / "shop" / f"gear_{i:02d}.png"
        composed_icon(i).save(dst, optimize=True)
        print("[GEAR_UI]", dst.relative_to(PROJECT), "(composed)")
        small = OUT / "hud" / f"smallgear_{i:02d}.png"
        small_icon(i).save(small, optimize=True)
        print("[GEAR_UI]", small.relative_to(PROJECT))
        if i >= 12:
            legacy_small_icon(i).save(RES / "Gears" / f"gear_{i:02d}.png", optimize=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
