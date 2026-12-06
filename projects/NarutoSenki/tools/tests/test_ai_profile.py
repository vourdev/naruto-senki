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

    def test_every_roster_unit_has_a_profile(self):
        """The AI now trusts the profile: a roster hero without a row would lose skills."""
        import narsen_lint as L
        rows = dict(ai_profile.profiles())
        roster = {h for h in L.select_heroes_lua() if h != "None"} | set(L.transform_map().values())
        self.assertEqual(sorted(roster - set(rows)), [])

    def test_every_skill_has_a_decided_role(self):
        """Every skill must be damage, utility or an explicit support cast (never undecided)."""
        known = 0
        for flag in ("kDamage", "kUtility", "kSummon", "kStance17", "kStance18", "kHeal", "kTransform"):
            known |= ai_profile.FLAG_BIT[flag]
        for unit, skills in ai_profile.profiles():
            for i, (_, flags) in enumerate(skills):
                self.assertTrue(flags & known, f"{unit} skill{i + 1}")

    def test_projectile_travel_is_part_of_the_reach(self):
        rows = dict(ai_profile.profiles())
        # Kaguya's long-range projectile reaches far past her swing box (>= 300 px travel).
        self.assertGreaterEqual(rows["Kaguya"][1][0], 300)
        # Hashirama's melee kit never claims a projectile range.
        self.assertLess(rows["Hashirama"][0][0], 300)


if __name__ == "__main__":
    unittest.main()
