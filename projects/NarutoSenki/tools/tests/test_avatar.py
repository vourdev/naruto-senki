"""build_avatar(): only the hero breaks out of the medallion, never detached specks.

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import sys
import unittest
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import make_hero_ui as ui  # noqa: E402


class AvatarTest(unittest.TestCase):
    def test_detached_bits_outside_the_circle_are_dropped(self):
        # head (ellipse) with spiky hair reaching up, plus a detached flame far to the right
        img = Image.new("RGBA", (400, 400), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        d.ellipse((140, 120, 260, 260), fill=(250, 220, 170, 255))
        d.polygon([(150, 140), (200, 20), (250, 140)], fill=(250, 200, 60, 255))  # hair spike
        d.ellipse((298, 148, 322, 176), fill=(20, 60, 255, 255))                  # loose flame, lands right of the ring
        avatar = np.asarray(ui.build_avatar(img, (150, 130, 250, 250)))

        cw, ch = ui.SPEC_SIZES["avatar"]
        yy, xx = np.mgrid[0:ch, 0:cw]
        outside = np.hypot(xx - 53.5, yy - 53.5) > 33.8
        flame = (avatar[..., 2] > 150) & (avatar[..., 0] < 120) & (avatar[..., 3] > 20)
        self.assertFalse((flame & outside).any(), "detached flame drawn outside the medallion")
        hair = (avatar[..., 1] > 180) & (avatar[..., 2] < 100) & (avatar[..., 3] > 20)
        self.assertTrue((hair & outside).any(), "hair connected to the head must still break out")

    def test_user_hero_face_strict_source_binding(self):
        """user_hero_face() must load the exact image named in user_hero_faces.json (never cross-mix heroes & face_refs)."""
        import json
        import tempfile
        import shutil
        import nswos_heroes as H

        tmp = Path(tempfile.mkdtemp())
        try:
            heroes_dir = tmp / "heroes"
            refs_dir = tmp / "face_refs"
            heroes_dir.mkdir()
            refs_dir.mkdir()
            # Heroes asset is 400x400 red, face_refs asset is 200x200 blue
            Image.new("RGBA", (400, 400), (220, 40, 40, 255)).save(heroes_dir / "Darui.png")
            Image.new("RGBA", (200, 200), (40, 40, 220, 255)).save(refs_dir / "Darui.png")
            cfg = tmp / "user_hero_faces.json"
            cfg.write_text(json.dumps({"Darui": [200.0, 120.0, 2.0, "heroes"]}), encoding="utf-8")

            old_h, old_r, old_cfg = H.USER_HEROES, H.USER_FACE_REFS, H.TOOLS_DIR
            try:
                H.USER_HEROES, H.USER_FACE_REFS = heroes_dir, refs_dir
                H.load_user_faces.cache_clear()
                orig_load = H.load_user_faces
                H.load_user_faces = lambda: {"Darui": (200.0, 120.0, 2.0, "heroes")}
                res = H.user_hero_face("Darui")
                self.assertIsNotNone(res)
                im, coords = res
                self.assertEqual(im.size, (400, 400))
                self.assertEqual(im.getpixel((10, 10)), (220, 40, 40, 255))
                self.assertEqual(coords[:3], (200.0, 120.0, 2.0))
            finally:
                H.USER_HEROES, H.USER_FACE_REFS, H.TOOLS_DIR = old_h, old_r, old_cfg
                H.load_user_faces = orig_load
                H.load_user_faces.cache_clear()
        finally:
            shutil.rmtree(tmp)

    @unittest.skipUnless((Path(__file__).resolve().parent.parent / "user_hero_faces.json").exists(),
                         "face calibration config missing")
    def test_v6_heads_use_explicit_calibrated_sources(self):
        """Every V6 HUD head must come from an explicit [ex, ey, s, source] binding."""
        import json
        import nswos_heroes as H
        import narsen_lint as L

        raw = json.loads((Path(__file__).resolve().parent.parent / "user_hero_faces.json").read_text(encoding="utf-8"))
        for hero in ("Kawaki", "KawakiAdult", "Mitsuki", "OugaYatsume", "Matsuri"):
            self.assertIn(hero, raw)
            self.assertEqual(len(raw[hero]), 4, hero)
            self.assertEqual(raw[hero][3], "heroes", hero)
            self.assertTrue((H.USER_HEROES / f"{hero}.png").exists(), hero)
            H.load_user_faces.cache_clear()
            self.assertIsNotNone(H.user_hero_face(hero), hero)
            head = Path(__file__).resolve().parent.parent.parent / "Resources" / "UI" / "NSWOS" / "hero" / "head" / f"{hero}.png"
            self.assertIsNone(L.Linter._head_portrait_bounds_error(head), hero)

    def test_head_bounds_catches_shifted_hud_avatar(self):
        """ui-head-bounds check catches severely off-center HUD avatars (like Darui/ShindenSasuke regression)."""
        import tempfile
        import shutil
        import narsen_lint as L

        tmp = Path(tempfile.mkdtemp())
        try:
            bad = tmp / "Bad.png"
            im = Image.new("RGBA", (748, 206), (0, 0, 0, 0))
            ImageDraw.Draw(im).rectangle((5, 20, 95, 160), fill=(240, 200, 160, 255))  # mean_x = 50 (< 85)
            im.save(bad)
            err = L.Linter._head_portrait_bounds_error(bad)
            self.assertIsNotNone(err)

            good = tmp / "Good.png"
            im2 = Image.new("RGBA", (748, 206), (0, 0, 0, 0))
            ImageDraw.Draw(im2).rectangle((60, 10, 200, 160), fill=(240, 200, 160, 255))  # mean_x = 130, mean_y = 85
            im2.save(good)
            self.assertIsNone(L.Linter._head_portrait_bounds_error(good))
        finally:
            shutil.rmtree(tmp)


if __name__ == "__main__":
    unittest.main()
