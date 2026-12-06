"""Regression tests for Wi-Fi Battle code entry and NSWOS popup-style panel cards."""

from __future__ import annotations

import re
import unittest
from pathlib import Path

from PIL import Image

REPO_ROOT = Path(__file__).resolve().parents[2]
WIFI_LUA = REPO_ROOT / "lua" / "online" / "OnlineWifiLayer.lua"
ONLINE_DIR = REPO_ROOT / "Resources" / "UI" / "NSWOS" / "online"


class OnlineWifiTests(unittest.TestCase):
    def test_code_editbox_uses_sensitive_ime_and_explicit_search(self) -> None:
        src = WIFI_LUA.read_text(encoding="utf-8")
        # Must use kEditBoxInputFlagSensitive so Android IME does not buffer/drop the 4th character
        self.assertIn("kEditBoxInputFlagSensitive", src)
        self.assertNotIn("kEditBoxInputFlagInitialCapsAllCharacters", src)
        # Must inform player when look-alike characters (0/O/1/I/L) are stripped
        self.assertRegex(src, r"0.*O.*1.*I.*L")
        # setCode must not auto-trigger startSearch inside a 'changed' event
        set_code_m = re.search(r"function OnlineWifiLayer:setCode\(.*?\nend", src, re.DOTALL)
        self.assertIsNotNone(set_code_m)
        self.assertNotIn("self:startSearch()", set_code_m.group(0))

    def test_wifi_panels_exist_and_match_portrait_card_aspect(self) -> None:
        for name in ("panel_create.png", "panel_join.png"):
            p = ONLINE_DIR / name
            self.assertTrue(p.exists(), f"Missing {p}")
            with Image.open(p) as im:
                self.assertEqual(im.mode, "RGBA")
                w, h = im.size
                self.assertGreaterEqual(w, 400)
                self.assertGreaterEqual(h, 500)
                ratio = w / float(h)
                self.assertAlmostEqual(ratio, 700.0 / 848.0, delta=0.05)


if __name__ == "__main__":
    unittest.main()
