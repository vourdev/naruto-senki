#!/usr/bin/env python3
"""Render a unit's action frames exactly where the engine draws them.

Every cell places the frame with the engine semantics (CCSprite anchor (0.5, 0),
plist ``offset`` + ``sourceSize``), draws the ground line (green, y=0) and the HP
bar line (red, y = Idle ``attackRangeY``), plus a 10 px height grid. Use it to
check that the CHARACTER'S FEET sit on the green line in every frame. Do not
judge by the lowest opaque pixel: glow, craters and dust may sink below the feet.

    python3 tools/frame_truepos.py NarutoHokage --actions skill04 --out /tmp/hk4
    python3 tools/frame_truepos.py NarutoBaryon --mon NarutoBaryonYataikuzu --out /tmp/yk

Writes ``<out>_<n>.png`` sheets (32 cells each).
"""
import argparse
import glob
import os
import plistlib
import re

from PIL import Image, ImageDraw

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
NINJA = os.path.join(ROOT, "Resources", "Unit", "Ninja")
MON = os.path.join(ROOT, "Resources", "Unit", "Mon")


def _nums(s):
    return [float(v) for v in re.findall(r"-?[\d.]+", s)]


def load_frames(hero):
    frames = {}
    for p in sorted(glob.glob(os.path.join(NINJA, hero, "*.plist"))):
        with open(p, "rb") as fh:
            data = plistlib.load(fh)
        tex = Image.open(p[:-6] + ".png").convert("RGBA")
        for name, v in data["frames"].items():
            frames[name] = (tex, v)
    return frames


def placed(frames, name):
    """Trimmed image + (left, bottom) in engine coords relative to the anchor."""
    tex, v = frames[name]
    x, y, w, h = _nums(v["frame"])
    ox, oy = _nums(v["offset"])
    _, sh = _nums(v["sourceSize"])
    if v.get("rotated"):
        img = tex.crop((x, y, x + h, y + w)).rotate(90, expand=True)
    else:
        img = tex.crop((x, y, x + w, y + h))
    return img, (ox - w / 2, sh / 2 + oy - h / 2)


def xml_actions(path):
    text = open(path).read()
    return [(m.group(1), re.findall(r"<f>([^<]+)</f>", m.group(2)))
            for m in re.finditer(r'<action name="([^"]+)"(.*?)</action>', text, re.S)]


def hp_height(hero):
    text = open(os.path.join(NINJA, hero, hero + ".xml")).read()
    idle = re.search(r'<action name="Idle">.*?</action>', text, re.S).group(0)
    m = re.search(r'<p type="attackRangeY">([^<]+)</p>', idle)
    return float(m.group(1)) if m else 80.0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("hero")
    ap.add_argument("--actions", default="nAttack,skill01,skill02,skill03,skill04,skill05")
    ap.add_argument("--mon", help="render the frames of this Unit/Mon XML instead")
    ap.add_argument("--out", required=True)
    ap.add_argument("--zoom", type=float, default=1.5)
    args = ap.parse_args()

    frames = load_frames(args.hero)
    if args.mon:
        acts = xml_actions(os.path.join(MON, args.mon + ".xml"))
        wanted = None
    else:
        acts = xml_actions(os.path.join(NINJA, args.hero, args.hero + ".xml"))
        wanted = set(args.actions.split(","))
    names = []
    for act, fs in acts:
        if wanted is None or act in wanted:
            names += [n for n in fs if n in frames and n not in names and not n.endswith("blank")]

    hp = hp_height(args.hero)
    z, cw, top, bot, cols = args.zoom, 200, 220, 20, 8
    W, H = int(cw * z), int((top + bot) * z)
    for part in range(0, len(names), 32):
        sel = names[part:part + 32]
        rows = (len(sel) + cols - 1) // cols
        sheet = Image.new("RGBA", (W * cols, H * rows), (30, 30, 40, 255))
        d = ImageDraw.Draw(sheet)
        for i, n in enumerate(sel):
            cx, cy = (i % cols) * W, (i // cols) * H
            cell = Image.new("RGBA", (cw, top + bot), (30, 30, 40, 255))
            img, (l, b) = placed(frames, n)
            cell.alpha_composite(img, (int(cw / 2 + l), int(top - (b + img.size[1]))))
            sheet.paste(cell.resize((W, H), Image.NEAREST), (cx, cy))
            for yv in range(0, top, 10):
                yy = cy + int((top - yv) * z)
                col = (0, 255, 0, 255) if yv == 0 else (110, 110, 110, 255)
                d.line([(cx, yy), (cx + (W if yv == 0 else 10), yy)], fill=col)
                if yv % 20 == 0:
                    d.text((cx + 12, yy - 6), str(yv), fill=(220, 220, 220, 255))
            yy = cy + int((top - hp) * z)
            d.line([(cx, yy), (cx + W, yy)], fill=(255, 60, 60, 255))
            d.rectangle([cx, cy, cx + W - 1, cy + H - 1], outline=(80, 80, 80, 255))
            d.text((cx + 40, cy + 3), n.replace(args.hero + "_", ""), fill=(255, 255, 0, 255))
        out = f"{args.out}_{part // 32}.png"
        sheet.save(out)
        print(out)


if __name__ == "__main__":
    main()
