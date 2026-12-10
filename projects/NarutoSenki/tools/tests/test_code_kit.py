"""Regression tests for Code animations and sprite frame integrity."""

from __future__ import annotations

import plistlib
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CODE_DIR = REPO_ROOT / "Resources" / "Unit" / "Ninja" / "Code"
CODE_XML = CODE_DIR / "Code.xml"

BROKEN_FRAMES = {
    "Code_AirHurt_01",
    "Code_Float_01",
    "Code_Float_02",
    "Code_Float_03",
    "Code_NAttack_01",
    "Code_NAttack_02",
    "Code_NAttack_03",
    "Code_NAttack_04",
    "Code_NAttack_05",
    "Code_NAttack_06",
    "Code_NAttack_08",
    "Code_NAttack_09",
    "Code_NAttack_10",
    "Code_NAttack_11",
    "Code_NAttack_12",
    "Code_Skill02_05",
    "Code_Skill02_06",
    "Code_Skill03_01",
    "Code_Skill03_02",
    "Code_Skill03_03",
    "Code_Skill03_04",
    "Code_Skill03_05",
    "Code_Skill03_06",
    "Code_Skill03_07",
    "Code_Skill03_08",
    "Code_Skill03_09",
    "Code_Skill03_10",
}


def _load_frame_rects() -> dict[str, tuple[int, int]]:
    out: dict[str, tuple[int, int]] = {}
    for p in sorted(CODE_DIR.glob("*.plist")):
        with p.open("rb") as fh:
            for k, v in plistlib.load(fh)["frames"].items():
                _, _, rw, rh = [int(x) for x in re.findall(r"-?\d+", v["frame"])]
                out[k] = (rw, rh)
    return out


class CodeKitTests(unittest.TestCase):
    def test_all_xml_frames_exist_and_have_valid_non_corrupt_rects(self) -> None:
        rects = _load_frame_rects()
        root = ET.parse(CODE_XML).getroot()
        for act in root.findall("action"):
            an = act.get("name")
            for f in act.findall("./frame/f"):
                fn = f.text
                self.assertIn(fn, rects, f"{an}: missing frame {fn}")
                w, h = rects[fn]
                self.assertGreater(w, 16, f"{an}: speck/empty frame {fn} ({w}x{h})")
                self.assertGreater(h, 16, f"{an}: speck/empty frame {fn} ({w}x{h})")
                self.assertNotIn(fn, BROKEN_FRAMES, f"{an}: references broken frame {fn}")

    def test_skill_sequences_are_clean_and_chronological(self) -> None:
        root = ET.parse(CODE_XML).getroot()
        by_act = {a.get("name"): [f.text for f in a.findall("./frame/f")] for a in root.findall("action")}
        self.assertGreaterEqual(len(by_act["nAttack"]), 6)
        self.assertGreaterEqual(len(by_act["skill03"]), 12)
        # skill02 starts with dash/approach (Skill02_15) before climax/explosion
        self.assertEqual(by_act["skill02"][0], "Code_Skill02_15")
        # skill04 plays windup/slash -> sky drop -> vortex -> final laser blast cleanly (01..29)
        self.assertEqual(by_act["skill04"][0], "Code_Skill04_01")
        self.assertEqual(by_act["skill04"][-1], "Code_Skill04_29")


if __name__ == "__main__":
    unittest.main()
