"""NSWOS art for BlackSoul UI frames that layouts address by name and size.

Pause, options, confirm dialogs, gear shop, result screen and training popup place their
sprites from the BlackSoul frame sizes, so the NSWOS art is fitted into a canvas of exactly the
original size:
  - atlas frames  -> Resources/UI/NSWOS/frames/<frame>.png, re-registered under the same frame
                     name at runtime (nswos::overrideFrames, list in Classes/UI/NswosFrames.h);
  - loose files   -> overwritten in place (same size, so code using them is unchanged).
Captions without NSWOS art are rendered with the NSWOS brush BMFont (Fonts/nswos_1.fnt).
"""

from __future__ import annotations

import re
from functools import lru_cache
from pathlib import Path

from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RESOURCES = PROJECT_ROOT / "Resources"
WORKSPACE = PROJECT_ROOT.parent.parent.parent
S1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Standalone_PNG" / "UI"
P1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Sliced_Sprites" / "UI" / "Plist"
NLS = WORKSPACE / "raw_assets" / "nswos_ninja_legends_extracted" / "Sliced_Sprites"
NLP = WORKSPACE / "raw_assets" / "nswos_ninja_legends_extracted" / "Standalone_PNG"
OUT = RESOURCES / "UI" / "NSWOS" / "frames"


# ---------- BMFont text ----------
@lru_cache(maxsize=None)
def _font():
    fnt = (RESOURCES / "Fonts" / "nswos_1.fnt").read_text(encoding="utf-8", errors="replace")
    page = Image.open(RESOURCES / "Fonts" / "nswos_1.png").convert("RGBA")
    chars = {}
    for m in re.finditer(r"char id=(\d+)\s+x=(\d+)\s+y=(\d+)\s+width=(\d+)\s+height=(\d+)\s+"
                         r"xoffset=(-?\d+)\s+yoffset=(-?\d+)\s+xadvance=(\d+)", fnt):
        cid, x, y, w, h, xo, yo, adv = map(int, m.groups())
        chars[chr(cid)] = (page.crop((x, y, x + w, y + h)), xo, yo, adv)
    line = int(re.search(r"lineHeight=(\d+)", fnt).group(1))
    return chars, line


