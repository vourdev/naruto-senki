#!/usr/bin/env python3
"""
Blacksoul-style UI generator for imported characters.

For every hero it writes:
  Resources/UI/<Hero>_skill1..5.png   round skill-button icons
  Resources/Select/<Hero>_font.png    name plate shown on the select screen

Skill icons: the "peak" frame of action skill0N (the frame with the most opaque pixels, i.e. the
widest pose / biggest effect) is cut from the hero's sprite sheets, framed on a tinted radial
background inside a dark metallic ring, rendered at 70x70 and downsampled to the engine size.
The HUD shows icons with ActionButton::setDisplayFrame() without scaling and every stock icon in
UI.plist is 44x44, so 44 is the default output size (--size 70 writes full-size masters instead).

Usage:
  python3 tools/generate_hero_ui.py                     # all new heroes
  python3 tools/generate_hero_ui.py Anko Kabuto         # selected heroes
  python3 tools/generate_hero_ui.py --masters DIR       # also keep 70x70 masters in DIR
"""

import argparse
import colorsys
import io
import plistlib
import re
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RES = PROJECT_ROOT / "Resources"
NINJA = RES / "Unit" / "Ninja"
# v1.27 UI atlas sliced by tools/extract_sprites.py (UI.pvr.ccz is CCZp-encrypted, key in that script)
V127_UI = PROJECT_ROOT.parents[2] / "raw_assets/v1.27_beta4_sliced/Sliced_Sprites/UI"
V127_SELECT = V127_UI.parent / "Select"  # official brush-style name plates (<Hero>_font.png)

# Skill icons are taken from existing art instead of being generated:
#   ("v127", name)  -> official icon from the v1.27 client (<name>_skill1..5)
#   ("stock", name) -> icon of a stock hero in Resources/UI.plist; the 5 Kage pack replaced these heroes'
#                      slots (Ay <- Lee, Mei <- Neji, Onoki <- Konan), so their skill order matches.
ICON_SOURCES = {
    "Anko": ("v127", "Anko"),
    "Anko3": ("v127", "Anko3"),
    "Kabuto": ("v127", "Kabuto"),
    "Kurenai": ("v127", "Kurenai"),
    "Hashirama": ("v127", "Hashirama"),
    "SageHashirama": ("v127", "SageHashirama"),
    "Ay": ("stock", "Lee"),
    "Mei": ("stock", "Neji"),
    "Onoki": ("stock", "Konan"),
}

MASTER = 70  # render size

# hero -> (sheet dirs to search for frames, kanji line, latin line)
HEROES = {
    "Anko": (["Anko"], "御手洗アンコ", "MITARASHI ANKO"),
    "Anko3": (["Anko3"], "御手洗アンコ", "ANKO (CURSE MARK)"),
    "Kabuto": (["Kabuto"], "薬師カブト", "YAKUSHI KABUTO"),
    "Kurenai": (["Kurenai"], "夕日紅", "YUHI KURENAI"),
    "Hashirama": (["Hashirama", "SageHashirama"], "千手柱間", "SENJU HASHIRAMA"),
    "SageHashirama": (["SageHashirama", "Hashirama"], "千手柱間", "HASHIRAMA (SAGE)"),
    "Ay": (["Ay"], "四代目雷影", "RAIKAGE A"),
    "Mei": (["Mei"], "照美メイ", "TERUMI MEI"),
    "Onoki": (["Onoki"], "オオノキ", "ONOKI"),
    # V8 sprite pack batch
    "Fugaku": (["Fugaku"], "宇智波富岳", "UCHIHA FUGAKU"),
    "Gengetsu": (["Gengetsu"], "鬼灯幻月", "HOZUKI GENGETSU"),
    "KinkakuGinkaku": (["KinkakuGinkaku"], "金角银角", "KINKAKU & GINKAKU"),
    "KashinKoji": (["KashinKoji"], "果心居士", "KASHIN KOJI"),
    "PainShurado": (["PainShurado"], "佩恩 修罗道", "PAIN SHURADO"),
    # Konan's kit was replaced by the "Konan Akatsuki" pack: icons show the new jutsu
    "Konan": (["Konan"], "小南", "KONAN"),
}

