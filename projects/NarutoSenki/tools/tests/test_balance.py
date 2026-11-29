"""The added heroes follow the power curve of their number of forms (see tools/balance.py).

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import balance  # noqa: E402

SELECTABLE = ["Kurenai", "Kabuto", "Anko", "Ay", "Mei", "Onoki", "YugitoEdo", "Yagura", "Toneri",
              "Hashirama", "MadaraEMS", "HanJinchuriki", "RoshiEdo"]


class PowerCurveTest(unittest.TestCase):
    def test_damage_follows_the_curve_of_the_form_count(self):
        for hero in balance.HEROES:
            with self.subTest(hero=hero, curve=balance.HEROES[hero]):
                self.assertEqual(balance.check(hero), [], "(skill, damage at stock cd, target)")

    def test_late_forms_outscale_early_heroes(self):
        """Ougi 2 is the late-game damage: last forms > stock > one-form heroes."""
        def o2(hero):
            return balance.effective(balance.hero_stats(hero), "skill05")
        late = min(o2(h) for h, c in balance.HEROES.items() if c == "three_form_final")
        mid = max(o2(h) for h, c in balance.HEROES.items() if c == "two_form_final")
        early = max(o2(h) for h, c in balance.HEROES.items() if c == "one_form")
        self.assertGreater(late, mid)
        self.assertGreater(mid, early)

    def test_selectable_heroes_start_with_stock_hp(self):
        import narsen_lint as L
        roster = {h for h in L.select_heroes_lua() if h != "None"} | set(SELECTABLE)
        import xml.etree.ElementTree as ET
        for hero in sorted(roster):
            xml = TOOLS.parent / "Resources" / "Unit" / "Ninja" / hero / f"{hero}.xml"
            idle = ET.parse(xml).getroot().find("action")  # slot 0 = Idle (read by position)
            hp = float(next(p.text for p in idle.iter("p") if p.get("type") == "attackValue"))
            with self.subTest(hero=hero):
                self.assertLessEqual(hp, balance.SELECTABLE_MAX_HP)

    def test_skill_cooldowns_survive_the_cd_gear(self):
        """Gear05 takes 5 s off skills 1-3 (unsigned): a cd of 5 or less would wrap around."""
        for hero in balance.HEROES:
            st = balance.hero_stats(hero)
            for k in ("skill01", "skill02", "skill03"):
                with self.subTest(hero=hero, skill=k):
                    self.assertGreater(st[k]["cd"], 5)


if __name__ == "__main__":
    unittest.main()


class CoverageTest(unittest.TestCase):
    """AGENTS.md §13: a new hero/form cannot ship without a balance curve."""

    def test_every_roster_unit_is_balanced_or_frozen_legacy(self):
        import narsen_lint as L
        units = {h for h in L.select_heroes_lua() if h != "None"} | set(L.transform_map().values())
        missing = sorted(u for u in units if u not in balance.HEROES and u not in balance.NOT_ON_CURVE)
        self.assertEqual(missing, [], "add these to balance.HEROES with the curve of their form count "
                                      "and run `python3 tools/balance.py --fit <Hero>`")

    def test_legacy_list_only_shrinks(self):
        self.assertFalse(balance.NOT_ON_CURVE & set(balance.HEROES), "a hero cannot be both curved and legacy")

