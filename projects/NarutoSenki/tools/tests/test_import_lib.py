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

    def test_two_forms_with_same_xml_stem_keep_distinct_frame_prefixes(self):
        imp = I.Importer.__new__(I.Importer)
        imp.stem_map = {"Naruto": "NarutoBaryon"}  # last --unit overwrote shared stem
        u1 = I.UnitSpec(Path("Naruto Hokage/Naruto/Naruto.xml"), "NarutoHokage", stem="Naruto")
        u2 = I.UnitSpec(Path("Baryon/Naruto/Naruto.xml"), "NarutoBaryon", stem="Naruto")
        self.assertEqual(imp.rename_frame(u1, "Naruto_Idle_01"), "NarutoHokage_Idle_01")
        self.assertEqual(imp.rename_frame(u2, "Naruto_Idle_01"), "NarutoBaryon_Idle_01")

    def test_nested_entity_defs_and_leaf_naming(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            (tmp / "Waepon" / "Monster" / "Menma").mkdir(parents=True)
            sub_xml = tmp / "Waepon" / "Monster" / "Menma" / "MaS2.xml"
            sub_xml.write_text("<unit/>")
            imp = I.Importer.__new__(I.Importer)
            imp.src = tmp
            defs = imp._defs(("monster", "mon"))
            self.assertEqual(defs.get("Menma/MaS2"), sub_xml)
            self.assertEqual(defs.get("MaS2"), sub_xml)
        finally:
            shutil.rmtree(tmp)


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


def engine_rect(fd):
    """Where cocos2d-x 2.x draws a format-2 frame inside its sourceSize (x left, y up from the
    bottom): offsetPosition = offset + (sourceSize - rect)/2 (CCSprite::setDisplayFrame)."""
    import re
    n = lambda s: [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", s)]
    _, _, w, h = n(fd["frame"])
    sw, sh = n(fd["sourceSize"])
    ox, oy = n(fd["offset"])
    return ox + (sw - w) / 2, oy + (sh - h) / 2, w, h


class PivotTest(unittest.TestCase):
    """Mod packs keep the pivot in `offset` while sourceColorRect says {{0,0},{w,h}}; the engine
    only reads `offset`. A repack must draw every opaque pixel at the same place."""

    def test_offset_wins_over_source_color_rect(self):
        import plistlib
        tmp = Path(tempfile.mkdtemp())
        try:
            img = Image.new("RGBA", (40, 30), (0, 0, 0, 0))
            img.paste(Image.new("RGBA", (10, 6), (255, 0, 0, 255)), (5, 20))   # opaque block
            img.save(tmp / "src.png")
            src_fd = {"frame": "{{0,0},{40,30}}", "offset": "{43.5,-95}", "rotated": False,
                      "sourceColorRect": "{{0,0},{40,30}}", "sourceSize": "{40,30}"}
            with open(tmp / "src.plist", "wb") as f:
                plistlib.dump({"frames": {"A.png": src_fd},
                               "metadata": {"format": 2, "textureFileName": "src.png"}}, f)
            fr = I.read_sheet(tmp / "src.plist")["A"]
            out = I.pack([fr], tmp, "Out")
            with open(tmp / "Out.plist", "rb") as f:
                new_fd = plistlib.load(f)["frames"]["A"]
            # engine position of the opaque block (bottom-left, y up) before and after
            sx, sy, _, sh_ = engine_rect(src_fd)
            src_block = (sx + 5, sy + (30 - 26))          # block bottom = 30-(20+6) rows above rect bottom
            nx, ny, nw, nh = engine_rect(new_fd)
            m = I.FRAME_MARGIN                              # transparent border kept around the art
            self.assertEqual((nw, nh), (10 + 2 * m, 6 + 2 * m))  # trimmed to the block (+ margin)
            self.assertAlmostEqual(nx + m, src_block[0], delta=0.5)
            self.assertAlmostEqual(ny + m, src_block[1], delta=0.5)
        finally:
            shutil.rmtree(tmp)


class MarginTest(unittest.TestCase):
    def test_packed_art_never_touches_the_frame_edge(self):
        """CC_FIX_ARTIFACTS_BY_STRECHING_TEXEL shrinks the rect by half a texel: art on the edge
        is clipped in game (ObitoZetsu staff ring, 2026-11-27)."""
        import plistlib
        import numpy as np
        tmp = Path(tempfile.mkdtemp())
        try:
            art = Image.new("RGBA", (12, 9), (0, 0, 0, 255))
            out = I.pack([I.FrameImg("B", art, 20, 20, 4, 5)], tmp, "Out")
            with open(tmp / "Out.plist", "rb") as f:
                fd = plistlib.load(f)["frames"]["B"]
            x, y, w, h = (int(v) for v in fd["frame"].replace("{", "").replace("}", "").split(","))
            a = np.asarray(Image.open(tmp / "Out.png").convert("RGBA"))[y:y + h, x:x + w, 3]
            self.assertFalse(a[0].any() or a[-1].any() or a[:, 0].any() or a[:, -1].any())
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


class NestedEntityTest(unittest.TestCase):
    """A Mon spawned by an imported Projectile is part of the hero's closure (AGENTS §12 #3): it must
    be renamed into the hero namespace even when the game already has a Mon with the same name."""

    def test_mon_spawned_by_projectile_is_vendored_and_renamed(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            res, pkg = tmp / "res", tmp / "pkg"
            (res / "Unit" / "Mon").mkdir(parents=True)
            (res / "Unit" / "Projectile").mkdir(parents=True)
            # the game's own (unrelated) Jibaku
            (res / "Unit" / "Mon" / "Jibaku.xml").write_text(
                '<unit><action name="Idle"><frame><f>Jibaku_Move_01</f></frame></action></unit>')
            (pkg / "Bullet").mkdir(parents=True)
            (pkg / "Mon").mkdir(parents=True)
            (pkg / "Bullet" / "Prim.xml").write_text(
                '<unit><action name="Idle"><data><p type="attackType">Prim</p></data>'
                '<frame><f>Prim_01</f><e type="setMon">Jibaku</e></frame></action></unit>')
            (pkg / "Mon" / "Jibaku.xml").write_text(
                '<unit><action name="Idle"><data><p type="attackType">Jibaku</p></data>'
                '<frame><f>Dimension_Op_01</f></frame></action></unit>')
            (pkg / "Hero.xml").write_text("<unit/>")
            u = I.UnitSpec(pkg / "Hero.xml", "Obi")
            imp = I.Importer(pkg, [u], res=res)
            tx = I.Transaction(res, tmp / "_bk")
            new = imp._entity(tx, u, "Projectile", "Prim", imp.bullet_defs, lambda f, *_: f)
            self.assertEqual(new, "ObiPrim")
            prim = (res / "Unit" / "Projectile" / "ObiPrim.xml").read_text()
            self.assertIn(">ObiJibaku<", prim)
            mon = (res / "Unit" / "Mon" / "ObiJibaku.xml").read_text()
            self.assertIn("Dimension_Op_01", mon)
            # the game's Jibaku is untouched
            self.assertIn("Jibaku_Move_01", (res / "Unit" / "Mon" / "Jibaku.xml").read_text())
        finally:
            shutil.rmtree(tmp)


class EntityFolderNamesTest(unittest.TestCase):
    """Packs name their entity folders Mons/ (V5 Shisui) or Blt/ (V6 Ouga Yatsume). The package's own
    Mon must win over the game's unrelated Mon of the same name (Shisui KageBom eye flash vs
    Shikamaru's KageBom trap)."""

    def test_mons_and_blt_folders_are_package_entities(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            res, pkg = tmp / "res", tmp / "pkg"
            (res / "Unit" / "Mon").mkdir(parents=True)
            (res / "Unit" / "Mon" / "KageBom.xml").write_text(
                '<unit><action name="Idle"><frame><f>KageBom_Move_01</f></frame></action></unit>')
            (pkg / "Mons").mkdir(parents=True)
            (pkg / "Blt").mkdir(parents=True)
            (pkg / "Mons" / "KageBom.xml").write_text(
                '<unit><action name="Idle"><data><p type="attackType">Tiger</p></data>'
                '<frame><f>Sharinggan_Shisui_01</f></frame></action></unit>')
            (pkg / "Blt" / "PreDm.xml").write_text(
                '<unit><action name="Idle"><frame><f>Nol</f></frame></action></unit>')
            (pkg / "Hero.xml").write_text("<unit/>")
            u = I.UnitSpec(pkg / "Hero.xml", "Shisui")
            imp = I.Importer(pkg, [u], res=res)
            self.assertIn("KageBom", imp.mon_defs)
            self.assertIn("PreDm", imp.bullet_defs)
            tx = I.Transaction(res, tmp / "_bk")
            new = imp._entity(tx, u, "Mon", "KageBom", imp.mon_defs, lambda f, *_: f)
            self.assertEqual(new, "ShisuiKageBom")
            mon = (res / "Unit" / "Mon" / "ShisuiKageBom.xml").read_text()
            self.assertIn("Sharinggan_Shisui_01", mon)
            self.assertNotIn("KageBom_Move_01", mon)
        finally:
            shutil.rmtree(tmp)


class SlotGraftTest(unittest.TestCase):
    """--slot-map may graft slots the package does not have (keeps a hero's skill11/skill12)."""

    def test_graft_appends_missing_slots_in_order(self):
        import xml.etree.ElementTree as ET
        pkg = ET.fromstring('<unit><action name="Idle"/><action name="skill01"/></unit>')
        u = I.UnitSpec(Path("x.xml"), "Hero",
                       slot_map={"skill01": "@Hero:skill01", "skill11": "@Hero:skill11", "skill12": "@Hero:skill12"})
        imp = I.Importer.__new__(I.Importer)
        imp.notes, imp._graft_of = [], {}
        grafted = {("Hero", n): {"action": ET.fromstring(f'<action name="{n}"><p type="g">{n}</p></action>')}
                   for n in ("skill01", "skill11", "skill12")}
        out = imp._apply_slots(pkg, u, grafted)
        self.assertEqual([a.get("name") for a in out], ["Idle", "skill01", "skill11", "skill12"])
        self.assertEqual(out[3].find("p").text, "skill12")


class UnitFrameScopeTest(unittest.TestCase):
    """Two forms in one package reuse frame names (Naruto_Idle_01): each unit must take its own
    folder's frames, and --prefer-sheet picks between same-named frames inside one unit."""

    def _sheet(self, folder: Path, stem: str, w: int):
        folder.mkdir(parents=True, exist_ok=True)
        I.pack([I.FrameImg("Naruto_Idle_01", Image.new("RGBA", (w, 10), (255, 0, 0, 255)), w, 10, 0, 0)], folder, stem)

    def test_frames_resolve_per_unit_folder_and_preference(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            self._sheet(pkg / "Hokage" / "Naruto", "Naruto", 11)
            self._sheet(pkg / "Baryon" / "Naruto", "Naruto", 22)        # overlay effect, same name
            self._sheet(pkg / "Baryon" / "Skills", "Naruto_Skill", 33)  # the real body frame
            (pkg / "Hokage" / "Naruto" / "Naruto.xml").write_text("<unit/>")
            (pkg / "Baryon" / "Naruto" / "Naruto.xml").write_text("<unit/>")
            h = I.UnitSpec(pkg / "Hokage" / "Naruto" / "Naruto.xml", "NarutoHokage")
            b = I.UnitSpec(pkg / "Baryon" / "Naruto" / "Naruto.xml", "NarutoBaryon", prefer_sheet="Skills")
            imp = I.Importer(pkg, [h, b], res=tmp / "res")
            self.assertEqual(imp.unit_frames(h)["Naruto_Idle_01"].img.width, 11)
            self.assertEqual(imp.unit_frames(b)["Naruto_Idle_01"].img.width, 33)
        finally:
            shutil.rmtree(tmp)

    def test_pack_audio_finds_root_intro_and_unnested_dirs(self):
        import xml.etree.ElementTree as ET
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            (pkg / "Borushiki").mkdir(parents=True)
            (pkg / "CharBorushikiNMF").mkdir()
            (pkg / "Effect").mkdir()
            # Minimal valid Ogg Vorbis headers suffice for L.audio_kind == 'ogg' copy
            for p in (
                pkg / "Borushiki.ogg",
                pkg / "Borushiki_ougis.ogg",
                pkg / "CharBorushikiNMF" / "Skill01.ogg",
                pkg / "Effect" / "Boom.ogg",
            ):
                p.write_bytes(b"OggS\x00\x02" + b"\x00" * 64)
            (pkg / "Borushiki" / "Borushiki.xml").write_text("<unit/>")
            res = tmp / "res"
            (res / "Audio").mkdir(parents=True)
            (res / "Audio" / "list.xml").write_text("<file>\n</file>")
            u = I.UnitSpec(pkg / "Borushiki" / "Borushiki.xml", "Boruto")
            imp = I.Importer(pkg, [u], res=res)
            tx = I.Transaction(res, tmp / "bak")
            jobs, entries = {}, []
            xml = ET.fromstring(
                '<unit><action name="skill01"><frame>'
                '<e type="setSound">Audio/CharBorushikiNMF/Skill01.mp3</e>'
                '<e type="setSound">Audio/Effect/Boom.wav</e>'
                '</frame></action></unit>'
            )
            imp._fix_audio(tx, u, xml, jobs, entries)
            sounds = [e.text for e in xml.findall(".//e[@type='setSound']")]
            self.assertEqual(sounds, ["Audio/Boruto/Skill01.ogg", "Audio/Boruto/Boom.ogg"])
            self.assertTrue((res / "Audio" / "Boruto" / "Skill01.ogg").exists())
            self.assertTrue((res / "Audio" / "Boruto" / "Boom.ogg").exists())
        finally:
            shutil.rmtree(tmp)


class PackQuirksTest(unittest.TestCase):
    def test_misspelled_event_type_is_fixed(self):
        root = I.parse_unit('<unit><action name="skill02"><data/><frame>'
                            '<e type="setDekay">3</e></frame></action></unit>')
        notes = []
        I.clean_unit(root, "T", notes)
        self.assertEqual([e.get("type") for e in root.iter("e")], ["setDelay"])
        self.assertTrue(notes)

    def test_combined_intro_ougis_folder(self):
        self.assertTrue(I.media_group_dir("Intro + Ougis", "Intro"))
        self.assertTrue(I.media_group_dir("Intro + Ougis", "Ougis"))
        self.assertTrue(I.media_group_dir("Intro", "Intro"))
        self.assertFalse(I.media_group_dir("Kakashi", "Intro"))
        self.assertFalse(I.media_group_dir("Introduction", "Intro"))

    def test_sound_folder_counts_as_audio_root(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            (pkg / "Hero").mkdir(parents=True)
            (pkg / "Hero" / "Hero.xml").write_text("<unit/>")
            (pkg / "Sound" / "Pain").mkdir(parents=True)
            clip = pkg / "Sound" / "Pain" / "SFX_Skill01_01.ogg"
            clip.write_bytes(b"OggS" + b"\x00" * 64)
            imp = I.Importer(pkg, [I.UnitSpec(pkg / "Hero" / "Hero.xml", "Hero")], res=tmp / "res")
            self.assertEqual(imp._find_pack_audio("Audio/Pain/SFX_Skill01_01.ogg"), clip)
            self.assertEqual(imp._find_pack_audio("Audio/pain/sfx_skill01_01"), clip)
        finally:
            shutil.rmtree(tmp)

    def test_intro_ougi_clip_names_ignore_case(self):
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            (pkg / "Kisame").mkdir(parents=True)
            (pkg / "Kisame" / "Kisame.xml").write_text("<unit/>")
            media = pkg / "Audio" / "Intro & Ougis"
            media.mkdir(parents=True)
            for n in ("Kisame.ogg", "Kisame_Ougis.ogg"):
                (media / n).write_bytes(b"OggS" + b"\x00" * 64)
            imp = I.Importer(pkg, [I.UnitSpec(pkg / "Kisame" / "Kisame.xml", "Nagato")], res=tmp / "res")
            self.assertEqual(imp.media_clip("Intro", "Kisame.ogg"), media / "Kisame.ogg")
            self.assertEqual(imp.media_clip("Ougis", "Kisame_ougis.ogg"), media / "Kisame_Ougis.ogg")
            self.assertIsNone(imp.media_clip("Ougis", "Kiba_ougis.ogg"))
        finally:
            shutil.rmtree(tmp)

    def test_buff_effect_frames_are_vendored_under_engine_names(self):
        import xml.etree.ElementTree as ET
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            frames = [I.FrameImg(f"hsBuff_Effect_{i:02d}", Image.new("RGBA", (4, 4), (0, 0, 255, 255)), 4, 4, 0, 0)
                      for i in range(1, 13)]
            (pkg / "Hinata").mkdir(parents=True)
            I.pack(frames, pkg / "Hinata", "Hinata")
            (pkg / "Hinata" / "Hinata.xml").write_text("<unit/>")
            u = I.UnitSpec(pkg / "Hinata" / "Hinata.xml", "Hinata")
            imp = I.Importer(pkg, [u], res=tmp / "res")
            root = ET.fromstring('<unit><action name="skill01"><data><p type="attackType">hsBuff</p></data>'
                                 '<frame/></action></unit>')
            needed = {}
            imp._vendor_buff_frames(u, root, needed)
            self.assertEqual(sorted(needed), [f"hsBuff_Effect_{i:02d}" for i in range(1, 13)])
        finally:
            shutil.rmtree(tmp)

    def test_stock_sound_alias(self):
        import xml.etree.ElementTree as ET
        tmp = Path(tempfile.mkdtemp())
        try:
            pkg = tmp / "pkg"
            (pkg / "Hero").mkdir(parents=True)
            (pkg / "Hero" / "Hero.xml").write_text("<unit/>")
            res = tmp / "res"
            (res / "Audio" / "Effect").mkdir(parents=True)
            (res / "Audio" / "Effect" / "ougis.ogg").write_bytes(b"OggS" + b"\x00" * 64)
            u = I.UnitSpec(pkg / "Hero" / "Hero.xml", "Hero")
            imp = I.Importer(pkg, [u], res=res)
            xml = ET.fromstring('<unit><action name="skill05"><frame>'
                                '<e type="setSound">Audio/Effect/ougis_effect.ogg</e></frame></action></unit>')
            imp._fix_audio(I.Transaction(res, tmp / "bak"), u, xml, {}, [])
            self.assertEqual(xml.find(".//e").text, "Audio/Effect/ougis.ogg")
        finally:
            shutil.rmtree(tmp)
