#!/usr/bin/env python3
"""Replace the BlackSoul frog minions (Unit/Flog) with the 1.0.2 ninja minions from the ported pack.

The ported pack ships the same six Flog units (KotetsuFlog, IzumoFlog, KakashiFlog, PainFlog,
FemalePainFlog, ObitoFlog) with human ninja art and longer animations. For each unit:
  - frames are read with import_lib.read_sheet (pivot from `offset`), renamed to the BlackSoul
    key format (no '.png') and re-packed into Unit/Flog/<Name>.png/.plist (format 2);
    the old <Name>.pvr.ccz is removed;
  - the pack XML is converted to engine tags; the frame lists and delays come from the pack,
    the stats stay BlackSoul's (attackValue, ranges, cd), except the Idle attackRangeY which the
    engine uses as the unit height (HP bar position) and is set from the pack's idle frame.

Run:  python3 tools/import_nswos_flogs.py      (from projects/NarutoSenki)
"""

from __future__ import annotations

import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import import_lib as L  # noqa: E402

PROJECT_ROOT = TOOLS_DIR.parent
DST = PROJECT_ROOT / "Resources" / "Unit" / "Flog"
SRC = PROJECT_ROOT.parent.parent.parent / "raw_assets" / "nswos_1.0.2_extracted" / "_raw_assets" / "Element" / "Flog"
UNITS = ("KotetsuFlog", "IzumoFlog", "KakashiFlog", "PainFlog", "FemalePainFlog", "ObitoFlog")
HP_BAR_GAP = 4  # units between the head and the HP bar


def data_of(action: ET.Element) -> ET.Element | None:
    return action.find("data")


def convert(name: str) -> int:
    frames = L.read_sheet(SRC / f"{name}.plist")
    nswos = ET.fromstring(L.legacy_to_engine_xml((SRC / f"{name}.xml").read_text(encoding="utf-8")))
    blacksoul = ET.parse(DST / f"{name}.xml").getroot()

    bs_actions = {a.get("name"): a for a in blacksoul.findall("action")}
    for action in nswos.findall("action"):
        for f in action.iter("f"):
            f.text = L.strip_png((f.text or "").strip())
            if f.text not in frames:
                raise SystemExit(f"[NSWOS_FLOGS] {name}: frame {f.text} missing from the NSWOS sheet")
        # stats stay BlackSoul's
        old = data_of(action)
        bs = bs_actions.get(action.get("name"))
        if old is not None and bs is not None and data_of(bs) is not None:
            action.remove(old)
            action.insert(0, data_of(bs))

    idle = next(a for a in nswos.findall("action") if a.get("name") == "Idle")
    first = frames[idle.find("frame").find("f").text]
    head = first.src_h - first.place_y
    for p in data_of(idle).findall("p"):
        if p.get("type") == "attackRangeY":
            p.text = str(int(round(head)) + HP_BAR_GAP)

    for old in DST.glob(f"{name}.*"):
        if old.suffix in (".png", ".plist", ".ccz"):
            old.unlink()
    L.pack(list(frames.values()), DST, name)
    L.write_xml(nswos, DST / f"{name}.xml")
    return len(frames)


def main() -> int:
    if not SRC.exists():
        print(f"[NSWOS_FLOGS] source missing: {SRC}")
        return 1
    for name in UNITS:
        n = convert(name)
        print(f"[NSWOS_FLOGS] {name}: {n} frames")
    return 0


if __name__ == "__main__":
    sys.exit(main())
