"""Regression tests for Konan V8 animation frames, vertical alignment, and audio."""

from __future__ import annotations

import plistlib
import re
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

from PIL import Image

REPO_ROOT = Path(__file__).resolve().parents[2]
KONAN_DIR = REPO_ROOT / "Resources" / "Unit" / "Ninja" / "Konan"
KONAN_XML = KONAN_DIR / "Konan.xml"
KONAN_PLIST = KONAN_DIR / "Konan.plist"


def _vis_y_bounds(plist_path: Path) -> dict[str, tuple[float, float]]:
    with plist_path.open("rb") as fh:
        frames = plistlib.load(fh)["frames"]
    sheet = Image.open(plist_path.with_suffix(".png")).convert("RGBA")
    out: dict[str, tuple[float, float]] = {}
    for name, m in frames.items():
        rx, ry, rw, rh = [int(x) for x in re.findall(r"-?\d+", m["frame"])]
        ox, oy = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", m["offset"])]
        _, sh = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", m["sourceSize"])]
        if rw <= 0 or rh <= 0:
            continue
        rot = bool(m.get("rotated", False))
        crop = sheet.crop((rx, ry, rx + rh, ry + rw)).rotate(90, expand=True) if rot else sheet.crop((rx, ry, rx + rw, ry + rh))
        bb = crop.getbbox()
        if not bb:
            continue
        vis_bot = sh / 2.0 + oy - rh / 2.0 + (crop.height - bb[3])
        vis_top = sh / 2.0 + oy + rh / 2.0 - bb[1]
        out[name] = (vis_bot, vis_top)
    return out


class KonanKitTests(unittest.TestCase):
    def test_walk_has_multiple_distinct_frames_and_distinct_skills(self) -> None:
        root = ET.parse(KONAN_XML).getroot()
        by_name = {a.get("name"): [f.text for f in a.findall("./frame/f")] for a in root.findall("action")}
        self.assertGreaterEqual(len(set(by_name["Walk"])), 3, "Walk must not freeze on 1 frame")
        self.assertNotEqual(by_name["skill02"], by_name["skill05"], "skill02 and skill05 must not duplicate the same frames")

    def test_character_frames_have_no_vertical_jitter_jumps(self) -> None:
        bounds = _vis_y_bounds(KONAN_PLIST)
        root = ET.parse(KONAN_XML).getroot()
        for act_name in ("Idle", "Walk", "Hurt", "nAttack", "skill01", "skill02", "skill03", "skill04", "skill05"):
            act = root.find(f"./action[@name='{act_name}']")
            fs = [f.text for f in act.findall("./frame/f") if f.text in bounds]
            bots = [bounds[f][0] for f in fs]
            self.assertLessEqual(
                max(bots) - min(bots),
                26.0,
                f"{act_name} vertical bottom jumps wildly: {list(zip(fs, bots))}",
            )


if __name__ == "__main__":
    unittest.main()
