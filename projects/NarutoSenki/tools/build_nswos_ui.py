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
    # "Online Battle": generated in the menu01 lettering style (raw_assets/branding/menu_online.png)
    "menu/menu05": (WORKSPACE / "raw_assets" / "branding" / "menu_online.png", 0.655, DENSITY),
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
    # character select (layout: Ninja Legends lua/ui/SelectLayer.lua)
    "select/bg": (S1 / "Background" / "select_bg.png", 0.40, DENSITY),
    "select/title": (S1 / "SelectLayer" / "selectChar_tittle.png", 0.315, DENSITY),
    "select/line": (S1 / "SelectLayer" / "line.png", 0.465, DENSITY),
    "select/1p_font": (S1 / "SelectLayer" / "1p_font.png", 0.35, DENSITY),
    "select/com_font": (S1 / "SelectLayer" / "com_font.png", 0.35, DENSITY),
    "select/1p_select": (S1 / "SelectLayer" / "1p_select.png", 0.312, DENSITY),
    "select/com_select": (S1 / "SelectLayer" / "com_select.png", 0.312, DENSITY),
    "select/circle": (S1 / "SelectLayer" / "Circle.png", 0.45, DENSITY),
    "select/circle2": (S1 / "SelectLayer" / "Circle2.png", 0.66, DENSITY),
    "select/arrow_l": (S1 / "SelectLayer" / "arrowPage_L.png", 0.068, DENSITY),
    "select/arrow_r": (S1 / "SelectLayer" / "arrowPage_R.png", 0.068, DENSITY),
    "select/start": (S1 / "SelectLayer" / "start.png", 0.48, DENSITY),
    "select/team_bg": (S1 / "SelectLayer" / "team_bg.png", 0.28, DENSITY),
    "select/team_font": (S1 / "SelectLayer" / "teamSelect_font.png", 0.32, DENSITY),
    "select/unknown": (S1 / "SelectLayer" / "unknow_chara.png", 0.366, DENSITY),
    "select/picked": (S1 / "SelectLayer" / "selected.png", 0.27, DENSITY),
    "select/cloud_one": (SL / "UI" / "selectLayer" / "images" / "cloud_one.png", 0.72, DENSITY),
    "select/cloud_two": (SL / "UI" / "selectLayer" / "images" / "cloud_two.png", 0.72, DENSITY),
    "select/button_bg": (SL / "UI" / "startMenu" / "button_bg.png", 0.14, DENSITY),
    "hero/sel/None": (S1 / "SelectButton" / "None.png", 0.27, DENSITY),
    **{f"load/tips_{i}": (S1 / "Background" / f"tips_{i}.png", 0.465, 1.5) for i in range(1, 7)},
    # stage select (layout from the NSWOS reference screenshots)
    "map/bg": (N1 / "Standalone_PNG" / "Maps" / "Select" / "mapSelect_bg.png", 0.40, DENSITY),
    "map/name_bg": (N1 / "Standalone_PNG" / "Maps" / "Select" / "mapName_bg.png", 0.40, DENSITY),
    "map/btn": (N1 / "Standalone_PNG" / "Maps" / "Select" / "mapBtn.png", 0.25, DENSITY),
    "map/leaf": (N1 / "Standalone_PNG" / "Maps" / "Select" / "leaf.png", 0.42, DENSITY),
    "map/title": (N1 / "Standalone_PNG" / "Maps" / "Select" / "ss_font.png", 0.40, DENSITY),
    "map/frog1": (N1 / "Standalone_PNG" / "Maps" / "Select" / "frog1.png", 0.25, DENSITY),
    "map/frog2": (N1 / "Standalone_PNG" / "Maps" / "Select" / "frog2.png", 0.25, DENSITY),
    "map/none": (N1 / "Standalone_PNG" / "Maps" / "Select" / "none.png", 0.25, DENSITY),
    **{f"map/preview_{i}": (N1 / "Standalone_PNG" / "Maps" / "Select" / f"map{i}_preview.png", 0.72, 1.5) for i in range(1, 31)},
    **{f"map/icon_{i}": (N1 / "Standalone_PNG" / "Maps" / "Select" / f"map{i}_icon.png", 0.25, DENSITY) for i in range(1, 31)},
    # battle result / record screen
    "result/bg": (S1 / "InGame" / "gameover_bg.png", 0.76, DENSITY),
    **{f"result/list_{m}": (S1 / "InGame" / f"listBg_mode{m}.png", 0.76, DENSITY) for m in range(1, 5)},
    "result/kill_icon": (S1 / "InGame" / "totalKill_icon.png", 0.45, DENSITY),
    "result/dead_icon": (S1 / "InGame" / "totalDead_icon.png", 0.45, DENSITY),
    "result/frog_icon": (S1 / "InGame" / "totalFrog_icon.png", 0.45, DENSITY),
    "result/time_bg": (S1 / "InGame" / "time_bg.png", 0.76, DENSITY),
    "result/victory": (P1 / "Rank" / "rank_victory.png", 0.50, DENSITY),
    "result/defeat": (P1 / "Rank" / "res_defeat.png", 0.52, DENSITY),
    **{f"result/rank_{r}": (P1 / "Rank" / f"rank_{r}.png", 0.40, DENSITY) for r in ("C", "B", "A", "S", "SR", "SS", "SSR", "SSS", "SSSR")},
    # ChatGPT 1-theme NSWOS panels, buttons, and stat/tooltip banners
    "training/panel_bg": (WORKSPACE / "raw_assets" / "branding" / "training_panel_bg.png", 0.314, DENSITY),
    "record/card_bg": (WORKSPACE / "raw_assets" / "branding" / "skill_record_bg.png", 0.215, DENSITY),
    "record/stat_bg": (WORKSPACE / "raw_assets" / "branding" / "record_stat_bg.png", 0.60, DENSITY),
    "record/tip_bg": (WORKSPACE / "raw_assets" / "branding" / "record_tip_bg.png", 0.60, DENSITY),
    "buttons/primary": (WORKSPACE / "raw_assets" / "branding" / "btn_primary.png", 0.60, DENSITY),
    "buttons/secondary": (WORKSPACE / "raw_assets" / "branding" / "btn_secondary.png", 0.60, DENSITY),
    "buttons/danger": (WORKSPACE / "raw_assets" / "branding" / "btn_danger.png", 0.60, DENSITY),
    "buttons/tertiary": (WORKSPACE / "raw_assets" / "branding" / "btn_tertiary.png", 0.60, DENSITY),
    "buttons/icon": (WORKSPACE / "raw_assets" / "branding" / "btn_icon.png", 0.60, DENSITY),
    "buttons/form": (WORKSPACE / "raw_assets" / "branding" / "btn_form.png", 0.60, DENSITY),
    "online/input_inset": (WORKSPACE / "raw_assets" / "branding" / "online_input_inset.png", 1.0, 1.0),
}

