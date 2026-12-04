"""Background-removal regression tests for tools/make_hero_ui.py.

Each case pastes a real hero cut-out (known alpha = ground truth) onto a synthetic background,
runs strip_solid_background(), and checks two things:
  * residual background: background pixels that stay visible (alpha > 32)  -> must be ~0
  * hero loss: solid hero pixels (alpha > 200) that become see-through (alpha < 128) -> must be small

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import io
import sys
import unittest
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import make_hero_ui as ui  # noqa: E402

FIXTURES = TOOLS / "tests" / "fixtures" / "bg_removal"
HEROES = ["Select/Mei_half.png", "Record/Onoki_full.png", "Ougis/Ay_CutIn.png"]

MAX_RESIDUAL = 0.005   # <= 0.5% of background pixels may survive
MAX_HERO_LOSS = 0.02   # <= 2% of solid hero pixels may be eaten
MAX_SPILL = 0.01       # <= 1% of the visible edge pixels may carry the background's tint
MAX_SPILL_JPEG = 0.02  # JPEG stores colour at half resolution: a little more smear on the edge
MARGIN = 24


def load_hero(rel):
    return Image.open(FIXTURES / rel).convert("RGBA")


def checker(size, a, b, cell=8):
    w, h = size
    yy, xx = np.mgrid[0:h, 0:w]
    m = ((yy // cell + xx // cell) % 2).astype(bool)
    arr = np.where(m[..., None], np.array(a, np.uint8), np.array(b, np.uint8))
    return Image.fromarray(arr.astype(np.uint8), "RGB")


def gradient(size, top, bottom):
    w, h = size
    t = np.linspace(0.0, 1.0, h)[:, None, None]
    arr = (np.array(top) * (1 - t) + np.array(bottom) * t).repeat(w, axis=1)
    return Image.fromarray(arr.astype(np.uint8), "RGB")


def solid(size, color):
    return Image.new("RGB", size, color)


def compose(hero, bg):
    """Paste hero on bg (RGB). Returns (scene RGB, hero alpha on the full canvas)."""
    canvas_alpha = Image.new("L", bg.size, 0)
    canvas_alpha.paste(hero.getchannel("A"), (MARGIN, MARGIN))
    scene = bg.copy()
    scene.paste(hero, (MARGIN, MARGIN), hero)
    return scene, np.asarray(canvas_alpha)


def jpeg(img, quality=85):
    buf = io.BytesIO()
    img.save(buf, "JPEG", quality=quality)
    buf.seek(0)
    return Image.open(buf).convert("RGB")


def grow(mask, px):
    for _ in range(px):
        p = np.pad(mask, 1)
        mask = (mask | p[:-2, 1:-1] | p[2:, 1:-1] | p[1:-1, :-2] | p[1:-1, 2:]
                | p[:-2, :-2] | p[:-2, 2:] | p[2:, :-2] | p[2:, 2:])
    return mask


def score(out, truth_alpha, edge_px=0):
    """(residual, loss). edge_px ignores background pixels that touch the hero: JPEG chroma
    subsampling mixes hero colour into them, so they belong to the edge, not the background."""
    a = np.asarray(out.convert("RGBA"))[..., 3]
    bg = (truth_alpha == 0) & ~grow(truth_alpha > 0, edge_px)
    hero = truth_alpha > 200
    residual = float(np.mean(a[bg] > 32)) if bg.any() else 0.0
    loss = float(np.mean(a[hero] < 128)) if hero.any() else 0.0
    return residual, loss


def tinted(rgba, v):
    """Visible pixels whose colour, relative to grey, points the way of chroma direction v."""
    c = rgba[..., :3].astype(float)
    u = c - c.mean(axis=2, keepdims=True)
    along = (u @ v) / (np.linalg.norm(v) ** 2)
    cos = (u @ v) / (np.linalg.norm(u, axis=2) * np.linalg.norm(v) + 1e-6)
    return (rgba[..., 3] > 32) & (cos > 0.9) & (along > 0.25)


def spill_fraction(out, hero_canvas, v, edge_px=3):
    """Share of visible pixels along the hero edge that are tinted toward the background while
    the original hero pixel there is not (or is not hero at all)."""
    truth_a = hero_canvas[..., 3]
    zone = grow(truth_a == 0, edge_px) & (out[..., 3] > 32)
    spill = zone & tinted(out, v) & ~tinted(hero_canvas, v)
    return float(spill.sum()) / max(int(zone.sum()), 1)


class BackgroundRemovalTest(unittest.TestCase):
    def check(self, make_bg, post=None, heroes=HEROES):
        """Background gone and hero intact; for JPEG either that, or the tool must warn that
        hero and background colours are too close to separate (never a silent leftover)."""
        for rel in heroes:
            with self.subTest(hero=rel):
                hero = load_hero(rel)
                size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
                scene, truth = compose(hero, make_bg(size))
                if post:
                    scene = post(scene)
                out, report = ui.remove_background(scene.convert("RGBA"))
                residual, loss = score(out, truth, edge_px=1 if post else 0)
                if post and report.ambiguous:
                    continue
                self.assertLessEqual(residual, MAX_RESIDUAL, f"background left: {residual:.2%} ({report})")
                self.assertLessEqual(loss, MAX_HERO_LOSS, f"hero eaten: {loss:.2%} ({report})")

    def test_no_background_colour_spill_on_edges(self):
        """Edge pixels must not keep the background's tint (thin green line around a hero cut
        from a green screen). Same contract as check(): for JPEG either clean, or the tool warns
        (hero drawn in the background's colour, e.g. Mei's blue dress / green eyes). JPEG halves
        colour resolution, so its edge gets a slightly higher limit."""
        for colour in [(0, 177, 64), (255, 0, 255), (40, 90, 230)]:
            v = np.array(colour, float) - np.mean(colour)
            for post in (None, jpeg):
                for rel in HEROES:
                    with self.subTest(bg=colour, jpeg=bool(post), hero=rel):
                        hero = load_hero(rel)
                        size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
                        scene, _ = compose(hero, solid(size, colour))
                        hero_canvas = Image.new("RGBA", size, (0, 0, 0, 0))
                        hero_canvas.paste(hero, (MARGIN, MARGIN))
                        out, report = ui.remove_background((post(scene) if post else scene).convert("RGBA"))
                        if post and report.ambiguous:
                            continue
                        spill = spill_fraction(np.asarray(out), np.asarray(hero_canvas), v)
                        limit = MAX_SPILL_JPEG if post else MAX_SPILL
                        self.assertLessEqual(spill, limit, f"tinted edge pixels: {spill:.2%} ({report})")

    def test_lossless_backgrounds_are_never_ambiguous_for_contrasting_hero(self):
        """Ay has no colours near green: the warning must not fire for an easy case."""
        hero = load_hero("Ougis/Ay_CutIn.png")
        size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
        scene, _ = compose(hero, solid(size, (0, 177, 64)))
        _, report = ui.remove_background(jpeg(scene).convert("RGBA"))
        self.assertFalse(report.ambiguous, str(report))

    def test_close_colours_are_reported(self):
        """Onoki's dark trousers sit right next to a dark checkerboard: must be flagged."""
        hero = load_hero("Record/Onoki_full.png")
        size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
        scene, _ = compose(hero, checker(size, (43, 43, 43), (60, 60, 60)))
        _, report = ui.remove_background(jpeg(scene).convert("RGBA"))
        self.assertTrue(report.ambiguous, str(report))

    def test_white(self):
        self.check(lambda s: solid(s, (255, 255, 255)))

    def test_light_checkerboard(self):
        self.check(lambda s: checker(s, (255, 255, 255), (204, 204, 204)))

    def test_dark_checkerboard(self):
        self.check(lambda s: checker(s, (43, 43, 43), (60, 60, 60)))

    def test_solid_colour(self):
        self.check(lambda s: solid(s, (0, 177, 64)))  # green screen

    def test_gradient(self):
        self.check(lambda s: gradient(s, (120, 180, 240), (235, 245, 255)))

    def test_jpeg_white(self):
        self.check(lambda s: solid(s, (255, 255, 255)), post=jpeg)

    # sprites ripped from the internet are usually JPEGs: compression noise and ringing around
    # the hero must not survive as a halo
    def test_jpeg_light_checkerboard(self):
        self.check(lambda s: checker(s, (255, 255, 255), (204, 204, 204)), post=jpeg)

    def test_jpeg_dark_checkerboard(self):
        self.check(lambda s: checker(s, (43, 43, 43), (60, 60, 60)), post=jpeg)

    def test_jpeg_solid_colour(self):
        self.check(lambda s: solid(s, (0, 177, 64)), post=jpeg)

    def test_jpeg_gradient(self):
        self.check(lambda s: gradient(s, (120, 180, 240), (235, 245, 255)), post=jpeg)

    def test_black(self):
        self.check(lambda s: solid(s, (0, 0, 0)))

    def test_enclosed_pocket(self):
        """Background trapped inside a closed shape (e.g. between arm and body) must go too."""
        def bg_with_ring(size):
            img = solid(size, (255, 255, 255))
            return img
        for rel in HEROES[:1]:
            hero = load_hero(rel)
            size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
            scene, truth = compose(hero, bg_with_ring(size))
            # a closed dark ring drawn next to the hero, enclosing a 30x30 patch of background
            ring = ImageDraw.Draw(scene)
            box = (4, size[1] // 2 - 20, 44, size[1] // 2 + 20)
            ring.rectangle(box, outline=(40, 20, 20), width=5)
            truth = truth.copy()
            x0, y0, x1, y1 = box
            truth[y0:y1 + 1, x0:x1 + 1] = np.maximum(truth[y0:y1 + 1, x0:x1 + 1], 0)
            ring_mask = np.zeros_like(truth, dtype=bool)
            ring_mask[y0:y1 + 1, x0:x1 + 1] = True
            ring_mask[y0 + 5:y1 - 4, x0 + 5:x1 - 4] = False
            truth = np.where(ring_mask, 255, truth)
            out = ui.strip_solid_background(scene.convert("RGBA"))
            residual, loss = score(out, truth)
            self.assertLessEqual(residual, MAX_RESIDUAL, f"background left: {residual:.2%}")
            self.assertLessEqual(loss, MAX_HERO_LOSS, f"hero eaten: {loss:.2%}")

    def test_glowing_white_core_is_kept(self):
        """A white-hot core inside a bright glow (rasengan) is part of the hero, not a trapped
        background pocket: pockets are bounded by line art, glow cores by bright light."""
        hero = load_hero(HEROES[0])
        size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
        scene, truth = compose(hero, solid(size, (255, 255, 255)))
        cx, cy, r_core, r_out = size[0] // 2, size[1] // 2, 9, 22
        yy, xx = np.mgrid[0:size[1], 0:size[0]]
        d = np.hypot(xx - cx, yy - cy)
        t = np.clip((d - r_core) / (r_out - r_core), 0, 1)[..., None]
        glow = (np.array([255, 255, 255]) * (1 - t) + np.array([60, 150, 255]) * t).astype(np.uint8)
        disk = d <= r_out
        arr = np.asarray(scene).copy()
        arr[disk] = glow[disk]
        truth = np.where(disk, 255, truth)
        out = np.asarray(ui.strip_solid_background(Image.fromarray(arr).convert("RGBA")))
        core = d <= r_core
        self.assertGreater(float(np.mean(out[..., 3][core] > 200)), 0.98, "glow core was removed")

    def test_alpha_input_with_leftover_box(self):
        """Already-transparent PNG that still has a white box behind the hero."""
        for rel in HEROES:
            with self.subTest(hero=rel):
                hero = load_hero(rel)
                size = (hero.width + 2 * MARGIN, hero.height + 2 * MARGIN)
                box = Image.new("RGBA", size, (0, 0, 0, 0))
                ImageDraw.Draw(box).rectangle((MARGIN // 2, MARGIN // 2, size[0] - MARGIN // 2, size[1] - MARGIN // 2),
                                              fill=(255, 255, 255, 255))
                scene = box.copy()
                scene.alpha_composite(hero, (MARGIN, MARGIN))
                truth = np.zeros((size[1], size[0]), np.uint8)
                truth[MARGIN:MARGIN + hero.height, MARGIN:MARGIN + hero.width] = np.asarray(hero.getchannel("A"))
                out = ui.strip_solid_background(scene.convert("RGBA"))
                residual, loss = score(out, truth)
                self.assertLessEqual(residual, MAX_RESIDUAL, f"background left: {residual:.2%}")
                self.assertLessEqual(loss, MAX_HERO_LOSS, f"hero eaten: {loss:.2%}")

    def test_clean_cutout_untouched(self):
        """A PNG that is already a clean cut-out must come back pixel-identical, including
        busts cropped by the canvas so the hero touches three or four edges."""
        cropped = ["Record/Hashirama_full.png", "Record/SageHashirama_full.png", "Record/YugitoEdo_full.png",
                   "Select/MadaraSixPaths_half.png", "Select/Hashirama_half.png", "Ougis/MG_CutIn.png",
                   "Ougis/Hashirama_CutIn.png", "Ougis/SageHashirama_CutIn.png", "Select/SageHashirama_half.png"]
        for rel in HEROES + cropped:
            with self.subTest(hero=rel):
                hero = load_hero(rel)
                out = ui.strip_solid_background(hero)
                self.assertTrue(np.array_equal(np.asarray(out), np.asarray(hero)))


if __name__ == "__main__":
    unittest.main()
