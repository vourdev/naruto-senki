from pathlib import Path
import re
import unittest

NR_DIR = Path(__file__).resolve().parents[2]
CLASSES_DIR = NR_DIR / "Classes"
LUA_DIR = NR_DIR / "lua"


class TestSkinRegistry(unittest.TestCase):
    def test_cpp_character_registry_mappings(self):
        reg = (CLASSES_DIR / "Data" / "CharacterRegistry.h").read_text(encoding="utf-8")
        self.assertIsNotNone(
            re.search(
                r"getTransformTarget.*?currentName\s*==\s*HeroEnum::LeeBruceLee\).*?HeroEnum::RockLeeBruceLee",
                reg,
                re.S,
            )
        )
        self.assertIsNotNone(
            re.search(
                r"HeroEnum::LeeBruceLee.*?HeroEnum::RockLeeBruceLee.*?return HeroEnum::Lee;",
                reg,
                re.S,
            )
        )
        self.assertIn('{"LeeBruceLee", false}', reg)
        self.assertIn('{"RockLeeBruceLee", false}', reg)

        provider = (CLASSES_DIR / "Core" / "Provider.hpp").read_text(encoding="utf-8")
        self.assertIn('#include "Shinobi/LeeBruceLee.hpp"', provider)
        self.assertIn('"LeeBruceLee"', provider)
        self.assertIn('"RockLeeBruceLee"', provider)
        self.assertIn("new LeeBruceLee()", provider)

    def test_skins_excluded_from_standalone_roster(self):
        unit_defines = (CLASSES_DIR / "Data" / "UnitDefines.h").read_text(encoding="utf-8")
        m = re.search(r"kHeroList\[\]\s*=\s*\{(.*?)\};", unit_defines, re.S)
        self.assertIsNotNone(m)
        self.assertNotIn("LeeBruceLee", m.group(1))
        self.assertNotIn("RockLeeBruceLee", m.group(1))

        basic_lua = (LUA_DIR / "class" / "basic.lua").read_text(encoding="utf-8")
        self.assertNotIn("LeeBruceLee", basic_lua)
        self.assertNotIn("RockLeeBruceLee", basic_lua)

    def test_lua_hero_skins_and_ui_wiring(self):
        skins_lua = (LUA_DIR / "class" / "HeroSkins.lua").read_text(encoding="utf-8")
        self.assertIn("Lee = {", skins_lua)
        self.assertIn("id = 'Lee'", skins_lua)
        self.assertIn("id = 'LeeBruceLee'", skins_lua)

        config_lua = (LUA_DIR / "config.lua").read_text(encoding="utf-8")
        self.assertIn("require 'class.HeroSkins'", config_lua)

        for rel in ("ui/SelectLayer.lua", "online/OnlineSelectLayer.lua"):
            txt = (LUA_DIR / rel).read_text(encoding="utf-8")
            self.assertIn("HeroSkins", txt, f"{rel} missing HeroSkins wiring")
            self.assertIn("'SKIN'", txt, f"{rel} missing SKIN control")

        skill_txt = (LUA_DIR / "ui" / "SkillLayer.lua").read_text(encoding="utf-8")
        self.assertNotIn("'SKIN'", skill_txt)
        self.assertNotIn("'LeeBruceLee'", skill_txt)

        display_cfg = (LUA_DIR / "class" / "HeroDisplayConfig.lua").read_text(encoding="utf-8")
        self.assertIn("LeeBruceLee", display_cfg)
        self.assertIn("RockLeeBruceLee", display_cfg)

    def test_host_session_deduplicates_skins(self):
        host = (CLASSES_DIR / "Online" / "Session" / "HostSession.cpp").read_text(encoding="utf-8")
        self.assertIn('#include "Data/CharacterRegistry.h"', host)
        self.assertIn("CharacterRegistry::getBaseCharacter", host)
        self.assertEqual(host.count("canonicalHeroKey("), 5)


if __name__ == "__main__":
    unittest.main()
