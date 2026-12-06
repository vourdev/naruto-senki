"""Regression tests for Obito range caps and damage rebalancing."""

from __future__ import annotations

import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
UNIT_ROOT = REPO_ROOT / "Resources" / "Unit"


class ObitoKitTests(unittest.TestCase):
    def test_obito_cpp_caps_drawn_reach(self) -> None:
        rik_hpp = (REPO_ROOT / "Classes" / "Core" / "Shinobi" / "ObitoRikudou.hpp").read_text(encoding="utf-8")
        war_hpp = (REPO_ROOT / "Classes" / "Core" / "Shinobi" / "ObitoWar.hpp").read_text(encoding="utf-8")
        self.assertIn("getAttackReach(bool front) override", rik_hpp)
        self.assertIn("getDrawnAttackReach(front)", rik_hpp)
        self.assertIn("getAttackReach(bool front) override", war_hpp)
        self.assertIn("getDrawnAttackReach(front)", war_hpp)

    def test_obito_rikudou_ranges_and_damage_rebalanced(self) -> None:
        root = ET.parse(UNIT_ROOT / "Ninja" / "ObitoRikudou" / "ObitoRikudou.xml").getroot()
        for slot, max_rx in (("nAttack", 0), ("skill02", 0), ("skill03", 32), ("skill04", 0), ("skill05", 0)):
            rx = int(root.find(f"./action[@name='{slot}']/data/p[@type='attackRangeX']").text)
            self.assertLessEqual(rx, max_rx, f"ObitoRikudou {slot} attackRangeX too large: {rx}")
        jibaku = ET.parse(UNIT_ROOT / "Mon" / "ObitoRikudouJibaku.xml").getroot()
        j_rx = int(jibaku.find("./action[@name='nAttack']/data/p[@type='attackRangeX']").text)
        self.assertLessEqual(j_rx, 64)

    def test_obito_zetsu_nattack_and_skill_ranges_rebalanced(self) -> None:
        root = ET.parse(UNIT_ROOT / "Ninja" / "ObitoZetsu" / "ObitoZetsu.xml").getroot()
        na = root.find("./action[@name='nAttack']")
        na_val = int(na.find("./data/p[@type='attackValue']").text)
        na_hits = len(na.findall("./frame/e[@type='setAttackBox']"))
        self.assertLessEqual(na_val * na_hits, 400, f"ObitoZetsu nAttack damage too high: {na_val*na_hits}")
        for slot in ("nAttack", "skill01", "skill02", "skill03", "skill04", "skill05"):
            rx = int(root.find(f"./action[@name='{slot}']/data/p[@type='attackRangeX']").text)
            self.assertLessEqual(rx, 16, f"ObitoZetsu {slot} attackRangeX too large: {rx}")


if __name__ == "__main__":
    unittest.main()
