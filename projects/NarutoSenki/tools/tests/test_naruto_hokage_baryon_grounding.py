"""NarutoHokage / NarutoBaryon: Naruto's feet stay on the ground (level with
the HP bar) in every action frame.

The offsets in the fixture were verified frame-by-frame by rendering each frame
at its in-game position (offset + anchor (0.5, 0)) and measuring where the
character's feet land, not where the lowest opaque pixel is. Glow, craters and
dust are allowed to sink below the feet, so "lowest opaque pixel" heuristics
lifted the body 35-90 px and are not used here.

Airborne frames from the source art (Hokage Skill01_17-22, Baryon Skill02_05-11
and Skill04_14-21) were edited so the character layer sits on the ground while
the ground effects stay in place; they live in the extra shards
NarutoHokage_6 / NarutoBaryon_8.

If a frame offset must change, re-verify the render and regenerate the fixture.
"""
import glob
import json
import os
import plistlib
import re
import unittest

HERE = os.path.dirname(__file__)
NINJA = os.path.abspath(os.path.join(HERE, "..", "..", "Resources", "Unit", "Ninja"))
FIXTURE = os.path.join(HERE, "fixtures", "naruto_hokage_baryon_grounded_offsets.json")


def _frames(hero):
    out = {}
    for p in glob.glob(os.path.join(NINJA, hero, "*.plist")):
        with open(p, "rb") as fh:
            for name, v in plistlib.load(fh)["frames"].items():
                out.setdefault(name, []).append((os.path.basename(p), v))
    return out


class NarutoHokageBaryonGroundingTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        with open(FIXTURE) as fh:
            cls.golden = json.load(fh)

    def test_action_frame_offsets_match_verified_values(self):
        diffs = []
        for hero in ("NarutoHokage", "NarutoBaryon"):
            frames = _frames(hero)
            for name, want in self.golden.items():
                if not name.startswith(hero + "_"):
                    continue
                self.assertIn(name, frames, f"{name} missing from {hero} sheets")
                _, v = frames[name][0]
                size = re.findall(r"\{\{[^}]*\},(\{[^}]*\})\}", v["frame"])[0]
                got = {"offset": v["offset"], "sourceSize": v["sourceSize"], "size": size}
                if got != want:
                    diffs.append(f"{name}: {got} != {want}")
        self.assertEqual(diffs, [], "frame offsets drifted from the verified grounded values:\n" + "\n".join(diffs))

    def test_frame_names_unique_across_shards(self):
        for hero in ("NarutoHokage", "NarutoBaryon"):
            dup = {n: [p for p, _ in v] for n, v in _frames(hero).items() if len(v) > 1}
            self.assertEqual(dup, {}, f"{hero} frame defined in several shards (first loaded wins)")

    def test_edited_ground_shards_are_loadable(self):
        # LoadLayer stops at the first missing shard number, so the extra
        # shards must continue the sequence without gaps.
        for hero, last in (("NarutoHokage", 6), ("NarutoBaryon", 8)):
            for i in range(2, last + 1):
                self.assertTrue(os.path.exists(os.path.join(NINJA, hero, f"{hero}_{i}.plist")), f"{hero}_{i}.plist")
                self.assertTrue(os.path.exists(os.path.join(NINJA, hero, f"{hero}_{i}.png")), f"{hero}_{i}.png")


if __name__ == "__main__":
    unittest.main()
