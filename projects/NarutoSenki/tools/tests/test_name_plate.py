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
        import import_lib as L
        from PIL import Image
        sheet = L.read_sheet(TOOLS.parent / "Resources" / "Select.plist")["Naruto_font"]
        official = Image.new("RGBA", (sheet.src_w, sheet.src_h))
        official.alpha_composite(sheet.img, (int(sheet.place_x), int(sheet.place_y)))
        naruto = R.black_ratio(official)
        for kanji, latin in (("宇智波带土", "UCHIHA OBITO"), ("漩涡鸣人", "UZUMAKI NARUTO")):
            img = R.render(kanji, latin)
            self.assertEqual(img.height, 58)
            self.assertGreaterEqual(img.width, 140)
            ratio = R.black_ratio(img)
            self.assertLessEqual(abs(ratio - naruto), 0.03, (latin, ratio, naruto))

    def test_long_names_widen_the_canvas(self):
        self.assertGreater(R.render("宇智波带土", "UCHIHA OBITO ZETSU CONTROL").width, 200)
