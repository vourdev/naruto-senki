#!/usr/bin/env python3
"""Repair sprite frames that the source mod pack cut flat at the frame edge.

Some packs crop the art at the frame rectangle (Itachi ET: top of the head on every Walk frame;
Obito Under Zetsu Control: left tip of the staff on every Walk frame). The engine draws exactly
what is in the rect, so the cut shows in game. This tool rebuilds the missing pixels:

  cap      round off a flat top edge (hair): adds a few rows above, narrowing, outlined
  extend   continue a thin diagonal line (staff, weapon) past the left edge along its slope

Placement is preserved (the frame grows outward; offsets keep every existing pixel where the
engine drew it before). Repaired frames go into a new shard {Hero}_{N+1} (next free number in
the loader pattern) and their old entries are removed from the original plists, because the
global SpriteFrameCache keeps the first frame loaded under a name.

Usage: python3 tools/repair_cut_frames.py <Hero> <cap|extend> <frame-prefix> [amount]
       e.g. repair_cut_frames.py Itachi cap Itachi_Walk_ 3
            repair_cut_frames.py ObitoZetsu extend ObitoZetsu_Walk_ 8
"""
from __future__ import annotations

import plistlib
import sys
from pathlib import Path

import numpy as np
from PIL import Image

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import import_lib as IL  # noqa: E402

RES = TOOLS.parent / "Resources" / "Unit" / "Ninja"
ALPHA = 40


def cap_top(img: Image.Image, rows: int) -> tuple[Image.Image, int, int]:
    a = np.asarray(img).copy()
    op = a[0, :, 3] > ALPHA
    xs = np.where(op)[0]
    if len(xs) == 0:
        return img, 0, 0
    lo, hi = int(xs.min()), int(xs.max())
    rows = max(1, min(rows, (hi - lo + 1) // 3))
    dark = a[0, lo:hi + 1][op[lo:hi + 1]]
    outline = dark[np.argmin(dark[:, :3].sum(1))]
    out = np.zeros((a.shape[0] + rows, a.shape[1], 4), np.uint8)
    out[rows:] = a
    for k in range(1, rows + 1):
        y = rows - k
        l, r = lo + k + (k > 1), hi - k - (k > 1)
        if l > r:
            break
        out[y, l:r + 1] = a[0, l:r + 1]
        out[y, l] = outline
        out[y, r] = outline
        if k == rows:
            out[y, l:r + 1] = outline
    return Image.fromarray(out), 0, rows


def extend_left(img: Image.Image, length: int) -> tuple[Image.Image, int, int]:
    a = np.asarray(img).copy()
    col0 = np.where(a[:, 0, 3] > ALPHA)[0]
    if len(col0) == 0:
        return img, 0, 0
    # only the topmost run touching the edge is the line (feet/cloth lower down must not be smeared)
    run = [col0[0]]
    for y in col0[1:]:
        if y - run[-1] > 1:
            break
        run.append(y)
    col0 = np.array(run)
    # a thin dark line in the upper half (staff/weapon), not skin/cloth/feet
    if col0.mean() > a.shape[0] * 0.5 or len(col0) > 4 or a[col0, 0, :3].mean() > 90:
        return img, 0, 0
    # follow the line through the first columns to get its slope (rows per column)
    ys = []
    band = (col0.min() - 2, col0.max() + 2)
    for c in range(0, min(10, a.shape[1])):
        rows = [y for y in np.where(a[:, c, 3] > ALPHA)[0] if band[0] - c <= y <= band[1] + c]
        if not rows:
            break
        ys.append((c, float(np.mean(rows))))
    slope = 0.0
    if len(ys) >= 3:
        c, y = np.array(ys).T
        slope = float(np.polyfit(c, y, 1)[0])
    rise = int(np.ceil(abs(slope) * length)) + 1
    top_pad = rise if slope > 0 else 0
    out = np.zeros((a.shape[0] + top_pad + (rise if slope < 0 else 0), a.shape[1] + length, 4), np.uint8)
    out[top_pad:top_pad + a.shape[0], length:] = a
    column = a[col0, 0]
    for d in range(1, length + 1):
        dy = int(round(-slope * d))
        keep = column
        rows = col0
        if d > length - 2:  # taper the tip
            mid = len(col0) // 2
            keep, rows = column[mid:mid + 1], col0[mid:mid + 1]
        for y, px in zip(rows, keep):
            yy = top_pad + y + dy
            if 0 <= yy < out.shape[0]:
                out[yy, length - d] = px
    res = Image.fromarray(out)
    return res, length, top_pad


def main(argv: list[str]) -> int:
    hero, mode, prefix = argv[:3]
    amount = int(argv[3]) if len(argv) > 3 else (3 if mode == "cap" else 8)
    folder = RES / hero
    sheets = sorted(folder.glob(f"{hero}*.plist"))
    frames: dict[str, IL.FrameImg] = {}
    owner: dict[str, Path] = {}
    for pl in sheets:
        for name, f in IL.read_sheet(pl).items():
            if name.startswith(prefix) and f.img is not None:
                frames[name] = f
                owner[name] = pl
    if not frames:
        print(f"[REPAIR] no frames {prefix}* in {hero}", file=sys.stderr)
        return 1
    fixed = []
    for name, f in sorted(frames.items()):
        if mode == "cap":
            img, dx, dy = cap_top(f.img, amount)
        elif mode == "extend":
            img, dx, dy = extend_left(f.img, amount)
        else:
            raise SystemExit(f"unknown mode {mode}")
        fixed.append(IL.FrameImg(name, img, f.src_w, f.src_h, f.place_x - dx, f.place_y - dy))
        print(f"[REPAIR] {name}: {f.img.size} -> {img.size}")
    # next free shard number in the loader pattern ({H}.plist, {H}_2 .. {H}_N, no gaps)
    n = 2
    while (folder / f"{hero}_{n}.plist").exists():
        n += 1
    # drop the old entries so the repaired frames are the only ones with these names
    for pl in set(owner.values()):
        data = plistlib.load(open(pl, "rb"))
        for name in list(data["frames"]):
            if IL.strip_png(name) in frames:
                del data["frames"][name]
        with open(pl, "wb") as fh:
            plistlib.dump(data, fh)
    written = IL.pack(fixed, folder, f"{hero}_{n}")
    print("[REPAIR] wrote", ", ".join(p.name for p in written))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
