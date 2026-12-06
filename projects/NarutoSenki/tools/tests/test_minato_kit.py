"""Regression tests for MinatoHokage kit replacement and smooth KCM transform."""

from __future__ import annotations

import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
MINATO_XML = REPO_ROOT / "Resources" / "Unit" / "Ninja" / "MinatoHokage" / "MinatoHokage.xml"
MINATO_HPP = REPO_ROOT / "Classes" / "Core" / "Shinobi" / "MinatoHokage.hpp"
HERO_HPP = REPO_ROOT / "Classes" / "Core" / "Hero.hpp"
CHAR_BASE_H = REPO_ROOT / "Classes" / "CharacterBase.h"


class MinatoKitTests(unittest.TestCase):
    def test_skill03_uses_cbuff_stance_with_valid_cooldown(self) -> None:
        root = ET.parse(MINATO_XML).getroot()
        s3 = root.find("./action[@name='skill03']")
        self.assertIsNotNone(s3)
        props = {p.get("type"): p.text for p in s3.findall("./data/p")}
        self.assertEqual(props.get("attackType"), "cBuff")
        duration = int(props.get("attackRangeY", "0"))
        cd = int(props.get("cd", "0"))
        self.assertGreater(duration, 0)
        self.assertGreaterEqual(cd, duration)
        buff_events = [e.text for e in s3.findall("./frame/e[@type='setBuff']")]
        self.assertIn("17", buff_events)

    def test_skill05_bridges_shiki_fujin_into_kcm_before_transform(self) -> None:
        root = ET.parse(MINATO_XML).getroot()
        s5 = root.find("./action[@name='skill05']")
        self.assertIsNotNone(s5)
        events = [(e.tag, e.get("type"), e.text) for e in s5.find("./frame")]
        transform_idx = next(
            i for i, item in enumerate(events) if item == ("e", "setTransform", "40")
        )
        frames_before_transform = [
            txt for tag, _, txt in events[:transform_idx] if tag == "f" and txt
        ]
        self.assertTrue(
            any("Skill05_" in f for f in frames_before_transform),
            "skill05 must still perform Reaper Death Seal before KCM awakening",
        )
        self.assertTrue(
            any("Skill10_" in f for f in frames_before_transform),
            "skill05 must bridge into golden KCM aura frames before setTransform",
        )
        invincibles = [txt for tag, typ, txt in events if tag == "e" and typ == "setCommand"]
        self.assertIn("setInvincible", invincibles)
        self.assertIn("reInvincible", invincibles)

    def test_minato_cpp_uses_stance_shinobi_without_legacy_hiraishin_flags(self) -> None:
        hpp = MINATO_HPP.read_text(encoding="utf-8")
        self.assertIn("class MinatoHokage : public StanceShinobi", hpp)
        self.assertIn("getAttackReach(bool front) override", hpp)
        self.assertIn("getDrawnAttackReach(front)", hpp)
        self.assertIn("State::NATTACK", hpp)

        char_base = CHAR_BASE_H.read_text(encoding="utf-8")
        hiraishin_block = char_base.split("bool\t\t\t\tisHiraishinUser()", 1)[1].split("}", 1)[0]
        self.assertNotIn("HeroEnum::MinatoHokage", hiraishin_block)

        hero_hpp = HERO_HPP.read_text(encoding="utf-8")
        self.assertNotIn('name == "MinatoHokage"', hero_hpp)

    def test_shiki_fujin_backdrop_fullscreen_and_tight_hitboxes(self) -> None:
        jibaku = REPO_ROOT / "Resources" / "Unit" / "Mon" / "MinatoHokageJibakuEX.xml"
        jroot = ET.parse(jibaku).getroot()
        beh = jroot.find("./action[@name='Idle']/data/p[@type='behaviour']")
        self.assertIsNotNone(beh)
        self.assertEqual(beh.text, "ScreenBackdrop")

        root = ET.parse(MINATO_XML).getroot()
        s12 = root.find("./action[@name='skill12']")
        charges = [int(e.text) for e in s12.findall("./frame/e[@type='setChargeB']")]
        self.assertEqual(charges, [], "buffed nAttack must not lunge across the lane with setChargeB")

        kcm_root = ET.parse(REPO_ROOT / "Resources" / "Unit" / "Ninja" / "MinatoEdoKcm" / "MinatoEdoKcm.xml").getroot()
        for slot in ("skill01", "skill02", "skill03", "skill04", "skill05"):
            rx = int(kcm_root.find(f"./action[@name='{slot}']/data/p[@type='attackRangeX']").text)
            self.assertEqual(rx, 0, f"MinatoEdoKcm {slot} should match drawn frame without extra rx bloat")


if __name__ == "__main__":
    unittest.main()