def text(caption: str) -> Image.Image:
    chars, line = _font()
    width = sum(chars.get(c, chars.get(" ", (None, 0, 0, line // 3)))[3] for c in caption) + 4
    img = Image.new("RGBA", (max(1, width), line + 8), (0, 0, 0, 0))
    x = 2
    for c in caption:
        glyph = chars.get(c)
        if glyph is None:
            x += line // 3
            continue
        g, xo, yo, adv = glyph
        if g.width and g.height:
            img.alpha_composite(g, (x + xo, max(0, yo)))
        x += adv
    return img.crop(img.getbbox()) if img.getbbox() else img


# ---------- fitting ----------
def contain(img: Image.Image, size, fill=0.92) -> Image.Image:
    w, h = size
    s = min(w * fill / img.width, h * fill / img.height)
    im = img.resize((max(1, round(img.width * s)), max(1, round(img.height * s))), Image.Resampling.LANCZOS)
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    out.alpha_composite(im, ((w - im.width) // 2, (h - im.height) // 2))
    return out


def cover(img: Image.Image, size) -> Image.Image:
    w, h = size
    s = max(w / img.width, h / img.height)
    im = img.resize((max(1, round(img.width * s)), max(1, round(img.height * s))), Image.Resampling.LANCZOS)
    left, top = (im.width - w) // 2, (im.height - h) // 2
    return im.crop((left, top, left + w, top + h))


def nine(img: Image.Image, size, border: int) -> Image.Image:
    """9-slice scale (corners kept, edges and centre stretched); border in source pixels."""
    w, h = size
    b = border
    k = min(1.0, w / (2.5 * b), h / (2.5 * b))  # shrink the corners for very small targets
    src = img if k == 1.0 else img.resize((max(1, round(img.width * k)), max(1, round(img.height * k))), Image.Resampling.LANCZOS)
    b = max(1, round(b * k))
    sw, sh = src.size
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    xs, ys = [0, b, sw - b, sw], [0, b, sh - b, sh]
    dx, dy = [0, b, w - b, w], [0, b, h - b, h]
    for i in range(3):
        for j in range(3):
            piece = src.crop((xs[i], ys[j], xs[i + 1], ys[j + 1]))
            tw, th = dx[i + 1] - dx[i], dy[j + 1] - dy[j]
            if tw > 0 and th > 0 and piece.width and piece.height:
                out.alpha_composite(piece.resize((tw, th), Image.Resampling.LANCZOS), (dx[i], dy[j]))
    return out


@lru_cache(maxsize=None)
def _serif_font():
    fnt = (RESOURCES / "Fonts" / "nswos_serif.fnt").read_text(encoding="utf-8", errors="replace")
    page = Image.open(RESOURCES / "Fonts" / "nswos_serif.png").convert("RGBA")
    chars = {}
    for m in re.finditer(r"char id=(\d+)\s+x=(\d+)\s+y=(\d+)\s+width=(\d+)\s+height=(\d+)\s+"
                         r"xoffset=(-?\d+)\s+yoffset=(-?\d+)\s+xadvance=(\d+)", fnt):
        cid, x, y, w, h, xo, yo, adv = map(int, m.groups())
        chars[chr(cid)] = (page.crop((x, y, x + w, y + h)), xo, yo, adv)
    line = int(re.search(r"lineHeight=(\d+)", fnt).group(1))
    return chars, line


def serif_text(caption_str: str) -> Image.Image:
    chars, line = _serif_font()
    width = sum(chars.get(c, chars.get(" ", (None, 0, 0, line // 3)))[3] for c in caption_str) + 4
    img = Image.new("RGBA", (max(1, width), line + 8), (0, 0, 0, 0))
    x = 2
    for c in caption_str:
        glyph = chars.get(c)
        if glyph is None:
            x += line // 3
            continue
        g, xo, yo, adv = glyph
        if g.width and g.height:
            img.alpha_composite(g, (x + xo, max(0, yo)))
        x += adv
    return img.crop(img.getbbox()) if img.getbbox() else img


def pill_button(caption_str: str, size, pressed=False, fill=(28, 28, 36, 238), border=(200, 164, 93, 230)) -> Image.Image:
    """Clean NSWOS bordered pill button with centered serif typography."""
    from PIL import ImageDraw
    w, h = size
    bg_col = (min(255, fill[0] + 24), min(255, fill[1] + 18), min(255, fill[2] + 16), fill[3]) if pressed else fill
    out = Image.new("RGBA", size, bg_col)
    d = ImageDraw.Draw(out)
    d.rectangle((0, 0, w - 1, h - 1), outline=border, width=1)
    out.alpha_composite(contain(serif_text(caption_str), size, fill=0.62))
    return dim(out, 0.85) if pressed else out


def dim(img: Image.Image, factor=0.72) -> Image.Image:
    r, g, b, a = img.split()
    r, g, b = (ch.point(lambda v: int(v * factor)) for ch in (r, g, b))
    return Image.merge("RGBA", (r, g, b, a))


def text_button(caption: str, size, pressed=False) -> Image.Image:
    strip = Image.open(NLP / "UI" / "startMenu" / "button_bg.png").convert("RGBA")
    out = strip.resize(size, Image.Resampling.LANCZOS)
    out.alpha_composite(contain(text(caption), size, fill=0.62))
    return dim(out) if pressed else out


def caption(caption_text: str, size) -> Image.Image:
    return contain(text(caption_text), size, fill=0.95)


def panel(size) -> Image.Image:
    return nine(Image.open(P1 / "UIPause" / "notif_bg2.png").convert("RGBA"), size, 46)


def art(path: Path):
    return Image.open(path).convert("RGBA")


# ---------- what is replaced ----------
def _rank(letter):
    # the rank letters keep their aspect; cropped to the glyphs so they fill the frame height
    def make(size):
        im = art(P1 / "Rank" / f"rank_{letter}.png")
        return contain(im.crop(im.getbbox()), size, fill=1.0)
    return make


RANK_TINTS = {1: (70, 150, 70), 2: (175, 175, 180), 3: (214, 168, 60), 4: (200, 40, 40), 5: (170, 120, 60), 6: (110, 50, 170)}


def record_card(rank):
    """Record screen card: ChatGPT-generated dark NSWOS frame with subtle gold filigree and crimson smoke."""
    def make(size):
        src = WORKSPACE / "raw_assets" / "branding" / "skill_record_bg.png"
        if src.exists():
            return Image.open(src).convert("RGBA").resize(size, Image.Resampling.LANCZOS)
        w, h = size
        smoke = cover(art(S1 / "Background" / "select_bg.png").crop((300, 0, 1300, 898)), size)
        tint = Image.new("RGBA", size, RANK_TINTS[rank] + (255,))
        return Image.blend(smoke, tint, 0.35)
    return make


def record_frame(size):
    """Transparent overlay when skill_record_bg already provides the antique gold frame."""
    return Image.new("RGBA", size, (0, 0, 0, 0))


def record_pill(size):
    """Sleek dark charcoal pill with crisp 1px antique gold border."""
    w, h = size
    out = Image.new("RGBA", size, (18, 18, 24, 218))
    from PIL import ImageDraw
    d = ImageDraw.Draw(out)
    d.rectangle((0, 0, w - 1, h - 1), outline=(200, 164, 93, 215), width=1)
    return out


def training_gear_slot(size):
    """Dark obsidian gear slot square with stepped antique bronze/gold rim for TrainingInspector."""
    w, h = size
    out = Image.new("RGBA", size, (18, 18, 25, 242))
    from PIL import ImageDraw
    d = ImageDraw.Draw(out)
    d.rectangle((0, 0, w - 1, h - 1), outline=(148, 118, 66, 232), width=3)
    d.rectangle((3, 3, w - 4, h - 4), outline=(48, 42, 34, 215), width=2)
    # Corner micro-chamfers & subtle bronze corner studs
    for cx, cy in ((2, 2), (w - 3, 2), (2, h - 3), (w - 3, h - 3)):
        d.rectangle((cx - 1, cy - 1, cx + 1, cy + 1), fill=(214, 178, 102, 235))
    return out


def training_gear_border_equipped(size):
    """NSWOS antique gold frame with crisp corner brackets for equipped Training gears."""
    w, h = size
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    from PIL import ImageDraw
    d = ImageDraw.Draw(out)
    d.rectangle((1, 1, w - 2, h - 2), outline=(228, 186, 94, 245), width=3)
    d.rectangle((4, 4, w - 5, h - 5), outline=(140, 96, 40, 215), width=2)
    arm = max(10, min(w, h) // 5)
    hi = (255, 228, 148, 255)
    for (x0, y0, dx, dy) in ((0, 0, 1, 1), (w - 1, 0, -1, 1), (0, h - 1, 1, -1), (w - 1, h - 1, -1, -1)):
        d.line([(x0, y0), (x0 + dx * arm, y0)], fill=hi, width=4)
        d.line([(x0, y0), (x0, y0 + dy * arm)], fill=hi, width=4)
    return out


def training_gear_border_selected(size):
    """NSWOS crimson-and-gold targeting reticle frame for selected gear in Training."""
    w, h = size
    out = Image.new("RGBA", size, (0, 0, 0, 0))
    from PIL import ImageDraw
    d = ImageDraw.Draw(out)
    d.rectangle((0, 0, w - 1, h - 1), outline=(218, 66, 48, 240), width=4)
    d.rectangle((4, 4, w - 5, h - 5), outline=(252, 222, 134, 255), width=3)
    arm = max(12, min(w, h) // 4)
    hi = (255, 242, 182, 255)
    for (x0, y0, dx, dy) in ((0, 0, 1, 1), (w - 1, 0, -1, 1), (0, h - 1, 1, -1), (w - 1, h - 1, -1, -1)):
        d.line([(x0 + dx * 2, y0 + dy * 2), (x0 + dx * arm, y0 + dy * 2)], fill=hi, width=3)
        d.line([(x0 + dx * 2, y0 + dy * 2), (x0 + dx * 2, y0 + dy * arm)], fill=hi, width=3)
    return out


def _shop_art_or(rel: str, fallback):
    p = RESOURCES / "UI" / "NSWOS" / rel
    return Image.open(p).convert("RGBA") if p.exists() else fallback()


FRAME_OVERRIDES = {
    **{f"skill_bg{i}": record_card(i) for i in range(1, 7)},
    "skill_frame": record_frame,
    "detail_bg": record_pill,
    "gold_bg": record_pill,
    "change_btn": lambda s: pill_button("FORM", s, False, fill=(104, 26, 30, 235), border=(212, 174, 96, 240)),
    "change_btn2": lambda s: pill_button("FORM", s, True, fill=(104, 26, 30, 235), border=(212, 174, 96, 240)),
    # pause / confirm dialogs
    "resume": lambda s: contain(art(P1 / "UIPause" / "btn_resume.png"), s),
    "btm": lambda s: contain(art(P1 / "UIPause" / "btn_tomenu.png"), s),
    "confirm_bg": panel,
    "confirm_title": lambda s: caption("DO YOU CONFIRM", s),
    "surrender_text": lambda s: caption("Surrender this match?", s),
    "btm_text": lambda s: caption("Return to Main Menu?", s),
    "yes_btn1": lambda s: contain(art(P1 / "UIPause" / "btn_yes1.png"), s),
    "yes_btn2": lambda s: contain(art(P1 / "UIPause" / "btn_yes2.png"), s),
    "no_btn1": lambda s: contain(art(P1 / "UIPause" / "btn_no1.png"), s),
    "no_btn2": lambda s: contain(art(P1 / "UIPause" / "btn_no2.png"), s),
    "close_btn1": lambda s: contain(art(NLS / "Result" / "close_btn1.png").crop((0, 2, 61, 56)), s, fill=0.95),
    "close_btn2": lambda s: dim(contain(art(NLS / "Result" / "close_btn2.png").crop((0, 2, 61, 56)), s, fill=0.95)),
    # gear shop (reuse redesigned NSWOS shop art)
    "gears_bg": lambda s: cover(_shop_art_or("shop/bg.png", lambda: art(S1 / "GearUI" / "gear_bg.png")), s),
    "gearBuy_btn": lambda s: contain(_shop_art_or("shop/buy.png", lambda: art(S1 / "GearUI" / "gear_buy.png")), s, fill=1.0),
    "gearBuy_btn2": lambda s: dim(contain(_shop_art_or("shop/buy.png", lambda: art(S1 / "GearUI" / "gear_buy.png")), s, fill=1.0)),
    # result
    "result_title": lambda s: caption("RESULT", s),
    "gameover_bg": lambda s: cover(art(P1 / "Rank" / "gameover_bg.png") if (P1 / "Rank" / "gameover_bg.png").exists()
                                   else art(S1 / "InGame" / "gameover_bg.png"), s),
    "list_bg": lambda s: nine(art(S1 / "InGame" / "listBg_mode1.png"), s, 40),
    "time_bg": lambda s: nine(art(S1 / "InGame" / "time_bg.png"), s, 12),
    "coin_bg": lambda s: nine(art(S1 / "InGame" / "time_bg.png"), s, 12),
    "result_C": _rank("C"), "result_B": _rank("B"), "result_A": _rank("A"), "result_S": _rank("S"),
    "result_SS": _rank("SS"), "result_SSS": _rank("SSS"), "result_SSSR": _rank("SSSR"),
    "result_Defeat": lambda s: contain(art(P1 / "Rank" / "res_defeat.png"), s, fill=1.0),
}

LOOSE_OVERRIDES = {
    "Options/options_btn.png": lambda s: contain(art(S1 / "MainMenu" / "menu02_button.png"), s, fill=1.0),
    "Options/custom_hud_btn.png": lambda s: caption("CUSTOM HUD", s),
    "Options/options_title.png": lambda s: caption("OPTIONS", s),
    "UI/Training/btn_maxlv.png": lambda s: text_button("MAX LV", s),
    "UI/Training/btn_maxlv2.png": lambda s: text_button("MAX LV", s, True),
    "UI/Training/btn_fullhp.png": lambda s: text_button("FULL HP", s),
    "UI/Training/btn_fullhp2.png": lambda s: text_button("FULL HP", s, True),
    "UI/Training/btn_kill.png": lambda s: text_button("KILL", s),
    "UI/Training/btn_kill2.png": lambda s: text_button("KILL", s, True),
    "UI/Training/btn_respawn.png": lambda s: text_button("RESPAWN", s),
    "UI/Training/btn_respawn2.png": lambda s: text_button("RESPAWN", s, True),
    "UI/Training/gearbg.png": training_gear_slot,
    "UI/Training/gear_border_orange.png": training_gear_border_equipped,
    "UI/Training/gear_border_selected.png": training_gear_border_selected,
    "UI/option_btn.png": lambda s: text_button("OPTION", s),
    "UI/auto_btn_on.png": lambda s: text_button("AUTO ON", s),
    "UI/auto_btn_off.png": lambda s: text_button("AUTO OFF", s, True),
}


def frame_sizes() -> dict[str, tuple[int, int]]:
    import sys
    sys.path.insert(0, str(TOOLS_DIR))
    import import_lib
    sizes = {}
    for plist in sorted(RESOURCES.glob("*.plist")):
        try:
            frames = import_lib.read_sheet(plist)
        except Exception:
            continue
        for name in FRAME_OVERRIDES:
            if name in frames and name not in sizes:
                sizes[name] = (int(frames[name].src_w), int(frames[name].src_h))
    return sizes


LOOSE_TARGET_SIZES = {
    "UI/Training/gearbg.png": (88, 84),
    "UI/Training/gear_border_orange.png": (88, 84),
    "UI/Training/gear_border_selected.png": (88, 84),
}


def build() -> list[str]:
    OUT.mkdir(parents=True, exist_ok=True)
    names = []
    sizes = frame_sizes()
    for name, make in FRAME_OVERRIDES.items():
        if name not in sizes:
            print(f"[NSWOS_UI] frame {name} not found in BlackSoul atlases, skipped")
            continue
        make(sizes[name]).save(OUT / f"{name}.png", optimize=True)
        names.append(name)
    for rel, make in LOOSE_OVERRIDES.items():
        path = RESOURCES / rel
        if not path.exists():
            print(f"[NSWOS_UI] {rel} missing, skipped")
            continue
        target_sz = LOOSE_TARGET_SIZES.get(rel, Image.open(path).size)
        make(target_sz).save(path, optimize=True)
    return names
