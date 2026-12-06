#!/usr/bin/env python3
"""Classes/Data/AiProfiles.h must match the current unit data (see tools/ai_profile.py).

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import ai_profile  # noqa: E402


class AiProfileTests(unittest.TestCase):
    def test_header_is_up_to_date(self):
        self.assertEqual(ai_profile.OUT.read_text(encoding="utf-8"), ai_profile.render(),
                         "Classes/Data/AiProfiles.h is stale; run python3 tools/ai_profile.py")

    def test_every_hero_has_five_skills(self):
        rows = ai_profile.profiles()
        self.assertGreater(len(rows), 100)
        for unit, skills in rows:
            self.assertEqual(len(skills), 5, unit)
            for reach, _ in skills:
                self.assertGreaterEqual(reach, 0, unit)
                self.assertLessEqual(reach, 480, unit)

    def test_projectile_travel_is_part_of_the_reach(self):
        rows = dict(ai_profile.profiles())
        # Temari's ougi are thrown far past their swing box (>= 300 px travel).
        self.assertGreaterEqual(rows["Temari"][3][0], 300)
        # Hashirama's melee kit never claims a projectile range.
        self.assertLess(rows["Hashirama"][0][0], 300)


if __name__ == "__main__":
    unittest.main()
