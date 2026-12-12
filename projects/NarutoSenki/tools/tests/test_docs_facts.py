"""Docs must describe the build that actually ships: package, app name, roster size.

Every claim below is derived from the code next to it, so a roster/skin import or a rebrand
cannot leave the guides telling agents to build something that no longer exists.
"""

import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
ROOT = PROJECT.parents[2]
DOCS = PROJECT / "docs"


def unit_count() -> int:
    """One AiProfiles row per unit/form; `narsen check --all` validates exactly these."""
    header = (PROJECT / "Classes/Data/AiProfiles.h").read_text(encoding="utf-8")
    return len(re.findall(r'^\s*\{ *"', header, re.M))


def package_name() -> str:
    gradle = (PROJECT / "proj.android-studio/app/build.gradle").read_text(encoding="utf-8")
    return re.search(r'applicationId\s+"([^"]+)"', gradle).group(1)


def app_name() -> str:
    strings = (PROJECT / "proj.android-studio/app/res/values/strings.xml").read_text(encoding="utf-8")
    return re.search(r'<string name="app_name">([^<]+)</string>', strings).group(1)


def select_slots() -> int:
    lua = (PROJECT / "lua/class/basic.lua").read_text(encoding="utf-8")
    block = re.search(r"ns\.CharactersLayout\s*=\s*\{(.*?)\n\}", lua, re.S).group(1)
    return len(re.findall(r"'([^']+)'", block))


class DocFactsTest(unittest.TestCase):
    def test_unit_count_claims_match_roster(self):
        count = unit_count()
        for doc in ("README.md", "AI_COM.md"):
            text = (DOCS / doc).read_text(encoding="utf-8")
            claims = re.findall(r"(\d+)\s+unit", text)
            self.assertTrue(claims, f"{doc} no longer states the unit count")
            for claimed in claims:
                self.assertEqual(int(claimed), count, f"{doc} claims {claimed} units, roster has {count}")

    def test_select_slot_claims_match_layout(self):
        slots = select_slots()
        text = (DOCS / "README.md").read_text(encoding="utf-8")
        for claimed in re.findall(r"(\d+)\s+slot", text):
            self.assertEqual(int(claimed), slots, f"docs/README.md claims {claimed} slots")

    def test_shipping_identity_is_the_documented_one(self):
        pkg = package_name()
        for doc in (PROJECT / "README.md", DOCS / "BUILD_AND_TEST.md"):
            self.assertIn(pkg, doc.read_text(encoding="utf-8"), doc.name)
        for doc in [PROJECT / "README.md", *DOCS.glob("*.md")]:
            self.assertNotIn("com.blacksoul", doc.read_text(encoding="utf-8"), doc.name)

    def test_agents_md_matches_strings_xml(self):
        agents = ROOT / "AGENTS.md"
        if not agents.exists():
            self.skipTest("AGENTS.md is outside the code repo")
        text = agents.read_text(encoding="utf-8")
        self.assertIn(f"**{app_name()}**", text, "AGENTS.md app name drifted from strings.xml")
        self.assertIn(f"`{package_name()}`", text, "AGENTS.md package drifted from build.gradle")


if __name__ == "__main__":
    unittest.main()
