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

    def test_obito_rikudou_skill04_targets_before_orb_and_uses_mon_samba(self) -> None:
        root = ET.parse(UNIT_ROOT / "Ninja" / "ObitoRikudou" / "ObitoRikudou.xml").getroot()
        children = list(root.find("./action[@name='skill04']/frame"))

        find_indices = [
            i for i, c in enumerate(children)
            if c.tag == "e" and c.attrib.get("type") == "setCommand" and (c.text or "").strip() == "findTarget"
        ]
        self.assertTrue(find_indices, "skill04 must invoke findTarget")

        samba_spawns = [
            (i, c.attrib.get("type"))
            for i, c in enumerate(children)
            if c.tag == "e"
            and c.attrib.get("type") in ("setMon", "setBullet")
            and (c.text or "").strip() == "ObitoRikudouSamba"
        ]
        self.assertEqual(len(samba_spawns), 1, "skill04 must spawn ObitoRikudouSamba once")
        spawn_idx, spawn_kind = samba_spawns[0]
        self.assertEqual(spawn_kind, "setMon", "ObitoRikudouSamba must spawn via setMon (grounded Effect Mon)")

        first_find = find_indices[0]
        self.assertLess(first_find, spawn_idx, "findTarget must run before ObitoRikudouSamba spawns")
        has_transport_before_spawn = any(
            c.tag == "e"
            and c.attrib.get("type") == "setCommand"
            and (c.text or "").strip() == "setTransport"
            for c in children[first_find:spawn_idx]
        )
        self.assertTrue(has_transport_before_spawn, "Phase 1 must align to target before spawning ObitoRikudouSamba")

        pre_find_charge = sum(
            int((c.text or "0").strip())
            for c in children[:first_find]
            if c.tag == "e" and c.attrib.get("type") == "setChargeB"
        )
        self.assertLessEqual(pre_find_charge, 120, f"blind setChargeB before findTarget too large: {pre_find_charge}")
        phase1_charge = sum(
            int((c.text or "0").strip())
            for c in children[:spawn_idx]
            if c.tag == "e" and c.attrib.get("type") == "setChargeB"
        )
        self.assertLessEqual(phase1_charge, 120, f"Phase 1 setChargeB overshoot too large: {phase1_charge}")

        self.assertFalse(
            (UNIT_ROOT / "Projectile" / "ObitoRikudouSamba.xml").exists(),
            "legacy Projectile/ObitoRikudouSamba.xml should be removed when converted to Mon",
        )
        samba_root = ET.parse(UNIT_ROOT / "Mon" / "ObitoRikudouSamba.xml").getroot()
        beh = samba_root.find("./action[@name='Idle']/data/p[@type='behaviour']")
        self.assertIsNotNone(beh)
        self.assertEqual((beh.text or "").strip(), "Effect")
        natt = samba_root.find("./action[@name='nAttack']")
        rx = int(natt.find("./data/p[@type='attackRangeX']").text)
        val = int(natt.find("./data/p[@type='attackValue']").text)
        self.assertGreaterEqual(rx, 50)
        self.assertLessEqual(val, 160)
        hits = [(c.text or "").strip() for c in natt.findall("./frame/e[@type='setAttackBox']")]
        self.assertIn("f_hit", hits)


if __name__ == "__main__":
    unittest.main()
