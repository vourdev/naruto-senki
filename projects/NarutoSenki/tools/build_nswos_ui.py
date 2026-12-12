#!/usr/bin/env python3
"""Build the front-end UI assets (title, main menu, options, credits, loading).

The reference UI is laid out on a 640x352 design (FIXED_HEIGHT) and draws high-resolution art at a
per-sprite scale (e.g. backgrounds at 0.40). Kenshin's design is 570x320, so every source
coordinate and scale is multiplied by K = 320/352.

Each asset is stored at DENSITY x its on-screen size (2x keeps it sharp on 1080p+ phones and
inside the 2048 texture limit). Very wide, soft assets (fog, brush) use a lower density.
The stored/raw ratio of every asset is written to:
  - lua/ui/NswosAssets.lua          (used by lua/ui/nswos.lua)
  - Classes/UI/NswosAssets.h        (used by Classes/UI/NswosTheme.hpp)
so runtime code only states the source scale it wants (nswos.scale(name, 0.40)).

Run:  python3 tools/build_nswos_ui.py         (from projects/NarutoSenki)
"""

from __future__ import annotations

import re
import shutil
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RESOURCES = PROJECT_ROOT / "Resources"
OUT_DIR = RESOURCES / "UI" / "NSWOS"


def _find_workspace(start: Path) -> Path:
    for p in (start, *start.parents):
        if (p / "raw_assets").is_dir():
            return p
    return start


WORKSPACE = _find_workspace(PROJECT_ROOT.parent.parent.parent)
N1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted"
NL = WORKSPACE / "raw_assets" / "nswos_ninja_legends_extracted"

K = 320.0 / 352.0
DENSITY = 4.0
MAX_TEXTURE = 2048

S1 = N1 / "Standalone_PNG" / "UI"
P1 = N1 / "Sliced_Sprites" / "UI" / "Plist"
SL = NL / "Standalone_PNG"

# key: (source, largest source scale the asset is drawn at, density)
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
    # options panel (ported pause assets)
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
    # character select (layout from the reference select screen)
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
    # user loading art 7..11: 16:9 sources kept at the stock 1896 px width so they share the stock ratio
    **{f"load/tips_{i}": (WORKSPACE / "raw_assets" / "branding" / "loading_tips" / f"tips_{i}.png", 0.465, 1.5) for i in range(7, 12)},
    # stage select (layout from the reference screenshots)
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
    "ingame/gamestart": (S1 / "InGame" / "gamestart.png", 0.44, DENSITY),
    "result/bg": (S1 / "InGame" / "gameover_bg.png", 0.76, DENSITY),
    **{f"result/list_{m}": (S1 / "InGame" / f"listBg_mode{m}.png", 0.76, DENSITY) for m in range(1, 5)},
    "result/kill_icon": (S1 / "InGame" / "totalKill_icon.png", 0.45, DENSITY),
    "result/dead_icon": (S1 / "InGame" / "totalDead_icon.png", 0.45, DENSITY),
    "result/frog_icon": (S1 / "InGame" / "totalFrog_icon.png", 0.45, DENSITY),
    "result/time_bg": (S1 / "InGame" / "time_bg.png", 0.76, DENSITY),
    "result/victory": (P1 / "Rank" / "rank_victory.png", 0.50, DENSITY),
    "result/defeat": (P1 / "Rank" / "res_defeat.png", 0.52, DENSITY),
    **{f"result/rank_{r}": (P1 / "Rank" / f"rank_{r}.png", 0.40, DENSITY) for r in ("C", "B", "A", "S", "SR", "SS", "SSR", "SSS", "SSSR")},
    # ChatGPT 1-theme panels, buttons, and stat/tooltip banners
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
    "online/input_bg": (WORKSPACE / "raw_assets" / "branding" / "online_input_bg.png", 1.0, 1.0),
    # Wi-Fi lobby panels (ChatGPT, NSWOS gold-frame style; raw: branding/chatgpt_narsen_gen/online_lobby_panels_raw.png)
    "online/panel_create": (WORKSPACE / "raw_assets" / "branding" / "online_panel_create.png", 0.25, DENSITY),
    "online/panel_join": (WORKSPACE / "raw_assets" / "branding" / "online_panel_join.png", 0.25, DENSITY),
    "online/input_inset": (WORKSPACE / "raw_assets" / "branding" / "online_input_inset.png", 1.0, 1.0),
}

# per-hero select art (diamond button + full-body preview), see tools/nswos_heroes.py
HERO_SEL_SCALE = 0.33   # SelectButton scale on the 3v3 select screen
HERO_HALF_SCALE = 0.358  # HeroHalf scale on the 3v3 select screen
HERO_HALF_DENSITY = 4.0
HUD_PANEL_SCALE = 0.344   # HUD panel / head canvas (748 px wide -> 234 Kenshin units)

