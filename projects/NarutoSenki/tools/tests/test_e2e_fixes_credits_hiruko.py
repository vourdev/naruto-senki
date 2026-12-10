import os
import plistlib
import re
import unittest
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
NR_DIR = os.path.join(ROOT, "projects", "NarutoSenki")
UNIT_DIR = os.path.join(NR_DIR, "Resources", "Unit")
CLASSES_DIR = os.path.join(NR_DIR, "Classes")
LUA_DIR = os.path.join(NR_DIR, "lua")


def parse_pair(s):
    return [float(x) for x in s.replace("{", "").replace("}", "").split(",")]


def parse_rect(s):
    return [float(x) for x in s.replace("{", "").replace("}", "").split(",")]


def load_unit_frames(rel_unit, prefix):
    d = os.path.join(UNIT_DIR, rel_unit)
    frames = {}
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".plist") and fn.startswith(prefix):
            with open(os.path.join(d, fn), "rb") as f:
                pl = plistlib.load(f)
            frames.update(pl["frames"])
    return frames


def action_frame_names(rel_unit, xml_name, action_names):
    root = ET.parse(os.path.join(UNIT_DIR, rel_unit, f"{xml_name}.xml")).getroot()
    out = {}
    for act in root.findall("action"):
        an = act.get("name")
        if an in action_names:
            out[an] = [f.text for f in act.findall("./frame/f") if f.text]
    return out


def frame_box(entry):
    _, _, tw, th = parse_rect(entry["frame"])
    ox, oy = parse_pair(entry.get("offset", "{0,0}"))
    sw, sh = parse_pair(entry.get("sourceSize", f"{{{tw},{th}}}"))
    bot_y = sh / 2.0 + oy - th / 2.0
    top_y = sh / 2.0 + oy + th / 2.0
    return tw, th, ox, oy, bot_y, top_y


