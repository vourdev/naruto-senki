"""The added heroes follow the power curve of their number of forms (see tools/balance.py).

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import balance  # noqa: E402

V6 = ["Kawaki", "KawakiAdult", "Mitsuki", "OugaYatsume", "Matsuri"]
SELECTABLE = ["Kurenai", "Kabuto", "Anko", "Ay", "Mei", "Onoki", "YugitoEdo", "Yagura", "Toneri",
              "Hashirama", "MadaraEMS", "HanJinchuriki", "RoshiEdo"]

class PowerCurveTest(unittest.TestCase):
    def test_damage_follows_the_curve_of_the_form_count(self):
        for hero in balance.HEROES:
            bad = [b for b in balance.check(hero)]
            with self.subTest(hero=hero, curve=balance.HEROES[hero]):
                self.assertEqual(bad, [], "(skill, damage at stock cd, target)")

    def test_late_forms_outscale_early_heroes(self):
        """Ougi 2 is the late-game damage: last forms > stock > one-form heroes."""
        def o2(hero):
            return balance.effective(balance.hero_stats(hero), "skill05")
        late = min(o2(h) for h, c in balance.HEROES.items() if c == "three_form_final")
        mid = max(o2(h) for h, c in balance.HEROES.items() if c == "two_form_final")
        early = max(o2(h) for h, c in balance.HEROES.items() if c == "one_form")
        self.assertGreater(late, mid)
        self.assertGreater(mid, early)

    def test_ougi2_of_final_forms_is_never_utility(self):
        """A one-form hero or the last form of a chain must have a damaging ougi 2."""
        for hero, curve in balance.HEROES.items():
            if curve != "one_form" and not curve.endswith("_final"):
                continue  # earlier forms may spend ougi 2 on the transform
            slot = "skill04" if hero in balance.FOUR_SKILL_HEROES else "skill05"
            e = balance.effective(balance.hero_stats(hero), slot)
            with self.subTest(hero=hero):
                self.assertGreaterEqual(e, balance.UTILITY_FRAC * balance.target(hero, slot))

    def test_v6_skills_all_deal_curve_damage(self):
        """V6 heroes: every skill 1-5 is within the tolerance (no ~0-damage utility escapes)."""
        for hero in V6:
            st = balance.hero_stats(hero)
            for k in balance.SKILLS:
                e, t = balance.effective(st, k), balance.target(hero, k)
                with self.subTest(hero=hero, skill=k):
                    self.assertLessEqual(abs(e - t), balance.TOLERANCE * t, (round(e), round(t)))

    def test_slot_summon_skills_count_their_summon(self):
        """PainChikusudo skill01/02 deal all their damage through the slot-picked summon
        (createClone by _currentActionSlot): it must be counted and on the curve."""
        st = balance.hero_stats("PainChikusudo")
        for k in ("skill01", "skill02"):
            e, t = balance.effective(st, k), balance.target("PainChikusudo", k)
            with self.subTest(skill=k):
                self.assertGreater(st[k]["dmg"], 0)
                self.assertLessEqual(abs(e - t), balance.TOLERANCE * t, (round(e), round(t)))

    def test_setspawn_unit_damage_is_counted(self):
        self.assertGreater(balance.spawn_damage("PainDevaPath,2", 100, 1), 0)
        self.assertEqual(balance.spawn_damage("NoSuchUnit,2", 100, 1), 0)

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

    def test_stance_damage_counted(self):
        """ImmortalSasuke skill03 Susanoo (cBuff 17) swaps nAttack for skill12 at its XML value: its swings count."""
        self.assertGreater(balance.stance_damage("ImmortalSasuke"), 0)
        self.assertGreater(balance.hero_stats("ImmortalSasuke")["skill03"]["dmg"], 0)

    def test_stance_swing_cap(self):
        """One stance swing (value x every attack box) never exceeds STANCE_SWING_CAP (15% of max HP)."""
        for hero in sorted(set(balance.STANCE_NATTACK) | set(balance.BUFF_TRANSFORM_ATTACK)):
            with self.subTest(hero=hero):
                self.assertLessEqual(balance.swing_damage(hero), balance.STANCE_SWING_CAP,
                                     balance.stance_swing(hero))

    def test_cc_skills_discounted(self):
        """Stun/Pull skills (AiProfiles flags) deal 0.80-0.90 of the undiscounted curve target."""
        for hero in balance.HEROES:
            st = balance.hero_stats(hero)
            slots = balance.SKILLS[:4] if hero in balance.FOUR_SKILL_HEROES else balance.SKILLS
            for k in slots:
                if not balance.cc_flags(hero, k):
                    continue
                e, t = balance.effective(st, k), balance.base_target(hero, k)
                if e < balance.UTILITY_FRAC * balance.target(hero, k):
                    continue
                with self.subTest(hero=hero, skill=k, cc=balance.cc_flags(hero, k)):
                    self.assertGreaterEqual(e, 0.80 * t, (round(e), round(t)))
                    self.assertLessEqual(e, 0.90 * t, (round(e), round(t)))

    def test_no_hardcoded_stance_nattack(self):
        """Stance nAttack values come from XML (skill12 attackValue), not C++ literals
        (absolute or additive, e.g. `getNAttackValue() + 460`, 2+ digits). Every Shinobi class is
        scanned: one class can carry several units (Sasuke.hpp = ImmortalSasuke + SasukeRinnegan)."""
        import re
        allow = {
            # stock Lee/RockLee gates (frozen NOT_ON_CURVE kit): +30/+60 per gate, removed on resume
            "Lee.hpp",
        }
        hits = []
        for hpp in sorted((TOOLS.parent / "Classes" / "Core" / "Shinobi").glob("*.hpp")):
            if hpp.name in allow:
                continue
            for n, line in enumerate(hpp.read_text(encoding="utf-8").splitlines(), 1):
                if re.search(r"setNAttackValue\([^;]*?(?<![\w.])\d{2,}", line):
                    hits.append(f"{hpp.name}:{n}")
        self.assertEqual(hits, [])

    def test_stance_swing_beats_normal_attack(self):
        """A stance swing replaces a normal nAttack swing: it hits at least STANCE_MIN_RATIO x the
        level-1 nAttack swing (value x boxes) and at most STANCE_SWING_CAP."""
        for hero in sorted(set(balance.STANCE_NATTACK) | set(balance.BUFF_TRANSFORM_ATTACK)):
            if not balance._swing_action(hero):
                continue  # NarutoRikudou: specials only, nAttack is not swapped
            sw, normal = balance.swing_damage(hero), balance.normal_swing(hero)
            with self.subTest(hero=hero, swing=sw, normal=normal):
                self.assertGreaterEqual(sw, normal)
                self.assertGreaterEqual(sw, balance.STANCE_MIN_RATIO * normal)
                self.assertLessEqual(sw, balance.STANCE_SWING_CAP)

    def test_stance_counts_surplus_over_normal_swings(self):
        """Stance value = (stance swing - normal swing) x swings + specials, never the full swing."""
        h = "ImmortalSasuke"
        p, _ = balance._actions(balance._hero_root(h))["skill03"]
        swings = balance.stance_swings(h, balance._num(p.get("attackRangeY")))
        self.assertGreater(swings, 1)  # Susanoo is a timed stance (skill12 no longer ends it)
        surplus = balance.swing_damage(h) - balance.normal_swing(h)
        self.assertEqual(balance.stance_damage(h), int(surplus * swings + balance.stance_specials(h)))

    def test_stance_ending_on_swing_counts_one_swing(self):
        """A swing action with setActionResume ends the stance on that swing (Suigetsu, Jugo, Zetsu)."""
        for h in ("Suigetsu", "Jugo", "Zetsu"):
            with self.subTest(hero=h):
                self.assertEqual(balance.stance_swings(h, 30), 1)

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

