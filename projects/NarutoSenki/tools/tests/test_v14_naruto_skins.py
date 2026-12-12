"""Regressions from the V14 NarutoSage / NarutoKCM E2E rounds."""

import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
RES = PROJECT / "Resources"


def action(xml: str, name: str) -> str:
    m = re.search(rf'<action name="{name}">.*?</action>', xml, re.S)
    assert m, name
    return m.group(0)


class NarutoSageRasenshurikenTest(unittest.TestCase):
    xml = (RES / "Unit/Mon/NarutoSageFudonSRK.xml").read_text(encoding="utf-8")

    def test_flies_and_detonates(self):
        # Effect played nAttack once and vanished: no explosion on hit / at max range.
        self.assertIn('<p type="behaviour">NarutoSageFudonSRK</p>', self.xml)
        provider = (PROJECT / "Classes/Core/Mon/MonProvider.hpp").read_text(encoding="utf-8")
        self.assertIn('key == "NarutoSageFudonSRK"', provider)
        self.assertGreater(action(self.xml, "Dead").count("<f>"), 10, "Dead = explosion frames")
        self.assertGreater(action(self.xml, "Walk").count("<f>"), 1, "Walk = spinning flight")

    def test_detonation_hits_match_balance_count(self):
        # balance.py counts the nAttack boxes; the detonating class deals damage from Dead.
        self.assertEqual(action(self.xml, "Dead").count("setAttackBox"),
                         action(self.xml, "nAttack").count("setAttackBox"))


class NarutoKcmTest(unittest.TestCase):
    xml = (RES / "Unit/Ninja/NarutoKCM/NarutoKCM.xml").read_text(encoding="utf-8")

    def test_skills_have_no_white_flash_backdrop(self):
        white_flash_frames = tuple(f"NarutoKCM_Skill01_{i}" for i in range(23, 29)) + ("NarutoKCM_Skill05_41",)
        for slot in ("skill01", "skill02", "skill03", "skill04", "skill05"):
            blk = action(self.xml, slot)
            self.assertNotIn("NarutoKCMJiuwei", blk, slot)
            for frame in white_flash_frames:
                self.assertNotIn(frame, blk, f"{slot}:{frame}")

    def test_each_skill_voice_is_its_own_clip(self):
        # The package's CJK-named voices all collapsed into Audio/NarutoKCM/sound.ogg on import.
        self.assertFalse((RES / "Audio/NarutoKCM/sound.ogg").exists())
        firsts = {}
        for name, clip in (("skill01", "comet"), ("skill02", "odama_rendan"), ("skill03", "odama_rasengan"),
                           ("skill04", "rasen_kyugan"), ("skill05", "tajuu")):
            self.assertIn(f"Audio/NarutoKCM/{clip}.ogg", action(self.xml, name))
            self.assertEqual((RES / f"Audio/NarutoKCM/{clip}.ogg").read_bytes()[:4], b"OggS")
            firsts[name] = clip
        self.assertEqual(len(set(firsts.values())), 5)


class NarutoSageVoiceTest(unittest.TestCase):
    def test_hurt_dead_are_sage_voices_not_hit_sfx(self):
        xml = (RES / "Unit/Ninja/NarutoSage/NarutoSage.xml").read_text(encoding="utf-8")
        self.assertIn("Audio/NarutoSage/NarutoSage_hurt.ogg", action(xml, "Hurt"))
        self.assertIn("Audio/NarutoSage/NarutoSage_dead.ogg", action(xml, "Dead"))


if __name__ == "__main__":
    unittest.main()
