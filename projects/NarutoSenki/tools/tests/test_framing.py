"""Portrait framing must match the stock Naruto Senki assets.

Stock select cards (Naruto, Tobirama, Minato ...): the face fills the card width and the eyes sit
at ~40% of the height. Stock HUD avatars: the face is ~45px wide in a 100x88 canvas. Stock record
previews: close-up of head + upper body. Stock halves: the hero fills the canvas from the very top
(GameOver anchors the half at the bottom of the panel, empty rows on top push the face down).

The synthetic figure has long hair wider than the face, like Hashirama: detect_face_box() then
returns a box sized by the hair, so builders must size the portrait by the face itself.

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

SKIN = (240, 200, 160, 255)
EYE = (20, 20, 160, 255)
HAIR_W = 180


def figure(face_w=87, eye_y=300, cx=300, size=(600, 900)):
    """Long-haired full-body figure: hair wider than the face, eyes at eye_y.
    Returns (image, face_box) with face_box sized like detect_face_box() does for long hair:
    fsize = max(cheek_w * 1.15, est_head_w * 0.90)."""
    img = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rectangle((cx - HAIR_W // 2, eye_y - 70, cx + HAIR_W // 2, eye_y + 220), fill=(30, 25, 25, 255))
    d.rectangle((cx - 110, eye_y + 110, cx + 110, size[1] - 1), fill=(150, 40, 40, 255))  # body
    d.ellipse((cx - face_w // 2, eye_y - 60, cx + face_w // 2, eye_y + 80), fill=SKIN)       # face
    for ex in (cx - 20, cx + 20):
        d.rectangle((ex - 6, eye_y - 3, ex + 6, eye_y + 3), fill=EYE)
    fsize = max(face_w * 1.15, HAIR_W * 0.90)
    fcy = eye_y + fsize * 0.16
    box = (int(cx - fsize / 2), int(fcy - fsize / 2), int(cx + fsize / 2), int(fcy + fsize / 2))
    return img, box


def eye_row(arr):
    m = (arr[..., 2] > 120) & (arr[..., 0] < 80) & (arr[..., 3] > 200)
    ys = np.where(m.any(axis=1))[0]
    return float(ys.mean()) if len(ys) else None


def skin_mask(arr):
    return (arr[..., 0] > 200) & (arr[..., 1] > 160) & (arr[..., 1] < 230) & (arr[..., 3] > 200)


def skin_width(arr, y):
    return int(skin_mask(arr)[int(round(y))].sum())


class SelectCardFramingTest(unittest.TestCase):
    def test_face_fills_card_like_stock(self):
        img, box = figure()
        card = np.asarray(ui.build_select_card(img, box, None))
        h, w = card.shape[:2]
        y = eye_row(card)
        self.assertIsNotNone(y, "eyes not visible")
        self.assertTrue(0.32 * h <= y <= 0.47 * h, f"eyes at {y / h:.0%} of height, stock ~40%")
        # the gold frame leaves ~28 of the 35 columns; stock faces cover 23-25 of them
        inside = int((card[int(round(y + 3)), :, 3] > 0).sum())
        self.assertGreaterEqual(skin_width(card, y + 3), 0.80 * inside, "face narrower than the card")


class AvatarFramingTest(unittest.TestCase):
    def test_face_as_big_as_stock_avatars(self):
        img, box = figure()
        av = np.asarray(ui.build_avatar(img, box))
        widest = int(skin_mask(av).sum(axis=1).max())
        self.assertTrue(40 <= widest <= 56, f"face {widest}px wide, stock avatars ~45px")
        y = eye_row(av)
        self.assertIsNotNone(y, "eyes not visible")
        self.assertTrue(34 <= y <= 48, f"eyes at y={y:.0f}, stock ~40")


class RecordPreviewFramingTest(unittest.TestCase):
    def test_full_body_pose_becomes_upper_body_close_up(self):
        img, box = figure()
        prev = np.asarray(ui.build_record_preview(img, box))
        h, w = prev.shape[:2]
        self.assertEqual((w, h), ui.SPEC_SIZES["record"])
        y = eye_row(prev)
        self.assertIsNotNone(y, "eyes not visible")
        self.assertTrue(0.18 * h <= y <= 0.40 * h, f"eyes at {y / h:.0%} of height")
        face = skin_width(prev, y + 3)
        self.assertTrue(0.22 * w <= face <= 0.40 * w, f"face {face}px wide in {w}px, stock ~28%")
        self.assertGreater(float(np.mean(prev[-1, :, 3] > 0)), 0.3, "body should run off the bottom")

    def test_wide_hair_is_not_cut_by_the_frame(self):
        """The skill screen panel is wider than the preview: a hard vertical cut through hair
        that exists in the source shows as a straight line (SageHashirama)."""
        img = Image.new("RGBA", (900, 900), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        d.ellipse((250, 200, 650, 700), fill=(30, 25, 25, 255))                    # wide flowing hair
        d.rectangle((300, 420, 600, 899), fill=(150, 40, 40, 255))                   # body
        d.ellipse((407, 240, 493, 380), fill=SKIN)                                   # face
        for ex in (430, 470):
            d.rectangle((ex - 6, 297, ex + 6, 303), fill=EYE)
        # generate_hero_ui() passes trimmed cut-outs: the hair top is row 0
        x0, y0 = img.getbbox()[:2]
        img = ui.trim_alpha(img)
        box = (360 - x0, 254 - y0, 540 - x0, 434 - y0)
        prev = np.asarray(ui.build_record_preview(img, box))
        a = prev[..., 3]
        self.assertFalse((a[0] > 32).any(), "hair cut at the top")
        self.assertFalse((a[:, :2] > 32).any() or (a[:, -2:] > 32).any(), "hair cut at the sides")

    def test_source_cut_edges_fade_out(self):
        """Armour that the source itself cuts at the image edge must not end in a hard line."""
        img, box = figure()
        d = ImageDraw.Draw(img)
        d.rectangle((0, 440, 599, 899), fill=(150, 40, 40, 255))                     # shoulders to edges
        prev = np.asarray(ui.build_record_preview(img, box))
        a = prev[..., 3].astype(int)
        row = a[int(a.shape[0] * 0.9)]                       # through the shoulders
        cols = np.where(row > 0)[0]
        self.assertGreater(len(cols), 0, "shoulders not visible")
        # a hard cut jumps to full alpha within a pixel; a fade ramps up over several
        self.assertLess(row[cols[0] + 2], 160, "left edge is a hard cut")
        self.assertLess(row[cols[-1] - 2], 160, "right edge is a hard cut")


class HalfFramingTest(unittest.TestCase):
    def test_wide_upper_body_fills_canvas_from_the_top(self):
        # wide bust (arms/scroll out to the sides): fitting by width leaves empty rows on top
        img = Image.new("RGBA", (900, 700), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        d.rectangle((0, 300, 899, 699), fill=(150, 40, 40, 255))     # shoulders + scroll
        d.ellipse((380, 40, 520, 260), fill=SKIN)                     # head
        half = np.asarray(ui.build_half(img))
        self.assertEqual(half.shape[1::-1], ui.SPEC_SIZES["half"])
        rows = np.where((half[..., 3] > 32).any(axis=1))[0]
        self.assertLessEqual(int(rows.min()), 4, f"{rows.min()} empty rows above the hero")
        self.assertEqual(int(rows.max()), half.shape[0] - 1, "hero must reach the bottom edge")
        cols = np.where(skin_mask(half).any(axis=0))[0]
        self.assertLess(abs(cols.mean() - half.shape[1] / 2), 12, "head must stay centred")


if __name__ == "__main__":
    unittest.main()


class FaceWidthFromBoxTest(unittest.TestCase):
    """Half-skin faces (Obito under Zetsu control) would measure only the skin half; the option
    sizes the face from the box instead."""

    def test_box_width_is_used_when_skin_measurement_is_disabled(self):
        import numpy as np
        from PIL import Image
        img = Image.new("RGBA", (400, 400), (0, 0, 0, 0))
        arr = np.zeros((400, 400, 4), np.uint8)
        arr[100:300, 100:200] = (230, 180, 150, 255)   # skin on the left half only
        arr[100:300, 200:300] = (240, 240, 240, 255)   # white (Zetsu) right half
        img = Image.fromarray(arr, "RGBA")
        box = (100, 100, 300, 300)
        _, _, measured = ui._face_metrics(img, box)
        ui.FACE_WIDTH_FROM_BOX = True
        try:
            _, _, from_box = ui._face_metrics(img, box)
        finally:
            ui.FACE_WIDTH_FROM_BOX = False
        self.assertLess(measured, 120)
        self.assertAlmostEqual(from_box, 200 / 1.15, delta=0.5)
