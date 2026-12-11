"""Regression tests for two device bugs (Dec 2026).

1. Mode 1v1 -> Back -> Training showed the character grid twice and Back did nothing.
   Game classes were pushed to Lua with plain ``tolua_pushusertype`` (no refid), so a Lua
   userdata outlived its C++ object. The next SelectLayer allocated at the same address got
   the old userdata back with its old Lua fields (``_isLeaving = true`` -> Back ignored, a
   dangling ``_selectImg`` -> init raised), and the init hook ran init again on the next node
   event, drawing a second grid.
2. Sounds missing or too quiet: the arrow click clip peaked at -14 dB, effects played at half
   volume under the battle music, hit sounds stole the SoundPool streams of voices, and 37
   units had no ougi CutIn clip.
"""
import re
import shutil
import subprocess
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
REPO = PROJECT.parents[1]
BINDINGS = REPO / "scripting" / "lua" / "cocos2dx_support" / "LuaCocos2d.cpp"
TOLUA_BASIC = REPO / "tools" / "tolua++" / "basic.lua"
SOUND_JAVA = REPO / "cocos2dx" / "platform" / "android" / "java" / "src" / "org" / "cocos2dx" / "lib" / "Cocos2dxSound.java"
AUDIO = PROJECT / "Resources" / "Audio"

GAME_CLASSES = ["GameScene", "StartMenu", "LoadLayer", "SelectLayer", "GameModeLayer",
                "GameLayer", "HudLayer", "BGLayer", "CCTips", "CCClippingNode"]


class LuaUserdataLifecycleTests(unittest.TestCase):
    def test_game_classes_are_pushed_with_a_refid(self):
        src = BINDINGS.read_text(errors="ignore")
        for cls in GAME_CLASSES:
            self.assertNotIn(f'tolua_pushusertype(tolua_S,(void*)tolua_ret,"{cls}")', src,
                             f"{cls} pushed without refid: stale Lua userdata is reused")
            self.assertIn(f'toluafix_pushusertype_ccobject(tolua_S, nID, pLuaID, (void*)tolua_ret,"{cls}")', src)

    def test_tolua_generator_keeps_the_refid_push(self):
        src = TOLUA_BASIC.read_text()
        types = src[src.index("local CCObjectTypes"):src.index("-- register CCObject types")]
        for cls in GAME_CLASSES:
            self.assertIn(f'"{cls}"', types, f"regenerating the bindings would drop the refid of {cls}")

    def test_init_hook_runs_init_once_even_if_it_fails(self):
        src = (PROJECT / "lua" / "utils" / "hook.lua").read_text()
        body = src[src.index("function hook.registerInitHandlerOnly"):]
        self.assertLess(body.index("unregisterScriptHandler"), body.index("function() target:init() end"))
        self.assertIn("xpcall", body)

    def test_select_layer_resets_screen_state(self):
        src = (PROJECT / "lua" / "ui" / "SelectLayer.lua").read_text()
        init = src[src.index("function SelectLayer:init()"):src.index("self:buildNswosChrome()")]
        for field in ("_isLeaving = false", "_mapSelectLayer = nil", "_selectImg = nil"):
            self.assertIn("self." + field, init)


def _peak_db(path):
    out = subprocess.run(["ffmpeg", "-nostats", "-i", str(path), "-af", "volumedetect", "-f", "null", "-"],
                         capture_output=True, text=True).stderr
    m = re.search(r"max_volume: (-?[\d.]+) dB", out)
    return float(m.group(1)) if m else None


class AudioLevelTests(unittest.TestCase):
    def test_effects_play_at_full_volume(self):
        src = SOUND_JAVA.read_text()
        self.assertRegex(src, r"DEFAULT_EFFECTS_VOLUME\s*=\s*1\.0f")
        self.assertNotIn("= 0.5f", src)
        self.assertNotIn("setSoundsVolume(0.5)", (PROJECT / "lua" / "ui" / "StartMenu.lua").read_text())

    def test_hits_cannot_steal_voice_streams(self):
        src = SOUND_JAVA.read_text()
        self.assertGreaterEqual(int(re.search(r"MAX_SIMULTANEOUS_STREAMS_DEFAULT\s*=\s*(\d+)", src).group(1)), 32)
        self.assertIn("Cocos2dxSound.priorityFor(pPath)", src)
        prio = {k: int(v) for k, v in re.findall(r"PRIORITY_(HIT|VOICE|CUE)\s*=\s*(\d+)", src)}
        self.assertLess(prio["HIT"], prio["VOICE"])
        self.assertLess(prio["VOICE"], prio["CUE"])

    def test_every_ougi_cutin_has_a_sound(self):
        cpp = (PROJECT / "Classes" / "GameLayer.cpp").read_text()
        play = cpp[cpp.index("void GameLayer::playOugiCutIn"):]
        self.assertIn("ougiCutInSound(ougisName)", play[:play.index("_hudLayer->setOugis")])
        header = (PROJECT / "Classes" / "GameLayer.h").read_text()
        fallback = re.search(r'kOugiCutInFallbackSound = "([^"]+)"', header).group(1)
        self.assertTrue((PROJECT / "Resources" / fallback).is_file(), fallback)

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_menu_and_shared_effect_clips_are_audible(self):
        quiet = []
        for folder in ("Effect", "Ougis"):
            for clip in sorted((AUDIO / folder).glob("*.ogg")):
                peak = _peak_db(clip)
                if peak is not None and peak < -10.0:
                    quiet.append(f"{clip.relative_to(AUDIO)}: peak {peak} dB")
        self.assertEqual(quiet, [], "clips too quiet to hear over the music (normalise to about -1 dB)")


class MusouFlogTests(unittest.TestCase):
    def test_musou_frogs_are_tougher_than_lane_frogs(self):
        src = (PROJECT / "Classes" / "GameMode" / "Impl" / "Musou.hpp").read_text()
        hp = float(re.search(r"kFlogHpScale = ([\d.]+)f", src).group(1))
        dmg = float(re.search(r"kFlogDamageScale = ([\d.]+)f", src).group(1))
        self.assertGreater(hp, 1.0)
        self.assertGreater(dmg, 1.0)
        spawn = src[src.index("void spawnFlog"):src.index("public:")]
        self.assertIn("kFlogHpScale", spawn)
        self.assertIn("kFlogDamageScale", spawn)


if __name__ == "__main__":
    unittest.main()
