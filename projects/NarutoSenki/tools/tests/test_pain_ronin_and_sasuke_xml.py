import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
RES = PROJECT / "Resources" / "Unit"
CLASSES = PROJECT / "Classes"


def _commands(action):
    return [e.text.strip() for e in action.findall("./frame/e[@type='setCommand']") if e.text]


class CombatXmlFixesTest(unittest.TestCase):
    def test_immortal_sasuke_amaterasu_tracks_target(self):
        root = ET.parse(RES / "Mon" / "ImmortalSasukeEmsAmaterasu.xml").getroot()
        idle = root.find("./action[@name='Idle']")
        natt = root.find("./action[@name='nAttack']")
        self.assertIsNotNone(idle)
        self.assertIsNotNone(natt)

        behaviour = [p.text.strip() for p in idle.findall("./data/p[@type='behaviour']")]
        self.assertEqual(behaviour, ["FakeItachi"])

        for action in (idle, natt):
            cmds = _commands(action)
            self.assertIn("findTarget", cmds)
            self.assertIn("setTransport", cmds)

    def test_pain_ronin_monster3_waits_before_detonating(self):
        root = ET.parse(RES / "Mon" / "PainRoninSamuraiRoninMonster3.xml").getroot()
        frame = root.find("./action[@name='nAttack']/frame")
        children = list(frame)
        det_idx = next(i for i, c in enumerate(children) if c.attrib.get("type") == "setDetonation")
        spawn_idx = [i for i, c in enumerate(children) if c.attrib.get("type") in ("setMon", "setBullet")]
        self.assertTrue(spawn_idx, "Monster3 must spawn its children")
        self.assertGreaterEqual(det_idx - max(spawn_idx), 4,
                                "children need frames to act before the parent detonates")

    def test_transient_spawner_is_never_stored_as_owner(self):
        base = (CLASSES / "CharacterBase.cpp").read_text()
        self.assertIn("CharacterBase *CharacterBase::getPersistentOwner()", base)
        self.assertIn("void CharacterBase::clearDanglingRefs(CharacterBase *deadUnit)", base)
        # setMon must not hand a transient Mon/Bullet pointer to the child as secMaster
        set_mon = base[base.index("void CharacterBase::setMon("):]
        set_mon = set_mon[: set_mon.index("void CharacterBase::setMonPer(")]
        self.assertIn("getPersistentOwner()", set_mon)
        self.assertIn("clearDanglingRefs(this)", (CLASSES / "Element.cpp").read_text())
        self.assertIn("clearDanglingRefs(this)", (CLASSES / "Core" / "Projectile" / "Bullet.hpp").read_text())

    def test_shinden_sasuke_nattack_has_kick_hitbox_and_calibrated_reach(self):
        root = ET.parse(RES / "Ninja" / "ShindenSasuke" / "ShindenSasuke.xml").getroot()
        natt = root.find("./action[@name='nAttack']")
        self.assertIsNotNone(natt)
        children = list(natt.find("./frame"))

        kick_sfx_idx = next(
            i for i, c in enumerate(children)
            if c.tag == "e" and c.attrib.get("type") == "setSound" and (c.text or "").strip().endswith("Kick.ogg")
        )
        post_kick_idx = next(
            i for i, c in enumerate(children)
            if c.tag == "f" and (c.text or "").strip() == "ShindenSasuke_NAttack_12"
        )
        kick_hitboxes = [
            (c.text or "").strip()
            for c in children[kick_sfx_idx:post_kick_idx]
            if c.tag == "e" and c.attrib.get("type") == "setAttackBox"
        ]
        self.assertTrue(kick_hitboxes, "ShindenSasuke nAttack kick (NAttack_08..11) must emit a setAttackBox")

        hpp = (CLASSES / "Core" / "Shinobi" / "ShindenSasuke.hpp").read_text(encoding="utf-8")
        m = re.search(
            r"State::NATTACK\)\s*return\s+MIN\(drawn,\s*front\s*\?\s*([\d.]+)f\s*:\s*([\d.]+)f\)",
            hpp,
        )
        self.assertIsNotNone(m, "ShindenSasuke::getAttackReach must clamp State::NATTACK front/back reach")
        front_cap, back_cap = float(m.group(1)), float(m.group(2))
        self.assertGreaterEqual(front_cap, 96.0, "NATTACK front reach must accommodate kick & sword drawn contact")
        self.assertLessEqual(back_cap, 32.0, "NATTACK back reach must stay tight to avoid behind-the-back hits")


if __name__ == "__main__":
    unittest.main()
