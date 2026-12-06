"""Minato's Flying Thunder God kunai (Projectile HiraishinKunai) re-enters skill02 when it lands:
HiraishinKunai::dealloc -> changeAction2() -> sAttack(SKILL2). changeAction2 must switch skill02 to
the teleport strike for every unit that throws the kunai, or the throw repeats forever
(MinatoHokage bug, 2026-11-27).

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent.parent


def kunai_throwers():
    out = []
    for xml in sorted((PROJECT / "Resources" / "Unit" / "Ninja").glob("*/*.xml")):
        text = xml.read_text(encoding="utf-8", errors="ignore")
        m = re.search(r'<action name="skill02">.*?</action>', text, re.S)
        if m and ">HiraishinKunai<" in m.group(0):
            out.append(xml.stem)
    return out


class HiraishinKunaiTest(unittest.TestCase):
    def test_every_kunai_thrower_switches_skill02(self):
        cpp = (PROJECT / "Classes" / "CharacterBase.cpp").read_text(encoding="utf-8")
        body = re.search(r"void CharacterBase::changeAction2\(\)\s*\{(.*?)\n\}", cpp, re.S).group(1)
        first = body.split("else if")[0]
        throwers = kunai_throwers()
        uses_family = "isHiraishinUser()" in first
        self.assertTrue(uses_family)
        helper = (PROJECT / "Classes" / "CharacterBase.h").read_text(encoding="utf-8")
        for hero in throwers:
            with self.subTest(hero=hero):
                self.assertTrue(uses_family and f"HeroEnum::{hero}" in helper,
                                f"{hero} throws HiraishinKunai but changeAction2 does not switch its skill02")

    def test_kunai_does_not_retrigger_without_teleport_action(self):
        src = (PROJECT / "Classes" / "Core" / "Projectile" / "HiraishinKunai.hpp").read_text(encoding="utf-8")
        self.assertIn("skillSPC2Array", src, "dealloc must not re-cast skill02 when the unit has no teleport action")
