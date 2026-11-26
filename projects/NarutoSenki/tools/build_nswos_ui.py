#!/usr/bin/env python3
"""Build the NSWOS-style front-end UI assets (title, main menu, options, credits, loading).

NSWOS lays its UI out on a 640x352 design (FIXED_HEIGHT) and draws high-resolution art at a
per-sprite scale (e.g. backgrounds at 0.40). BlackSoul's design is 570x320, so every NSWOS
coordinate and scale is multiplied by K = 320/352.

Each asset is stored at DENSITY x its on-screen size (2x keeps it sharp on 1080p+ phones and
inside the 2048 texture limit). Very wide, soft assets (fog, brush) use a lower density.
The stored/raw ratio of every asset is written to:
  - lua/ui/NswosAssets.lua          (used by lua/ui/nswos.lua)
  - Classes/UI/NswosAssets.h        (used by Classes/UI/NswosTheme.hpp)
so runtime code only states the NSWOS scale it wants (nswos.scale(name, 0.40)).

Run:  python3 tools/build_nswos_ui.py         (from projects/NarutoSenki)
"""

from __future__ import annotations

import shutil
import sys
from pathlib import Path

from PIL import Image, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RESOURCES = PROJECT_ROOT / "Resources"
OUT_DIR = RESOURCES / "UI" / "NSWOS"
WORKSPACE = PROJECT_ROOT.parent.parent.parent
N1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted"
NL = WORKSPACE / "raw_assets" / "nswos_ninja_legends_extracted"

K = 320.0 / 352.0
DENSITY = 2.0
MAX_TEXTURE = 2048

S1 = N1 / "Standalone_PNG" / "UI"
P1 = N1 / "Sliced_Sprites" / "UI" / "Plist"
SL = NL / "Standalone_PNG"

# key: (source, largest NSWOS scale the asset is drawn at, density)
MANIFEST: dict[str, tuple[Path, float, float]] = {
    # title
    "title/logo_bg1": (SL / "Logo" / "logo_bg1.png", 0.40, DENSITY),
    "title/logo_bg2": (SL / "Logo" / "logo_bg2.png", 0.40, DENSITY),
    "title/cloud_l": (SL / "Logo" / "cLogo_l.png", 0.40, DENSITY),
    "title/cloud_r": (SL / "Logo" / "cLogo_r.png", 0.40, DENSITY),
    "title/mugen": (SL / "Logo" / "mugen.png", 0.23, DENSITY),
    "title/start": (SL / "Logo" / "start.png", 0.86, DENSITY),
    "title/start_blur": (SL / "Logo" / "start_blur.png", 0.96, DENSITY),
    # shared front-end chrome
    "menu/menu_bg": (S1 / "Background" / "menu_bg.png", 0.40, DENSITY),
    "menu/siluet_1": (S1 / "MainMenu" / "siluet_1.png", 0.378, DENSITY),
    "menu/siluet_2": (S1 / "MainMenu" / "siluet_2.png", 0.378, DENSITY),
    "menu/red_flare": (S1 / "MainMenu" / "redFlare.png", 0.60, DENSITY),
    "menu/title_main": (S1 / "MainMenu" / "MainMenu_text.png", 0.375, DENSITY),
    "menu/menu01": (S1 / "MainMenu" / "menu01_button.png", 0.655, DENSITY),
    "menu/menu02": (S1 / "MainMenu" / "menu02_button.png", 0.655, DENSITY),
    "menu/menu03": (S1 / "MainMenu" / "menu03_button.png", 0.655, DENSITY),
    "menu/menu04": (S1 / "MainMenu" / "menu04_button.png", 0.655, DENSITY),
    "menu/arrow_up": (SL / "UI" / "startMenu" / "arrowUp.png", 0.51, DENSITY),
    "menu/arrow_up_touch": (SL / "UI" / "startMenu" / "arrowUp_touch.png", 0.51, DENSITY),
    "menu/arrow_down": (SL / "UI" / "startMenu" / "arrowDown.png", 0.51, DENSITY),
    "menu/arrow_down_touch": (SL / "UI" / "startMenu" / "arrowDown_touch.png", 0.51, DENSITY),
    "menu/coming_soon": (S1 / "MainMenu" / "comingSoon.png", 0.40, DENSITY),
    "menu/back_btn": (SL / "UI" / "selectLayer" / "images" / "back_btn.png", 0.12, DENSITY),
    "menu/black_fog": (S1 / "Logo" / "black_fog.png", 1.0, 0.5),
    "menu/white_fog": (S1 / "Logo" / "white_fog.png", 1.1, 0.5),
    "menu/brush": (S1 / "MainMenu" / "brush.png", 0.62, 1.0),
    "menu/leaf_1": (SL / "UI" / "startMenu" / "leaf_1.png", 0.30, DENSITY),
    "menu/leaf_2": (SL / "UI" / "startMenu" / "leaf_2.png", 0.26, DENSITY),
    "menu/leaf_3": (SL / "UI" / "startMenu" / "leaf_3.png", 0.22, DENSITY),
    "menu/leaf_6": (SL / "UI" / "startMenu" / "leaf_6.png", 0.26, DENSITY),
    # loading spinner
    "menu/loading_1": (S1 / "Logo" / "loading_1.png", 0.13, DENSITY),
    "menu/loading_2": (S1 / "Logo" / "loading_2.png", 0.13, DENSITY),
    "menu/loading_3": (S1 / "Logo" / "loading_3.png", 0.11, DENSITY),
    # options panel (NSWOS pause assets)
    "options/panel": (P1 / "UIPause" / "notif_bg.png", 0.55, DENSITY),
    "options/music_on": (P1 / "UIPause" / "btn_music1.png", 0.60, DENSITY),
    "options/music_off": (P1 / "UIPause" / "btn_music2.png", 0.60, DENSITY),
    "options/voice_on": (P1 / "UIPause" / "btn_voice1.png", 0.60, DENSITY),
    "options/voice_off": (P1 / "UIPause" / "btn_voice2.png", 0.60, DENSITY),
    # game mode select
    "mode/bg": (S1 / "Background" / "gamemode_bg.png", 1.0, DENSITY),
    "mode/title": (SL / "UI" / "startMenu" / "gameMode.png", 0.375, DENSITY),
    "mode/frame": (S1 / "GameMode" / "mode_img.png", 0.32, DENSITY),
    "mode/card_1v1": (S1 / "GameMode" / "1.png", 0.32, DENSITY),
    "mode/card_2v2": (S1 / "GameMode" / "2.png", 0.32, DENSITY),
    "mode/card_3v3": (S1 / "GameMode" / "3.png", 0.32, DENSITY),
    "mode/card_4v4": (S1 / "GameMode" / "4.png", 0.32, DENSITY),
    "mode/card_clone": (S1 / "GameMode" / "5.png", 0.32, DENSITY),
    "mode/card_musou": (S1 / "GameMode" / "6.png", 0.32, DENSITY),
}

