#!/usr/bin/env python3
"""Project docs must stay navigable: every relative link resolves to a real file."""
import re
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent.parent
LINK_RE = re.compile(r"\[[^\]]+\]\(([^)]+)\)")


def docs_files():
    return [PROJECT / "README.md", PROJECT / "tools" / "README.md",
            *sorted((PROJECT / "docs").glob("*.md"))]


class DocsLinksTests(unittest.TestCase):
    def test_every_relative_link_resolves(self):
        broken = []
        for doc in docs_files():
            self.assertTrue(doc.is_file(), f"missing doc: {doc.relative_to(PROJECT)}")
            for match in LINK_RE.finditer(doc.read_text(encoding="utf-8")):
                target = match.group(1).split("#")[0]
                if not target or target.startswith(("http://", "https://", "mailto:")):
                    continue
                if not (doc.parent / target).exists():
                    broken.append(f"{doc.relative_to(PROJECT)} -> {target}")
        self.assertEqual(broken, [], "broken documentation links: " + ", ".join(broken))

    def test_index_covers_the_guides(self):
        index = (PROJECT / "docs" / "README.md").read_text(encoding="utf-8")
        for guide in ("STRUCTURE.md", "ADDING_A_CHARACTER.md", "ASSETS.md",
                      "AI_COM.md", "TOOLS.md", "BUILD_AND_TEST.md"):
            self.assertIn(guide, index, f"docs/README.md does not link {guide}")


if __name__ == "__main__":
    unittest.main()