# per-hero select art (diamond button + full-body preview), see tools/nswos_heroes.py
HERO_SEL_SCALE = 0.33   # NSWOS SelectButton scale on the 3v3 select screen
HERO_HALF_SCALE = 0.358  # NSWOS HeroHalf scale on the 3v3 select screen
HERO_HALF_DENSITY = 1.5
HUD_PANEL_SCALE = 0.344   # HUD panel / head canvas (748 px wide -> 234 BlackSoul units)

BRANDING = WORKSPACE / "raw_assets" / "branding"
NSWOS_CARD = (328, 496)  # size of the NSWOS mode cards; user cards are normalised to it
# user-made mode cards (no NSWOS equivalent): key -> source
# studio splash shown before the title (user art, black background)
STUDIO_SPLASH = BRANDING / "studio_splash.png"
USER_CARDS = {
    "mode/card_training": BRANDING / "mode_training_src.png",
    "mode/card_boss": BRANDING / "mode_boss.png",
    "online/card_create": BRANDING / "online_create_src.png",
    "online/card_join": BRANDING / "online_join_src.png",
}

# Official NSWOS logo ("NARUTO 疾風伝 War of Shinobi"), falling back to local title art.
LOGO_SOURCES = [SL / "Logo" / "nswos.png", BRANDING / "logo_title.png", RESOURCES / "logo.png"]
LOGO_BOX = (355.0, 161.0)  # NSWOS logo art at scale 0.40, in BlackSoul design units

