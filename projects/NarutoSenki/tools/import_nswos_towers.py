#!/usr/bin/env python3
"""Import the NSWOS 1.0.2 per-map tower sprites (Maps/Tower/Tower1..30) as Unit/Tower/Tower<N>.

The battle maps 1..30 come from NSWOS (tools/import_nswos_maps.py); each NSWOS map has its own
tower art with the same number. Only the frames the engine uses are kept ('tower', 'htower'),
renamed to BlackSoul's key format (no '.png'), so Unit/Tower/TowerData.xml keeps working.
GameLayer::initTower loads Unit/Tower/Tower<mapId>.plist when it exists.

Run:  python3 tools/import_nswos_towers.py      (from projects/NarutoSenki)
"""

from __future__ import annotations

import plistlib
import shutil
import sys
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
DST = PROJECT_ROOT / "Resources" / "Unit" / "Tower"
SRC = PROJECT_ROOT.parent.parent.parent / "raw_assets" / "nswos_1.0.2_extracted" / "_raw_assets" / "Maps" / "Tower"
KEEP = ("tower", "htower")


def main() -> int:
    if not SRC.exists():
        print(f"[NSWOS_TOWERS] source missing: {SRC}")
        return 1
    done = 0
    for n in range(1, 31):
        plist, png = SRC / f"Tower{n}.plist", SRC / f"Tower{n}.png"
        if not plist.exists() or not png.exists():
            print(f"[NSWOS_TOWERS] Tower{n} missing, skipped")
            continue
        data = plistlib.load(open(plist, "rb"))
        frames = {}
        for key, fd in data.get("frames", {}).items():
            name = key[:-4] if key.endswith(".png") else key
            if name in KEEP:
                frames[name] = fd
        if set(frames) != set(KEEP):
            print(f"[NSWOS_TOWERS] Tower{n}: frames {sorted(frames)} incomplete, skipped")
            continue
        meta = dict(data.get("metadata", {}))
        meta["textureFileName"] = meta["realTextureFileName"] = f"Tower{n}.png"
        with open(DST / f"Tower{n}.plist", "wb") as fh:
            plistlib.dump({"frames": frames, "metadata": meta}, fh)
        shutil.copyfile(png, DST / f"Tower{n}.png")
        done += 1
    print(f"[NSWOS_TOWERS] imported {done} tower sheets -> {DST.relative_to(PROJECT_ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