BRANDING = WORKSPACE / "raw_assets" / "branding"
NSWOS_CARD = (328, 496)  # size of the NSWOS mode cards; user cards are normalised to it
# user-made mode cards (no NSWOS equivalent): key -> source
USER_CARDS = {
    "mode/card_training": BRANDING / "mode_training_src.png",
    "mode/card_boss": BRANDING / "mode_boss.png",
}

# Game logo (火影战记), user-provided: raw_assets/branding/logo_title.png (transparent).
# Falls back to the old BlackSoul logo. It is fitted into the box the NSWOS logo art occupies.
LOGO_SOURCES = [BRANDING / "logo_title.png", RESOURCES / "logo.png"]
LOGO_BOX = (355.0, 161.0)  # NSWOS logo art at scale 0.40, in BlackSoul design units

FONT_SRC = NL / "_raw_assets" / "Fonts"


def store(key: str, src: Path, nswos_scale: float, density: float) -> float:
    im = Image.open(src).convert("RGBA")
    ratio = min(1.0, nswos_scale * K * density)
    w, h = max(1, round(im.width * ratio)), max(1, round(im.height * ratio))
    if max(w, h) > MAX_TEXTURE:
        raise SystemExit(f"[NSWOS_UI] {key}: {w}x{h} exceeds {MAX_TEXTURE}; lower its density")
    if (w, h) != im.size:
        im = im.resize((w, h), Image.Resampling.LANCZOS)
    out = OUT_DIR / f"{key}.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    im.save(out, optimize=True)
    return w / Image.open(src).width


def build_logo() -> float:
    src = next(p for p in LOGO_SOURCES if p.exists())
    im = Image.open(src).convert("RGBA")
    bbox = im.getbbox()
    if bbox:
        im = im.crop(bbox)
    display_h = min(LOGO_BOX[1], LOGO_BOX[0] * im.height / im.width)
    ratio = min(1.0, display_h * DENSITY / im.height)
    im = im.resize((round(im.width * ratio), round(im.height * ratio)), Image.Resampling.LANCZOS)
    pad = 24
    canvas = Image.new("RGBA", (im.width + 2 * pad, im.height + 2 * pad), (0, 0, 0, 0))
    canvas.alpha_composite(im, (pad, pad))
    (OUT_DIR / "title").mkdir(parents=True, exist_ok=True)
    canvas.save(OUT_DIR / "title" / "logo.png", optimize=True)
    canvas.filter(ImageFilter.GaussianBlur(6)).save(OUT_DIR / "title" / "logo_blur.png", optimize=True)
    print(f"[NSWOS_UI] logo from {src.relative_to(WORKSPACE)} -> {canvas.size}")
    # NSWOS draws its logo at scale 0.40 (bouncing to 0.43). Pick the ratio so that
    # nswos.scale('title/logo', 0.40) shows the logo art display_h units tall.
    return im.height * 0.40 * K / display_h


