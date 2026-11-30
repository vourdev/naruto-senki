#!/usr/bin/env python3
"""Select name plate (Select/<Hero>_font.png) per AGENTS.md §4.

Top line: kanji in the game's calligraphy font fztc.ttf, tan/orange gradient (#DE9B67 -> #E2BA83),
thin black outline and a soft white outer glow (r 1.2, alpha ~75).
Bottom line: romaji in njnaruto.ttf, white, thin black outline. Canvas: height 58,
width max(140, text width + 24). AGENTS.md §4 requires the black outline share to stay at
24-28% of the visible text pixels; SS=4 with 0.85/0.65 px strokes lands all five V6 name plates
inside that band (25.5-27.8%).

Usage: python3 tools/render_name_plate.py <Hero> "<kanji>" "<ROMAJI>"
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
SS = 4  # supersampling (fractional outline widths need a higher grid than 3x)
H = 58
KANJI_SIZE, LATIN_SIZE = 29, 17
# AGENTS.md §4: keep the black outline at 24-28% of text pixels (not a thick 3 px solid border).
KANJI_STROKE, LATIN_STROKE = 0.85, 0.65
TOP, BOTTOM = (0xDE, 0x9B, 0x67), (0xE2, 0xBA, 0x83)


def render(kanji: str, latin: str) -> Image.Image:
    fk = ImageFont.truetype(str(FONT_KANJI), KANJI_SIZE * SS)
    fl = ImageFont.truetype(str(FONT_LATIN), LATIN_SIZE * SS)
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

    k_fill, k_edge = layer(kanji, fk, 1 * SS, KANJI_STROKE)
    l_fill, l_edge = layer(latin, fl, 35 * SS, LATIN_STROKE)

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
    hero, kanji, latin = argv[1], argv[2], argv[3]
    out = PROJECT_ROOT / "Resources" / "Select" / f"{hero}_font.png"
    img = render(kanji, latin)
    img.save(out)
    print(f"[NAME_PLATE] {out.relative_to(PROJECT_ROOT)} {img.size} black {black_ratio(img):.1%}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
