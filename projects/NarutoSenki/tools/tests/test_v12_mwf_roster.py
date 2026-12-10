"""Regression tests for V12 & MWF roster additions, replacements, audio, reach, and UI."""

from __future__ import annotations

import json
import os
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
CLASSES_ROOT = REPO_ROOT / "Classes"
RES_ROOT = REPO_ROOT / "Resources"
UNIT_ROOT = RES_ROOT / "Unit"
AUDIO_ROOT = RES_ROOT / "Audio"
LUA_ROOT = REPO_ROOT / "lua"
TOOLS_ROOT = REPO_ROOT / "tools"


def _exact_case_exists(root: Path, rel_path: str) -> bool:
    """Verify every path component exists with exact filesystem case."""
    cur = root
    for part in Path(rel_path).parts:
        if not cur.is_dir():
            return False
        if part not in os.listdir(cur):
            return False
        cur = cur / part
    return cur.is_file()


class V12MwfRosterTests(unittest.TestCase):
    def test_eida_daemon_templates_and_predicates(self) -> None:
        hero_enum = (CLASSES_ROOT / "Enums" / "HeroEnum.h").read_text(encoding="utf-8")
        kugutsu_enum = (CLASSES_ROOT / "Enums" / "KugutsuEnum.h").read_text(encoding="utf-8")
        chiyo_hpp = (CLASSES_ROOT / "Core" / "Shinobi" / "Chiyo.hpp").read_text(encoding="utf-8")
        parents_hpp = (CLASSES_ROOT / "Core" / "Kuchiyose" / "Parents.hpp").read_text(encoding="utf-8")
        eida_hpp = CLASSES_ROOT / "Core" / "Shinobi" / "Eida.hpp"
        daemon_hpp = CLASSES_ROOT / "Core" / "Kuchiyose" / "EidaDaemon.hpp"
        char_base = (CLASSES_ROOT / "CharacterBase.cpp").read_text(encoding="utf-8")

        for sym in ("mk_const(Eida);", "mk_const(Mamushi);", "mk_const(Namida);", "isGuardianMaster("):
            self.assertIn(sym, hero_enum)
        for sym in ("mk_const(EidaDaemon);", "isGuardianCompanion("):
            self.assertIn(sym, kugutsu_enum)

        self.assertIn("class GuardianMaster", chiyo_hpp)
        self.assertIn("class GuardianPuppet", parents_hpp)
        self.assertTrue(eida_hpp.is_file(), "Eida.hpp missing")
        self.assertTrue(daemon_hpp.is_file(), "EidaDaemon.hpp missing")
        self.assertIn("GuardianMaster", eida_hpp.read_text(encoding="utf-8"))
        self.assertIn("GuardianPuppet", daemon_hpp.read_text(encoding="utf-8"))

        # Ensure CharacterBase.cpp routes guardian logic via predicates rather than Chiyo/Parents alone.
        self.assertGreaterEqual(char_base.count("HeroEnum::isGuardianMaster("), 9)
        self.assertGreaterEqual(char_base.count("KugutsuEnum::isGuardianCompanion("), 6)
        self.assertNotIn("getName() == HeroEnum::Chiyo", char_base)
        self.assertNotIn("getName() != HeroEnum::Chiyo", char_base)
        self.assertNotIn("getName() == KugutsuEnum::Parents", char_base)
        self.assertNotIn("getName() != KugutsuEnum::Parents", char_base)

    def test_eida_daemon_companion_and_hooks(self) -> None:
        self.test_eida_daemon_templates_and_predicates()
        load_layer = (CLASSES_ROOT / "LoadLayer.cpp").read_text(encoding="utf-8")
        provider = (CLASSES_ROOT / "Core" / "Provider.hpp").read_text(encoding="utf-8")
        has_slain = (CLASSES_ROOT / "UI" / "HasSlainTemplate.cpp").read_text(encoding="utf-8")

        self.assertIn('mk_kugutsu_plist("EidaDaemon")', load_layer)
        self.assertIn('is("Eida")', provider)
        self.assertIn('is("EidaDaemon")', provider)
        self.assertIn('{"EidaDaemon", "Eida"}', has_slain)

        for rel in (
            UNIT_ROOT / "Ninja" / "Eida" / "Eida.xml",
            UNIT_ROOT / "Kugutsu" / "EidaDaemon" / "EidaDaemon.xml",
            UNIT_ROOT / "Kugutsu" / "EidaDaemon" / "EidaDaemon.plist",
            UNIT_ROOT / "Mon" / "EidaSanbao.xml",
            UNIT_ROOT / "Projectile" / "EidaDmnFx.xml",
        ):
            self.assertTrue(rel.is_file(), f"Missing Eida asset: {rel}")

        daemon_plist = (UNIT_ROOT / "Kugutsu" / "EidaDaemon" / "EidaDaemon.plist").read_text(encoding="utf-8")
        dmnfx_xml = (UNIT_ROOT / "Projectile" / "EidaDmnFx.xml").read_text(encoding="utf-8")
        dmn_frames = re.findall(r"<f>([^<]+)</f>", dmnfx_xml)
        self.assertTrue(dmn_frames, "EidaDmnFx.xml has no frames")
        for frame in dmn_frames:
            self.assertIn(frame, daemon_plist, f"{frame} missing from EidaDaemon.plist")

    def test_v12_mwf_all_audio_ascii_ogg_and_cased(self) -> None:
        xml_paths = [
            UNIT_ROOT / "Ninja" / "Eida" / "Eida.xml",
            UNIT_ROOT / "Kugutsu" / "EidaDaemon" / "EidaDaemon.xml",
            UNIT_ROOT / "Mon" / "EidaSanbao.xml",
            UNIT_ROOT / "Projectile" / "EidaDmnFx.xml",
            UNIT_ROOT / "Ninja" / "Mamushi" / "Mamushi.xml",
            UNIT_ROOT / "Mon" / "MamushiAkar.xml",
            UNIT_ROOT / "Mon" / "MamushiCakarX.xml",
            UNIT_ROOT / "Projectile" / "MamushiBlt01.xml",
            UNIT_ROOT / "Projectile" / "MamushiBlt02.xml",
            UNIT_ROOT / "Ninja" / "Namida" / "Namida.xml",
            UNIT_ROOT / "Projectile" / "NamidaKunai.xml",
            UNIT_ROOT / "Projectile" / "NamidaSRK.xml",
            UNIT_ROOT / "Ninja" / "Raikage3" / "Raikage3.xml",
            UNIT_ROOT / "Ninja" / "Toneri" / "Toneri.xml",
        ]
        xml_paths.extend(sorted((UNIT_ROOT / "Projectile").glob("Toneri*.xml")))

        for xml_path in xml_paths:
            self.assertTrue(xml_path.is_file(), f"Missing XML: {xml_path}")
            root = ET.parse(xml_path).getroot()
            for ev in root.findall(".//e[@type='setSound']"):
                val = (ev.text or "").strip()
                self.assertRegex(
                    val,
                    r"^Audio/[A-Za-z0-9_]+/[a-z0-9_]+\.ogg$",
                    f"Non-normalized setSound {val!r} in {xml_path.name}",
                )
                rel_after_audio = val.removeprefix("Audio/")
                self.assertTrue(
                    _exact_case_exists(AUDIO_ROOT, rel_after_audio),
                    f"Missing or mismatched-case audio {val} referenced in {xml_path.name}",
                )

        for rel in (
            AUDIO_ROOT / "Intro" / "Eida.ogg",
            AUDIO_ROOT / "Intro" / "Mamushi.ogg",
            AUDIO_ROOT / "Intro" / "Namida.ogg",
            AUDIO_ROOT / "Intro" / "Raikage3.ogg",
            AUDIO_ROOT / "Intro" / "Toneri.ogg",
            AUDIO_ROOT / "Ougis" / "Eida_ougis.ogg",
            AUDIO_ROOT / "Ougis" / "Mamushi_ougis.ogg",
            AUDIO_ROOT / "Ougis" / "Namida_ougis.ogg",
            AUDIO_ROOT / "Ougis" / "Raikage3_ougis.ogg",
            AUDIO_ROOT / "Ougis" / "Toneri_ougis.ogg",
        ):
            self.assertTrue(rel.is_file(), f"Missing Intro/Ougis audio: {rel}")
            self.assertEqual(rel.read_bytes()[:4], b"OggS", f"{rel} is not valid Ogg Vorbis (header={rel.read_bytes()[:4]!r})")

        for unit in ("Eida", "EidaDaemon", "Mamushi", "Namida", "Raikage3", "Toneri"):
            udir = AUDIO_ROOT / unit
            self.assertTrue(udir.is_dir(), f"Missing Audio dir: {udir}")
            for af in sorted(udir.iterdir()):
                if af.is_file():
                    self.assertEqual(af.suffix, ".ogg", f"Non-ogg file in Audio/{unit}: {af.name}")
                    self.assertEqual(af.read_bytes()[:4], b"OggS", f"Fake ogg (not OggS) in Audio/{unit}: {af.name}")
        for orphan in ("Lbscs.ogg", "Lsduar.ogg", "Lstrkcs.ogg", "Traikage_skill5.ogg"):
            self.assertFalse((AUDIO_ROOT / "Raikage3" / orphan).exists(), f"Orphan Raikage3 clip left: {orphan}")

        audio_list = ET.parse(AUDIO_ROOT / "list.xml").getroot()
        srcs = {node.attrib.get("src") for node in audio_list.findall(".//path")}
        for unit in ("Eida", "EidaDaemon", "Mamushi", "Namida", "Raikage3", "Toneri"):
            self.assertIn(unit, srcs, f"{unit} missing from Audio/list.xml")
        for node in audio_list.findall(".//path"):
            src = node.attrib.get("src")
            if src in ("Eida", "EidaDaemon", "Mamushi", "Namida", "Raikage3", "Toneri"):
                rel_p = (node.text or "").strip().replace("\\", "/")
                self.assertTrue(rel_p.endswith(".ogg"), f"list.xml non-ogg entry under {src}: {rel_p}")
                self.assertTrue(_exact_case_exists(AUDIO_ROOT, rel_p.removeprefix("Audio/")), f"Dead list.xml entry {rel_p}")

    def test_v12_mwf_no_orphan_actions_or_subunits(self) -> None:
        namida = ET.parse(UNIT_ROOT / "Ninja" / "Namida" / "Namida.xml").getroot()
        namida_actions = [a.attrib.get("name") for a in namida.findall("./action")]
        for forbidden in ("skill09", "skill10", "skill11", "skill12"):
            self.assertNotIn(forbidden, namida_actions)
        self.assertEqual(namida.findall(".//e[@type='setMonAttack']"), [])

        mamushi = ET.parse(UNIT_ROOT / "Ninja" / "Mamushi" / "Mamushi.xml").getroot()
        mamushi_actions = [a.attrib.get("name") for a in mamushi.findall("./action")]
        self.assertNotIn("skill10", mamushi_actions)

        self.assertFalse((UNIT_ROOT / "Projectile" / "Danzo.xml").exists())
        raikage = ET.parse(UNIT_ROOT / "Ninja" / "Raikage3" / "Raikage3.xml").getroot()
        bullets = {ev.text.strip() for ev in raikage.findall(".//e[@type='setBullet']") if ev.text}
        self.assertNotIn("Danzo", bullets)
        self.assertEqual([a.attrib.get("name") for a in raikage.findall("./action") if a.attrib.get("name") == "KnockDownDown"], [])

    def test_v12_mwf_drawn_reach_caps(self) -> None:
        for hero in ("Eida", "Mamushi", "Namida", "Raikage3", "Toneri"):
            hpp = CLASSES_ROOT / "Core" / "Shinobi" / f"{hero}.hpp"
            self.assertTrue(hpp.is_file(), f"Missing header: {hpp}")
            text = hpp.read_text(encoding="utf-8")
            self.assertIn("getAttackReach(bool front) override", text)
            self.assertIn("getDrawnAttackReach(front)", text)

            xml_path = UNIT_ROOT / "Ninja" / hero / f"{hero}.xml"
            self.assertTrue(xml_path.is_file(), f"Missing XML: {xml_path}")
            root = ET.parse(xml_path).getroot()
            for slot in ("nAttack", "skill01", "skill02", "skill03", "skill04", "skill05"):
                rx_node = root.find(f"./action[@name='{slot}']/data/p[@type='attackRangeX']")
                if rx_node is not None and rx_node.text:
                    self.assertLessEqual(int(rx_node.text), 112, f"{hero} {slot} attackRangeX too large: {rx_node.text}")

    def test_toneri_stance_single_tap_nattack(self) -> None:
        hpp = (CLASSES_ROOT / "Core" / "Shinobi" / "Toneri.hpp").read_text(encoding="utf-8")
        self.assertIn("canCancelNAttackOnRelease() const override", hpp)
        self.assertIn("!isStanceActive()", hpp)
        xml_root = ET.parse(UNIT_ROOT / "Ninja" / "Toneri" / "Toneri.xml").getroot()
        s3 = xml_root.find("./action[@name='skill03']")
        self.assertEqual(s3.find("./data/p[@type='attackType']").text.strip(), "cBuff")
        s12 = xml_root.find("./action[@name='skill12']")
        evs = [(e.get("type"), (e.text or "").strip()) for e in s12.findall("./frame/e")]
        self.assertIn(("setCommand", "findTarget"), evs)
        self.assertIn(("setCommand", "setTransport"), evs)
        self.assertTrue(any(t == "setActionResume" for t, _ in evs))

    def test_roster_layout_opsi_b_and_suigetsu_diamond(self) -> None:
        basic_lua = (LUA_ROOT / "class" / "basic.lua").read_text(encoding="utf-8")
        tokens = re.findall(
            r"'([^']+)'|\b(_None)\b",
            basic_lua.split("ns.CharactersLayout = {")[1].split("}")[0],
        )
        slots = [a or b for a, b in tokens]
        self.assertEqual(len(slots), 144, f"Expected 144 slots across 6 pages, got {len(slots)}")

        page5 = slots[96:120]
        page6 = slots[120:144]
        self.assertEqual(page5[17], "PainRoninSamurai")
        self.assertEqual(page5[18], "TobiramaRoninSamurai")
        self.assertEqual(page5[19], "TobiExtermination")
        self.assertEqual(page5[20], "Namida")
        self.assertEqual(page6[0], "Borushiki")
        self.assertEqual(page6[15], "Mamushi")
        self.assertEqual(page6[16], "KashinKoji")
        self.assertEqual(page6[23], "Eida")

        diamonds = json.loads((TOOLS_ROOT / "select_diamond_faces.json").read_text(encoding="utf-8"))
        self.assertEqual(diamonds["Suigetsu"][3], "branding")

    def test_nswos_assets_tables_include_v12_and_companion(self) -> None:
        nswos_lua = (LUA_ROOT / "ui" / "NswosAssets.lua").read_text(encoding="utf-8")
        nswos_h = (CLASSES_ROOT / "UI" / "NswosAssets.h").read_text(encoding="utf-8")
        for hero in ("Eida", "Mamushi", "Namida"):
            for kind in ("sel", "half", "head", "slain"):
                key = f"hero/{kind}/{hero}"
                self.assertIn(key, nswos_lua, f"{key} missing from NswosAssets.lua")
                self.assertIn(key, nswos_h, f"{key} missing from NswosAssets.h")
        for kind in ("head", "slain"):
            key = f"hero/{kind}/EidaDaemon"
            self.assertIn(key, nswos_lua, f"{key} missing from NswosAssets.lua")
            self.assertIn(key, nswos_h, f"{key} missing from NswosAssets.h")

    def test_v12_mwf_no_phantom_projectile_damage_and_eida_ougi_cd(self) -> None:
        for proj in ("ToneriBullet2T", "ToneriWos3", "MamushiBlt01", "MamushiBlt02", "EidaDmnFx"):
            root = ET.parse(UNIT_ROOT / "Projectile" / f"{proj}.xml").getroot()
            na = root.find("./action[@name='nAttack']")
            boxes = na.findall(".//e[@type='setAttackBox']")
            av = int((na.find("./data/p[@type='attackValue']").text or "0").strip())
            if not boxes:
                self.assertEqual(av, 0, f"{proj}.xml has attackValue={av} with 0 setAttackBox")

        eida_xml = ET.parse(UNIT_ROOT / "Ninja" / "Eida" / "Eida.xml").getroot()
        for slot in ("skill04", "skill05"):
            cd = int((eida_xml.find(f"./action[@name='{slot}']/data/p[@type='cd']").text or "0").strip())
            self.assertEqual(cd, 1, f"Eida {slot} Ougi cd should be 1 (got {cd})")

        daemon_hpp = (CLASSES_ROOT / "Core" / "Kuchiyose" / "EidaDaemon.hpp").read_text(encoding="utf-8")
        self.assertIn("getAttackReach(bool front) override", daemon_hpp)
        self.assertIn("getDrawnAttackReach(front)", daemon_hpp)
        self.assertIn("riderAttackValue", daemon_hpp)


if __name__ == "__main__":
    unittest.main()
