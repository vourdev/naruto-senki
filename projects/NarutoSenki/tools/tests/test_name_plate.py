"""Select name plates follow AGENTS.md §4 (two lines, official fonts, thin outline)."""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import render_name_plate as R  # noqa: E402


@unittest.skipUnless(R.FONT_KANJI.exists() and R.FONT_LATIN.exists(), "official fonts not in raw_assets")
class NamePlateTest(unittest.TestCase):
    def test_size_and_black_ratio(self):
        """AGENTS.md §4: black outline is 24-28% of visible text, not a thick solid border."""
        cases = (
            ("カワキ", "KAWAKI"),
            ("カワキ", "KAWAKI ADULT"),
            ("ミツキ", "MITSUKI"),
            ("オウガ ヤツメ", "OUGA YATSUME"),
            ("マツリ", "MATSURI"),
        )
        for kanji, latin in cases:
            img = R.render(kanji, latin)
            self.assertEqual(img.height, 58)
            self.assertGreaterEqual(img.width, 140)
            ratio = R.black_ratio(img)
            self.assertGreaterEqual(ratio, 0.24, (latin, ratio))
            self.assertLessEqual(ratio, 0.28, (latin, ratio))

    def test_long_names_widen_the_canvas(self):
        self.assertGreater(R.render("宇智波带土", "UCHIHA OBITO ZETSU CONTROL").width, 200)