BRANDING = WORKSPACE / "raw_assets" / "branding"
NSWOS_CARD = (328, 496)  # size of the reference mode cards; user cards are normalised to it
USER_CARD_HD = (656, 992)  # 2x HD stored size for user/generated cards
# user-made mode cards (no reference equivalent): key -> source
# studio splash shown before the title (user art, black background)
STUDIO_SPLASH = BRANDING / "studio_splash.png"
USER_CARDS = {
    "mode/card_training": BRANDING / "mode_training_src.png",
    "mode/card_boss": BRANDING / "mode_boss.png",
    "online/card_create": BRANDING / "online_create_src.png",
    "online/card_join": BRANDING / "online_join_src.png",
    "online/card_wifi": BRANDING / "online_wifi_src.png",
    "online/card_classic": BRANDING / "online_classic_src.png",
}

# Official logo ("NARUTO 疾風伝 War of Shinobi"), falling back to local title art.
LOGO_SOURCES = [SL / "Logo" / "nswos.png", BRANDING / "logo_title.png", RESOURCES / "logo.png"]
LOGO_BOX = (355.0, 161.0)  # logo art at scale 0.40, in Kenshin design units

FONT_SRC = NL / "_raw_assets" / "Fonts"
FRAME_NAMES: list[str] = []