FONT_JP = ["/System/Library/Fonts/ヒラギノ角ゴシック W8.ttc", "/System/Library/Fonts/ヒラギノ角ゴシック W6.ttc",
           "/System/Library/Fonts/Hiragino Sans GB.ttc"]
FONT_LATIN = ["/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf",
              "/System/Library/Fonts/Supplemental/Arial Bold.ttf"]


def first_font(paths, size):
    for p in paths:
        if Path(p).exists():
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


# ------------------------------------------------------------------------------------------
# sprite sheet access
# ------------------------------------------------------------------------------------------

def parse_rect(s):
    n = [int(float(v)) for v in re.findall(r"-?\d+(?:\.\d+)?", s)]
    return n[0], n[1], n[2], n[3]


class FrameLibrary:
    def __init__(self, dirs):
        self.frames = {}
        for d in dirs:
            for plist in sorted((NINJA / d).glob("*.plist")):
                data = plistlib.load(io.BytesIO(plist.read_bytes()))
                tex = plist.parent / data.get("metadata", {}).get("textureFileName", plist.stem + ".png")
                for name, fd in data.get("frames", {}).items():
                    key = name[:-4] if name.endswith(".png") else name
                    self.frames.setdefault(key, (tex, fd))
        self._sheets = {}

    def image(self, name):
        if name not in self.frames:
            return None
        tex, fd = self.frames[name]
        if tex not in self._sheets:
            self._sheets[tex] = Image.open(tex).convert("RGBA")
        sheet = self._sheets[tex]
        x, y, w, h = parse_rect(fd.get("frame") or fd.get("textureRect"))
        if fd.get("rotated") or fd.get("textureRotated"):
            # stored 90 degrees clockwise; undo with a counter-clockwise turn
            return sheet.crop((x, y, x + h, y + w)).rotate(90, expand=True)
        return sheet.crop((x, y, x + w, y + h))


def action_frames(hero, action):
    root = ET.parse(NINJA / hero / f"{hero}.xml").getroot()
    for a in root:
        if a.attrib.get("name") == action:
            return [f.text.strip() for f in a.iter("f") if f.text]
    return []


def peak_frame(lib, names):
    best, best_score = None, -1
    for n in dict.fromkeys(names):
        im = lib.image(n)
        if im is None:
            continue
        score = sum(im.getchannel("A").histogram()[41:])
        if score > best_score:
            best, best_score = im, score
    return best


# ------------------------------------------------------------------------------------------
# rendering
# ------------------------------------------------------------------------------------------

def dominant_color(im):
    small = im.resize((24, 24), Image.Resampling.BILINEAR)
    acc, n = [0, 0, 0], 0
    for r, g, b, a in (small.getpixel((x, y)) for y in range(24) for x in range(24)):
        if a > 100 and max(r, g, b) - min(r, g, b) > 25:  # skip grey / outline pixels
            acc[0] += r; acc[1] += g; acc[2] += b; n += 1
    if not n:
        return (90, 120, 170)
    # keep the hue but lift muddy browns/greys so the disc reads like the stock icons
    h, s, v = colorsys.rgb_to_hsv(*(c / n / 255 for c in acc))
    r, g, b = colorsys.hsv_to_rgb(h, max(s, 0.55), max(v, 0.62))
    return int(r * 255), int(g * 255), int(b * 255)


def radial_bg(size, color):
    bg = Image.new("RGBA", (size, size))
    px = bg.load()
    c = (size - 1) / 2
    for yy in range(size):
        for xx in range(size):
            d = min(1.0, ((xx - c) ** 2 + (yy - c) ** 2) ** 0.5 / c)
            k = 1.25 - 0.95 * d  # bright core, dark edge
            px[xx, yy] = tuple(max(0, min(255, int(v * k))) for v in color) + (255,)
    return bg


