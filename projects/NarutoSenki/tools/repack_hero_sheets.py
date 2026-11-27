#!/usr/bin/env python3
"""Repack a hero's main sheets ({H}.plist, {H}_2 .. {H}_N) with the current packer settings.

Every frame keeps its engine placement (offset semantics) and gets the transparent margin from
import_lib.with_margin, so the engine's half-texel shrink no longer clips art that touches the
frame edge. Frame names and the set of frames are unchanged; only the shard layout changes.

Usage: python3 tools/repack_hero_sheets.py <Hero> [<Hero> ...]
"""
from __future__ import annotations

import re
import shutil
import sys
import tempfile
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import import_lib as IL  # noqa: E402

RES = TOOLS.parent / "Resources" / "Unit" / "Ninja"


def main_sheets(hero: str) -> list[Path]:
    folder = RES / hero
    pat = re.compile(rf"^{re.escape(hero)}(_\d+)?\.plist$")
    return sorted((p for p in folder.glob("*.plist") if pat.match(p.name)),
                  key=lambda p: int(p.stem.rsplit("_", 1)[1]) if "_" in p.stem[len(hero):] else 1)


def repack(hero: str) -> None:
    sheets = main_sheets(hero)
    frames: dict[str, IL.FrameImg] = {}
    for pl in sheets:  # loader order: first sheet that defines a name wins
        for name, f in IL.read_sheet(pl).items():
            frames.setdefault(name, f)
    with tempfile.TemporaryDirectory() as tmp:
        written = IL.pack(list(frames.values()), Path(tmp), hero)
        for pl in sheets:
            pl.unlink()
            for ext in (".png", ".pvr.ccz"):
                tex = pl.with_suffix(ext) if ext == ".png" else pl.parent / (pl.stem + ext)
                if tex.exists():
                    tex.unlink()
        for f in written:
            shutil.copy2(f, RES / hero / f.name)
    print(f"[REPACK] {hero}: {len(frames)} frames, {len(sheets)} -> {len(written) // 2} sheets")


if __name__ == "__main__":
    for h in sys.argv[1:]:
        repack(h)
