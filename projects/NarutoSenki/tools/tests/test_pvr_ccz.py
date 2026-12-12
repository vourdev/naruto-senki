"""PNG -> .pvr.ccz shipping (tools/pvr_ccz.py + engine path mapping)."""

import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

TOOLS = Path(__file__).resolve().parents[1]
PROJECT = TOOLS.parent
ENGINE = PROJECT.parent.parent / "cocos2dx"
sys.path.insert(0, str(TOOLS))

import pvr_ccz  # noqa: E402


class PvrCczEncoderTest(unittest.TestCase):
    def _roundtrip(self, img: Image.Image) -> tuple[np.ndarray, bytes]:
        with tempfile.TemporaryDirectory() as td:
            src, dst = Path(td) / "a.png", Path(td) / "a.pvr.ccz"
            img.save(src)
            pvr_ccz.convert(src, dst)
            return np.asarray(pvr_ccz.decode(dst)), dst.read_bytes()

    def test_header_is_ccz_pvr3_rgba8888_premultiplied(self):
        img = Image.new("RGBA", (37, 19), (200, 100, 50, 128))  # NPOT on purpose
        _, raw = self._roundtrip(img)
        self.assertEqual(raw[:4], b"CCZ!")
        ctype, ver, _res, length = struct.unpack(">HHII", raw[4:16])
        self.assertEqual((ctype, ver), (0, 2))
        data = zlib.decompress(raw[16:])
        self.assertEqual(len(data), length)
        version, flags, fmt, _cs, _ct, h, w, depth, surf, faces, mips, meta = struct.unpack_from("<IIQIIIIIIIII", data)
        self.assertEqual(data[:4], b"PVR\x03")
        self.assertTrue(flags & 2, "premultiplied flag")
        self.assertEqual(fmt, 0x0808080861626772)
        self.assertEqual((w, h, depth, surf, faces, mips, meta), (37, 19, 1, 1, 1, 1, 0))
        self.assertEqual(len(data), 52 + 37 * 19 * 4)

    def test_pixels_match_engine_png_premultiply(self):
        rng = np.random.default_rng(7)
        px = rng.integers(0, 256, size=(23, 31, 4), dtype=np.uint8)
        out, _ = self._roundtrip(Image.fromarray(px, "RGBA"))
        a = px[..., 3:4].astype(np.uint32)
        want = ((px[..., :3].astype(np.uint32) * (a + 1)) >> 8).astype(np.uint8)
        np.testing.assert_array_equal(out[..., :3], want)
        np.testing.assert_array_equal(out[..., 3], px[..., 3])

    def test_opaque_rgb_png_unchanged(self):
        px = np.arange(12 * 8 * 3, dtype=np.uint32).reshape(12, 8, 3) % 256
        out, _ = self._roundtrip(Image.fromarray(px.astype(np.uint8), "RGB"))
        np.testing.assert_array_equal(out[..., :3], px.astype(np.uint8))
        self.assertTrue((out[..., 3] == 255).all())


class EnginePngToPvrMappingTest(unittest.TestCase):
    def test_full_path_maps_png_to_pvr_ccz(self):
        src = (ENGINE / "platform" / "CCFileUtils.cpp").read_text(encoding="utf-8")
        self.assertIn('".pvr.ccz"', src)
        self.assertRegex(src, r'ext == "\.png"')

    def test_android_is_file_exist_falls_back_to_pvr_ccz(self):
        src = (ENGINE / "platform" / "android" / "CCFileUtilsAndroid.cpp").read_text(encoding="utf-8")
        self.assertIn('".pvr.ccz"', src)

    def test_pvr3_premultiplied_flag_respected(self):
        src = (ENGINE / "textures" / "CCTexture2D.cpp").read_text(encoding="utf-8")
        self.assertIn("pvr->isForcePremultipliedAlpha() ? pvr->hasPremultipliedAlpha()", src)

    def test_sync_converts_pngs(self):
        src = (TOOLS / "narsen.py").read_text(encoding="utf-8")
        self.assertIn("pvr_ccz.convert_many", src)
        self.assertIn("NARSEN_KEEP_PNG", src)

    def test_gradle_does_not_copy_raw_resources(self):
        gradle = (PROJECT / "proj.android-studio" / "app" / "build.gradle").read_text(encoding="utf-8")
        self.assertNotIn("from '../../Resources'", gradle, "a Copy task would ship the PNGs again")
        self.assertIn("'../../tools/narsen.py', 'sync'", gradle)


if __name__ == "__main__":
    unittest.main()
