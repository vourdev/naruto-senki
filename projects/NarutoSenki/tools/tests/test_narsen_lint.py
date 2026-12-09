"""narsen_lint catches the data problems that show up on device as crashes,
blinking, invisible units or silent skills.

Run:  python3 -m unittest discover -s tools/tests -v      (from projects/NarutoSenki)
"""
import plistlib
import re
import shutil
import struct
import sys
import tempfile
import unittest
import zlib
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
import narsen_lint as L  # noqa: E402


def png_bytes(w, h, alpha=0):
    px = struct.pack("BBBB", 255, 255, 255, alpha)
    raw = b"".join(b"\x00" + px * w for _ in range(h))

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


def write_sheet(path: Path, frames: dict, size=(64, 64), fmt=2, alpha=0):
    path.parent.mkdir(parents=True, exist_ok=True)
    png = path.with_suffix(".png")
    png.write_bytes(png_bytes(*size, alpha=alpha))
    data = {"frames": {}, "metadata": {"format": fmt, "textureFileName": png.name,
                                      "realTextureFileName": png.name, "size": f"{{{size[0]},{size[1]}}}"}}
    for name, val in frames.items():
        if len(val) == 4:
            rect, off, src = val, "{0,0}", f"{{{val[2]},{val[3]}}}"
        else:
            rect, off, src = val[:4], val[4], val[5]
        if fmt == 3:
            data["frames"][name] = {"textureRect": f"{{{{{rect[0]},{rect[1]}}},{{{rect[2]},{rect[3]}}}}}",
                                    "textureRotated": False, "spriteOffset": off,
                                    "spriteSourceSize": src}
        else:
            data["frames"][name] = {"frame": f"{{{{{rect[0]},{rect[1]}}},{{{rect[2]},{rect[3]}}}}}",
                                    "offset": off, "rotated": False,
                                    "sourceColorRect": f"{{{{0,0}},{{{rect[2]},{rect[3]}}}}}",
                                    "sourceSize": src}
    with open(path, "wb") as f:
        plistlib.dump(data, f)


def action(name, frames, events="", data=None):
    data = data or [("attackType", "x"), ("attackValue", "100"), ("attackRangeX", "10"),
                    ("attackRangeY", "10"), ("cd", "5")]
    d = "".join(f'<p type="{k}">{v}</p>' for k, v in data)
    f = "".join(f"<f>{x}</f>" for x in frames)
    return f'<action name="{name}"><data>{d}</data><frame>{f}{events}</frame></action>'


def hero_xml(hero, n_actions=13, extra=None):
    acts = []
    for i, name in enumerate(L.HERO_ACTION_NAMES[:n_actions]):
        acts.append(action(name, [f"{hero}_{name}_01"], (extra or {}).get(name, "")))
    return '<?xml version="1.0" encoding="utf-8"?><unit>' + "".join(acts) + "</unit>"