FONT_SRC = NL / "_raw_assets" / "Fonts"
FRAME_NAMES: list[str] = []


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
    target_size = (round(im.width * ratio), round(im.height * ratio))
    im = im.resize(target_size, Image.Resampling.LANCZOS)
    pad = 24
    canvas = Image.new("RGBA", (im.width + 2 * pad, im.height + 2 * pad), (0, 0, 0, 0))
    canvas.alpha_composite(im, (pad, pad))
    (OUT_DIR / "title").mkdir(parents=True, exist_ok=True)
    canvas.save(OUT_DIR / "title" / "logo.png", optimize=True)

    blur_src = src.parent / f"{src.stem}_blur{src.suffix}"
    if blur_src.exists() and bbox:
        blur_im = Image.open(blur_src).convert("RGBA")
        # Include blur bleed around the sharp bbox so the glow does not clip.
        bpad = 16
        bx0 = max(0, bbox[0] - bpad)
        by0 = max(0, bbox[1] - bpad)
        bx1 = min(blur_im.width, bbox[2] + bpad)
        by1 = min(blur_im.height, bbox[3] + bpad)
        cropped = blur_im.crop((bx0, by0, bx1, by1))
        cw, ch = round(cropped.width * ratio), round(cropped.height * ratio)
        cropped = cropped.resize((cw, ch), Image.Resampling.LANCZOS)
        blur_canvas = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
        ox = pad - round((bbox[0] - bx0) * ratio)
        oy = pad - round((bbox[1] - by0) * ratio)
        blur_canvas.alpha_composite(cropped, (max(0, ox), max(0, oy)))
        blur_canvas.save(OUT_DIR / "title" / "logo_blur.png", optimize=True)
    else:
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
    n1_fonts = N1 / "_raw_assets" / "Fonts"
    for folder, src, dst in ((FONT_SRC, "1", "nswos_1"), (FONT_SRC, "heroname", "nswos_heroname"),
                             (n1_fonts, "serif", "nswos_serif"), (n1_fonts, "reggae", "nswos_reggae")):
        fnt = (folder / f"{src}.fnt").read_text(encoding="utf-8", errors="replace")
        fnt = fnt.replace(f'file="{src}.png"', f'file="{dst}.png"')
        (RESOURCES / "Fonts" / f"{dst}.fnt").write_text(fnt, encoding="utf-8")
        shutil.copyfile(folder / f"{src}.png", RESOURCES / "Fonts" / f"{dst}.png")


RECORD_INFO_BOX = (214, 120)  # design units, lua/ui/SkillLayer.lua info box


def clean_black_margin(src: Path) -> Path:
    """Copy of an opaque ChatGPT plate with the black margin outside its frame made transparent."""
    import tempfile
    im = card_alpha(Image.open(src))
    out = Path(tempfile.gettempdir()) / f"nswos_clean_{src.name}"
    im.save(out)
    return out


