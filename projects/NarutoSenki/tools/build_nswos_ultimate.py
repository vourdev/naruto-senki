#!/usr/bin/env python3
"""Normalize and pack NSWOS 1.0.2 Ultimate Cut-In & skill aura assets for Blacksoul."""

from __future__ import annotations

import os
import sys
from pathlib import Path
from PIL import Image, ImageDraw

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RESOURCES_DIR = PROJECT_ROOT / "Resources"
WORKSPACE_ROOT = PROJECT_ROOT.parent.parent.parent
NSWOS_DIR = WORKSPACE_ROOT / "raw_assets" / "nswos_1.0.2_extracted"

sys.path.insert(0, str(TOOLS_DIR))
import import_lib  # noqa: E402

TARGET_W = 467
TARGET_H = 360
CUTIN_W = 934
CUTIN_H = 720
ORIG_H = 479.0
SCALE = TARGET_H / ORIG_H
AURA_TARGET_H = 96
LOCK_SIZE = 176


def trim_frame(name: str, im: Image.Image) -> import_lib.FrameImg:
    """Trim transparent borders and return a FrameImg compatible with import_lib.pack."""
    rgba = im.convert("RGBA")
    sw, sh = rgba.size
    bbox = rgba.getbbox()
    if bbox is None:
        return import_lib.FrameImg(name, None, sw, sh, 0, 0)
    cropped = rgba.crop(bbox)
    return import_lib.FrameImg(name, cropped, sw, sh, bbox[0], bbox[1])


def build_ultimate_atlas(out_dir: Path) -> None:
    """Pack scaled 467x360 CutBg, CutLine_01..20, and frame_1..3 into <=2048x2048 atlas."""
    src_dir = NSWOS_DIR / "Sliced_Sprites" / "UI" / "Plist" / "Ultimate"
    frames: list[import_lib.FrameImg] = []
    for png_path in sorted(src_dir.glob("*.png")):
        im = Image.open(png_path).convert("RGBA")
        resized = im.resize((TARGET_W, TARGET_H), Image.Resampling.LANCZOS)
        frames.append(trim_frame(f"nswos_ult_{png_path.name}", resized))

    for old in out_dir.glob("Ultimate*"):
        old.unlink()
    written = import_lib.pack(frames, out_dir, "Ultimate")
    print(f"[NSWOS_ULT] Packed {len(frames)} Ultimate frames -> {[p.name for p in written]}")


def build_cut_mask(out_dir: Path) -> None:
    """Create diagonal corridor stencil mask matching frame_1/frame_2 inner-left edge."""
    mask = Image.new("RGBA", (TARGET_W, TARGET_H), (0, 0, 0, 0))
    draw = ImageDraw.Draw(mask)
    # Right side of diagonal line x = (207/360) * y (sits neatly underneath frame_1/frame_2)
    poly = [(0, 0), (TARGET_W - 1, 0), (TARGET_W - 1, TARGET_H - 1), (207, TARGET_H - 1)]
    draw.polygon(poly, fill=(255, 255, 255, 255))
    dst = out_dir / "cut_mask.png"
    mask.save(dst, "PNG", optimize=True)
    print(f"[NSWOS_ULT] Wrote diagonal stencil mask -> {dst.relative_to(RESOURCES_DIR)}")


def build_skill_aura(out_dir: Path) -> None:
    """Pack 18-frame auraSkill_01..18 and 44x44 lockEX overlay."""
    src_ui = NSWOS_DIR / "Sliced_Sprites" / "UI" / "Plist" / "UI"
    aura_frames: list[import_lib.FrameImg] = []
    for i in range(1, 19):
        p = src_ui / f"auraSkill_{i:02d}.png"
        im = Image.open(p).convert("RGBA")
        w = max(1, int(round(im.width * (AURA_TARGET_H / im.height))))
        resized = im.resize((w, AURA_TARGET_H), Image.Resampling.LANCZOS)
        aura_frames.append(trim_frame(f"nswos_ult_auraSkill_{i:02d}.png", resized))

    for old in out_dir.glob("SkillAura*"):
        old.unlink()
    written = import_lib.pack(aura_frames, out_dir, "SkillAura")
    print(f"[NSWOS_ULT] Packed {len(aura_frames)} SkillAura frames -> {[p.name for p in written]}")

    lock_src = src_ui / "lockEX.png"
    lock_im = Image.open(lock_src).convert("RGBA").resize((LOCK_SIZE, LOCK_SIZE), Image.Resampling.LANCZOS)
    lock_dst = out_dir / "lockEX.png"
    lock_im.save(lock_dst, "PNG", optimize=True)
    print(f"[NSWOS_ULT] Wrote lockEX icon -> {lock_dst.relative_to(RESOURCES_DIR)}")


def build_hero_cutins(out_dir: Path) -> None:
    """Normalize 32 official NSWOS HeroOugis CutIn portraits to HD 934x720 PNGs."""
    src_dir = NSWOS_DIR / "Standalone_PNG" / "UI" / "HeroOugis"
    out_dir.mkdir(parents=True, exist_ok=True)
    count = 0
    total_bytes = 0
    for png_path in sorted(src_dir.glob("*_CutIn.png")):
        im = Image.open(png_path).convert("RGBA")
        resized = im.resize((CUTIN_W, CUTIN_H), Image.Resampling.LANCZOS)
        dst = out_dir / png_path.name
        resized.save(dst, "PNG", optimize=True)
        count += 1
        total_bytes += dst.stat().st_size
    print(f"[NSWOS_ULT] Normalized {count} CutIn PNGs -> {out_dir.relative_to(RESOURCES_DIR)} "
          f"({total_bytes / (1024 * 1024):.2f} MB)")


def main() -> int:
    if not NSWOS_DIR.is_dir():
        print(f"[NARSEN_ERR] Missing NSWOS extracted assets at {NSWOS_DIR}", file=sys.stderr)
        return 1

    ult_dir = RESOURCES_DIR / "UI" / "Ultimate"
    ult_dir.mkdir(parents=True, exist_ok=True)
    cutin_dir = RESOURCES_DIR / "OugisNSWOS"

    build_ultimate_atlas(ult_dir)
    build_cut_mask(ult_dir)
    build_skill_aura(ult_dir)
    build_hero_cutins(cutin_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