class E2EFixesCreditsHirukoTests(unittest.TestCase):
    def test_naruto_hokage_skill04_anchors_grounded_and_centered(self):
        frames = load_unit_frames("Ninja/NarutoHokage", "NarutoHokage")
        acts = action_frame_names("Ninja/NarutoHokage", "NarutoHokage", {"skill04", "skill05"})
        self.assertEqual(len(acts["skill04"]), 36)
        self.assertIn("NarutoHokage_BNW_01", acts["skill04"])
        self.assertEqual(len(acts["skill05"]), 4)
        for fname in acts["skill04"]:
            if not (fname.startswith("NarutoHokage_Skill04_") or fname.startswith("NarutoHokage_BNW_")):
                continue
            tw, th, ox, oy, bot_y, _ = frame_box(frames[fname])
            self.assertGreater(tw, 0, fname)
            self.assertGreater(th, 0, fname)
            self.assertGreaterEqual(bot_y, -35.0, f"{fname} sinks below ground: bot_y={bot_y}")
            self.assertLessEqual(bot_y, 20.0, f"{fname} floats too high: bot_y={bot_y}")
            if fname.startswith("NarutoHokage_Skill04_"):
                self.assertLessEqual(abs(ox), 35.0, f"{fname} horizontal drift too large: ox={ox}")

    def test_naruto_baryon_record2_frames_duration_and_aligned_skills(self):
        frames = load_unit_frames("Ninja/NarutoBaryon", "NarutoBaryon")
        acts = action_frame_names(
            "Ninja/NarutoBaryon",
            "NarutoBaryon",
            {"skill01", "skill02", "skill03", "skill04", "skill05"},
        )
        self.assertEqual(len(acts["skill04"]), 88)
        self.assertEqual(len(acts["skill05"]), 85)
        for idx in range(1, 14):
            fn = f"NarutoBaryon_Skill04_{idx:02d}"
            self.assertIn(fn, frames, f"Missing restored Record2 frame {fn}")
            # Must come from Record2.plist (464x291 / 492x469), never stale 72x85 SageNaruto.plist
            self.assertGreater(parse_pair(frames[fn]["sourceSize"])[0], 400, f"{fn} still uses stale SageNaruto.plist")

        for aname, flist in acts.items():
            for fname in flist:
                if fname == "NarutoBaryon_blank":
                    continue
                self.assertIn(fname, frames, f"{aname} missing {fname}")
                tw, th, ox, oy, bot_y, _ = frame_box(frames[fname])
                self.assertGreater(tw, 16, f"{aname}/{fname} corrupt width {tw}")
                self.assertGreater(th, 16, f"{aname}/{fname} corrupt height {th}")
                # Keep Naruto's feet at y=0 while craters/sparks wrap down cleanly.
                self.assertGreaterEqual(bot_y, -115.0, f"{aname}/{fname} sinks underground: bot_y={bot_y}")
                self.assertLessEqual(bot_y, 12.0, f"{aname}/{fname} floats too high: bot_y={bot_y}")
                self.assertLessEqual(abs(ox), 100.0, f"{aname}/{fname} horizontal drift too large: ox={ox}")

        hokage_hpp = (Path(__file__).resolve().parents[2] / "Classes" / "Core" / "Shinobi" / "NarutoHokage.hpp").read_text()
        self.assertIn("kBaryonDuration = 20.0f", hokage_hpp)
        self.assertIn("20s", hokage_hpp)

    def test_eida_daemon_autonomous_ai_and_frame_fixes(self):
        with open(os.path.join(CLASSES_DIR, "Core", "Kuchiyose", "EidaDaemon.hpp"), encoding="utf-8") as f:
            daemon_src = f.read()
        self.assertIn("void perform() override", daemon_src)
        self.assertIn("notFindHero", daemon_src)
        self.assertIn("notFindFlog", daemon_src)
        self.assertIn("notFindTower", daemon_src)
        self.assertIn("attack(SKILL1)", daemon_src)
        self.assertIn("if (!_master || _master->getState() == State::DEAD)", daemon_src)
        self.assertNotIn("_master->attack(SKILL2)", daemon_src)
        self.assertNotIn("> 9", daemon_src)
        with open(os.path.join(CLASSES_DIR, "CharacterBase.cpp"), encoding="utf-8") as f:
            cb_src = f.read()
        self.assertIn("skillNum == 1 && !mo->_skillChangeBuffValue && mo->_isCanSkill1", cb_src)

        eida_acts = action_frame_names("Ninja/Eida", "Eida", {"skill04", "skill05"})
        for fname in eida_acts["skill05"]:
            self.assertFalse(
                fname.startswith("Eida_S2_") or fname.startswith("Eida_S3_") or fname.startswith("Eida_Wake_"),
                f"Eida.skill05 still contains leftover kick/wake frame {fname}",
            )
        eida_frames = load_unit_frames("Ninja/Eida", "Eida")
        for fname in eida_acts["skill04"]:
            _, _, ox, _, bot_y, _ = frame_box(eida_frames[fname])
            # Eida's boots rest at y=0 while the green ground aura wraps -60..-84px below y=0.
            self.assertGreaterEqual(bot_y, -90.0, f"Eida/{fname} sinks too deep: bot_y={bot_y}")
            self.assertLessEqual(bot_y, -55.0, f"Eida/{fname} floats above ground: bot_y={bot_y}")
            self.assertLessEqual(abs(ox), 105.0, f"Eida/{fname} horizontal drift too large: ox={ox}")

        daemon_xml = ET.parse(os.path.join(UNIT_DIR, "Kugutsu/EidaDaemon/EidaDaemon.xml")).getroot()
        natt_val = int(daemon_xml.find("./action[@name='nAttack']/data/p[@type='attackValue']").text)
        self.assertGreater(natt_val, 0, "EidaDaemon nAttack must deal non-zero damage")
        daemon_frames = load_unit_frames("Kugutsu/EidaDaemon", "EidaDaemon")
        daemon_acts = action_frame_names("Kugutsu/EidaDaemon", "EidaDaemon", {"skill01"})
        for fname in daemon_acts["skill01"]:
            _, _, _, _, bot_y, _ = frame_box(daemon_frames[fname])
            self.assertGreaterEqual(bot_y, -25.0, f"EidaDaemon/{fname} sinks below ground: bot_y={bot_y}")

    def test_credits_layer_nswos_scrolling_and_credits(self):
        with open(os.path.join(CLASSES_DIR, "CreditsLayer.h"), encoding="utf-8") as f:
            hdr = f.read()
        with open(os.path.join(CLASSES_DIR, "CreditsLayer.cpp"), encoding="utf-8") as f:
            cpp = f.read()
        self.assertIn("startScrolling", hdr)
        self.assertIn("restartCredits", hdr)
        self.assertNotIn("credits01.png", cpp)
        self.assertNotIn("credits02.png", cpp)
        self.assertNotIn('nswos::sprite("menu/brush"', cpp)
        self.assertIn("_isExiting", hdr)
        self.assertIn('getBoolForKey("isBGM", true)', cpp)
        for required in (
            "ClippingNode::create",
            "nswos::cover(\"menu/menu_bg\")",
            "nswos::addFogs",
            "nswos::backButton",
            "Donquixote Senki",
            "Rudi Gm",
            "Zakume",
            "BlackIsle",
            "Neimad",
            "Vaydra",
            "CREDITS_MUSIC",
        ):
            self.assertIn(required, cpp, f"CreditsLayer.cpp missing {required}")

    def test_hiruko_registered_balanced_audio_and_stance(self):
        with open(os.path.join(CLASSES_DIR, "Enums", "HeroEnum.h"), encoding="utf-8") as f:
            self.assertIn("mk_const(Hiruko)", f.read())
        with open(os.path.join(CLASSES_DIR, "Data", "UnitDefines.h"), encoding="utf-8") as f:
            self.assertIn("HeroEnum::Hiruko", f.read())
        with open(os.path.join(CLASSES_DIR, "Core", "Provider.hpp"), encoding="utf-8") as f:
            prov = f.read()
        self.assertIn("Shinobi/Hiruko.hpp", prov)
        self.assertIn('is("Hiruko")', prov)

        with open(os.path.join(CLASSES_DIR, "Core", "Shinobi", "Hiruko.hpp"), encoding="utf-8") as f:
            h_src = f.read()
        self.assertIn("_skillChangeBuffValue == 17", h_src)
        self.assertIn("getAttackReach", h_src)
        self.assertIn("GenericShinobi::attack(type);", h_src)
        self.assertIn("restoreBaseActions();", h_src)
        self.assertIn("aiOpenStance(3, 120.0f)", h_src)

        shenwei_xml = ET.parse(os.path.join(UNIT_DIR, "Mon", "HirukoShenwei.xml")).getroot()
        self.assertEqual(shenwei_xml.findtext("./action[@name='Idle']/data/p[@type='behaviour']"), "Effect")
        wc_xml = ET.parse(os.path.join(UNIT_DIR, "Projectile", "HirukoWaterCanon.xml")).getroot()
        self.assertNotEqual(wc_xml.findtext("./action[@name='Idle']/frame/f"), "Hiruko_Ndasmu")

        with open(os.path.join(LUA_DIR, "class", "basic.lua"), encoding="utf-8") as f:
            b_src = f.read()
        self.assertIn("'Hiruko'", b_src)

        xml_p = os.path.join(UNIT_DIR, "Ninja", "Hiruko", "Hiruko.xml")
        self.assertTrue(os.path.exists(xml_p), "Hiruko.xml missing")
        root = ET.parse(xml_p).getroot()
        for req_unit in (
            os.path.join(UNIT_DIR, "Mon", "HirukoShenwei.xml"),
            os.path.join(UNIT_DIR, "Projectile", "HirukoWaterCanon.xml"),
        ):
            self.assertTrue(os.path.exists(req_unit), f"Missing {req_unit}")

        # Verify skill frames keep their true ground-aura vertical baselines (never clamped up to -20)
        h_frames = load_unit_frames("Ninja/Hiruko", "Hiruko")
        for fname, max_bot_y in (
            ("Hiruko_Skill01_17", -70.0),
            ("Hiruko_Skill04_08", -60.0),
            ("Hiruko_Skill05_30", -120.0),
            ("Hiruko_Skill10_18", -95.0),
        ):
            _, _, _, _, bot_y, _ = frame_box(h_frames[fname])
            self.assertLessEqual(bot_y, max_bot_y, f"Hiruko/{fname} floats upward: bot_y={bot_y}")

        # Verify audio files are real OggS and lowercase ASCII
        audio_dir = os.path.join(NR_DIR, "Resources", "Audio", "Hiruko")
        self.assertTrue(os.path.isdir(audio_dir))
        for fn in os.listdir(audio_dir):
            self.assertRegex(fn, r"^[a-z0-9_]+\.ogg$", fn)
            with open(os.path.join(audio_dir, fn), "rb") as af:
                self.assertEqual(af.read(4), b"OggS", fn)

    def test_shinjuryu_stance_skill10_and_obitounmask_fixes(self):
        from PIL import Image
        with open(os.path.join(CLASSES_DIR, "Core", "Shinobi", "ShinjuRyu.hpp"), encoding="utf-8") as f:
            s_src = f.read()
        self.assertIn("_skillChangeBuffValue == 17", s_src)
        self.assertIn("skillSPC1Array", s_src)
        self.assertIn("restoreBaseActions();", s_src)

        for mon in ("Obito_MokutonBullet", "ObitoBulletEffect", "ObitoFireSfx2"):
            mxml = ET.parse(os.path.join(UNIT_DIR, "Mon", f"{mon}.xml")).getroot()
            self.assertEqual(mxml.findtext("./action[@name='Idle']/data/p[@type='behaviour']"), "Effect", mon)

        # ShinjuRyuBebegig must chase like Kuroari (Tiger AI + ct_hit trap, no b_hit knockback)
        bxml = ET.parse(os.path.join(UNIT_DIR, "Mon", "ShinjuRyuBebegig.xml")).getroot()
        self.assertEqual(bxml.findtext("./action[@name='Idle']/data/p[@type='attackType']"), "Tiger")
        self.assertEqual(bxml.findtext("./action[@name='Idle']/data/p[@type='behaviour']"), "Kuroari")
        self.assertEqual(bxml.findtext("./action[@name='Idle']/data/p[@type='cd']"), "320")
        b_idle_ev = {e.attrib.get("type") for e in bxml.findall("./action[@name='Idle']/frame/e")}
        self.assertNotIn("setMove", b_idle_ev)
        b_natt_boxes = [e.text for e in bxml.findall("./action[@name='nAttack']/frame/e[@type='setAttackBox']")]
        self.assertIn("ct_hit", b_natt_boxes)
        self.assertNotIn("b_hit", b_natt_boxes)

        # OugaYatsume skill02 must not trigger the dimension ScreenBackdrop (OugaYatsumeDogOugaPreDm1)
        dog_xml = ET.parse(os.path.join(UNIT_DIR, "Kuchiyose", "OugaYatsumeDog", "OugaYatsumeDog.xml")).getroot()
        s1_bullets = [e.text for e in dog_xml.findall("./action[@name='skill01']/frame/e[@type='setBullet']")]
        self.assertNotIn("OugaYatsumeDogOugaPreDm1", s1_bullets)

        ob_head = os.path.join(NR_DIR, "Resources", "UI", "NSWOS", "hero", "head", "ObitoUnmask.png")
        with Image.open(ob_head) as im:
            self.assertEqual(im.size, (748, 206))

        ob_audio = os.path.join(NR_DIR, "Resources", "Audio", "ObitoUnmask")
        for fn in os.listdir(ob_audio):
            self.assertTrue(fn.endswith(".ogg"), f"Non-OGG in Audio/ObitoUnmask: {fn}")
            with open(os.path.join(ob_audio, fn), "rb") as af:
                self.assertEqual(af.read(4), b"OggS", fn)


if __name__ == "__main__":
    unittest.main()
