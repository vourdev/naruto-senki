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
        # HP trough (y=82..95, x=275..718) and EXP trough (y=116..129, x=242..606) must be transparent.
        for y, x in ((88, 280), (88, 500), (84, 710), (122, 250), (122, 400), (118, 600)):
            self.assertEqual(a[y, x, 3], 0, f"panel.png trough pixel ({x},{y}) is still opaque")
        # Gold frame rows above/below and right edge shadow beyond troughs must stay opaque.
        for y, x in ((79, 500), (97, 500), (88, 728), (113, 400), (131, 400), (122, 622)):
            self.assertGreater(a[y, x, 3], 0, f"panel.png frame pixel ({x},{y}) was hollowed by mistake")

    def test_frame_draws_over_the_bars(self):
        src = HUD.read_text()
        self.assertIn("addChild(status_bar, 32);", src)
        self.assertIn("troughBack(274, 719, 88.5f, 15);", src)
        self.assertIn("troughBack(242, 607, 122.5f, 15);", src)
        self.assertIn("addChild(back, 29);", src)

    def test_scoreboard_stat_titles_have_their_own_line(self):
        src = HUD.read_text()
        self.assertIn("t->setPosition(Vec2(x, contentTop - 11.0f));", src)
        self.assertIn("const float rowsTop = contentTop - 22.0f;", src)

    def test_start_button_is_raised(self):
        src = SELECT.read_text()
        self.assertIn("startMenu:setPosition(width - u(76), u(50))", src)

    def test_musou_skull_splatter_badge_present(self):
        musou_skull = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "musou_skull.png"
        self.assertTrue(musou_skull.exists(), "missing Resources/UI/NSWOS/hud/musou_skull.png")
        with Image.open(musou_skull) as im:
            w, h = im.size
        self.assertGreaterEqual(w, 100)
        self.assertGreaterEqual(h, 80)
        src = HUD.read_text()
        self.assertIn('nswos::path("hud/musou_skull")', src)


if __name__ == "__main__":
    unittest.main()
