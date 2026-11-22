#!/usr/bin/env python3
"""
Select-screen card generator (Resources/Select/<Hero>_select.png, 35x65).

Stock cards are a tight face close-up inside a slanted frame: the face spans the card width
(cheek to cheek), the eyes sit at ~43% of the card height and the chin at ~77%. The frame (1px black
outline + 1px cream line, 3px on the right edge) and the parallelogram alpha are copied from a stock
card in Select.plist, so the new cards line up pixel-exact with the rest of the grid.

Per hero we only need: a portrait source, the eye line and the left/right face edges (in source px).

Usage:
  python3 tools/generate_select_cards.py              # all heroes below (+ official v1.27 copies)
  python3 tools/generate_select_cards.py Ay Mei       # selected heroes
  python3 tools/generate_select_cards.py --preview /tmp/cards.png
"""

import argparse
import plistlib
import re
from pathlib import Path

from PIL import Image, ImageFilter

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RES = PROJECT_ROOT / "Resources"
PORTRAITS = (PROJECT_ROOT.parents[2] / "raw_assets/custom_sprites/Naruto Senki PACK Sprite v1/5 Kage/"
             "_cropped_portraits")

# Heroes whose sprites come from the v1.27 client use its official cards as-is (sliced from the
# CCZp-encrypted Select.pvr.ccz by tools/extract_sprites.py).
V127_SELECT = PROJECT_ROOT.parents[2] / "raw_assets/v1.27_beta4_sliced/Sliced_Sprites/Select"
OFFICIAL = ("Anko", "Kabuto", "Kurenai")

CARD_W, CARD_H = 35, 65
EYE_LINE = 0.43       # eye height as a fraction of the card height (stock average)
FRAME_TEMPLATE = "Minato"

# hero -> (source image relative to PORTRAITS, eye_y, face_left_x, face_right_x, background rgb)
HEROES = {
    "Hashirama": ("Record/Hashirama_full.png", 50, 94, 166, (40, 34, 38)),
    "Ay": ("Ay_cutout.png", 53, 118, 185, (44, 52, 70)),
    "Mei": ("Mei_cutout.png", 82, 78, 134, (34, 46, 74)),
    "Onoki": ("Onoki_cutout.png", 53, 143, 230, (62, 40, 46)),
}


def stock_card(name):
    data = plistlib.load(open(RES / "Select.plist", "rb"))
    sheet = Image.open(RES / data["metadata"].get("textureFileName", "Select.png")).convert("RGBA")
    fd = data["frames"].get(f"{name}_select.png") or data["frames"][f"{name}_select"]
    x, y, w, h = [int(v) for v in re.findall(r"-?\d+", fd.get("frame") or fd["textureRect"])]
    if fd.get("rotated") or fd.get("textureRotated"):
        return sheet.crop((x, y, x + h, y + w)).rotate(90, expand=True)
    return sheet.crop((x, y, x + w, y + h))


def interior_mask(card):
    """Pixels inside the frame: per row, the alpha span minus 2px left / 3px right; rows 2..61."""
    a = card.getchannel("A")
    mask = Image.new("L", card.size, 0)
    for y in range(2, card.height - 3):
        xs = [x for x in range(card.width) if a.getpixel((x, y)) > 0]
        if not xs:
            continue
        for x in range(xs[0] + 2, xs[-1] - 2):
            mask.putpixel((x, y), 255)
    return mask


def face_crop(src, eye_y, x0, x1, bg):
    w = x1 - x0
    h = w * CARD_H / CARD_W
    cx = (x0 + x1) / 2
    left, top = cx - w / 2, eye_y - EYE_LINE * h
    box = tuple(int(round(v)) for v in (left, top, left + w, top + h))

    # pad with transparency when the box leaves the source (e.g. hair above the image top)
    canvas = Image.new("RGBA", (box[2] - box[0], box[3] - box[1]), (0, 0, 0, 0))
    canvas.alpha_composite(src.crop((max(0, box[0]), max(0, box[1]), min(src.width, box[2]),
                                     min(src.height, box[3]))),
                           (max(0, -box[0]), max(0, -box[1])))

    # cutouts have no background: use a dark vertical gradient like the stock cards
    back = Image.new("RGBA", canvas.size)
    for yy in range(canvas.height):
        k = 1.15 - 0.6 * yy / max(1, canvas.height - 1)
        back.paste(tuple(min(255, int(c * k)) for c in bg) + (255,), (0, yy, canvas.width, yy + 1))
    back.alpha_composite(canvas)

    out = back.resize((CARD_W, CARD_H), Image.Resampling.LANCZOS)
    return out.filter(ImageFilter.UnsharpMask(radius=0.8, percent=60, threshold=2))


def make_card(hero, template, inner):
    rel, eye_y, x0, x1, bg = HEROES[hero]
    src = Image.open(PORTRAITS / rel).convert("RGBA")
    face = face_crop(src, eye_y, x0, x1, bg)
    card = template.copy()          # frame + alpha from the stock card
    card.paste(face, (0, 0), inner)  # face only inside the frame
    return card


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("heroes", nargs="*")
    ap.add_argument("--preview", type=Path, default=None, help="write a 5x zoomed strip with stock cards")
    args = ap.parse_args()

    template = stock_card(FRAME_TEMPLATE)
    inner = interior_mask(template)
    heroes = args.heroes or list(HEROES) + list(OFFICIAL)
    cards = []
    for hero in heroes:
        if hero in OFFICIAL:
            card = Image.open(V127_SELECT / f"{hero}_select.png").convert("RGBA")
        else:
            card = make_card(hero, template, inner)
        card.save(RES / "Select" / f"{hero}_select.png")
        cards.append(card)
        print(f"[select] {hero}_select.png")

    if args.preview:
        ref = [stock_card(n) for n in ("Tobi", "Kimimaro", "Fuu", "Minato")]
        strip = Image.new("RGBA", ((CARD_W + 4) * (len(ref) + len(cards)), CARD_H + 4), (70, 22, 22, 255))
        for i, c in enumerate(ref + cards):
            strip.alpha_composite(c, (i * (CARD_W + 4), 2))
        strip.resize((strip.width * 5, strip.height * 5), Image.Resampling.NEAREST).save(args.preview)


if __name__ == "__main__":
    main()