def store(key: str, src: Path, nswos_scale: float, density: float) -> float:
    im = Image.open(src).convert("RGBA")
    ratio = min(1.0, nswos_scale * K * density)
    if max(im.width, im.height) * ratio > MAX_TEXTURE:
        ratio = MAX_TEXTURE / max(im.width, im.height)
    w, h = max(1, round(im.width * ratio)), max(1, round(im.height * ratio))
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
    # The logo is drawn at scale 0.40 (bouncing to 0.43). Pick the ratio so that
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
    """Fit mode and online card artwork to the reference card size (328x496, ratio 1.0)."""
    ratios = {}
    for key, src in USER_CARDS.items():
        if not src.exists():
            print(f"[NSWOS_UI] {key}: {src.name} missing, card skipped")
            continue
        raw = Image.open(src)
        has_alpha = raw.mode in ("RGBA", "LA") and raw.getchannel("A").getextrema()[0] < 255
        im = raw.convert("RGBA") if has_alpha else card_alpha(raw)
        target = NSWOS_CARD
        if not (has_alpha and im.size in (NSWOS_CARD, USER_CARD_HD)):
            bbox = im.getbbox()
            if bbox:
                im = im.crop(bbox)
        if im.size != target:
            im = im.resize(target, Image.Resampling.LANCZOS)
        out = OUT_DIR / f"{key}.png"
        out.parent.mkdir(parents=True, exist_ok=True)
        im.save(out, optimize=True)
        ratios[key] = target[0] / float(NSWOS_CARD[0])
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
    """Record info box: enlarge top header band (~22 design units) so OUGI/SKILL titles & types sit cleanly above the gold divider."""
    import nswos_overrides
    src = BRANDING / "skill_record_bg.png"
    if not src.exists():
        return {}
    w, h = (round(v * DENSITY) for v in RECORD_INFO_BOX)  # 856 x 480 (4x of 214 x 120)
    raw = card_alpha(Image.open(src))
    bbox = raw.getbbox()
    if bbox:
        raw = raw.crop(bbox)
    sw, sh = raw.size  # 1184 x 1285; header divider @ y=134, footer divider @ y=1056
    hdr_h = round(22.0 * DENSITY)   # 88px (22 design units tall -> plenty of room for titles!)
    ftr_h = round(19.0 * DENSITY)   # 76px (19 design units bottom footer)
    mid_h = h - hdr_h - ftr_h       # 316px body

    def _band_h_stretch(band: Image.Image, target_h: int) -> Image.Image:
        # Preserve left/right gold Konoha corner filigree proportionally, stretch center strip
        bh_scale = target_h / band.height
        tw = max(1, round(band.width * bh_scale))
        scaled = band.resize((tw, target_h), Image.Resampling.LANCZOS)
        cap = min(tw // 3, w // 3, round(24 * DENSITY))
        out_b = Image.new("RGBA", (w, target_h), (0, 0, 0, 0))
        out_b.alpha_composite(scaled.crop((0, 0, cap, target_h)), (0, 0))
        mid_strip = scaled.crop((cap, 0, tw - cap, target_h)).resize((w - 2 * cap, target_h), Image.Resampling.LANCZOS)
        out_b.alpha_composite(mid_strip, (cap, 0))
        out_b.alpha_composite(scaled.crop((tw - cap, 0, tw, target_h)), (w - cap, 0))
        return out_b

    top_band = _band_h_stretch(raw.crop((0, 0, sw, 138)), hdr_h)
    mid_src = raw.crop((0, 138, sw, 1054)).resize((sw // 3, (1054 - 138) // 3), Image.Resampling.LANCZOS)
    mid_band = nswos_overrides.nine(mid_src, (w, mid_h), 12)
    bot_band = _band_h_stretch(raw.crop((0, 1054, sw, sh)), ftr_h)

    box = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    box.alpha_composite(top_band, (0, 0))
    box.alpha_composite(mid_band, (0, hdr_h))
    box.alpha_composite(bot_band, (0, hdr_h + mid_h))

    out = OUT_DIR / "record" / "info_box.png"
    out.parent.mkdir(parents=True, exist_ok=True)
    box.save(out, optimize=True)
    return {"record/info_box": 1.0 / DENSITY}


SHOP_SCALE = 0.544  # gear shop panel scale (from the reference screenshot, 240/441 of 352)


def _draw_nswos_coin(sz: int = 64) -> Image.Image:
    """Crisp high-res antique-gold Konoha Ryo coin emblem (matching record/icon_coin)."""
    from PIL import ImageDraw
    s = 4
    w = sz * s
    cn = Image.new("RGBA", (w, w), (0, 0, 0, 0))
    dg = ImageDraw.Draw(cn)
    pad = round(w * 0.08)
    dg.ellipse((pad, pad, w - pad, w - pad), fill=(208, 156, 58, 255), outline=(250, 224, 142, 255), width=max(2, round(w * 0.055)))
    p2 = round(w * 0.19)
    dg.ellipse((p2, p2, w - p2, w - p2), fill=(158, 106, 32, 255), outline=(244, 204, 112, 230), width=max(1, round(w * 0.03)))
    h0, h1 = round(w * 0.40), round(w * 0.60)
    dg.rectangle((h0, h0, h1, h1), fill=(22, 18, 26, 245), outline=(246, 212, 122, 255), width=max(1, round(w * 0.035)))
    return cn.resize((sz, sz), Image.Resampling.LANCZOS)


def _draw_gold_frame_box(canvas: Image.Image, box: tuple[int, int, int, int], fill: tuple[int, int, int, int],
                         outer_col=(188, 148, 76, 225), inner_col=(64, 52, 34, 210), width: int = 2, corner_pips: bool = False) -> None:
    """Draw a recessed dark obsidian box with a double gold rim and optional corner diamond pips."""
    from PIL import ImageDraw
    x0, y0, x1, y1 = box
    overlay = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(overlay)
    d.rectangle((x0, y0, x1, y1), fill=fill, outline=outer_col, width=width)
    d.rectangle((x0 + width + 1, y0 + width + 1, x1 - width - 1, y1 - width - 1), outline=inner_col, width=1)
    if corner_pips:
        pip = (232, 194, 112, 245)
        r = max(3, width + 1)
        for cx, cy in ((x0 + 1, y0 + 1), (x1 - 1, y0 + 1), (x0 + 1, y1 - 1), (x1 - 1, y1 - 1)):
            d.polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=pip)
    canvas.alpha_composite(overlay)


def build_shop() -> dict[str, float]:
    """Gear shop art: obsidian/crimson/gold shop panel, crimson BUY button, selection ring,
    plus ratio placeholders for official gear icons & HUD gear/shop art installed by nswos_gear_ui."""
    from PIL import ImageDraw
    import nswos_overrides

    ratios: dict[str, float] = {}

    # 1. Shop background (2x HiDPI: 1258x882 for 629x441 design coords -> ratio = 2.0)
    W, H = 1258, 882
    card_src = BRANDING / "skill_record_bg.png"
    if card_src.exists():
        card = card_alpha(Image.open(card_src))
        card = card.resize((card.width // 3, card.height // 3), Image.Resampling.LANCZOS)
        bg = nswos_overrides.nine(card, (W, H), 56)
    else:
        bg = Image.new("RGBA", (W, H), (16, 16, 22, 248))
        _draw_gold_frame_box(bg, (6, 6, W - 7, H - 7), (18, 18, 24, 245), (208, 168, 88, 255), (60, 48, 28, 220), width=4, corner_pips=True)

    # Subtle obsidian darkening inside frame for readable shop list & detail contrast
    shade = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(shade).rectangle((28, 28, W - 29, H - 29), fill=(10, 10, 14, 118))
    bg.alpha_composite(shade)

    # Top header divider rule (y=88 at 2x = y=44 logical; leaves y=14..44 clean for "GEAR SHOP")
    hdr_band = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    hd = ImageDraw.Draw(hdr_band)
    hd.rectangle((22, 16, W - 23, 86), fill=(18, 18, 26, 210))
    hd.line((26, 86, W - 27, 86), fill=(196, 156, 82, 230), width=3)
    bg.alpha_composite(hdr_band)

    # Left scrollable gear list recessed tray (contains GearLayer listRect 46..373 x 62..335 -> 2x 92..746 x 124..670)
    _draw_gold_frame_box(bg, (64, 112, 772, 688), (12, 12, 17, 236),
                         outer_col=(184, 145, 74, 215), inner_col=(52, 42, 28, 200), width=3, corner_pips=True)

    # Right detail card centered around x=1030 (515 logical -> 842..1218 x 112..714)
    _draw_gold_frame_box(bg, (842, 112, 1218, 714), (16, 15, 22, 236),
                         outer_col=(196, 158, 84, 228), inner_col=(58, 45, 28, 210), width=3, corner_pips=True)
    # Title banner strip on detail card (y=115..192 -> vertical center 153 ~ pt(515, 72) = y=144)
    _draw_gold_frame_box(bg, (846, 115, 1214, 192), (52, 18, 24, 220),
                         outer_col=(188, 148, 76, 200), inner_col=(72, 32, 36, 180), width=2, corner_pips=False)
    # Subtle rule above active/passive tag & BUY button
    rule = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(rule).line((866, 560, 1194, 560), fill=(140, 112, 62, 150), width=2)
    bg.alpha_composite(rule)

    # Bottom-left 3 equipped sockets at x={239, 439, 639}, y=791 (logical {119.5, 219.5, 319.5}, y=395.5)
    for sx in (239, 439, 639):
        _draw_gold_frame_box(bg, (sx - 58, 791 - 58, sx + 58, 791 + 58), (16, 16, 22, 240),
                             outer_col=(192, 152, 78, 235), inner_col=(58, 46, 30, 215), width=3, corner_pips=True)

    # Bottom-right Gold Balance pill (842..1218 x 744..838, y_mid=791)
    _draw_gold_frame_box(bg, (842, 744, 1218, 838), (14, 15, 21, 240),
                         outer_col=(196, 158, 84, 230), inner_col=(58, 46, 30, 215), width=3, corner_pips=False)
    coin = _draw_nswos_coin(60)
    bg.alpha_composite(coin, (862, 791 - 30))

    shop_dir = OUT_DIR / "shop"
    shop_dir.mkdir(parents=True, exist_ok=True)
    bg.save(shop_dir / "bg.png", optimize=True)
    ratios["shop/bg"] = 2.0

    # 2. Crimson/gold BUY button (254x86 = 2x of 127x43 -> ratio = 2.0)
    pri = OUT_DIR / "buttons" / "primary.png"
    if pri.exists():
        pim = Image.open(pri).convert("RGBA")
        # 3-slice horizontally after matching target height so Konoha diamond brackets never squash
        th = 86
        tw = round(pim.width * th / max(1, pim.height))
        prs = pim.resize((tw, th), Image.Resampling.LANCZOS)
        cap = min(tw // 3, 72)
        buy_btn = Image.new("RGBA", (254, th), (0, 0, 0, 0))
        buy_btn.alpha_composite(prs.crop((0, 0, cap, th)), (0, 0))
        mid = prs.crop((cap, 0, tw - cap, th)).resize((254 - 2 * cap, th), Image.Resampling.LANCZOS)
        buy_btn.alpha_composite(mid, (cap, 0))
        buy_btn.alpha_composite(prs.crop((tw - cap, 0, tw, th)), (254 - cap, 0))
    else:
        buy_btn = Image.new("RGBA", (254, 86), (112, 24, 28, 245))
        _draw_gold_frame_box(buy_btn, (0, 0, 253, 85), (112, 24, 28, 245), (218, 178, 92, 255), (150, 48, 44, 220), width=4, corner_pips=True)
    buy_txt = nswos_overrides.serif_text("BUY")
    bh = 44
    bw = max(1, round(buy_txt.width * bh / max(1, buy_txt.height)))
    buy_glyph = buy_txt.resize((bw, bh), Image.Resampling.LANCZOS)
    shadow = Image.new("RGBA", buy_btn.size, (0, 0, 0, 0))
    shadow.paste((12, 6, 8, 200), ((254 - bw) // 2 + 2, (86 - bh) // 2 + 3), buy_glyph.getchannel("A"))
    buy_btn.alpha_composite(shadow)
    buy_btn.alpha_composite(buy_glyph, ((254 - bw) // 2, (86 - bh) // 2 - 1))
    buy_btn.save(shop_dir / "buy.png", optimize=True)
    ratios["shop/buy"] = 2.0

    # 3. Active selection gold reticle ring (used by GearLayer::highlight)
    sel_sz = 280
    sel = Image.new("RGBA", (sel_sz, sel_sz), (0, 0, 0, 0))
    sd = ImageDraw.Draw(sel)
    sd.ellipse((10, 10, sel_sz - 11, sel_sz - 11), outline=(255, 218, 118, 235), width=6)
    sd.ellipse((18, 18, sel_sz - 19, sel_sz - 19), outline=(218, 72, 48, 195), width=4)
    # 4 cardinal diamond markers
    mc = sel_sz // 2
    for px, py in ((mc, 10), (mc, sel_sz - 10), (10, mc), (sel_sz - 10, mc)):
        sd.polygon([(px, py - 9), (px + 9, py), (px, py + 9), (px - 9, py)], fill=(255, 234, 152, 255), outline=(90, 52, 18, 255))
    sel.save(shop_dir / "selected.png", optimize=True)
    ratios["shop/selected"] = 1.0

    # 4. HUD smallgear 00..08 from S1/GearUI (09..14, shop/gear_00..14, gear_slot, shop_icon & item2..4 are installed by nswos_gear_ui)
    for i in range(9):
        small = S1 / "GearUI" / f"smallgear_{i:02d}.png"
        ratios[f"hud/smallgear_{i:02d}"] = store(f"hud/smallgear_{i:02d}", small, 0.30, DENSITY)
    for i in range(15):
        ratios[f"shop/gear_{i:02d}"] = 1.0
    for i in range(9, 15):
        ratios[f"hud/smallgear_{i:02d}"] = 1.0

    ig = S1 / "InGame"
    for key, name, sc in (("hud/kill_icon", "kill_icon", 0.30), ("hud/dead_icon", "dead_icon", 0.30)):
        ratios[key] = store(key, ig / f"{name}.png", sc, DENSITY)
    return ratios


def build_hud() -> dict[str, float]:
    """Battle HUD art. Layout-bound buttons (attack, joystick, item 1) are written at the exact
    1x size of the Kenshin frames they replace (HUD layout and saved custom HUD positions use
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

        # black bevel ring of the reference skill buttons, laid over the Kenshin skill icons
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
    exact(S1 / "SkillButton" / "n_attack.png", (220, 220), "n_attack.png")
    exact(ui / "JoyStickBg.png", (240, 240), "joy_bg.png", crop=True)
    # the knob keeps its original size relative to the base inside a 3x HD 150 px frame (scaled to 50 px in JoyStick.cpp)
    knob = Image.open(ui / "JoyStick.png").convert("RGBA")
    ball = knob.crop(knob.getbbox())
    bg_box = Image.open(ui / "JoyStickBg.png").convert("RGBA").getbbox()
    ball_px = round(240 * ball.width / (bg_box[2] - bg_box[0]))
    frame = Image.new("RGBA", (150, 150), (0, 0, 0, 0))
    b = ball.resize((ball_px, ball_px), Image.Resampling.LANCZOS)
    frame.alpha_composite(b, ((150 - ball_px) // 2, (150 - ball_px) // 2))
    frame.save(out / "joy.png", optimize=True)
    exact(ui / "item1.png", (176, 176), "item1.png", crop=True)
    return ratios


def build_heroes(only_heroes: set[str] | None = None) -> dict[str, float]:
    """Diamond select button for every selectable hero, full-body preview across all battle units."""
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
        "Kimimaro": 0.65,
        "Ao": 0.60,
        "Jiraiya": 0.71,
        "SageHashirama": 0.67,
        "Mangetsu": 0.74,
        "Hamura": 0.78,
        "Momoshiki": 0.88,
        "Deepa": 0.61,
        "Inojin": 0.56,
        "Muu": 0.58,
        "Sarada": 0.93,
        "Haku": 0.50,
        "NarutoHokage": 0.62,
        "NarutoSage": 0.50,
        "NarutoKCM": 0.90,
        "UzumakiAshina": 0.50,
        "ObitoZetsu": 0.48,
        "Kawaki": 0.50,
        "KawakiAdult": 0.72,
        "Hanzo": 0.52,
        "SasukeRinnegan": 0.50,
        "Jura": 0.62,
        "Tsubaki": 0.71,
        "Urashiki": 0.65,
        "Code": 0.58,
        "Pain": 0.58,
        "PainChikusudo": 0.54,
        "PainNingendo": 0.56,
        "Sakon&Ukon": 0.55,
        "MetalLee": 1.0,
        "SumireKakei": 0.65,
        "Akatsuchi": 1.0,
        "HimawariTBV": 0.62,
        "Asuma": 1.0,
        "ShindenSasuke": 0.50,
        "KabutoSageMode": 0.56,
        "PainBreakArmor": 1.0,
        "TobiExtermination": 1.0,
        "Hizashi": 0.62,
        "SaradaAdult": 0.72,
        "MitsukiTBV": 0.62,
        "Delta": 0.54,
        "Eida": 0.52,
        "Mamushi": 0.78,
        "Namida": 0.62,
        "Toneri": 0.70,
        "Hiruko": 0.85,
    }
    # Per-hero placement tweaks on the 1226x886 canvas to match MadaraEMS / MadaraUchiha SoT framing
    HALF_ART_OVERRIDE = {"MinatoHokage": H.USER_HEROES / "MinatoHokage_EdoTensei.png"}
    HALF_LAYOUT = {
        "Pain": {"off_x": 15},
        "PainChikusudo": {"off_x": -52},
        "PainNingendo": {"off_x": 10},
        "Sakon&Ukon": {"off_x": -70},
        "Darui": {"target_h": 670, "off_x": 35, "top": 70, "fade_bottom": 90},
        "Rin": {"target_h": 700, "off_x": 0, "top": 78, "fade_bottom": 100},
        "Haku": {"off_x": -150},
        "Sarada": {"off_x": -22},
        "Urashiki": {"off_x": 75, "fade_right": (515, 625)},
        "MetalLee": {"target_h": 780, "fade_bottom": 80},
        "SumireKakei": {"target_h": 780, "fade_bottom": 60},
        "Akatsuchi": {"target_h": 760, "fade_bottom": 60},
        "HimawariTBV": {"target_h": 780, "fade_bottom": 60},
        "Asuma": {"target_h": 820},
        "ShindenSasuke": {"target_h": 835},
        "KabutoSageMode": {"target_h": 845},
        "PainBreakArmor": {"target_h": 820, "fade_bottom": 40},
        "TobiExtermination": {"target_h": 820, "fade_bottom": 55},
        "Hizashi": {"target_h": 820, "off_x": -55, "fade_bottom": 50},
        "SaradaAdult": {"target_h": 815, "fade_bottom": 45},
        "MitsukiTBV": {"target_h": 820, "fade_bottom": 50},
        "Delta": {"target_h": 820, "fade_bottom": 50},
        "Eida": {"target_h": 820, "fade_bottom": 50},
        "Mamushi": {"target_h": 800, "fade_bottom": 50},
        "Namida": {"target_h": 820, "fade_bottom": 50},
        "Toneri": {"target_h": 820, "fade_bottom": 50},
        "Hiruko": {"target_h": 810, "off_x": 20, "fade_bottom": 50},
        "ShinjuRyu": {"target_h": 870},
        "JinpachiMunashi": {"target_h": 810, "off_x": -10, "fade_bottom": 55},
        "TobiramaRoninSamurai": {"target_h": 845},
        "NarutoKCM": {"crop_top": 125, "off_x": -90, "fade_bottom": 50},
    }
    # Official HeroHalf art zoomed about its bbox (scale, top y on the 1226x886 canvas): the figure is
    # small next to the Madara SoT once the detail card crops the canvas to x 163..1063.
    HALF_ZOOM = {
        "Fuu": (1.22, 70),
    }
    ratios = {}
    with tempfile.TemporaryDirectory() as tmp:
        import narsen_lint as L
        diamond_faces = D.load_diamond_faces()
        for hero in list(dict.fromkeys([*H.roster(), *L.skin_heroes_lua()])):
            if only_heroes is not None and hero not in only_heroes:
                continue
            if hero in diamond_faces:
                dim = D.build_diamond(hero)
                if dim is not None:
                    src = Path(tmp) / f"{hero}_sel.png"
                    H.diamond_glass(dim).save(src)
                else:
                    print(f"[NSWOS_UI] {hero}: diamond source missing, keeping existing")
                    continue
            else:
                src = (H.N1_UI / "SelectButton" / "Hashirama.png") if hero == "Hashirama" else H.nswos_art(hero, "SelectButton")
                if src is not None and not src.exists():
                    src = None
            if src is None:
                user_res = H.user_hero_face(hero)
                if user_res is not None:
                    uhalf, uface = user_res
                    src = Path(tmp) / f"{hero}_sel.png"
                    zoom = H.DIAMOND_TUNE.get(hero, 1.0)
                    uface = (uface[0], uface[1], uface[2] / zoom, uface[3])
                    H.diamond_glass(H.framed_face("SelectButton", uhalf, uface)).save(src)
                else:
                    half = H.bs_frame(f"{hero}_half", ("Select",))
                    face = H.locate_face(hero, half) if half is not None else None
                    if face is None:
                        print(f"[NSWOS_UI] {hero}: no half/avatar, diamond skipped")
                        continue
                    src = Path(tmp) / f"{hero}_sel.png"
                    H.diamond_glass(H.framed_face("SelectButton", half, face)).save(src)
            raw_w = Image.open(src).width
            ratios[f"hero/sel/{hero}"] = store(f"hero/sel/{hero}", src, HERO_SEL_SCALE, DENSITY) * (raw_w / 176)
        # Full-body preview (HeroHalf), HUD heads & uniform 72x72 result small portraits for all battle units
        for unit in H.battle_units():
            if only_heroes is not None and unit not in only_heroes:
                continue
            half_src = H.nswos_art(unit, "HeroHalf")
            # preview-only art that differs from the official set (MinatoHokage = Edo Tensei Minato,
            # "Minato (Edo tensei) render [Naruto Mobile]" by Maxiuchiha22 on DeviantArt)
            override = HALF_ART_OVERRIDE.get(unit)
            if override is not None and override.exists():
                half_src = override
            if unit == "MinatoHokage" and half_src is not None and half_src.parent != H.USER_HEROES:
                # Zoom the official Minato thigh-up pose ~15% to match Naruto SoT head scale without clipping Rasengan/kunai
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
            elif half_src is not None and unit in HALF_ZOOM:
                zs, top = HALF_ZOOM[unit]
                im = Image.open(half_src).convert("RGBA")
                im = im.crop(im.getbbox())
                im = im.resize((round(im.width * zs), round(im.height * zs)), Image.Resampling.LANCZOS)
                canvas = Image.new("RGBA", (1226, 886), (0, 0, 0, 0))
                canvas.alpha_composite(im.crop((0, 0, im.width, min(im.height, 886 - top))), (613 - im.width // 2, top)) \
                    if 613 - im.width // 2 >= 0 else canvas.alpha_composite(
                        im.crop((im.width // 2 - 613, 0, im.width // 2 + 613, min(im.height, 886 - top))), (0, top))
                half_src = Path(tmp) / f"{unit}_zoomhalf.png"
                canvas.save(half_src)
            elif half_src is not None and half_src.parent == H.USER_HEROES:
                # user art: trim and place cleanly inside the 1226x886 canvas
                im = Image.open(half_src).convert("RGBA")
                if im.getbbox():
                    im = im.crop(im.getbbox())
                layout = HALF_LAYOUT.get(unit, {})
                if layout.get("crop_top"):
                    # drop aura/flames above the hair so the head lands on the SoT head line
                    im = im.crop((0, layout["crop_top"], im.width, im.height))
                if unit in HALF_CROP_BOTTOM_FRAC:
                    keep_h = max(1, round(im.height * HALF_CROP_BOTTOM_FRAC[unit]))
                    im = im.crop((0, 0, im.width, keep_h))
                target_h = layout.get("target_h", 795)
                k = min(target_h / im.height, 1140 / im.width)
                nw, nh_px = max(1, round(im.width * k)), max(1, round(im.height * k))
                im = im.resize((nw, nh_px), Image.Resampling.LANCZOS)
                if "fade_right" in layout:
                    x0, x1 = layout["fade_right"]
                    span = max(1, x1 - x0)
                    fade_row = bytes(
                        255 if x <= x0 else (0 if x >= x1 else round(255 * (x1 - x) / span))
                        for x in range(nw)
                    )
                    mask = Image.frombytes("L", (nw, 1), fade_row).resize((nw, nh_px), Image.Resampling.NEAREST)
                    r, g, b, a = im.split()
                    from PIL import ImageChops
                    im = Image.merge("RGBA", (r, g, b, ImageChops.multiply(a, mask)))
                if "fade_bottom" in layout:
                    # waist-up busts lifted to the SoT head line: soften the flat bottom edge
                    fb = layout["fade_bottom"]
                    col = bytes(255 if y < nh_px - fb else round(255 * (nh_px - y) / fb) for y in range(nh_px))
                    mask = Image.frombytes("L", (1, nh_px), col).resize((nw, nh_px), Image.Resampling.NEAREST)
                    from PIL import ImageChops
                    im.putalpha(ImageChops.multiply(im.getchannel("A"), mask))
                canvas = Image.new("RGBA", (1226, 886), (0, 0, 0, 0))
                px = max(0, min(1226 - nw, 630 - nw // 2 + layout.get("off_x", 0)))
                canvas.alpha_composite(im, (px, layout.get("top", 886 - nh_px)))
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
        extra_forms = ("ETMadara", "MG", "HokageMinato", "SasukeImmortal", "NarutoRikudo", "JiraiyaSage")
        head_targets = list(dict.fromkeys([*H.reachable_all_units(), *extra_forms]))
        for unit in head_targets:
            if only_heroes is not None and unit not in only_heroes:
                continue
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
    """Crisp 2x/4x-supersampled Skill Preview rings, selection highlight, and stat icons."""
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


def load_tables() -> tuple[dict[str, float], list[str]]:
    """Existing ratio table and frame list from the generated Lua (targeted --heroes rebuilds
    update their own entries instead of rewriting the whole table)."""
    ratios: dict[str, float] = {}
    frames: list[str] = []
    lua_path = PROJECT_ROOT / "lua" / "ui" / "NswosAssets.lua"
    if not lua_path.exists():
        return ratios, frames
    text = lua_path.read_text(encoding="utf-8")
    ratios.update((k, float(v)) for k, v in re.findall(r"\['([^']+)'\] = ([0-9.]+),", text))
    m = re.search(r"NswosAssets\.frames = \{([^}]*)\}", text)
    if m:
        frames = re.findall(r"'([^']+)'", m.group(1))
    return ratios, frames


def write_tables(ratios: dict[str, float], frames: list[str] | None = None) -> None:
    names = FRAME_NAMES if frames is None else frames
    lua = ["-- Generated by tools/build_nswos_ui.py. Do not edit.",
           "-- stored/raw size ratio of every UI asset (see lua/ui/nswos.lua).",
           f"NswosAssets = {{ K = {K:.6f}, ratio = {{"]
    lua += [f"    ['{k}'] = {v:.6f}," for k, v in sorted(ratios.items())]
    lua += ["} }", "NswosAssets.frames = {" + ", ".join(f"'{n}'" for n in names) + "}", ""]
    (PROJECT_ROOT / "lua" / "ui" / "NswosAssets.lua").write_text("\n".join(lua), encoding="utf-8")

    cpp = ["// Generated by tools/build_nswos_ui.py. Do not edit.",
           "// stored/raw size ratio of every UI asset (see Classes/UI/NswosTheme.hpp).",
           "#pragma once", "", "namespace NswosAssets", "{",
           f"static constexpr float K = {K:.6f}f;", "",
           "struct Entry", "{", "\tconst char *key;", "\tfloat ratio;", "};", "",
           "static constexpr Entry kEntries[] = {"]
    cpp += [f'\t{{"{k}", {v:.6f}f}},' for k, v in sorted(ratios.items())]
    cpp += ["};", "} // namespace NswosAssets", ""]
    (PROJECT_ROOT / "Classes" / "UI" / "NswosAssets.h").write_text("\n".join(cpp), encoding="utf-8")


def main() -> int:
    import argparse
    ap = argparse.ArgumentParser(description="Build NSWOS UI assets")
    ap.add_argument("--heroes", help="Comma-separated hero/unit IDs to rebuild (hero/sel, hero/half, result/small) in place")
    args = ap.parse_args()
    if args.heroes:
        only = {h.strip() for h in args.heroes.split(",") if h.strip()}
        ratios, frames = load_tables()
        built = build_heroes(only_heroes=only)
        if ratios:  # merge into the existing table, never write one with only these few entries
            ratios.update(built)
            write_tables(ratios, frames)
            print(f"[NSWOS_UI] ratio table updated ({len(ratios)} entries)")
        else:
            print("[NSWOS_UI] NswosAssets table missing, ratios left untouched (run the full build once)")
        print(f"[NSWOS_UI] targeted rebuild ({len(only)} hero(es), {len(built)} assets)")
        return 0
    missing = [str(src) for src, _, _ in MANIFEST.values() if not src.exists()]
    if missing:
        print("[NSWOS_UI] missing sources:\n  " + "\n  ".join(missing))
        return 1
    # Preserve pre-built hero portraits and standalone NSWOS functional sprites across OUT_DIR rebuilds.
    preserved: dict[str, Path] = {}
    for sub in ("hero/head", "hero/slain", "hero/sel", "hero/half", "result/small", "record", "select"):
        for png in sorted((OUT_DIR / sub).glob("*.png")):
            if sub in ("record", "select") and png.stem not in ("Black_select", "None_select") and not png.stem.startswith("skill_blink"):
                continue
            preserved[f"{sub}/{png.stem}"] = png
    for hud_keep in ("hud/skull", "hud/musou_skull"):
        hud_png = OUT_DIR / f"{hud_keep}.png"
        if hud_png.exists():
            preserved[hud_keep] = hud_png
    stash = Path(tempfile.mkdtemp(prefix="nswos_keep_"))
    for key, src in preserved.items():
        shutil.copy2(src, stash / f"{key.replace('/', '__')}.png")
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
    copy_font()
    ratios.update(build_heroes())
    kept = []
    for key, src in preserved.items():
        # Calibrated hero portraits already in Resources are not reproducible from the sources (hand
        # tuning, user renders, glass passes): a full rebuild only ADDS portraits for new heroes.
        # Re-render an existing hero on purpose with --heroes <Hero>.
        portrait = key.startswith(("hero/", "result/small"))
        if key in ratios and not portrait:
            continue
        dst = OUT_DIR / f"{key}.png"
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(stash / f"{key.replace('/', '__')}.png", dst)
        if key.startswith(("hero/", "result/small", "hud/musou_skull")):
            ratios[key] = 1.0
        kept.append(key)
    shutil.rmtree(stash, ignore_errors=True)
    if kept:
        print(f"[NSWOS_UI] kept {len(kept)} existing portrait(s)/sprite(s) (use --heroes to re-render a hero)")
    ratios.update(build_hud())
    ratios.update(build_record_box())
    ratios.update(build_shop())
    ratios.update(build_record_ui())
    import nswos_overrides
    import build_nswos_hpbar
    import nswos_gear_ui
    frame_names = nswos_overrides.build()
    if build_nswos_hpbar.main() != 0:
        return 1
    if nswos_gear_ui.main() != 0:
        return 1
    ratios["hud/gear_slot"] = 1.0
    ratios["hud/shop_icon"] = 1.0
    hdr = ["// Generated by tools/build_nswos_ui.py (tools/nswos_overrides.py). Do not edit.",
           "// Kenshin frames re-registered with the new UI art (Resources/UI/NSWOS/frames/<name>.png).",
           "#pragma once", "", "namespace NswosFrames", "{", "static constexpr const char *kNames[] = {"]
    hdr += [f'\t"{n}",' for n in frame_names] + ["};", "} // namespace NswosFrames", ""]
    (PROJECT_ROOT / "Classes" / "UI" / "NswosFrames.h").write_text("\n".join(hdr), encoding="utf-8")
    global FRAME_NAMES
    FRAME_NAMES = frame_names
    write_tables(ratios)
    total = sum(p.stat().st_size for p in OUT_DIR.rglob("*.png"))
    print(f"[NSWOS_UI] {len(ratios)} assets -> {OUT_DIR.relative_to(PROJECT_ROOT)} ({total / 1e6:.1f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
