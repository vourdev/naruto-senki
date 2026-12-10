import re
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

    def test_loading_screen_plays_loading_music(self):
        src = LOAD_LAYER.read_text()
        body = src[src.index("void LoadLayer::playBGM(float dt)"):]
        body = body[: body.index("void LoadLayer::preloadAudio()")]
        self.assertIn("LOADING_MUSIC", body)
        self.assertIn("playBackgroundMusic", body)
        self.assertIn("isBgmEnabled()", body)

    def test_stage_select_preloads_start_music(self):
        src = STAGE_SELECT.read_text()
        self.assertIn("audio.preloadSound(ns.music.START_MUSIC)", src)


if __name__ == "__main__":
    unittest.main()