def render_icon(frame):
    S = MASTER
    color = dominant_color(frame)
    icon = radial_bg(S, color)

    # trim, then fit the pose into the disc
    bbox = frame.getchannel("A").point(lambda v: 255 if v > 30 else 0).getbbox()
    if bbox:
        frame = frame.crop(bbox)
    inner = S - 16
    scale = min(inner / frame.width, inner / frame.height) * 1.15  # slight zoom, ring hides the edges
    fw, fh = max(1, int(frame.width * scale)), max(1, int(frame.height * scale))
    frame = frame.resize((fw, fh), Image.Resampling.LANCZOS)

    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    glow.paste((255, 255, 255, 110), ((S - fw) // 2, (S - fh) // 2), frame.getchannel("A"))
    icon.alpha_composite(glow.filter(ImageFilter.GaussianBlur(3)))
    icon.alpha_composite(frame, ((S - fw) // 2, (S - fh) // 2))

    # circular cut
    r_disc = S / 2 - 6
    mask = Image.new("L", (S * 4, S * 4), 0)
    ImageDraw.Draw(mask).ellipse([(S * 2 - r_disc * 4), (S * 2 - r_disc * 4),
                                  (S * 2 + r_disc * 4), (S * 2 + r_disc * 4)], fill=255)
    mask = mask.resize((S, S), Image.Resampling.LANCZOS)
    disc = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    disc.paste(icon, (0, 0), mask)

    # soft outer halo + dark metallic ring (matches the stock UI.plist icons)
    out = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    halo = Image.new("L", (S, S), 0)
    ImageDraw.Draw(halo).ellipse([2, 2, S - 3, S - 3], fill=150)
    out.paste((235, 230, 215, 255), (0, 0), halo.filter(ImageFilter.GaussianBlur(2.2)))
    out.alpha_composite(disc)

    ring = Image.new("RGBA", (S * 4, S * 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(ring)
    c = S * 2
    d.ellipse([c - r_disc * 4 - 10, c - r_disc * 4 - 10, c + r_disc * 4 + 10, c + r_disc * 4 + 10],
              outline=(28, 24, 22, 255), width=14)
    d.arc([c - r_disc * 4 - 4, c - r_disc * 4 - 4, c + r_disc * 4 + 4, c + r_disc * 4 + 4],
          200, 340, fill=(150, 145, 135, 200), width=4)
    out.alpha_composite(ring.resize((S, S), Image.Resampling.LANCZOS))

    # inner vignette
    vig = Image.new("L", (S, S), 0)
    ImageDraw.Draw(vig).ellipse([S / 2 - r_disc, S / 2 - r_disc, S / 2 + r_disc, S / 2 + r_disc],
                                outline=120, width=3)
    shade = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    shade.paste((0, 0, 0, 255), (0, 0), ImageChops.multiply(vig.filter(ImageFilter.GaussianBlur(2)), mask))
    out.alpha_composite(shade)
    return out


def outlined_text(draw, pos, text, font, fill, outline, width):
    draw.text(pos, text, font=font, fill=fill, stroke_width=width, stroke_fill=outline)


def render_font(kanji, latin, size=(152, 56)):
    W, H = size
    sc = 4  # supersample
    img = Image.new("RGBA", (W * sc, H * sc), (0, 0, 0, 0))

    # kanji: orange-gold gradient with dark brown outline
    jp = first_font(FONT_JP, 30 * sc)
    while jp.getlength(kanji) > (W - 6) * sc and jp.size > 12 * sc:
        jp = first_font(FONT_JP, jp.size - sc)
    tw = jp.getlength(kanji)
    jx, jy = (W * sc - tw) / 2, 1 * sc
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).text((jx, jy), kanji, font=jp, fill=(255, 255, 255, 255), stroke_width=0)
    grad = Image.new("RGBA", img.size)
    gp = ImageDraw.Draw(grad)
    top, bottom = (255, 214, 140), (196, 108, 42)
    for yy in range(img.height):
        t = min(1.0, max(0.0, (yy - jy) / (32 * sc)))
        gp.line([(0, yy), (img.width, yy)], fill=tuple(int(a + (b - a) * t) for a, b in zip(top, bottom)) + (255,))
    outline = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(outline).text((jx, jy), kanji, font=jp, fill=(60, 30, 12, 255), stroke_width=3 * sc,
                                 stroke_fill=(60, 30, 12, 255))
    img.alpha_composite(outline)
    img.paste(grad, (0, 0), layer.getchannel("A"))

    # latin: white bold italic with black outline
    la = first_font(FONT_LATIN, 15 * sc)
    while la.getlength(latin) > (W - 8) * sc and la.size > 8 * sc:
        la = first_font(FONT_LATIN, la.size - sc)
    lw = la.getlength(latin)
    d = ImageDraw.Draw(img)
    outlined_text(d, ((W * sc - lw) / 2, 36 * sc), latin, la, (255, 255, 255, 255), (0, 0, 0, 255), 2 * sc)

    img = img.resize((W, H), Image.Resampling.LANCZOS)
    bbox = img.getbbox()
    return img.crop((0, 0, W, H)) if not bbox else img


# ------------------------------------------------------------------------------------------

_STOCK_UI = None


def stock_icon(name):
    """Untrimmed frame <name> from Resources/UI.plist."""
    global _STOCK_UI
    if _STOCK_UI is None:
        data = plistlib.load(open(RES / "UI.plist", "rb"))
        _STOCK_UI = (data, Image.open(RES / data["metadata"].get("textureFileName", "UI.png")).convert("RGBA"))
    data, sheet = _STOCK_UI
    fd = data["frames"].get(name) or data["frames"][name + ".png"]
    x, y, w, h = parse_rect(fd.get("frame") or fd.get("textureRect"))
    rotated = fd.get("rotated") or fd.get("textureRotated")
    im = sheet.crop((x, y, x + h, y + w)).rotate(90, expand=True) if rotated else sheet.crop((x, y, x + w, y + h))
    sw, sh = parse_rect("{" + (fd.get("sourceSize") or fd.get("spriteSourceSize") or f"{{{w},{h}}}") + ",{0,0}}")[:2]
    ox, oy = [int(float(v)) for v in re.findall(r"-?\d+(?:\.\d+)?", fd.get("offset") or fd.get("spriteOffset") or "{0,0}")]
    out = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
    out.paste(im, ((sw - w) // 2 + ox, (sh - h) // 2 - oy))
    return out


def save_font(hero, kanji, latin):
    """Official v1.27 name plate when the client has one, otherwise a rendered fallback."""
    dst = RES / "Select" / f"{hero}_font.png"
    official = V127_SELECT / f"{hero}_font.png"
    if official.exists():
        Image.open(official).convert("RGBA").save(dst)
        return "v127"
    render_font(kanji, latin).save(dst)
    return "rendered"


def copy_icons(hero, size):
    kind, src = ICON_SOURCES[hero]
    for n in range(1, 6):
        if kind == "v127":
            im = Image.open(V127_UI / f"{src}_skill{n}.png").convert("RGBA")
        else:
            im = stock_icon(f"{src}_skill{n}")
        if im.size != (size, size):
            im = im.resize((size, size), Image.Resampling.LANCZOS)
        im.save(RES / "UI" / f"{hero}_skill{n}.png")
    return f"{kind}:{src}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("heroes", nargs="*")
    ap.add_argument("--size", type=int, default=44, help="output icon size (engine uses 44)")
    ap.add_argument("--masters", type=Path, default=None, help="also save 70x70 masters here")
    ap.add_argument("--generate-icons", action="store_true",
                    help="render icons from sprites even for heroes listed in ICON_SOURCES")
    args = ap.parse_args()

    for hero in args.heroes or HEROES:
        dirs, kanji, latin = HEROES[hero]
        if hero in ICON_SOURCES and not args.generate_icons:
            src = copy_icons(hero, args.size)
            print(f"[UI] {hero}: skill1..5 from {src} + font ({save_font(hero, kanji, latin)})")
            continue
        lib = FrameLibrary(dirs)
        for n in range(1, 6):
            names = action_frames(hero, f"skill0{n}")
            frame = peak_frame(lib, names)
            if frame is None:
                print(f"[UI] {hero} skill{n}: no frames found, skipped")
                continue
            icon = render_icon(frame)
            if args.masters:
                args.masters.mkdir(parents=True, exist_ok=True)
                icon.save(args.masters / f"{hero}_skill{n}.png")
            out = icon if args.size == MASTER else icon.resize((args.size, args.size), Image.Resampling.LANCZOS)
            out.save(RES / "UI" / f"{hero}_skill{n}.png")
        print(f"[UI] {hero}: skill1..5 ({args.size}px) + font ({save_font(hero, kanji, latin)})")


if __name__ == "__main__":
    main()
