#!/usr/bin/env python3
"""Install the shared HD Susanoo sprite set into a hero's own sheets (self-contained, §12 #4).

Source: raw_assets/branding/susanoo/<color>/frames/{Idle_01..04,Walk_01..06,Attack_01..08,
Transform_01..06}.png - 520x420 canvases, unit origin = bottom centre, facing right. Masters
(ChatGPT sheets) are in .../master/. Frames are added to the hero's main sheets as
"<prefix>_<Name>" (default prefix "<Hero>Susanoo"); earlier frames with that prefix are
replaced, then the main sheets are repacked (placement of every other frame is unchanged).

Wire them in the hero XML, e.g. skill09 (SPC4 idle), skill12 (SPC3 walk), skill11 (SPC2
attack) and the transform frames at the end of the ougi that starts the Susanoo.

Usage: python3 tools/install_susanoo.py <Hero> [--prefix NAME] [--color purple|green|blue] [--no-transform]
"""
from __future__ import annotations

import argparse
import shutil
import sys
import tempfile
from pathlib import Path

from PIL import Image

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import import_lib as IL  # noqa: E402
from repack_hero_sheets import main_sheets, RES  # noqa: E402

ASSETS = TOOLS.parents[3] / "raw_assets" / "branding" / "susanoo"
if not ASSETS.exists():
    ASSETS = Path("/Users/zero/Projects/NARSEN/raw_assets/branding/susanoo")


def load_set(color: str) -> dict[str, IL.FrameImg]:
    out = {}
    for p in sorted((ASSETS / color / "frames").glob("*.png")):
        im = Image.open(p).convert("RGBA")
        bb = im.getbbox()
        crop = im.crop(bb) if bb else None
        out[p.stem] = IL.FrameImg(p.stem, crop, im.width, im.height, bb[0] if bb else 0, bb[1] if bb else 0)
    if not out:
        raise SystemExit(f"no frames in {ASSETS / color / 'frames'}")
    return tighten(out)


def tighten(frames: dict[str, IL.FrameImg]) -> dict[str, IL.FrameImg]:
    """Shrink each animation's canvas to its frames, symmetric around the unit origin.

    The engine sizes hurt/attack boxes from the sprite's content size, so a padded 520 px canvas
    would make the Susanoo much wider than the art. Per animation (Idle/Walk/...) the canvas keeps
    the bottom-centre origin and the same size for every frame (no jitter between frames)."""
    groups: dict[str, list[str]] = {}
    for n in frames:
        groups.setdefault(n.rsplit("_", 1)[0], []).append(n)
    out = {}
    for names in groups.values():
        fs = [frames[n] for n in names if frames[n].img is not None]
        cw, ch = fs[0].src_w, fs[0].src_h
        cx = cw / 2
        half = max(max(cx - f.place_x, f.place_x + f.img.width - cx) for f in fs) + 4
        top = min(f.place_y for f in fs) - 4
        w, h = int(round(half * 2)), int(ch - top)
        dx = int(round(cx - half))
        for n in names:
            f = frames[n]
            out[n] = IL.FrameImg(n, f.img, w, h, f.place_x - dx, f.place_y - top) if f.img is not None else f
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("hero")
    ap.add_argument("--prefix")
    ap.add_argument("--color", default="purple")
    ap.add_argument("--no-transform", action="store_true",
                    help="skip Transform_* (hero has its own transform frames)")
    a = ap.parse_args()
    prefix = a.prefix or f"{a.hero}Susanoo"
    sheets = main_sheets(a.hero)
    if not sheets:
        raise SystemExit(f"{a.hero}: no main sheets")
    frames: dict[str, IL.FrameImg] = {}
    for pl in sheets:
        for name, f in IL.read_sheet(pl).items():
            if not name.startswith(prefix + "_"):
                frames.setdefault(name, f)
    for stem, f in load_set(a.color).items():
        if a.no_transform and stem.startswith("Transform_"):
            continue
        n = f"{prefix}_{stem}"
        frames[n] = IL.FrameImg(n, f.img, f.src_w, f.src_h, f.place_x, f.place_y)
    with tempfile.TemporaryDirectory() as tmp:
        written = IL.pack(list(frames.values()), Path(tmp), a.hero)
        for pl in sheets:
            pl.unlink()
            pl.with_suffix(".png").unlink(missing_ok=True)
        for f in written:
            shutil.copy2(f, RES / a.hero / f.name)
    print(f"[SUSANOO] {a.hero}: {prefix}_* installed ({len(frames)} frames, {len(sheets)} -> {len(written) // 2} sheets)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
