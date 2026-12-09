import os
import plistlib
import re
import unittest
import xml.etree.ElementTree as ET

import numpy as np
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", ".."))
UNIT_DIR = os.path.join(ROOT, "projects", "NarutoSenki", "Resources", "Unit", "Ninja")


def _nums(s):
    return [float(x) for x in re.findall(r"-?[\d.]+", str(s))]


def load_hero_frames(hero):
    d = os.path.join(UNIT_DIR, hero)
    out = {}
    for fn in sorted(os.listdir(d)):
        if fn.endswith(".plist") and fn.startswith(hero):
            plist_path = os.path.join(d, fn)
            png_path = plist_path[:-6] + ".png"
            with open(plist_path, "rb") as f:
                pl = plistlib.load(f)
            tex = Image.open(png_path).convert("RGBA")
            for k, v in pl["frames"].items():
                x, y, w, h = [int(n) for n in _nums(v["frame"])]
                rot = bool(v.get("rotated", False))
                sw, sh = [int(n) for n in _nums(v["sourceSize"])]
                ox, oy = _nums(v.get("offset", "{0,0}"))
                cw, ch = (h, w) if rot else (w, h)
                if w > 0 and h > 0:
                    crop = tex.crop((x, y, x + cw, y + ch))
                    if rot:
                        crop = crop.rotate(90, expand=True)
                    alpha = np.array(crop.split()[3]) > 10
                    ys = alpha.nonzero()[0]
                    pad_bot = (h - 1 - int(ys.max())) if len(ys) else 0
                    opaque_bot_y = (sh - h) / 2.0 + oy + pad_bot
                else:
                    opaque_bot_y = 0.0
                scr = _nums(v["sourceColorRect"]) if "sourceColorRect" in v else [0, 0, w, h]
                out[k] = {
                    "w": w,
                    "h": h,
                    "sw": sw,
                    "sh": sh,
                    "ox": ox,
                    "oy": oy,
                    "opaque_bot_y": opaque_bot_y,
                    "scr": scr,
                    "plist": fn,
                }
    return out


def action_frames(hero, actions):
    root = ET.parse(os.path.join(UNIT_DIR, hero, f"{hero}.xml")).getroot()
    res = {}
    for act in root.findall("action"):
        an = act.get("name")
        if an in actions:
            res[an] = [f.text.strip() for f in act.findall("./frame/f") if f.text]
    return res


class FrameAlignmentTests(unittest.TestCase):
    def _assert_hero_skills_grounded(self, hero, max_bot_y=25.0, min_bot_y=-65.0):
        frames = load_hero_frames(hero)
        acts = action_frames(hero, {"nAttack", "skill01", "skill02", "skill03", "skill04", "skill05"})
        offenders = []
        for aname, flist in acts.items():
            for fn in flist:
                if "blank" in fn.lower() or fn not in frames:
                    continue
                info = frames[fn]
                by = info["opaque_bot_y"]
                if by > max_bot_y or by < min_bot_y:
                    offenders.append(f"{aname}/{fn}: opaque_bot_y={by:.1f} (off=({info['ox']},{info['oy']}), src={info['sw']}x{info['sh']})")
        self.assertEqual(offenders, [], f"{hero} has unaligned frames:\n" + "\n".join(offenders))

    def test_naruto_hokage_skill_vertical_alignment(self):
        self._assert_hero_skills_grounded("NarutoHokage", max_bot_y=25.0, min_bot_y=-65.0)

    def test_naruto_baryon_skill_vertical_alignment(self):
        self._assert_hero_skills_grounded("NarutoBaryon", max_bot_y=12.0, min_bot_y=-115.0)

    def test_temari_skill_vertical_alignment(self):
        self._assert_hero_skills_grounded("Temari", max_bot_y=25.0, min_bot_y=-95.0)

    def test_sasuke_rinnegan_skill03_alignment(self):
        frames = load_hero_frames("SasukeRinnegan")
        acts = action_frames("SasukeRinnegan", {"skill03"})
        offenders = [
            f"{fn}: {frames[fn]['opaque_bot_y']}"
            for fn in acts["skill03"]
            if fn in frames and not (-55.0 <= frames[fn]["opaque_bot_y"] <= 5.0)
        ]
        self.assertEqual(offenders, [])

    def test_konan_skills_alignment(self):
        frames = load_hero_frames("Konan")
        acts = action_frames("Konan", {"skill01", "skill03"})
        offenders = [
            f"{an}/{fn}: {frames[fn]['opaque_bot_y']}"
            for an, flist in acts.items()
            for fn in flist
            if fn in frames and not (-25.0 <= frames[fn]["opaque_bot_y"] <= 10.0)
        ]
        self.assertEqual(offenders, [])


if __name__ == "__main__":
    unittest.main()