class LintFixture(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.res = self.tmp / "Resources"
        (self.res / "Unit" / "Mon").mkdir(parents=True)
        (self.res / "Unit" / "Projectile").mkdir(parents=True)
        (self.res / "Audio" / "Effect").mkdir(parents=True)
        (self.res / "Audio" / "list.xml").write_text("<list></list>")
        L._plist_cached.cache_clear()
        L.global_frame_owners.cache_clear()

    def tearDown(self):
        shutil.rmtree(self.tmp)

    def make_hero(self, hero, n_actions=13, extra=None, frames=None, sheet_name=None):
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        (d / f"{hero}.xml").write_text(hero_xml(hero, n_actions, extra))
        names = frames if frames is not None else [f"{hero}_{n}_01" for n in L.HERO_ACTION_NAMES]
        write_sheet(d / f"{sheet_name or hero}.plist", {n: (0, 0, 4, 4) for n in names})

    def lint(self, hero):
        rep = L.Report()
        L.Linter(self.res, check_registry=False)._lint_hero(hero, rep)
        return {i.code for i in rep.issues if i.severity == "error"}, rep


class XmlLayoutTest(LintFixture):
    def test_clean_hero_has_no_errors(self):
        self.make_hero("Good")
        errors, rep = self.lint("Good")
        self.assertEqual(errors, set(), [i.fmt() for i in rep.issues])

    def test_too_few_actions_is_a_force_close(self):
        self.make_hero("Short", n_actions=12)
        self.assertIn("action-count", self.lint("Short")[0])

    def test_event_without_attribute_is_a_null_deref(self):
        self.make_hero("NoAttr", extra={"skill01": "<e>Audio/x.ogg</e>"})
        self.assertIn("xml-attr", self.lint("NoAttr")[0])

    def test_missing_xml(self):
        self.assertIn("xml-missing", self.lint("Ghost")[0])


class FrameTest(LintFixture):
    def test_missing_skill_frames_blink(self):
        frames = [f"Blink_{n}_01" for n in L.HERO_ACTION_NAMES if n != "skill03"]
        self.make_hero("Blink", frames=frames)
        errors, _ = self.lint("Blink")
        self.assertIn("frame-missing", errors)
        self.assertIn("action-empty", errors)

    def test_sheet_with_off_pattern_name_is_never_loaded(self):
        # Frames exist, but in Off_Skill1.plist which LoadLayer never loads.
        self.make_hero("Off", frames=["Off_Idle_01"])
        d = self.res / "Unit" / "Ninja" / "Off"
        write_sheet(d / "Off_Skill1.plist", {f"Off_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES[1:]})
        errors, rep = self.lint("Off")
        self.assertIn("action-empty", errors)
        self.assertIn("sheet-unloaded", {i.code for i in rep.issues})

    def test_shard_gap_stops_loader(self):
        self.make_hero("Gap", frames=["Gap_Idle_01"])
        d = self.res / "Unit" / "Ninja" / "Gap"
        write_sheet(d / "Gap_3.plist", {f"Gap_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES[1:]})
        self.assertIn("action-empty", self.lint("Gap")[0])

    def test_oversized_texture(self):
        self.make_hero("Huge")
        d = self.res / "Unit" / "Ninja" / "Huge"
        write_sheet(d / "Huge.plist", {f"Huge_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES}, size=(2049, 8))
        self.assertIn("texture-size", self.lint("Huge")[0])

    def test_format3_without_anchor(self):
        self.make_hero("Fmt3")
        d = self.res / "Unit" / "Ninja" / "Fmt3"
        write_sheet(d / "Fmt3.plist", {f"Fmt3_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES}, fmt=3)
        self.assertIn("plist-format", self.lint("Fmt3")[0])

    def test_frame_outside_png(self):
        self.make_hero("Edge")
        d = self.res / "Unit" / "Ninja" / "Edge"
        frames = {f"Edge_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES}
        frames["Edge_Idle_01"] = (60, 60, 10, 10)
        write_sheet(d / "Edge.plist", frames)
        self.assertIn("frame-bounds", self.lint("Edge")[0])

    def test_co_resident_frame_collision_is_caught(self):
        from unittest import mock
        self.make_hero("Base", frames=[f"Base_{n}_01" for n in L.HERO_ACTION_NAMES] + ["Shared_Idle_01"])
        self.make_hero("Form", frames=[f"Form_{n}_01" for n in L.HERO_ACTION_NAMES] + ["Shared_Idle_01"])
        with mock.patch.dict(L.PRELOAD_EXTRAS, {"Base": [("char", "Form")]}):
            self.assertIn("frame-collision", self.lint("Base")[0])
            self.assertIn("frame-collision", self.lint("Form")[0])


class EntityTest(LintFixture):
    def test_missing_mon_xml(self):
        self.make_hero("Summoner", extra={"skill01": '<e type="setMon">NoSuchMon</e>'})
        self.assertIn("mon-missing", self.lint("Summoner")[0])

    def test_mon_frames_must_be_loaded_with_the_hero(self):
        mon = ['<action name="%s"><data></data><frame><f>Pet_Walk_01</f></frame></action>' % n
               for n in L.HERO_ACTION_NAMES[:8]]
        (self.res / "Unit" / "Mon" / "Pet.xml").write_text("<unit>" + "".join(mon) + "</unit>")
        self.make_hero("Owner", extra={"skill01": '<e type="setMon">Pet</e>'})
        self.assertIn("mon-frame-missing", self.lint("Owner")[0])

    def test_negative_attack_value_is_rejected(self):
        data = [("attackType", "aAttack"), ("attackValue", "-660"), ("attackRangeX", "10"),
                ("attackRangeY", "10"), ("cd", "0")]
        mon = [action(n, ["Neg_Idle_01"], data=data) for n in L.HERO_ACTION_NAMES[:8]]
        (self.res / "Unit" / "Mon" / "NegMon.xml").write_text("<unit>" + "".join(mon) + "</unit>")
        self.make_hero("Neg", extra={"skill01": '<e type="setMon">NegMon</e>'})
        self.assertIn("stat-negative", self.lint("Neg")[0])

    def test_effect_mon_without_detonation_never_ends(self):
        mon = ['<action name="%s"><data>%s</data><frame><f>Owner2_Idle_01</f></frame></action>'
               % (n, '<p type="behaviour">Effect</p>' if n == "Idle" else "") for n in L.HERO_ACTION_NAMES[:8]]
        (self.res / "Unit" / "Mon" / "Gate.xml").write_text("<unit>" + "".join(mon) + "</unit>")
        self.make_hero("Owner2", extra={"skill01": '<e type="setMon">Gate</e>'})
        _, rep = self.lint("Owner2")
        self.assertIn("mon-no-end", {i.code for i in rep.issues})


class SummonClosureTest(LintFixture):
    """Kuchiyose units a hero spawns (setSpawn / setClone) are linted with the hero."""

    def make_summon(self, unit, sound):
        d = self.res / "Unit" / "Kuchiyose" / unit
        d.mkdir(parents=True, exist_ok=True)
        acts = [action(n, [f"{unit}_{n}_01"], f'<e type="setSound">{sound}</e>' if n == "nAttack" else "")
                for n in L.HERO_ACTION_NAMES]
        (d / f"{unit}.xml").write_text("<unit>" + "".join(acts) + "</unit>")
        write_sheet(d / f"{unit}.plist", {f"{unit}_{n}_01": (0, 0, 4, 4) for n in L.HERO_ACTION_NAMES})
        (self.res / "Audio" / "Effect" / "break.ogg").write_bytes(b"OggS" + b"\0" * 20)

    def test_setspawn_summon_sound_case_is_reported_on_the_caster(self):
        from unittest import mock
        self.make_summon("Toad", "Audio/Effect/Break.ogg")
        self.make_hero("Caller", extra={"skill05": '<e type="setSpawn">Toad,2</e>'})
        with mock.patch.dict(L.PRELOAD_EXTRAS, {"Caller": [("plist", "Unit/Kuchiyose/Toad/Toad.plist")]}):
            errors, rep = self.lint("Caller")
        self.assertIn("sound-case", errors)
        self.assertTrue(any("summon Toad" in i.message for i in rep.issues), [i.fmt() for i in rep.issues])

    def test_setclone_summon_from_preload_is_linted(self):
        from unittest import mock
        self.make_summon("Frog", "Audio/Effect/Break.ogg")
        self.make_hero("Cloner", extra={"skill01": '<e type="setClone">8</e>'})
        with mock.patch.dict(L.PRELOAD_EXTRAS, {"Cloner": [("plist", "Unit/Kuchiyose/Frog/Frog.plist")]}):
            self.assertIn("sound-case", self.lint("Cloner")[0])

    def test_clean_summon_adds_nothing(self):
        from unittest import mock
        self.make_summon("Slugling", "Audio/Effect/break.ogg")
        self.make_hero("Healer", extra={"skill01": '<e type="setSpawn">Slugling,0</e>'})
        with mock.patch.dict(L.PRELOAD_EXTRAS, {"Healer": [("plist", "Unit/Kuchiyose/Slugling/Slugling.plist")]}):
            errors, rep = self.lint("Healer")
        self.assertEqual(errors, set(), [i.fmt() for i in rep.issues])


class AudioTest(LintFixture):
    def test_case_mismatch_is_silent_on_android(self):
        (self.res / "Audio" / "Effect" / "slash1.ogg").write_bytes(b"OggS" + b"\0" * 20)
        self.make_hero("Loud", extra={"skill01": '<e type="setSound">Audio/Effect/Slash1.ogg</e>'})
        self.assertIn("sound-case", self.lint("Loud")[0])

    def test_fake_ogg_is_flagged(self):
        (self.res / "Audio" / "Effect" / "fake.ogg").write_bytes(b"ID3" + b"\0" * 20)
        self.make_hero("Fake", extra={"skill01": '<e type="setSound">Audio/Effect/fake.ogg</e>'})
        _, rep = self.lint("Fake")
        self.assertIn("sound-format", {i.code for i in rep.issues})

    def test_random_sound_reuses_folder(self):
        act = L.Action(0, "Idle", [], [], [("setRandomSound", "Audio/A/x.ogg,y.ogg")], True)
        self.assertEqual(L.sound_refs(act), ["Audio/A/x.ogg", "Audio/A/y.ogg"])


class AllowlistTest(unittest.TestCase):
    def test_match_filters_by_message(self):
        allow = [{"hero": "Kidomaru", "code": "frame-bounds", "match": "Skill04_013"}]
        self.assertTrue(L.is_allowed(L.Issue("Kidomaru", "frame-bounds", "error", "x Skill04_013"), allow))
        self.assertFalse(L.is_allowed(L.Issue("Kidomaru", "frame-bounds", "error", "other"), allow))


class PivotTest(LintFixture):
    def test_walk_vertical_drift_is_flagged(self):
        self.make_hero("Walker")
        d = self.res / "Unit" / "Ninja" / "Walker"
        frames = {f"Walker_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}
        frames["Walker_Walk_01"] = (0, 0, 8, 8, "{0,20}", "{8,8}")
        write_sheet(d / "Walker.plist", frames, alpha=255)
        _, rep = self.lint("Walker")
        msgs = [i.message for i in rep.issues if i.code == "pivot-drift"]
        self.assertTrue(any("'Walk'" in m for m in msgs), msgs)

    def test_skill_frame_below_feet_is_not_flagged(self):
        # ground splashes / smoke legitimately reach below the feet; "fixing" them by raising the
        # frame lifted NarutoRikudou's body mid-skill. Placement must stay as in the source package.
        hero = "NarutoRikudou"
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        acts = [action(n, [f"{hero}_{n}_01"] if n != "skill01" else [f"{hero}_skill01_01", f"{hero}_skill01_02"])
                for n in L.HERO_ACTION_NAMES]
        (d / f"{hero}.xml").write_text('<?xml version="1.0" encoding="utf-8"?><unit>' + "".join(acts) + "</unit>")
        frames = {f"{hero}_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}
        frames[f"{hero}_skill01_02"] = (0, 0, 8, 8, "{0,-80}", "{8,8}")
        write_sheet(d / f"{hero}.plist", frames, alpha=255)
        _, rep = self.lint(hero)
        msgs = [i.message for i in rep.issues if i.code == "pivot-drift"]
        self.assertFalse(any("skill01_02" in m for m in msgs), msgs)

    def test_cinematic_backdrop_frame_is_not_flagged_as_a_jump(self):
        # PainRoninSamurai skill05 opens on a 515x370 arena panel drawn around the caster (the
        # hero body is inside the art at a different pivot). Panels an order of magnitude larger
        # than the Idle frame are backdrops, not the hero leaving the ground.
        hero = "NarutoRikudou"
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        acts = [action(n, [f"{hero}_{n}_01", f"{hero}_{n}_02"] if n == "skill01" else [f"{hero}_{n}_01"])
                for n in L.HERO_ACTION_NAMES]
        (d / f"{hero}.xml").write_text('<?xml version="1.0" encoding="utf-8"?><unit>' + "".join(acts) + "</unit>")
        frames = {f"{hero}_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}
        frames[f"{hero}_skill01_02"] = (0, 0, 8, 8, "{0,0}", "{8,8}")
        frames[f"{hero}_skill01_01"] = (0, 0, 8, 8, "{0,-80}", "{200,200}")
        write_sheet(d / f"{hero}.plist", frames, alpha=255)
        _, rep = self.lint(hero)
        msgs = [i.message for i in rep.issues if i.code == "pivot-drift"]
        self.assertFalse(any("skill01_01" in m for m in msgs), msgs)

    def test_ougi2_without_setougis_is_flagged(self):
        hero = "NarutoRikudou"
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        acts = [action(n, [f"{hero}_{n}_01"]) for n in L.HERO_ACTION_NAMES]
        (d / f"{hero}.xml").write_text('<?xml version="1.0" encoding="utf-8"?><unit>' + "".join(acts) + "</unit>")
        write_sheet(d / f"{hero}.plist", {f"{hero}_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}, alpha=255)
        _, rep = self.lint(hero)
        self.assertIn("ougi-cutin", [i.code for i in rep.issues])

    def test_fast_walk_is_flagged(self):
        hero = "NarutoKuramaLink"
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        (d / f"{hero}.xml").write_text(hero_xml(hero, extra={"Walk": '<e type="setDelay">-5</e>'}))
        write_sheet(d / f"{hero}.plist", {f"{hero}_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}, alpha=255)
        _, rep = self.lint(hero)
        self.assertIn("walk-speed", [i.code for i in rep.issues])

    def test_negative_unit_height_is_flagged(self):
        hero = "ObitoZetsu"
        d = self.res / "Unit" / "Ninja" / hero
        d.mkdir(parents=True, exist_ok=True)
        acts = [action(n, [f"{hero}_{n}_01"], data=[("attackType", hero), ("attackValue", "6000"), ("attackRangeX", "51"),
                                                    ("attackRangeY", "-10"), ("cd", "224")] if n == "Idle" else None)
                for n in L.HERO_ACTION_NAMES]
        (d / f"{hero}.xml").write_text('<?xml version="1.0" encoding="utf-8"?><unit>' + "".join(acts) + "</unit>")
        write_sheet(d / f"{hero}.plist", {f"{hero}_{n}_01": (0, 0, 8, 8, "{0,0}", "{8,8}") for n in L.HERO_ACTION_NAMES}, alpha=255)
        _, rep = self.lint(hero)
        self.assertTrue(any(i.code == "stat-sanity" and "height" in i.message for i in rep.issues),
                        [i.message for i in rep.issues])


class LoaderMirrorTest(unittest.TestCase):
    """PRELOAD_EXTRAS must stay in sync with LoadLayer::perloadCharIMG."""

    def test_every_loadlayer_branch_is_mirrored(self):
        src = (L.CLASSES_DIR / "LoadLayer.cpp").read_text()
        body = src[src.index("void LoadLayer::perloadCharIMG"):src.index("void LoadLayer::unloadCharIMG")]
        names = set(re.findall(r"name == HeroEnum::(\w+)", body))
        self.assertTrue(names)
        self.assertEqual(sorted(names - set(L.PRELOAD_EXTRAS)), [],
                         "LoadLayer has preload branches missing from narsen_lint.PRELOAD_EXTRAS")


class RepoTest(unittest.TestCase):
    """The shipped Resources pass the gate used by `narsen build`."""

    def test_repo_has_no_errors(self):
        import io
        from contextlib import redirect_stdout
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = L.run(None, quiet_warnings=True)
        self.assertEqual(rc, 0, buf.getvalue()[-3000:])

    def test_naruto_three_form_chain_has_no_pivot_warnings(self):
        linter = L.Linter(L.RESOURCES_DIR, check_registry=True)
        for hero in ("NarutoKuramaLink", "FinalNaruto", "NarutoRikudou"):
            rep = L.Report()
            linter._lint_hero(hero, rep)
            self.assertEqual([i.fmt() for i in rep.issues], [], f"{hero} has lint issues")


if __name__ == "__main__":
    unittest.main()


class OnlineHookTest(unittest.TestCase):
    """Online Battle code stays in Classes/Online + lua/online; only listed offline files may call it."""

    def _tree(self, files):
        root = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, root)
        for rel, text in files.items():
            p = root / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text)
        return root

    def test_online_hook_rejects_unlisted_file(self):
        root = self._tree({
            "Classes/CharacterBase.cpp": "void f() { if (online::active()) {} }\n",
            "lua/ui/SelectLayer.lua": "local ev = online.poll()\n",
            "Classes/GearLayer.cpp": '#include "Online/OnlineService.h"\n',
        })
        hits = {rel for rel, _ in L.online_hook_violations(root)}
        self.assertEqual(hits, {"Classes/CharacterBase.cpp", "lua/ui/SelectLayer.lua", "Classes/GearLayer.cpp"})

    def test_online_hook_allows_listed_files(self):
        root = self._tree({
            "Classes/StartMenu.cpp": 'lua_call_func("enterOnlineMenu"); // online::\n',
            "Classes/AppDelegate.cpp": "online::registerLuaBindings(L);\n",
            "lua/ui/init.lua": "require 'online.OnlineMenu'\n",
            "Classes/Online/OnlineService.cpp": "online::log(\"x\");\n",
            "lua/online/RoomLayer.lua": "online.poll()\n",
            "Classes/CharacterBase.cpp": "// offline code mentioning onlineMode is fine\nint onlineMode = 0;\n",
        })
        self.assertEqual(L.online_hook_violations(root), [])

    def test_repo_has_no_online_hook_violations(self):
        self.assertEqual(L.online_hook_violations(L.PROJECT_ROOT), [])


class StanceKitTests(unittest.TestCase):
    """Phase 0 of docs/plans/2026-12-06-com-ai-upgrade.md: buff stances must apply and be timed."""

    def test_change_action_is_found_through_class_inheritance(self):
        self.assertTrue(L.class_has_override("ImmortalSasuke", "changeAction"))  # : Sasuke
        self.assertTrue(L.class_has_override("Sasori", "changeAction"))          # : Kankuro
        self.assertTrue(L.class_has_override("Hashirama", "changeAction"))       # : StanceShinobi
        self.assertFalse(L.class_has_override("GenericShinobi", "noSuchHook"))

    def test_known_stance_kits_are_fixed(self):
        issues = L.Report()
        L.Linter(L.RESOURCES_DIR).lint_stance_kits(issues)
        bad = {(i.hero, i.code) for i in issues.issues}
        for hero in ("Hashirama", "PainRoninSamurai", "Rasa", "Pakura", "RoshiEdo", "Mifune", "Utakata"):
            self.assertNotIn((hero, "stance-no-change"), bad, hero)
            self.assertNotIn((hero, "stance-duration"), bad, hero)


class BrandingTest(unittest.TestCase):
    def test_android_package_and_jni_are_kenshin_and_app_name_is_nswos(self):
        android = L.PROJECT_ROOT / "proj.android-studio" / "app"
        self.assertIn('applicationId "com.kenshin.narutosenki"', (android / "build.gradle").read_text())
        self.assertIn('package="com.kenshin.narutosenki"', (android / "AndroidManifest.xml").read_text())
        java_new = android / "src" / "com" / "kenshin" / "narutosenki" / "NarutoSenki.java"
        java_old = android / "src" / "com" / "blacksoul" / "narutosenki" / "NarutoSenki.java"
        self.assertTrue(java_new.exists(), "NarutoSenki.java must live under com/kenshin/narutosenki")
        self.assertFalse(java_old.exists(), "legacy com/blacksoul/narutosenki directory must be removed")
        self.assertIn("package com.kenshin.narutosenki;", java_new.read_text())
        jni = (L.PROJECT_ROOT / "Classes" / "Online" / "OnlineService.cpp").read_text()
        self.assertIn("com/kenshin/narutosenki/NarutoSenki", jni)
        self.assertNotIn("com/blacksoul/narutosenki", jni)
        self.assertIn('com.kenshin.narutosenki', (L.PROJECT_ROOT / "tools" / "narsen.py").read_text())
        self.assertIn('com.kenshin.narutosenki', (L.PROJECT_ROOT / "tools" / "quick_training.sh").read_text())
        for rel in ("res/values/strings.xml", "res/values-en/strings.xml"):
            self.assertIn('<string name="app_name">NSWOS REBORN</string>', (android / rel).read_text())

    def test_no_blacksoul_wording_left_in_runtime_sources(self):
        hits = []
        for sub in ("Classes", "lua"):
            for p in (L.PROJECT_ROOT / sub).rglob("*"):
                if p.is_file() and "blacksoul" in p.read_text(errors="ignore").lower():
                    hits.append(str(p.relative_to(L.PROJECT_ROOT)))
        self.assertEqual(hits, [])


class SpectatorAndScoreboardTest(unittest.TestCase):
    def test_spectator_and_scoreboard_contracts_present(self):
        gl_h = (L.PROJECT_ROOT / "Classes" / "GameLayer.h").read_text()
        gl_cpp = (L.PROJECT_ROOT / "Classes" / "GameLayer.cpp").read_text()
        hud_h = (L.PROJECT_ROOT / "Classes" / "HudLayer.h").read_text()
        hud_cpp = (L.PROJECT_ROOT / "Classes" / "HudLayer.cpp").read_text()

        self.assertIn("Hero *_spectateTarget", gl_h)
        self.assertIn("Hero *resolveSpectateTarget()", gl_h)
        self.assertIn("void cycleSpectateTarget()", gl_h)
        self.assertIn("GameMode::Training", gl_cpp)
        self.assertIn("State::DEAD", gl_cpp)

        for sig in ("updateSpectatorBanner", "onSpectatorSwitch",
                    "onScoreboardTapped", "openScoreboardModal",
                    "closeScoreboardModal", "refreshScoreboardModal"):
            self.assertIn(sig, hud_h)
            self.assertIn(sig, hud_cpp)
        self.assertIn("isSpectatorBannerVisible", hud_h)
        self.assertIn("isSpectatorBannerVisible", gl_cpp)
        self.assertIn("unschedule(schedule_selector(HudLayer::refreshScoreboardModal))", hud_cpp)
        self.assertIn("playerGroup == Group::Konoha", hud_cpp)
        self.assertIn("setTouchPriority(-130)", hud_cpp)
        self.assertIn("setTouchPriority(-55)", hud_cpp)
        self.assertNotIn("\u2022", hud_cpp)