def card_alpha(im: Image.Image) -> Image.Image:
    """Make the solid black outside a card's rounded frame transparent (flood fill from the edges)."""
    im = im.convert("RGBA")
    if im.getchannel("A").getextrema()[0] < 255:
        return im  # already has transparency
    w, h = im.size
    dark = im.convert("L").point(lambda v: 255 if v <= 10 else 0)
    from PIL import ImageDraw
    for seed in [(0, 0), (w - 1, 0), (0, h - 1), (w - 1, h - 1)]:
        if dark.getpixel(seed) == 255:
            ImageDraw.floodfill(dark, seed, 128)
    outside = dark.point(lambda v: 255 if v == 128 else 0).filter(ImageFilter.MaxFilter(3))
    alpha = Image.eval(outside, lambda v: 255 - v).filter(ImageFilter.GaussianBlur(0.8))
    im.putalpha(alpha)
    return im


def build_user_cards() -> dict[str, float]:
    """Trim, fit to the NSWOS card size and store like the NSWOS cards (ratio relative to 328 px)."""
    import tempfile
    ratios = {}
    with tempfile.TemporaryDirectory() as tmp:
        for key, src in USER_CARDS.items():
            if not src.exists():
                print(f"[NSWOS_UI] {key}: {src.name} missing, card skipped")
                continue
            im = card_alpha(Image.open(src))
            bbox = im.getbbox()
            if bbox:
                im = im.crop(bbox)
            im = im.resize(NSWOS_CARD, Image.Resampling.LANCZOS)
            norm = Path(tmp) / f"{key.replace('/', '_')}.png"
            im.save(norm)
            ratios[key] = store(key, norm, 0.32, DENSITY)
    return ratios


def copy_font() -> None:
    fnt = (FONT_SRC / "1.fnt").read_text(encoding="utf-8", errors="replace")
    fnt = fnt.replace('file="1.png"', 'file="nswos_1.png"')
    (RESOURCES / "Fonts" / "nswos_1.fnt").write_text(fnt, encoding="utf-8")
    shutil.copyfile(FONT_SRC / "1.png", RESOURCES / "Fonts" / "nswos_1.png")


def write_tables(ratios: dict[str, float]) -> None:
    lua = ["-- Generated by tools/build_nswos_ui.py. Do not edit.",
           "-- stored/raw size ratio of every NSWOS UI asset (see lua/ui/nswos.lua).",
           f"NswosAssets = {{ K = {K:.6f}, ratio = {{"]
    lua += [f"    ['{k}'] = {v:.6f}," for k, v in sorted(ratios.items())]
    lua += ["} }", ""]
    (PROJECT_ROOT / "lua" / "ui" / "NswosAssets.lua").write_text("\n".join(lua), encoding="utf-8")

    cpp = ["// Generated by tools/build_nswos_ui.py. Do not edit.",
           "// stored/raw size ratio of every NSWOS UI asset (see Classes/UI/NswosTheme.hpp).",
           "#pragma once", "", "namespace NswosAssets", "{",
           f"static constexpr float K = {K:.6f}f;", "",
           "struct Entry", "{", "\tconst char *key;", "\tfloat ratio;", "};", "",
           "static constexpr Entry kEntries[] = {"]
    cpp += [f'\t{{"{k}", {v:.6f}f}},' for k, v in sorted(ratios.items())]
    cpp += ["};", "} // namespace NswosAssets", ""]
    (PROJECT_ROOT / "Classes" / "UI" / "NswosAssets.h").write_text("\n".join(cpp), encoding="utf-8")


def main() -> int:
    missing = [str(src) for src, _, _ in MANIFEST.values() if not src.exists()]
    if missing:
        print("[NSWOS_UI] missing sources:\n  " + "\n  ".join(missing))
        return 1
    if OUT_DIR.exists():
        shutil.rmtree(OUT_DIR)
    ratios = {key: store(key, *spec) for key, spec in MANIFEST.items()}
    ratios["title/logo"] = build_logo()
    ratios["title/logo_blur"] = ratios["title/logo"]
    ratios.update(build_user_cards())
    copy_font()
    write_tables(ratios)
    total = sum(p.stat().st_size for p in OUT_DIR.rglob("*.png"))
    print(f"[NSWOS_UI] {len(ratios)} assets -> {OUT_DIR.relative_to(PROJECT_ROOT)} ({total / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
