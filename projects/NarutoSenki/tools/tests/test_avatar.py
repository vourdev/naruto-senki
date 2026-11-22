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


if __name__ == "__main__":
    unittest.main()
