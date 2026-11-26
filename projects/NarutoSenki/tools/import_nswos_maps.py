#!/usr/bin/env python3
"""Replace standard battle maps (1..30) with NSWOS 1.0.2 maps.

Each NSWOS 1.0.2 tileset is 3072x480 (96x15 tiles of 32x32), which exceeds the
2048px GPU / narsen_lint texture limit. This script repacks tiles 1:1 losslessly
into 1536x960 (48x30 tiles = 1440 tiles) in row-major GID order, updates the
tileset header in 1..30.tmx, and removes legacy BlackSoul 1..23 map files.

Run: python3 tools/import_nswos_maps.py   (from projects/NarutoSenki)
"""

from __future__ import annotations

import base64
import gzip
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
MAPS_DIR = PROJECT_ROOT / "Resources" / "Maps"
WORKSPACE = PROJECT_ROOT.parent.parent.parent
N1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted"
N1_TILES = N1 / "Standalone_PNG" / "Maps" / "Tiles"
N1_TMX = N1 / "_raw_assets" / "Maps" / "Tiles"

TILE_SIZE = 32
SRC_COLS = 96
SRC_ROWS = 15
DST_COLS = 48
DST_ROWS = 30


def repack_tileset(src_png: Path, dst_png: Path) -> None:
    src = Image.open(src_png).convert("RGBA")
    if src.size != (SRC_COLS * TILE_SIZE, SRC_ROWS * TILE_SIZE):
        raise ValueError(f"{src_png.name}: expected 3072x480, got {src.size}")
    dst = Image.new("RGBA", (DST_COLS * TILE_SIZE, DST_ROWS * TILE_SIZE), (0, 0, 0, 0))
    for idx in range(SRC_COLS * SRC_ROWS):
        sx = (idx % SRC_COLS) * TILE_SIZE
        sy = (idx // SRC_COLS) * TILE_SIZE
        dx = (idx % DST_COLS) * TILE_SIZE
        dy = (idx // DST_COLS) * TILE_SIZE
        tile = src.crop((sx, sy, sx + TILE_SIZE, sy + TILE_SIZE))
        dst.paste(tile, (dx, dy))
    dst.save(dst_png, optimize=True)


def convert_tmx(src_tmx: Path, dst_tmx: Path, map_id: int) -> None:
    raw = src_tmx.read_text(encoding="utf-8")
    root = ET.fromstring(raw)

    tileset = root.find("tileset")
    if tileset is None:
        raise ValueError(f"{src_tmx.name}: missing <tileset>")
    tileset.set("columns", str(DST_COLS))
    tileset.set("tilecount", str(SRC_COLS * SRC_ROWS))

    img_el = tileset.find("image")
    if img_el is None:
        raise ValueError(f"{src_tmx.name}: missing <image>")
    img_el.set("source", f"tile{map_id}.png")
    img_el.set("width", str(DST_COLS * TILE_SIZE))
    img_el.set("height", str(DST_ROWS * TILE_SIZE))

    # Normalize layer data to base64+gzip so TMX stays compact
    for layer in root.findall("layer"):
        data_el = layer.find("data")
        if data_el is None or not data_el.text:
            continue
        if data_el.get("encoding") == "base64" and not data_el.get("compression"):
            raw_bytes = base64.b64decode(data_el.text.strip())
            gz_bytes = gzip.compress(raw_bytes)
            data_el.set("compression", "gzip")
            data_el.text = "\n   " + base64.b64encode(gz_bytes).decode("ascii") + "\n  "

    tree = ET.ElementTree(root)
    ET.indent(tree, space=" ")
    xml_out = '<?xml version="1.0" encoding="UTF-8"?>\n' + ET.tostring(root, encoding="unicode") + "\n"
    dst_tmx.write_text(xml_out, encoding="utf-8")


def clean_legacy_maps() -> int:
    removed = 0
    patterns = (
        re.compile(r"^([1-9]|[12][0-9]|30)\.tmx$"),
        re.compile(r"^tile([1-9]|[12][0-9]|30)\.png$"),
        re.compile(r"^tile\d+\.plist$"),
        re.compile(r"^map_bg\d+\.png$"),
        re.compile(r"^preview_bg\d+\.png$"),
        re.compile(r"^map_view\d+\.png$"),
    )
    for p in sorted(MAPS_DIR.iterdir()):
        if p.is_file() and any(pat.match(p.name) for pat in patterns):
            p.unlink()
            removed += 1
    return removed


def main() -> int:
    if not N1_TILES.exists() or not N1_TMX.exists():
        print(f"[NSWOS_MAPS] source dir missing: {N1}")
        return 1

    removed = clean_legacy_maps()
    print(f"[NSWOS_MAPS] Removed {removed} legacy map files")

    for map_id in range(1, 31):
        src_png = N1_TILES / f"tile{map_id}.png"
        src_tmx = N1_TMX / f"{map_id}.tmx"
        if not src_png.exists() or not src_tmx.exists():
            print(f"[NSWOS_MAPS] Missing map {map_id}: {src_png} / {src_tmx}")
            return 1
        repack_tileset(src_png, MAPS_DIR / f"tile{map_id}.png")
        convert_tmx(src_tmx, MAPS_DIR / f"{map_id}.tmx", map_id)

    print("[NSWOS_MAPS] Imported 30 NSWOS maps (1536x960 tilesets + 1..30.tmx)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
