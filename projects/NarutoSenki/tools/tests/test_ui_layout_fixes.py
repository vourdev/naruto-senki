import re
import unittest
from pathlib import Path

import numpy as np
from PIL import Image

PROJECT = Path(__file__).resolve().parents[2]
HUD = PROJECT / "Classes" / "HudLayer.cpp"
PANEL = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "panel.png"
SELECT = PROJECT / "lua" / "ui" / "SelectLayer.lua"


class UiLayoutFixesTest(unittest.TestCase):
    def test_panel_troughs_are_hollow(self):
        a = np.array(Image.open(PANEL).convert("RGBA"))
        # HP trough interior and EXP trough interior must be transparent so the bars show.
        for y, x in ((88, 500), (88, 650), (122, 400), (122, 550)):
            self.assertEqual(a[y, x, 3], 0, f"panel.png trough pixel ({x},{y}) is still opaque")
        # the gold frame around the trough must stay opaque
        self.assertGreater(a[82, 500, 3], 0, "panel.png frame row was hollowed by mistake")

    def test_frame_draws_over_the_bars(self):
        src = HUD.read_text()
        self.assertIn("addChild(status_bar, 32);", src)
        self.assertIn("troughBack(288, 706, 88.5f, 13);", src)
        self.assertIn("troughBack(252, 596, 122.5f, 13);", src)
        self.assertIn("addChild(back, 29);", src)

    def test_scoreboard_stat_titles_have_their_own_line(self):
        src = HUD.read_text()
        self.assertIn("t->setPosition(Vec2(x, contentTop - 11.0f));", src)
        self.assertIn("const float rowsTop = contentTop - 22.0f;", src)

    def test_start_button_is_raised(self):
        src = SELECT.read_text()
        self.assertIn("startMenu:setPosition(width - u(76), u(50))", src)


if __name__ == "__main__":
    unittest.main()
