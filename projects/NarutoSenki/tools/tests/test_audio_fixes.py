import re
import shutil
import subprocess
import unittest
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[2]
REPO = PROJECT.parents[1]
SOUND_JAVA = REPO / "cocos2dx" / "platform" / "android" / "java" / "src" / "org" / "cocos2dx" / "lib" / "Cocos2dxSound.java"
LOAD_LAYER = PROJECT / "Classes" / "LoadLayer.cpp"
STAGE_SELECT = PROJECT / "lua" / "ui" / "NswosStageSelect.lua"


class AudioFixesTest(unittest.TestCase):
    def test_sound_pool_cache_is_large_enough_for_a_full_match(self):
        src = SOUND_JAVA.read_text()
        cap = int(re.search(r"MAX_LOADED_SOUNDS\s*=\s*(\d+)", src).group(1))
        self.assertGreaterEqual(cap, 256)

    def test_eviction_prefers_intro_voices(self):
        src = SOUND_JAVA.read_text()
        self.assertIn("pickEvictionCandidate", src)
        self.assertIn("Audio/Intro/", src)
        # the LRU loop must ask the helper instead of blindly taking the eldest key
        loop = src[src.index("while (this.mPathSoundIDMap.size() >= Cocos2dxSound.MAX_LOADED_SOUNDS)"):]
        loop = loop[: loop.index("soundID = this.createSoundIDFromAsset")]
        self.assertIn("pickEvictionCandidate()", loop)

    def test_sound_queue_is_deep_dedupes_and_never_drops_cues(self):
        src = SOUND_JAVA.read_text()
        cap = int(re.search(r"MAX_QUEUED_EFFECTS\s*=\s*(\d+)", src).group(1))
        self.assertGreaterEqual(cap, 128)
        self.assertNotIn("mEffecToPlayWhenLoadedArray.size() < 64", src)
        self.assertIn("static boolean isCue(final String", src)
        prio = src[src.index("static int priorityFor"):]
        prio = prio[: prio.index("private int doPlayEffect")]
        self.assertIn("isCue(pPath)", prio)
        play = src[src.index("public int playEffect"):src.index("public void stopEffect")]
        self.assertIn("enqueueWhenLoaded(", play)
        enq = src[src.index("private void enqueueWhenLoaded"):]
        enq = enq[: enq.index("\n\t}\n")]
        # dedupe by soundID, cues bypass the cap, drops are logged
        self.assertIn("info.soundID == soundID", enq)
        self.assertIn("isCue(", enq)
        self.assertIn("MAX_QUEUED_EFFECTS", enq)
        self.assertIn("NARSEN_WARN sound queue drop: ", enq)

    def test_loading_screen_follows_nswos(self):
        # NSWOS: confirm.ogg on START, start_music.ogg when the loading art appears, no loading
        # music, and the battle begins only after the 4.6 s jingle
        src = LOAD_LAYER.read_text()
        body = src[src.index("void LoadLayer::playStartJingle(float dt)"):]
        body = body[: body.index("void LoadLayer::preloadAudio()")]
        self.assertIn("playEffect(START_MUSIC)", body)
        self.assertNotIn("LOADING_MUSIC", src)
        header = (PROJECT / "Classes" / "LoadLayer.h").read_text()
        delay = float(re.search(r"kStartJingleDelay = ([\d.]+)f", header).group(1))
        total = float(re.search(r"kLoadingSeconds = ([\d.]+)f", header).group(1))
        self.assertGreaterEqual(total - delay, 4.6)
        stage = STAGE_SELECT.read_text()
        confirm = stage[stage.index("local function confirmMap"):stage.index("local initialCell")]
        self.assertNotIn("START_MUSIC", confirm)
        self.assertIn("nswos.playUiSfx('confirm')", confirm)

    def test_arrows_play_select_like_nswos(self):
        theme = (PROJECT / "Classes" / "UI" / "NswosTheme.hpp").read_text()
        self.assertNotIn("Audio/Menu/page_music.ogg", theme)
        lua = (PROJECT / "lua" / "ui" / "nswos.lua").read_text()
        self.assertNotIn("Audio/Menu/page_music.ogg", lua)

    def test_single_kill_plays_sound(self):
        # a lone kill banner (no streak) used to be silent
        clip = PROJECT / "Resources" / "Audio" / "Menu" / "kill1.ogg"
        self.assertEqual(clip.read_bytes()[:4], b"OggS")
        audio_hpp = (PROJECT / "Classes" / "Enums" / "Audio.hpp").read_text()
        self.assertIn('#define KILL1_SOUND _soundPerfix "kill1.ogg"', audio_hpp)
        hud = (PROJECT / "Classes" / "HudLayer.cpp").read_text()
        helper = hud[hud.index("static void playSingleKillSound"):hud.index("void HudLayer::setReport(")]
        self.assertIn("kRoleTower", helper)
        self.assertIn("isVoiceEnabled()", helper)
        self.assertIn("playEffect(KILL1_SOUND)", helper)
        report = hud[hud.index("void HudLayer::setReport("):hud.index("void HudLayer::setBuffDisplay")]
        # immediate banner and queued non-streak banner both play it; streak path does not
        self.assertEqual(report.count("playSingleKillSound("), 2)
        cache = report[report.index("void HudLayer::setReportCache"):]
        self.assertLess(cache.index("if (num2 >= 1)"), cache.index("else\n\t\t\t{\n\t\t\t\tplaySingleKillSound"))
        self.assertIn("preloadEffect(KILL1_SOUND)", LOAD_LAYER.read_text())

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_single_kill_clip_is_audible(self):
        clip = PROJECT / "Resources" / "Audio" / "Menu" / "kill1.ogg"
        out = subprocess.run(["ffmpeg", "-nostats", "-i", str(clip), "-af", "volumedetect", "-f", "null", "-"],
                             capture_output=True, text=True).stderr
        peak = float(re.search(r"max_volume: (-?[\d.]+) dB", out).group(1))
        self.assertGreaterEqual(peak, -10.0)

    def test_stage_select_preloads_start_music(self):
        src = STAGE_SELECT.read_text()
        self.assertIn("audio.preloadSound(ns.music.START_MUSIC)", src)


if __name__ == "__main__":
    unittest.main()
