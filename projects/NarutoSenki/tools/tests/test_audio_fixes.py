import re
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import compress_hero_audio as cha  # noqa: E402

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


class MatchAudioPreloadTest(unittest.TestCase):
    """Hero voices / ougi clips were decoded lazily on first use (late or lost): LoadLayer now preloads
    each match hero's sound closure from Audio/preload/<Hero>.txt."""

    @classmethod
    def setUpClass(cls):
        cls.manifests = cha.render_manifests()

    def test_manifests_are_up_to_date(self):
        on_disk = {p.name: p.read_text(encoding="utf-8") for p in cha.PRELOAD_DIR.glob("*.txt")}
        self.assertEqual(on_disk, self.manifests,
                         "Audio/preload is stale; run python3 tools/compress_hero_audio.py --manifest")

    def test_every_roster_hero_has_a_manifest(self):
        import narsen_lint as L
        roster = {h for h in L.select_heroes_lua() if h != "None"} | set(L.transform_map().values())
        self.assertEqual(sorted(h for h in roster if f"{h}.txt" not in self.manifests), [])

    def test_manifest_paths_exist_case_exact_and_are_ogg(self):
        res = PROJECT / "Resources"
        for name, text in self.manifests.items():
            for rel in text.splitlines():
                self.assertTrue(rel.startswith("Audio/"), (name, rel))
                path = res / rel
                self.assertTrue(path.exists(), (name, rel))
                self.assertIn(path.name, {p.name for p in path.parent.iterdir()}, (name, rel))
                if rel.endswith(".ogg"):
                    self.assertEqual(path.read_bytes()[:4], b"OggS", (name, rel))

    def test_forms_and_ougi_ride_with_base_hero(self):
        naruto = self.manifests["NarutoKuramaLink.txt"].splitlines()
        self.assertTrue(any(r.startswith("Audio/FinalNaruto/") or "FinalNaruto" in r for r in naruto))
        self.assertTrue(any("NarutoRikudou" in r for r in naruto))
        self.assertTrue(any(r.startswith("Audio/Ougis/") for r in naruto))

    def test_full_match_fits_sound_pool(self):
        header = (PROJECT / "Classes" / "LoadLayer.h").read_text()
        budget = int(re.search(r"kMatchAudioBudget = (\d+)", header).group(1))
        self.assertEqual(budget, cha.MATCH_AUDIO_BUDGET)
        # 8 largest manifests, each preloaded up to its share of the budget, plus the menu cues
        lists = sorted((t.splitlines() for t in self.manifests.values()), key=len, reverse=True)[:8]
        union = set().union(*(set(lst[: budget // 8]) for lst in lists))
        menu = list((PROJECT / "Resources" / "Audio" / "Menu").glob("kill*.ogg")) + ["battle_start", "battle_start1",
                                                                                     "start_music"]
        cap = int(re.search(r"MAX_LOADED_SOUNDS\s*=\s*(\d+)", SOUND_JAVA.read_text()).group(1))
        self.assertLessEqual(len(union) + len(menu), cap - 32, "leave room for lazily loaded hits")

    def test_budget_constant_matches_generator(self):
        header = (PROJECT / "Classes" / "LoadLayer.h").read_text()
        self.assertEqual(int(re.search(r"kMatchAudioBudget = (\d+)", header).group(1)), cha.MATCH_AUDIO_BUDGET)

    def test_swaps_preload_and_match_end_unloads(self):
        src = LOAD_LAYER.read_text()
        body = src[src.index("void LoadLayer::preloadMatchAudio("):src.index("void LoadLayer::unloadMatchAudio()")]
        self.assertIn("s_matchClips.insert(clip).second", body)
        self.assertIn("room / (heroes.size() - i)", body)
        unload = src[src.index("void LoadLayer::unloadMatchAudio()"):]
        self.assertIn("unloadEffect(", unload[: unload.index("\n}\n")])
        all_chars = src[src.index("void LoadLayer::unloadAllCharsIMG"):]
        self.assertIn("unloadMatchAudio();", all_chars[: all_chars.index("\n}\n")])
        self.assertIn("LoadLayer::swapMatchAudio(oldName, newHeroName, remaining)",
                      (PROJECT / "Classes" / "GameLayer.cpp").read_text())
        self.assertIn("LoadLayer::swapMatchAudio(c->getName(), newCharName, remaining)",
                      (PROJECT / "Classes" / "GameMode" / "Impl" / "RandomDeathmatch.hpp").read_text())

    def test_swap_releases_outgoing_hero_clips(self):
        """A mid-match swap frees the outgoing hero's budget share: clips are tracked per hero, the
        ones no other hero holds are unloaded (unless the hero or its form is still in the match),
        then the incoming hero is preloaded. unloadMatchAudio forgets the per-hero table."""
        src = LOAD_LAYER.read_text()
        pre = src[src.index("void LoadLayer::preloadMatchAudio("):]
        pre = pre[: pre.index("\n}\n")]
        self.assertIn("s_heroClips[hero].insert(clip)", pre)
        rel = src[src.index("void LoadLayer::releaseMatchHeroAudio("):]
        rel = rel[: rel.index("\n}\n")]
        self.assertIn("heroStillInMatch(key, remaining)", rel)
        self.assertIn("CharacterRegistry::getBaseCharacter(outgoing)", rel)
        self.assertIn("held.second.count(clip)", rel)
        self.assertIn("unloadEffect(clip.c_str())", rel)
        self.assertIn("s_matchClips.erase(clip)", rel)
        self.assertNotIn("kill", rel)  # Menu cues are never in s_heroClips and never released
        swap = src[src.index("void LoadLayer::swapMatchAudio("):]
        swap = swap[: swap.index("\n}\n")]
        self.assertLess(swap.index("releaseMatchHeroAudio(outgoing, remaining)"),
                        swap.index("preloadMatchAudio({incoming})"))
        unload = src[src.index("void LoadLayer::unloadMatchAudio()"):]
        self.assertIn("s_heroClips.clear()", unload[: unload.index("\n}\n")])

    def test_manifest_lists_ougi_cues_first(self):
        for name, text in self.manifests.items():
            tiers = [cha._tier(r) for r in text.splitlines()]
            self.assertEqual(tiers, sorted(tiers), name)

    def test_no_large_battle_clips(self):
        self.assertEqual([str(p) for p in cha.large_clips()], [])

    @unittest.skipUnless(shutil.which("ffmpeg"), "ffmpeg not installed")
    def test_preloaded_clips_are_audible(self):
        from concurrent.futures import ThreadPoolExecutor
        clips = sorted({r for t in self.manifests.values() for r in t.splitlines()})

        def peak(rel):
            out = subprocess.run(["ffmpeg", "-nostats", "-i", str(PROJECT / "Resources" / rel), "-af",
                                  "volumedetect", "-f", "null", "-"], capture_output=True, text=True,
                                 errors="replace").stderr
            m = re.search(r"max_volume: (-?[\d.]+) dB", out)
            return rel, float(m.group(1)) if m else 0.0

        with ThreadPoolExecutor(max_workers=8) as pool:
            quiet = [(rel, p) for rel, p in pool.map(peak, clips) if p < -10.0]
        self.assertEqual(quiet, [])

    def test_load_layer_preloads_match_audio(self):
        src = LOAD_LAYER.read_text()
        self.assertIn("void LoadLayer::preloadMatchAudio(const std::vector<std::string> &heroes)", src)
        body = src[src.index("void LoadLayer::preloadMatchAudio("):]
        body = body[: body.index("\n}\n")]
        self.assertIn('"Audio/preload/{}.txt"', body)
        self.assertIn("preloadEffect(", body)
        self.assertIn("Diagnostics::logMissingAudio", body)
        img = src[src.index("void LoadLayer::preloadIMG()"):src.index("void LoadLayer::perloadCharIMG")]
        self.assertIn("preloadMatchAudio(loadVector)", img)
        self.assertIn("preloadMatchAudio", (PROJECT / "Classes" / "LoadLayer.h").read_text())

    def test_eviction_spares_cues_and_queued_sounds(self):
        src = SOUND_JAVA.read_text()
        body = src[src.index("private String pickEvictionCandidate()"):]
        body = body[: body.index("\n\t}\n")]
        self.assertIn("isCue(", body)
        self.assertIn("isQueued(", body)
        self.assertIn("NARSEN_WARN", body)


if __name__ == "__main__":
    unittest.main()
