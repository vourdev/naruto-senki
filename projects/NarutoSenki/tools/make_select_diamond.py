#!/usr/bin/env python3
"""Generate aligned NSWOS SelectButton diamond portraits (176x176) using Naruto SoT framing.

Reads calibrated [eye_x, eye_y, face_scale] entries from tools/select_diamond_faces.json,
crops/scales the hero source portrait (SelectButton -> NSWOS HeroHalf / branding -> Select *_half)
and composites inside the official None.png diamond frame & interior mask.

Usage:
    python3 tools/make_select_diamond.py ShindenSasuke NarutoHokage
    python3 tools/make_select_diamond.py --all
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import nswos_heroes as H  # noqa: E402

FACES_JSON = TOOLS_DIR / "select_diamond_faces.json"


def load_diamond_faces() -> dict[str, tuple[float, float, float]]:
    if not FACES_JSON.exists():
        return {}
    raw = json.loads(FACES_JSON.read_text(encoding="utf-8"))
    return {k: (float(v[0]), float(v[1]), float(v[2])) for k, v in raw.items()}


def load_diamond_sources() -> dict[str, str]:
    if not FACES_JSON.exists():
        return {}
    raw = json.loads(FACES_JSON.read_text(encoding="utf-8"))
    return {k: str(v[3]) for k, v in raw.items() if len(v) >= 4 and v[3]}


def _crop_nz(im: Image.Image) -> Image.Image:
    im = im.convert("RGBA")
    bb = im.getbbox()
    return im.crop(bb) if bb else im


def diamond_source(hero: str) -> Image.Image | None:
    """Resolve the cropped source artwork matching face calibration coordinate space."""
    src_kind = load_diamond_sources().get(hero)
    if src_kind == "bs_half":
        im = H.bs_frame(f"{hero}_half", ("Select",))
        if im is not None:
            return _crop_nz(im)
    elif src_kind == "bs_full":
        im = H.bs_frame(f"{hero}_full", ("Record",))
        if im is not None:
            return _crop_nz(im)
    elif src_kind == "bs_avatar":
        im = H.bs_frame(f"{hero}_avatar", ("UI",))
        if im is not None:
            return _crop_nz(im)
    elif src_kind == "face_refs":
        ref = H.USER_FACE_REFS / f"{hero}.png"
        if ref.exists():
            return _crop_nz(Image.open(ref))
    elif src_kind == "branding":
        br = H.USER_HEROES / f"{hero}.png"
        if br.exists():
            return _crop_nz(Image.open(br))

    ref = H.USER_FACE_REFS / f"{hero}.png"
    br = H.USER_HEROES / f"{hero}.png"
    p = ref if ref.exists() else (br if br.exists() else H.nswos_art(hero, "HeroHalf"))
    if p is not None and p.exists():
        return _crop_nz(Image.open(p))
    im = H.bs_frame(f"{hero}_half", ("Select",))
    return _crop_nz(im) if im is not None else None


def build_diamond(hero: str) -> Image.Image | None:
    faces = load_diamond_faces()
    if hero not in faces:
        return None
    src = diamond_source(hero)
    if src is None:
        return None
    ex, ey, scale = faces[hero]
    return H.framed_face("SelectButton", src, (ex, ey, scale, 1.0))


def main() -> int:
    ap = argparse.ArgumentParser(description="Build calibrated 176x176 NSWOS diamond portraits.")
    ap.add_argument("heroes", nargs="*")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--out-dir", type=Path, default=None)
    args = ap.parse_args()

    faces = load_diamond_faces()
    targets = sorted(faces) if args.all else args.heroes
    if not targets:
        ap.print_help()
        return 1

    out_dir = args.out_dir or (TOOLS_DIR.parent / "Resources" / "UI" / "NSWOS" / "hero" / "sel")
    out_dir.mkdir(parents=True, exist_ok=True)
    for h in targets:
        im = build_diamond(h)
        if im is None:
            print(f"[DIAMOND] {h}: missing face calibration or source")
            continue
        p = out_dir / f"{h}.png"
        # Save at native 176x176 HD matching SelectButton resolution
        H.diamond_glass(im.resize((176, 176), Image.Resampling.LANCZOS)).save(p, optimize=True)
        print(f"[DIAMOND] wrote {p}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
