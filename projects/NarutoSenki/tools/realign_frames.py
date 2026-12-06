#!/usr/bin/env python3
"""Rebuild the horizontal pivot of hero body frames whose source lost it.

Some extracted packs (ninja_pixel_4 `_raw_assets`: Akatsuchi, TemariWar) store every frame
trimmed to its own bounding box with offset {0,0}, so the engine centres each pose on its
bbox: a punch or an opened fan shoves the body backwards and the hero jitters through every
skill. There is no source pivot to restore, so this tool picks an anchor that stays on the
body in every pose and moves each frame so that anchor sits on the unit's x:

  torso  median x of the opaque pixels between 20% and 75% of the frame height
         (thin arms and legs barely move it; for bulky bodies such as Akatsuchi)
  hair   median x of a blonde hair colour, for heroes whose weapon outweighs the body
         (Temari's fan); lying and airborne poses still use the torso

Only frames named <Hero>_<Body action>_* (Idle, Walk, NAttack, SkillNN, Hurt, AirHurt,
KnockDown, Float, Dead) are touched; effects and Mon/Projectile frames keep their data.
The y offset is kept. sourceSize grows so the drawn rect stays inside it.

    python3 tools/realign_frames.py Akatsuchi --anchor torso
    python3 tools/realign_frames.py Temari --anchor hair --body-prefix Temari_TemariWar_
"""
import argparse
import glob
import os
import plistlib
import re
import sys

import numpy as np
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Resources", "Unit", "Ninja")
BODY = re.compile(r"(Idle|Walk|NAttack|Skill\d+|Hurt|AirHurt|KnockDown|Float|Dead)_\d+$")


def _nums(s):
    return [float(x) for x in re.findall(r"-?[\d.]+", s)]


def _crop(tex, v):
    x, y, w, h = [int(n) for n in _nums(v["frame"])]
    if v.get("rotated"):
        return tex.crop((x, y, x + h, y + w)).rotate(90, expand=True)
    return tex.crop((x, y, x + w, y + h))


def torso_x(im):
    a = np.array(im.split()[3]) > 128
    ys, xs = a.nonzero()
    if len(xs) == 0:
        return None
    top, bottom = ys.min(), ys.max()
    hh = bottom - top + 1
    band = (ys >= top + 0.2 * hh) & (ys <= bottom - 0.25 * hh)
    return float(np.median(xs[band] if band.sum() > 10 else xs))


def hair_x(im):
    a = np.array(im).astype(int)
    r, g, b, al = a[..., 0], a[..., 1], a[..., 2], a[..., 3]
    m = (al > 128) & (r > 190) & (g > 150) & (b < 110) & (r - b > 110)
    xs = m.nonzero()[1]
    if len(xs) < 6:
        return torso_x(im)
    return float(np.median(xs))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("hero")
    ap.add_argument("--anchor", choices=("torso", "hair"), required=True)
    ap.add_argument("--body-prefix", help="frame name prefix of the body frames (default <Hero>_)")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    prefix = args.body_prefix or args.hero + "_"
    anchor = torso_x if args.anchor == "torso" else hair_x
    folder = os.path.join(ROOT, args.hero)
    changed = 0
    for path in sorted(glob.glob(os.path.join(folder, "*.plist"))):
        with open(path, "rb") as fh:
            data = plistlib.load(fh)
        tex = Image.open(path[:-6] + ".png").convert("RGBA")
        dirty = False
        for name, v in data["frames"].items():
            if not name.startswith(prefix) or not BODY.search(name[len(prefix):]):
                continue
            im = _crop(tex, v)
            # lying / airborne poses: the head is at one end of the body, use the torso
            lying = re.match(r"(KnockDown|Float|AirHurt|Dead)_", name[len(prefix):])
            ax = (torso_x if lying else anchor)(im)
            if ax is None:
                continue
            ox = round(im.width / 2 - ax)
            oy = _nums(v["offset"])[1]
            sw, sh = [int(n) for n in _nums(v["sourceSize"])]
            sw = max(sw, im.width + 2 * abs(ox))
            new_off = "{%d,%d}" % (ox, oy)
            new_size = "{%d,%d}" % (sw, sh)
            if v["offset"] == new_off and v["sourceSize"] == new_size:
                continue
            print("%s: %s %s -> %s %s" % (name, v["offset"], v["sourceSize"], new_off, new_size))
            v["offset"], v["sourceSize"] = new_off, new_size
            if "sourceColorRect" in v:
                left = int(sw / 2 + ox - im.width / 2)
                top = int(sh / 2 - oy - im.height / 2)
                v["sourceColorRect"] = "{{%d,%d},{%d,%d}}" % (left, top, im.width, im.height)
            dirty = True
            changed += 1
        if dirty and not args.dry_run:
            with open(path, "wb") as fh:
                plistlib.dump(data, fh)
    print("[realign] %s: %d frame(s)%s" % (args.hero, changed, " (dry run)" if args.dry_run else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