def build_record_box() -> dict[str, float]:
    """Record info box: the record tip frame 9-sliced (corners kept) to the box size."""
    import nswos_overrides
    # same art as the character card (gold corner ornaments, dark crimson smoke), 9-sliced
    src = BRANDING / "skill_record_bg.png"
    if not src.exists():
        return {}
    w, h = (round(v * DENSITY) for v in RECORD_INFO_BOX)
    card = card_alpha(Image.open(src))
    card = card.resize((card.width // 3, card.height // 3), Image.Resampling.LANCZOS)  # ~400 px: corners ~55 px
    box = nswos_overrides.nine(card, (w, h), 56)
    out = OUT_DIR / "record" / "info_box.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    box.save(out, optimize=True)
    return {"record/info_box": 1.0 / DENSITY}


SHOP_SCALE = 0.544  # NSWOS gear shop panel scale (from the NSWOS screenshot, 240/441 of 352)


def build_shop() -> dict[str, float]:
    """NSWOS gear shop art: panel, Buy button, round gear icons (price baked in) and the small
    gear icons shown in the HUD gear slots. Gears 09-11 exist only in BlackSoul: their round
    icons reuse an NSWOS ring of the same price with the BlackSoul icon inside."""
    import tempfile
    from PIL import ImageDraw
    g = S1 / "GearUI"
    ratios = {"shop/bg": store("shop/bg", g / "gear_bg.png", SHOP_SCALE, DENSITY),
              "shop/buy": store("shop/buy", g / "gear_buy.png", SHOP_SCALE, DENSITY)}
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(12):
            src = g / f"gear_{i:02d}.png"
            if not src.exists():
                ring = Image.open(g / ("gear_06.png" if i % 3 == 0 else "gear_07.png")).convert("RGBA")
                w, h = ring.size
                inner = Image.new("L", ring.size, 0)
                ImageDraw.Draw(inner).ellipse((14, 10, w - 14, h * 0.72), fill=255)
                core = Image.new("RGBA", ring.size, (0, 0, 0, 0))
                # dark disc behind the icon so the ring art below it does not show through
                ImageDraw.Draw(core).ellipse((14, 10, w - 14, h * 0.72), fill=(30, 40, 30, 255))
                icon = Image.open(RESOURCES / "Gears" / f"gear_{i:02d}.png").convert("RGBA")
                icon = icon.resize((70, 70), Image.Resampling.LANCZOS)
                core.alpha_composite(icon, ((w - 70) // 2, 14))
                ring.paste(core, (0, 0), inner)
                src = Path(tmp) / f"gear_{i:02d}.png"
                ring.save(src)
            ratios[f"shop/gear_{i:02d}"] = store(f"shop/gear_{i:02d}", src, SHOP_SCALE * 0.6, DENSITY)

            small = g / f"smallgear_{i:02d}.png"
            if not small.exists():
                im = Image.open(RESOURCES / "Gears" / f"gear_{i:02d}.png").convert("RGBA")
                canvas = Image.new("RGBA", (50, 42), (0, 0, 0, 0))
                im = im.resize((40, 40), Image.Resampling.LANCZOS)
                canvas.alpha_composite(im, (5, 1))
                small = Path(tmp) / f"small_{i:02d}.png"
                canvas.save(small)
            ratios[f"hud/smallgear_{i:02d}"] = store(f"hud/smallgear_{i:02d}", small, 0.30, DENSITY)

        # HUD gear slot: the NSWOS slanted gear slot (UI plist gearbg, 81 x 34)
        sp = P1 / "UI" / "gearbg.png"
        ratios["hud/gear_slot"] = store("hud/gear_slot", sp, 0.66 * 0.344, 3.0)
    ig = S1 / "InGame"
    for key, name, sc in (("hud/kill_icon", "kill_icon", 0.30), ("hud/dead_icon", "dead_icon", 0.30),
                          ("hud/shop_icon", "shop_icon", 0.36)):
        ratios[key] = store(key, ig / f"{name}.png", sc, DENSITY)
    return ratios


def build_hud() -> dict[str, float]:
    """Battle HUD art. Layout-bound buttons (attack, joystick, item 1) are written at the exact
    1x size of the BlackSoul frames they replace (HUD layout and saved custom HUD positions use
    those sizes); decorative parts use the usual 2x density and the ratio table."""
    import tempfile
    ig, ui, mp = S1 / "InGame", P1 / "UI", P1 / "Map"
    ratios = {}
    with tempfile.TemporaryDirectory() as tmp:
        panel = Image.new("RGBA", (748, 206), (0, 0, 0, 0))
        for layer in ("exp_bg", "hp_bg", "lifeBar"):
            panel.alpha_composite(Image.open(ig / f"{layer}.png").convert("RGBA"))
        pp = Path(tmp) / "panel.png"
        panel.save(pp)
        ratios["hud/panel"] = store("hud/panel", pp, HUD_PANEL_SCALE, DENSITY)
        for key, src, scale in (("hud/hpbar", ig / "hpbar.png", 0.25), ("hud/expbar", ig / "expbar.png", 0.25),
                                ("hud/kill_bg", ig / "kill_bg.png", 0.5), ("hud/time_bg", ig / "time_bg.png", 0.45),
                                ("hud/minimap", mp / "minimap_bg.png", 0.42)):
            ratios[key] = store(key, src, scale, DENSITY)

        # black bevel ring of the NSWOS skill buttons, laid over the BlackSoul skill icons
        btn = Image.open(S1 / "SkillButton" / "Naruto_skill1.png").convert("RGBA")
        w, h = btn.size
        ring = btn.copy()
        alpha = ring.getchannel("A")  # a copy: edit it, then put it back
        a = alpha.load()
        for y in range(h):
            for x in range(w):
                if (x - w / 2) ** 2 + (y - h / 2) ** 2 < (w * 0.40) ** 2:
                    a[x, y] = 0
        ring.putalpha(alpha)
        rp = Path(tmp) / "ring.png"
        ring.save(rp)
        ratios["hud/skill_ring"] = store("hud/skill_ring", rp, 0.25, DENSITY)

    out = OUT_DIR / "hud"
    out.mkdir(parents=True, exist_ok=True)
    def exact(src, size, name, crop=False):
        im = Image.open(src).convert("RGBA")
        if crop and im.getbbox():
            im = im.crop(im.getbbox())
        im.resize(size, Image.Resampling.LANCZOS).save(out / name, optimize=True)
    exact(S1 / "SkillButton" / "n_attack.png", (55, 55), "n_attack_1x.png")
    exact(ui / "JoyStickBg.png", (80, 80), "joy_bg_1x.png", crop=True)
    # the knob keeps its NSWOS size relative to the base (ball ~1/3 of it) inside the 50 px frame
    knob = Image.open(ui / "JoyStick.png").convert("RGBA")
    ball = knob.crop(knob.getbbox())
    bg_box = Image.open(ui / "JoyStickBg.png").convert("RGBA").getbbox()
    ball_px = round(80 * ball.width / (bg_box[2] - bg_box[0]))
    frame = Image.new("RGBA", (50, 50), (0, 0, 0, 0))
    b = ball.resize((ball_px, ball_px), Image.Resampling.LANCZOS)
    frame.alpha_composite(b, ((50 - ball_px) // 2, (50 - ball_px) // 2))
    frame.save(out / "joy_1x.png", optimize=True)
    exact(ui / "item1.png", (44, 44), "item1_1x.png", crop=True)
    return ratios


def build_heroes() -> dict[str, float]:
    """Diamond select button for every selectable hero, NSWOS full-body preview across all battle units."""
    import tempfile
    import nswos_heroes as H
    import make_select_diamond as D
    # Per-hero bottom crop fraction (keeps thighs/waist up so heads match Naruto SoT scale without flat side clips)
    HALF_CROP_BOTTOM_FRAC = {
        "Kurenai": 0.67,
        "MinatoEdoKcm": 0.77,
        "Chiyo": 0.77,
        "Suigetsu": 0.66,
        "Zetsu": 0.74,
        "Shisui": 0.67,
        "Fu": 0.63,
        "Kimimaro": 0.65,
        "Ao": 0.60,
        "Jiraiya": 0.71,
    }
    ratios = {}
    with tempfile.TemporaryDirectory() as tmp:
        diamond_faces = D.load_diamond_faces()
        for hero in H.roster():
            if hero in diamond_faces:
                dim = D.build_diamond(hero)
                if dim is not None:
                    src = Path(tmp) / f"{hero}_sel.png"
                    dim.save(src)
                else:
                    src = None
            else:
                src = H.nswos_art(hero, "SelectButton")
            if src is None:
                user_res = H.user_hero_face(hero)
                if user_res is not None:
                    uhalf, uface = user_res
                    src = Path(tmp) / f"{hero}_sel.png"
                    H.framed_face("SelectButton", uhalf, uface).save(src)
                else:
                    half = H.bs_frame(f"{hero}_half", ("Select",))
                    face = H.locate_face(hero, half) if half is not None else None
                    if face is None:
                        print(f"[NSWOS_UI] {hero}: no half/avatar, diamond skipped")
                        continue
                    src = Path(tmp) / f"{hero}_sel.png"
                    H.framed_face("SelectButton", half, face).save(src)
            raw_w = Image.open(src).width
            ratios[f"hero/sel/{hero}"] = store(f"hero/sel/{hero}", src, HERO_SEL_SCALE, DENSITY) * (raw_w / 176)
        # NSWOS full-body preview (HeroHalf), HUD heads & uniform 72x72 result small portraits for all battle units
        for unit in H.battle_units():
            half_src = H.nswos_art(unit, "HeroHalf")
            if unit == "MinatoHokage" and half_src is not None and half_src.parent != H.USER_HEROES:
                # Zoom NSWOS Minato thigh-up pose ~15% to match Naruto SoT head scale without clipping Rasengan/kunai
                im = Image.open(half_src).convert("RGBA")
                bb = im.getbbox()
                if bb:
                    crop = im.crop(bb)
                    scale = 1.15
                    nw, nh_px = round(crop.width * scale), round(crop.height * scale)
                    rs = crop.resize((nw, nh_px), Image.Resampling.LANCZOS)
                    canvas = Image.new("RGBA", (1226, 886), (0, 0, 0, 0))
                    # Align horizontally near center and keep feet/coat cropped cleanly below bottom edge
                    px = max(0, min(1226 - nw, 613 - nw // 2))
                    py = max(48, 886 - round(nh_px * 0.87))
                    canvas.alpha_composite(rs, (px, py))
                    half_src = Path(tmp) / f"{unit}_minatohalf.png"
                    canvas.save(half_src)
            elif half_src is not None and half_src.parent == H.USER_HEROES:
                # user art: trim and place cleanly inside the NSWOS 1226x886 canvas
                im = Image.open(half_src).convert("RGBA")
                if im.getbbox():
                    im = im.crop(im.getbbox())
                if unit in HALF_CROP_BOTTOM_FRAC:
                    keep_h = max(1, round(im.height * HALF_CROP_BOTTOM_FRAC[unit]))
                    im = im.crop((0, 0, im.width, keep_h))
                k = min(795 / im.height, 1140 / im.width)
                nw, nh_px = max(1, round(im.width * k)), max(1, round(im.height * k))
                im = im.resize((nw, nh_px), Image.Resampling.LANCZOS)
                canvas = Image.new("RGBA", (1226, 886), (0, 0, 0, 0))
                px = max(0, min(1226 - nw, 630 - nw // 2))
                canvas.alpha_composite(im, (px, 886 - nh_px))
                half_src = Path(tmp) / f"{unit}_userhalf.png"
                canvas.save(half_src)
            if half_src is not None:
                ratios[f"hero/half/{unit}"] = store(f"hero/half/{unit}", half_src, HERO_HALF_SCALE, HERO_HALF_DENSITY)
            sm = H.small_portrait(unit)
            if sm is not None:
                out_sm = OUT_DIR / "result" / "small" / f"{unit}.png"
                out_sm.parent.mkdir(parents=True, exist_ok=True)
                sm.save(out_sm, optimize=True)
                ratios[f"result/small/{unit}"] = 1.0
        # HUD heads and 144x144 HasSlain circle portraits across all reachable units + form aliases
        extra_forms = ("ETMadara", "MG", "HokageMinato", "SasukeImmortal", "NarutoSage", "NarutoRikudo", "JiraiyaSage")
        head_targets = list(dict.fromkeys([*H.reachable_all_units(), *extra_forms]))
        for unit in head_targets:
            head = H.head_canvas(unit)
            if head is None:
                print(f"[NSWOS_UI] {unit}: no head art, HUD keeps the avatar")
            else:
                hp = Path(tmp) / f"{unit}_head.png"
                head.save(hp)
                ratios[f"hero/head/{unit}"] = store(f"hero/head/{unit}", hp, HUD_PANEL_SCALE, DENSITY)
            sl = H.slain_portrait(unit)
            if sl is not None:
                out_sl = OUT_DIR / "hero" / "slain" / f"{unit}.png"
                out_sl.parent.mkdir(parents=True, exist_ok=True)
                sl.save(out_sl, optimize=True)
                ratios[f"hero/slain/{unit}"] = 1.0
    return ratios


def build_record_ui() -> dict[str, float]:
    """Crisp 2x/4x-supersampled NSWOS Skill Preview rings, selection highlight, and stat icons."""
    from PIL import ImageDraw
    rec_dir = OUT_DIR / "record"
    rec_dir.mkdir(parents=True, exist_ok=True)

    def make_ring(size: int, outer_col, inner_col, stroke_w: int, halo_col=None) -> Image.Image:
        aa = 4
        sz = size * aa
        im = Image.new("RGBA", (sz, sz), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        cx = cy = sz // 2
        if halo_col is not None:
            r0 = sz // 2 - 4
            d.ellipse((cx - r0, cy - r0, cx + r0, cy + r0), outline=halo_col, width=stroke_w * aa + 8)
        r1 = sz // 2 - 8
        d.ellipse((cx - r1, cy - r1, cx + r1, cy + r1), outline=outer_col, width=stroke_w * aa)
        r2 = r1 - stroke_w * aa - 4
        d.ellipse((cx - r2, cy - r2, cx + r2, cy + r2), outline=inner_col, width=max(2, aa))
        return im.resize((size, size), Image.Resampling.LANCZOS)

    # Normal skill bezel, Ougi ultimate crimson-gold bezel, and active gold selection halo
    make_ring(96, (125, 118, 108, 225), (36, 36, 44, 210), 3).save(rec_dir / "skill_ring.png", optimize=True)
    make_ring(96, (218, 174, 92, 245), (156, 36, 42, 235), 4, (140, 26, 34, 115)).save(rec_dir / "ougi_ring.png", optimize=True)
    make_ring(108, (255, 222, 128, 255), (210, 152, 62, 240), 4, (255, 198, 92, 110)).save(rec_dir / "skill_selected.png", optimize=True)

    # 48x48 supersampled icons (clock, flame-bond crest, coin)
    # 1) Time / Clock
    clk = Image.new("RGBA", (192, 192), (0, 0, 0, 0))
    dc = ImageDraw.Draw(clk)
    dc.ellipse((24, 24, 168, 168), fill=(26, 26, 34, 220), outline=(212, 174, 96, 255), width=10)
    dc.ellipse((38, 38, 154, 154), outline=(140, 114, 68, 160), width=4)
    dc.line((96, 96, 96, 52), fill=(246, 232, 196, 255), width=10)
    dc.line((96, 96, 130, 108), fill=(218, 174, 92, 255), width=10)
    dc.ellipse((88, 88, 104, 104), fill=(255, 225, 145, 255))
    clk.resize((48, 48), Image.Resampling.LANCZOS).save(rec_dir / "icon_time.png", optimize=True)

    # 2) Bonds / Crest shield
    bnd = Image.new("RGBA", (192, 192), (0, 0, 0, 0))
    db = ImageDraw.Draw(bnd)
    db.polygon([(96, 20), (164, 96), (96, 172), (28, 96)], fill=(128, 28, 34, 235), outline=(218, 178, 98, 255))
    db.line([(96, 20), (164, 96), (96, 172), (28, 96), (96, 20)], fill=(218, 178, 98, 255), width=10)
    db.polygon([(96, 52), (132, 96), (96, 140), (60, 96)], fill=(238, 198, 118, 240))
    bnd.resize((48, 48), Image.Resampling.LANCZOS).save(rec_dir / "icon_bonds.png", optimize=True)

    # 3) Gold coin
    cn = Image.new("RGBA", (192, 192), (0, 0, 0, 0))
    dg = ImageDraw.Draw(cn)
    dg.ellipse((22, 22, 170, 170), fill=(196, 146, 54, 255), outline=(248, 218, 128, 255), width=10)
    dg.ellipse((38, 38, 154, 154), fill=(166, 116, 36, 255), outline=(245, 205, 110, 220), width=5)
    dg.rectangle((78, 78, 114, 114), fill=(28, 24, 30, 245), outline=(245, 210, 118, 255), width=6)
    cn.resize((48, 48), Image.Resampling.LANCZOS).save(rec_dir / "icon_coin.png", optimize=True)

    return {
        "record/skill_ring": 1.0,
        "record/ougi_ring": 1.0,
        "record/skill_selected": 1.0,
        "record/icon_time": 1.0,
        "record/icon_bonds": 1.0,
        "record/icon_coin": 1.0,
    }


def write_tables(ratios: dict[str, float]) -> None:
    lua = ["-- Generated by tools/build_nswos_ui.py. Do not edit.",
           "-- stored/raw size ratio of every NSWOS UI asset (see lua/ui/nswos.lua).",
           f"NswosAssets = {{ K = {K:.6f}, ratio = {{"]
    lua += [f"    ['{k}'] = {v:.6f}," for k, v in sorted(ratios.items())]
    lua += ["} }", "NswosAssets.frames = {" + ", ".join(f"'{n}'" for n in FRAME_NAMES) + "}", ""]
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
    card_src = BRANDING / "skill_record_bg.png"
    if "record/card_bg" in MANIFEST and card_src.exists():
        _, sc, dens = MANIFEST["record/card_bg"]
        MANIFEST["record/card_bg"] = (clean_black_margin(card_src), sc, dens)
    ratios = {key: store(key, *spec) for key, spec in MANIFEST.items()}
    ratios["title/logo"] = build_logo()
    ratios["title/logo_blur"] = ratios["title/logo"]
    import make_mode_cards
    make_mode_cards.generate_all()
    ratios.update(build_user_cards())
    if STUDIO_SPLASH.exists():
        ratios["title/studio"] = store("title/studio", STUDIO_SPLASH, 320 / 939 / K, 1.5)
    ratios.update(build_heroes())
    ratios.update(build_hud())
    ratios.update(build_record_box())
    ratios.update(build_shop())
    ratios.update(build_record_ui())
    import nswos_overrides
    import build_nswos_hpbar
    frame_names = nswos_overrides.build()
    if build_nswos_hpbar.main() != 0:
        return 1
    hdr = ["// Generated by tools/build_nswos_ui.py (tools/nswos_overrides.py). Do not edit.",
           "// BlackSoul frames re-registered with NSWOS art (Resources/UI/NSWOS/frames/<name>.png).",
           "#pragma once", "", "namespace NswosFrames", "{", "static constexpr const char *kNames[] = {"]
    hdr += [f'\t"{n}",' for n in frame_names] + ["};", "} // namespace NswosFrames", ""]
    (PROJECT_ROOT / "Classes" / "UI" / "NswosFrames.h").write_text("\n".join(hdr), encoding="utf-8")
    global FRAME_NAMES
    FRAME_NAMES = frame_names
    copy_font()
    write_tables(ratios)
    total = sum(p.stat().st_size for p in OUT_DIR.rglob("*.png"))
    print(f"[NSWOS_UI] {len(ratios)} assets -> {OUT_DIR.relative_to(PROJECT_ROOT)} ({total / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
