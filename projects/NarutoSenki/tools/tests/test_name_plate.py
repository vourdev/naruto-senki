"""Select name plates follow AGENTS.md §4 (two lines, official fonts, thin outline)."""
import sys
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import render_name_plate as R  # noqa: E402

V6_PLATES = (
    ("Kawaki", "カワキ", "KAWAKI"),
    ("KawakiAdult", "カワキ", "KAWAKI ADULT"),
    ("Mitsuki", "ミツキ", "MITSUKI"),
    ("OugaYatsume", "オウガ ヤツメ", "OUGA YATSUME"),
    ("Matsuri", "マツリ", "MATSURI"),
)


def official_naruto_ratio():
    import import_lib as L
    from PIL import Image
    sheet = L.read_sheet(TOOLS.parent / "Resources" / "Select.plist")["Naruto_font"]
    official = Image.new("RGBA", (sheet.src_w, sheet.src_h))
    official.alpha_composite(sheet.img, (int(sheet.place_x), int(sheet.place_y)))
    return R.black_ratio(official)


@unittest.skipUnless(R.FONT_KANJI.exists() and R.FONT_LATIN.exists(), "official fonts not in raw_assets")
class NamePlateTest(unittest.TestCase):
    def test_size_and_black_ratio(self):
        """The default style keeps the outline share of the official Naruto plate."""
        naruto = official_naruto_ratio()
        for kanji, latin in (("宇智波带土", "UCHIHA OBITO"), ("漩涡鸣人", "UZUMAKI NARUTO")):
            img = R.render(kanji, latin)
            self.assertEqual(img.height, 58)
            self.assertGreaterEqual(img.width, 140)
            ratio = R.black_ratio(img)
            self.assertLessEqual(abs(ratio - naruto), 0.03, (latin, ratio, naruto))

    def test_v6_style_is_a_per_call_option(self):
        """The thinner V6 style stays in the AGENTS.md §4 24-28% band and reproduces the shipped
        V6 plates; it does not change the default render."""
        from PIL import Image
        for hero, kanji, latin in V6_PLATES:
            img = R.render(kanji, latin, **R.V6_STYLE)
            self.assertEqual(img.height, 58)
            ratio = R.black_ratio(img)
            with self.subTest(hero=hero):
                self.assertGreaterEqual(ratio, 0.24, (latin, ratio))
                self.assertLessEqual(ratio, 0.28, (latin, ratio))
                shipped = TOOLS.parent / "Resources" / "Select" / f"{hero}_font.png"
                if shipped.exists():
                    self.assertLessEqual(abs(R.black_ratio(Image.open(shipped)) - ratio), 0.01, hero)
        self.assertEqual((R.SS, R.KANJI_STROKE, R.LATIN_STROKE), (3, 1.2, 1.0))

    def test_long_names_widen_the_canvas(self):
        self.assertGreater(R.render("宇智波带土", "UCHIHA OBITO ZETSU CONTROL").width, 200)
