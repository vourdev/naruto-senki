"""Regression tests for the Code kit (re-imported from ~/Downloads/Code, a032f4fb).

The original in-game garbling came from frame-name collisions between the body
sheet and the skill sheet (the engine's frame cache keeps the first one loaded),
which produced zero-size or foreign frames. These tests pin the integrity of the
current, user-verified kit.
"""

from __future__ import annotations

import collections
import plistlib
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CODE_DIR = REPO_ROOT / "Resources" / "Unit" / "Ninja" / "Code"
CODE_XML = CODE_DIR / "Code.xml"


def _frames() -> dict[str, list[tuple[str, tuple[int, int]]]]:
    out: dict[str, list[tuple[str, tuple[int, int]]]] = collections.defaultdict(list)
    for p in sorted(CODE_DIR.glob("*.plist")):
        with p.open("rb") as fh:
            for k, v in plistlib.load(fh)["frames"].items():
                _, _, rw, rh = [int(x) for x in re.findall(r"-?\d+", v["frame"])]
                out[k].append((p.name, (rw, rh)))
    return out


def _actions() -> dict[str, list[str]]:
    root = ET.parse(CODE_XML).getroot()
    return {a.get("name"): [f.text for f in a.findall("./frame/f")] for a in root.findall("action")}


class CodeKitTests(unittest.TestCase):
    def test_frame_names_are_unique_across_sheets(self) -> None:
        dup = {k: [p for p, _ in v] for k, v in _frames().items() if len(v) > 1}
        self.assertEqual(dup, {}, "frame defined in several Code sheets (first loaded wins -> garbled frames)")

    def test_all_xml_frames_exist_and_are_not_specks(self) -> None:
        frames = _frames()
        for an, flist in _actions().items():
            for fn in flist:
                self.assertIn(fn, frames, f"{an}: missing frame {fn}")
                w, h = frames[fn][0][1]
                self.assertGreater(w, 16, f"{an}: speck/empty frame {fn} ({w}x{h})")
                self.assertGreater(h, 16, f"{an}: speck/empty frame {fn} ({w}x{h})")

    def test_skill_sequences_are_complete_and_chronological(self) -> None:
        acts = _actions()
        self.assertGreaterEqual(len(acts["nAttack"]), 8)
        for an, prefix in (("skill01", "Code_Skill01_"), ("skill02", "Code_Skill02_"),
                           ("skill03", "Code_Skill03_"), ("skill04", "Code_Skill04_"),
                           ("skill05", "Code_CodeUltimate_")):
            flist = [f for f in acts[an] if f.startswith(prefix)]
            self.assertGreaterEqual(len(flist), 12, f"{an} lost frames")
            nums = [int(f.rsplit("_", 1)[1]) for f in flist]
            self.assertEqual(nums, sorted(nums), f"{an} frames out of order")
        self.assertEqual(acts["skill04"][0], "Code_Skill04_01")
        self.assertEqual(acts["skill04"][-1], "Code_Skill04_29")


if __name__ == "__main__":
    unittest.main()
