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

    def test_musou_hud_splatter_and_hide_coin_minimap(self):
        musou_skull = PROJECT / "Resources" / "UI" / "NSWOS" / "hud" / "musou_skull.png"
        self.assertTrue(musou_skull.exists(), "missing musou_skull.png")
        with Image.open(musou_skull) as im:
            rgba = np.array(im.convert("RGBA"))
            bbox = im.getbbox()
        self.assertIsNotNone(bbox)
        bbox_left, bbox_top, bbox_right, bbox_bottom = bbox
        h, w = rgba.shape[:2]
        self.assertLessEqual(bbox_left, 15, f"musou_skull.png has large left blank margin: {bbox_left}")
        self.assertLessEqual(bbox_top, 10, f"musou_skull.png has large top blank margin: {bbox_top}")
        self.assertGreaterEqual(bbox_right, w - 5, "musou_skull.png should sit flush against right edge")

        # Upper-right quadrant should be substantially filled by the ink splatter + crimson swirl + white skull
        upper_right = rgba[: h // 2, w // 2 :]
        ur_opaque_ratio = float((upper_right[:, :, 3] > 128).mean())
        self.assertGreaterEqual(ur_opaque_ratio, 0.45, f"upper-right splatter too sparse: {ur_opaque_ratio:.2f}")

        # White skull pixels and dark crimson swirl pixels must both be present
        white_mask = (rgba[:, :, 3] > 200) & (rgba[:, :, 0] > 210) & (rgba[:, :, 1] > 210) & (rgba[:, :, 2] > 210)
        self.assertGreaterEqual(int(white_mask.sum()), 250, "missing crisp white skull/crossbones")
        crimson_mask = (rgba[:, :, 3] > 180) & (rgba[:, :, 0] > 45) & (rgba[:, :, 0] < 150) & (rgba[:, :, 1] < 35) & (rgba[:, :, 2] < 35)
        self.assertGreaterEqual(int(crimson_mask.sum()), 200, "missing deep crimson inner swirl")

        src = HUD.read_text()
        # Generous badge sizing (~28% screen height)
        self.assertIn("winHeight * 0.28f", src)
        # Bold red kill label using Fonts::Red
        self.assertIn('_musouKillLabel = CCLabelBMFont::create("0", Fonts::Red)', src)
        # gameClock moved to top-center in Musou
        self.assertIn("gameClock->setAnchorPoint(Vec2(0.5f, 0.5f));", src)
        self.assertIn("gameClock->setPosition(Vec2(winWidth / 2, _killScoreY));", src)

        # coinLabel must be hidden at creation and guarded across layoutShopButton / setCoin / offCoin
        self.assertIn("coinLabel->setVisible(false);", src)
        for fn_name in ("HudLayer::layoutShopButton()", "HudLayer::setCoin(", "HudLayer::offCoin("):
            idx = src.find(fn_name)
            self.assertNotEqual(idx, -1, f"missing {fn_name}")
            body = src[idx : idx + 600]
            self.assertIn("GameMode::Musou", body, f"{fn_name} must guard coinLabel visibility in Musou")
            self.assertIn("coinLabel->setVisible(false)", body, f"{fn_name} must keep coinLabel hidden in Musou")

        # miniLayer must be skipped in GameMode::Musou
        mini_idx = src.find("miniLayer = Layer::create();")
        self.assertNotEqual(mini_idx, -1)
        mini_context = src[max(0, mini_idx - 200) : mini_idx + 120]
        self.assertIn("s_GameMode != GameMode::Musou", mini_context)

        # HPBar resolveKillCredit -> updateMusouKills wiring intact
        hpbar = (PROJECT / "Classes" / "HPBar.cpp").read_text()
        self.assertIn("CharacterBase *currentSlayer = resolveKillCredit(_slayer);", hpbar)
        self.assertIn("updateMusouKills(currentSlayer->_flogNum);", hpbar)


if __name__ == "__main__":
    unittest.main()
