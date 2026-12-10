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
    "Code_NAttack_07",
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


def _load_frame_meta() -> dict[str, tuple[int, int, float, float, float]]:
    out: dict[str, tuple[int, int, float, float, float]] = {}
    for p in sorted(CODE_DIR.glob("*.plist")):
        with p.open("rb") as fh:
            for k, v in plistlib.load(fh)["frames"].items():
                _, _, rw, rh = [int(x) for x in re.findall(r"-?\d+", v["frame"])]
                _, sh = [int(x) for x in re.findall(r"-?\d+", v["sourceSize"])]
                ox, oy = [float(x) for x in re.findall(r"-?[\d.]+", v["offset"])]
                bot_y = oy + (sh - rh) / 2.0
                out[k] = (rw, rh, ox, oy, bot_y)
    return out


def _load_frame_rects() -> dict[str, tuple[int, int]]:
    return {k: (w, h) for k, (w, h, _, _, _) in _load_frame_meta().items()}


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

    def test_nattack_uses_consistent_close_combat_frames(self) -> None:
        meta = _load_frame_meta()
        root = ET.parse(CODE_XML).getroot()
        nattack = next(a for a in root.findall("action") if a.get("name") == "nAttack")
        frames = [f.text for f in nattack.findall("./frame/f")]
        self.assertGreaterEqual(len(frames), 8)
        for fn in frames:
            rw, rh, ox, _, bot_y = meta[fn]
            self.assertLessEqual(rw, 250, f"nAttack oversized VFX frame {fn}: rw={rw}")
            self.assertLessEqual(abs(ox), 45.0, f"nAttack horizontal snap {fn}: ox={ox}")
            self.assertGreaterEqual(bot_y, -32.0, f"nAttack low bot_y {fn}: {bot_y}")
            self.assertLessEqual(bot_y, 6.0, f"nAttack floating bot_y {fn}: {bot_y}")

    def test_skill_pivots_are_not_shifted_upward(self) -> None:
        meta = _load_frame_meta()
        for fn in ("Code_Skill01_01", "Code_Skill01_05", "Code_Skill01_08"):
            self.assertGreaterEqual(meta[fn][4], -16.0, f"{fn} feet sunk too low: {meta[fn][4]}")
        for fn in ("Code_Skill03_15", "Code_Skill03_18", "Code_Skill03_22"):
            self.assertLessEqual(meta[fn][4], -55.0, f"{fn} shifted upward: {meta[fn][4]}")
        for fn in ("Code_Skill04_03", "Code_Skill04_04", "Code_Skill04_05", "Code_Skill04_06"):
            self.assertLessEqual(meta[fn][4], -65.0, f"{fn} shifted upward: {meta[fn][4]}")
        for fn in ("Code_CodeUltimate_27", "Code_CodeUltimate_35", "Code_CodeUltimate_43"):
            self.assertLessEqual(meta[fn][4], -58.0, f"{fn} shifted upward: {meta[fn][4]}")

    def test_skill_sequences_are_clean_and_chronological(self) -> None:
        root = ET.parse(CODE_XML).getroot()
        by_act = {a.get("name"): [f.text for f in a.findall("./frame/f")] for a in root.findall("action")}
        self.assertGreaterEqual(len(by_act["nAttack"]), 8)
        self.assertGreaterEqual(len(by_act["skill03"]), 12)
        # skill02 starts with dash/approach (Skill02_15) before climax/explosion
        self.assertEqual(by_act["skill02"][0], "Code_Skill02_15")
        # skill04 plays windup/slash -> sky drop -> vortex -> final laser blast cleanly (01..29)
        self.assertEqual(by_act["skill04"][0], "Code_Skill04_01")
        self.assertEqual(by_act["skill04"][-1], "Code_Skill04_29")


if __name__ == "__main__":
    unittest.main()
