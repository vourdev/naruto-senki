#!/usr/bin/env python3
"""Select name plate (Select/<Hero>_font.png) per AGENTS.md §4.

Top line: kanji in the game's calligraphy font fztc.ttf, tan/orange gradient (#DE9B67 -> #E2BA83),
thin black outline (~1.8 px, supersampled) and a soft white outer glow (r 1.2, alpha ~75).
Bottom line: romaji in njnaruto.ttf, white, ~1.4 px black outline. Canvas: height 58,
width max(140, text width + 24). The outline share matches the official Naruto plate (black_ratio
within 3 points; AGENTS' 25.9% figure is not reproducible on the shipped plate).

The V6 plates (Kawaki, KawakiAdult, Mitsuki, OugaYatsume, Matsuri) were rendered with a thinner
style (V6_STYLE: SS 4, kanji 29 px, strokes 0.85/0.65 px, black share 25.5-27.8%); it is a per-call
option (`--style v6`), not the default.

Usage: python3 tools/render_name_plate.py <Hero> "<kanji>" "<ROMAJI>" [--style v6]
"""

from __future__ import annotations

import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RAW = PROJECT_ROOT.parent.parent.parent / "raw_assets"
FONT_KANJI = RAW / "extracted_nsvk_assets" / "Fonts" / "fztc.ttf"
FONT_LATIN = RAW / "extracted_v1.27_beta4" / "assets" / "Fonts" / "njnaruto.ttf"
SS = 3  # supersampling
H = 58
KANJI_SIZE, LATIN_SIZE = 27, 17
# 1.2 / 1.0 px gives the same black share as the official Naruto plate (Select.plist Naruto_font)
KANJI_STROKE, LATIN_STROKE = 1.2, 1.0
# thinner style used for the V6 plates (render(..., **V6_STYLE)); SS 4 for the fractional strokes
V6_STYLE = {"ss": 4, "kanji_size": 29, "latin_size": 17, "kanji_stroke": 0.85, "latin_stroke": 0.65}
# V7 plates (long romaji names): ss 4 rounds the stroke to 4/4 px like V6_STYLE's 4/3, so the black
# share lands at 24-26% for names whose Latin line is much wider than the kanji (AGENTS.md §4 range).
V7_STYLE = {"ss": 4, "kanji_size": 29, "latin_size": 17, "kanji_stroke": 1.0, "latin_stroke": 0.75}
STYLES = {"default": {}, "v6": V6_STYLE, "v7": V7_STYLE}
TOP, BOTTOM = (0xDE, 0x9B, 0x67), (0xE2, 0xBA, 0x83)


def render(kanji: str, latin: str, *, ss: int = SS, kanji_size: int = KANJI_SIZE, latin_size: int = LATIN_SIZE,
           kanji_stroke: float = KANJI_STROKE, latin_stroke: float = LATIN_STROKE) -> Image.Image:
    SS = ss  # noqa: N806 (local supersampling factor)
    fk = ImageFont.truetype(str(FONT_KANJI), kanji_size * SS)
    fl = ImageFont.truetype(str(FONT_LATIN), latin_size * SS)
    tw = max(fk.getlength(kanji), fl.getlength(latin)) / SS
    W = int(max(140, tw + 24))
    big = (W * SS, H * SS)
    out = Image.new("RGBA", big, (0, 0, 0, 0))

    def layer(text, font, y, stroke):
        x = (big[0] - font.getlength(text)) / 2
        fill = Image.new("L", big, 0)
        ImageDraw.Draw(fill).text((x, y), text, font=font, fill=255)
        edge = Image.new("L", big, 0)
        ImageDraw.Draw(edge).text((x, y), text, font=font, fill=255, stroke_width=int(round(stroke * SS)), stroke_fill=255)
        return fill, edge

    k_fill, k_edge = layer(kanji, fk, 1 * SS, kanji_stroke)
    l_fill, l_edge = layer(latin, fl, 35 * SS, latin_stroke)

    # soft white glow around the kanji
    glow = k_edge.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1.2 * SS))
    out.paste(Image.new("RGBA", big, (255, 255, 255, 75)), (0, 0), glow)
    # black outlines
    black = Image.new("RGBA", big, (0, 0, 0, 255))
    out.paste(black, (0, 0), k_edge)
    out.paste(black, (0, 0), l_edge)
    # kanji gradient fill
    grad = np.zeros((big[1], big[0], 4), np.uint8)
    ys = np.clip((np.arange(big[1]) - SS) / (32 * SS), 0, 1)[:, None]
    for c in range(3):
        grad[..., c] = (TOP[c] + (BOTTOM[c] - TOP[c]) * ys).astype(np.uint8)
    grad[..., 3] = 255
    out.paste(Image.fromarray(grad, "RGBA"), (0, 0), k_fill)
    out.paste(Image.new("RGBA", big, (255, 255, 255, 255)), (0, 0), l_fill)
    return out.resize((W, H), Image.Resampling.LANCZOS)


def black_ratio(img: Image.Image) -> float:
    a = np.asarray(img.convert("RGBA")).astype(int)
    text = a[..., 3] > 128
    dark = text & (a[..., :3].max(axis=2) < 60)
    return float(dark.sum()) / max(1, int(text.sum()))


def main(argv) -> int:
    import argparse
    ap = argparse.ArgumentParser(description="Render Select/<Hero>_font.png")
    ap.add_argument("hero")
    ap.add_argument("kanji")
    ap.add_argument("latin")
    ap.add_argument("--style", choices=sorted(STYLES), default="default")
    args = ap.parse_args(argv[1:])
    hero, kanji, latin = args.hero, args.kanji, args.latin
    out = PROJECT_ROOT / "Resources" / "Select" / f"{hero}_font.png"
    img = render(kanji, latin, **STYLES[args.style])
    img.save(out)
    print(f"[NAME_PLATE] {out.relative_to(PROJECT_ROOT)} {img.size} black {black_ratio(img):.1%}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
