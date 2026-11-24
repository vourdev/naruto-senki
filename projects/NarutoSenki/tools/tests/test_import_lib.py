"""import_lib converts foreign packages into self-contained, engine-safe units.

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

from PIL import Image

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import import_lib as I  # noqa: E402

LEGACY = """﻿  <?xml version="1.0" encoding="utf8"?>
<animation>
// modder comment
 <action value="Idle"><date><dateName type="attackType">Sai</dateName>
   <coldName type="coldDown">5</coldName></date>
   <frame><frameName>Sai_Idle_01.png</frameName>
   <eventName type="setCommand">setCounter</eventName>
   <eventName type="setCommand">addHP</eventName></frame></action>
 <action value="skill01"><date><dateName type="attackType">x</dateName></date>
   <frame><eventName type="setMon2">Snake</eventName><eventName type="">junk</eventName>
   <eventName type="setCommand">setInvicible</eventName></frame></action>
 <action value="skill02"><date></date></action>
</animation>"""


class XmlTest(unittest.TestCase):
    def setUp(self):
        self.root = I.parse_unit(LEGACY)
        self.notes = []
        I.clean_unit(self.root, "T", self.notes)

    def test_legacy_tags_become_engine_tags(self):
        self.assertEqual(self.root.tag, "unit")
        self.assertEqual([a.get("name") for a in self.root], ["Idle", "skill01", "skill02"])
        self.assertEqual(I.frames_of(self.root), ["Sai_Idle_01"])
        self.assertEqual(self.root[0].find("data")[1].get("type"), "cd")

    def test_cheats_typos_and_empty_events_are_cleaned(self):
        idle_cmds = [e.text for e in self.root[0].iter("e")]
        self.assertEqual(idle_cmds, [])
        s1 = [(e.get("type"), e.text) for e in self.root[1].iter("e")]
        self.assertEqual(s1, [("setMon", "Snake"), ("setCommand", "setInvincible")])

    def test_missing_frame_tag_is_added(self):
        self.assertIsNotNone(self.root[2].find("frame"))


class NamingTest(unittest.TestCase):
    def test_frames_move_into_the_new_namespace(self):
        imp = I.Importer.__new__(I.Importer)
        imp.stem_map = {"Kimimaro": "ObitoRikudou", "Jugo": "Obito"}
        u = I.UnitSpec(Path("x.xml"), "ObitoRikudou")
        self.assertEqual(imp.rename_frame(u, "Kimimaro_Idle_01"), "ObitoRikudou_Idle_01")
        self.assertEqual(imp.rename_frame(u, "Jugo_Skill05_01"), "Obito_Skill05_01")
        self.assertEqual(imp.rename_frame(u, "Shoryu_01"), "ObitoRikudou_Shoryu_01")

    def test_audio_names_are_ascii(self):
        self.assertEqual(I.safe_audio_name("Susano'o!.ogg"), "Susano_o.ogg")
        self.assertEqual(I.safe_audio_name("Dead=.wav"), "Dead.ogg")


class PackTest(unittest.TestCase):
    def test_maxrects_respects_the_texture_limit(self):
        frames = [I.FrameImg(f"f{i}", Image.new("RGBA", (700, 500), (255, 0, 0, 255)), 700, 500, 0, 0)
                  for i in range(20)]
        tmp = Path(tempfile.mkdtemp())
        try:
            out = I.pack(frames, tmp, "Hero")
            pngs = [p for p in out if p.suffix == ".png"]
            self.assertEqual([p.name for p in pngs][:2], ["Hero.png", "Hero_2.png"])
            for p in pngs:
                with Image.open(p) as im:
                    w, h = im.size
                self.assertLessEqual(max(w, h), I.MAX_DIM)
        finally:
            shutil.rmtree(tmp)


class TransactionTest(unittest.TestCase):
    def test_rollback_restores_and_removes(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            keep = tmp / "a.txt"
            keep.write_text("old")
            tx = I.Transaction(tmp, tmp / "_bk")
            tx.touch(keep)
            keep.write_text("new")
            created = tmp / "dir" / "b.txt"
            created.parent.mkdir()
            tx.touch(created)
            created.write_text("x")
            tx.rollback()
            self.assertEqual(keep.read_text(), "old")
            self.assertFalse(created.exists())
            self.assertFalse(created.parent.exists())
        finally:
            shutil.rmtree(tmp)


if __name__ == "__main__":
    unittest.main()
