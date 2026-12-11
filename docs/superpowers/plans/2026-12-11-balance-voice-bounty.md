# Stance Balance, Voice Reliability, Bounty — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** No one-shot stances (ImmortalSasuke Susanoo etc.), reliable cue/voice audio on Android, team bounty gold for killing "rich" heroes.

**Architecture:** Balance stays data-driven: stance values move from C++ literals into XML stance actions so `tools/balance.py` can count and `--fit` them, with test-enforced caps. Audio: preload match closure + never-drop cue queue in `Cocos2dxSound`. Bounty: pure helper `computeBounty` + hook in `HPBar` hero-death path + online mirror.

**Tech Stack:** cocos2d-x 2.2 C++, Java (Android SoundPool), Python 3 tooling + unittest.

**Spec:** `docs/superpowers/specs/2026-12-11-balance-voice-bounty-design.md`

All paths below relative to `projects/NarutoSenki/` unless noted.

## Global Constraints
- Order & branches: `fix/stance-balance` → `fix/voice-reliability` → `feat/bounty`.
- Stance total on skill03 curve ±25% (`TOLERANCE`); per-swing damage ≤ 15% of `SELECTABLE_MAX_HP` (975).
- CC skills on curve: damage −10…−20%, never below `UTILITY_FRAC` share.
- Bounty: rich = streak ≥ 3 or coin ≥ 1500; bonus = `min(600, 50*streak + coin/10)` to every member of killer team; victim loses nothing.
- Audio peaks ≥ −10 dB after re-encode (AGENTS §12 #37). Cue priority unchanged (Effect 1 < voice 2 < Ougis/Menu 3).
- Never run emulator (AGENTS §8.6). Each branch ends: `./narsen check --all` 0 errors, `luac -p` on changed Lua, `python3 -m unittest discover -s tools/tests`, `./narsen build --release`, report size + SHA-256.

## Review Focus
- Stance buff ending mid-swing / on death / on transform must restore original nAttack (no permanent 1160 left). → Task 2 test reads restore path.
- Victim with streak but killed by tower/minion/guardian: no bounty (only hero slayer). → Task 7 test.
- Online client must not double-pay bounty (host only). → Task 8.
- Same sound requested many times while loading: played once, not 64 times. → Task 5 test.
- Hero stance heroes whose values are dynamic (scale with level) must still be capped. → Task 1 table covers level-0 and max gear.

---

### Task 1: balance.py counts stance damage
**Files:** Modify `tools/balance.py`; Test `tools/tests/test_balance.py`
**Interfaces:** Produces `stance_damage(hero: str, form_root) -> int` and table `STANCE_NATTACK: dict[str, dict]` = `{hero: {"skill": "skill03", "swing_action": "nAttack"|"skillNN", "value_from": "xml"}}`.
- [ ] Step 1: Grep every `cBuff`/`setBuff 17|18` skill in roster XML and every `setNAttackValue(` in `Classes/Core/Shinobi/*.hpp`; record hero → overridden value in a scratch table (ImmortalSasuke=1160 ×8 boxes, 25 s; plus Juzo, Kiba, Mitsuki, Choji, NarutoKuramaLink, Shisui, Naruto, Lee, NarutoHokage, Jugo, Tsunade, SusanooShinobi, Suigetsu, OugaYatsume, Zetsu, Sasuke-family).
- [ ] Step 2: Failing tests `test_stance_damage_counted` (ImmortalSasuke skill03 reported > 0) and `test_stance_swing_cap` (every stance per-swing value×boxes ≤ 975 for all roster heroes, using `MULTI_HIT_CAP`-style hit cap of boxes).
- [ ] Step 3: Run `python3 -m unittest tools.tests.test_balance -v` → FAIL.
- [ ] Step 4: Implement `stance_damage`: swings = `attackRangeY / SWING_INTERVAL`, per swing = stance value × min(boxes, 2) (one target meets ≤2 overlapping boxes), plus stance special actions skill10–12 with damage. Skill03 report = max(direct, stance). Extend `BUFF_TRANSFORM_ATTACK` rather than duplicate logic where it already fits.
- [ ] Step 5: Run tests → `test_stance_damage_counted` PASS, `test_stance_swing_cap` still FAIL (real bugs). Commit `test+tool: count stance damage in balance.py`.

### Task 2: Move stance values to XML and fit
**Files:** Modify `Classes/Core/Shinobi/Sasuke.hpp:504-540` + other stance hpp from Task 1 list; their `Resources/Unit/Ninja/<Hero>/<Hero>.xml`; Test `tools/tests/test_balance.py`
**Interfaces:** Consumes Task 1. Produces convention: stance swing value = `attackValue` of the stance nAttack action (`skill12`/SPC3 data, or new `<p type="stanceAttack">` read via existing action data) — C++ reads it instead of literal.
- [ ] Step 1: Failing test `test_no_hardcoded_stance_nattack`: regex `setNAttackValue\(\d{3,}\)` in `Classes/Core/Shinobi/*.hpp` → empty.
- [ ] Step 2: Replace literals (e.g. `setNAttackValue(1160)`) with the value from the stance action data; keep the temp/restore path (`setTempAttackValue1`/`resumeAction_*`) unchanged; also fix Sasuke.hpp:491 `gained` calc which hardcodes 1160.
- [ ] Step 3: `python3 tools/balance.py --fit <Hero>` for each stance hero; manually cap per-swing ≤ 975.
- [ ] Step 4: All balance tests PASS; `./narsen check --all` 0 errors. Commit `fix(balance): stance damage data-driven and on curve`.

### Task 3: CC damage discount
**Files:** Modify `tools/balance.py`, Test `tools/tests/test_balance.py`
**Interfaces:** Consumes `Classes/Data/AiProfiles.h` flags via `tools/ai_profile.py` (Stun/Launch/Pull). Produces `CC_DISCOUNT = 0.85` applied to target of flagged skills.
- [ ] Step 1: Failing test `test_cc_skills_discounted`: for each skill flagged Stun/Launch/Pull, damage ≤ 0.90 × curve target and ≥ 0.80 × target.
- [ ] Step 2: Implement discount in target computation; `--fit` all affected heroes; regenerate `python3 tools/ai_profile.py`.
- [ ] Step 3: Tests + `check --all` PASS. Print before/after table into commit body. Commit, release build, report SHA-256. Merge to main.

### Task 4: Single-kill sound
**Files:** Modify `Classes/HudLayer.cpp:1161` (`setReport`); add asset `Resources/Audio/Menu/kill1.ogg` (from existing NSWOS/extracted kill cue, normalized); Test `tools/tests/test_audio_fixes.py`
- [ ] Step 1: Failing test `test_single_kill_plays_sound`: `HudLayer.cpp` setReport non-streak path references `Audio/Menu/kill1.ogg`, file exists and starts with `OggS`.
- [ ] Step 2: Play it when `num` < 1 (no streak banner) and voice on. Preload in `LoadLayer.cpp:93`.
- [ ] Step 3: PASS; commit.

### Task 5: Cue queue never drops, dedupe
**Files:** Modify `cocos2dx/platform/android/java/src/org/cocos2dx/lib/Cocos2dxSound.java:205-212`; Test `tools/tests/test_audio_fixes.py` (static source assertions)
**Interfaces:** Produces `static boolean isCue(String path)` (Menu/Ougis).
- [ ] Step 1: Failing tests: queue cap ≥ 128; cue paths bypass cap; same `soundID` queued at most once (no duplicate add); drop logs `NARSEN_WARN sound queue drop`.
- [ ] Step 2: Implement; PASS; commit.

### Task 6: Preload match audio closure + re-encode large clips
**Files:** Modify `Classes/LoadLayer.cpp` (per hero in match: preload hero voice dir from XML `setSound` closure, `Audio/Ougis/<Hero>_ougis.ogg`, `Audio/Menu/kill*`, battle start); `tools/compress_hero_audio.py` (mono 22050 Hz for > 300 KB, normalize peak −1 dB); Test `tools/tests/test_audio_fixes.py`
**Interfaces:** Produces `void LoadLayer::preloadMatchAudio(const std::vector<std::string>& heroes)`; data file `Resources/Audio/preload/<Hero>.txt` generated by `tools/compress_hero_audio.py --manifest` (list of paths in hero closure) so C++ doesn't parse XML.
- [ ] Step 1: Failing tests: every roster hero has manifest; manifest paths exist; no `.ogg` > 300 KB except BGM; all peaks ≥ −10 dB (ffmpeg volumedetect, skip if ffmpeg missing).
- [ ] Step 2: Implement manifest generation + re-encode; implement preload; total loaded ≤ `MAX_LOADED_SOUNDS` 256 (assert in test with 8 largest manifests).
- [ ] Step 3: PASS, `check --all`, release build, SHA-256. Ask user to test on phone with `adb logcat | grep NARSEN_WARN`. Merge to main after user confirms.

### Task 7: Bounty core
**Files:** Create `Classes/Data/Bounty.hpp`; Modify `Classes/CharacterBase.h` (add `_streak` with getter/setter), `Classes/HPBar.cpp:338-400` (hero death path); Test `tools/tests/test_bounty.py` (compiles nothing — mirror formula in Python and assert C++ constants by regex), plus C++ static asserts in `Bounty.hpp`
**Interfaces:** Produces `inline uint32_t computeBounty(uint32_t streak, uint32_t coin)` returning 0 unless `streak>=3 || coin>=1500`, else `min(600, 50*streak + coin/10)`; `uint32_t CharacterBase::getStreak()`, `setStreak(uint32_t)`.
- [ ] Step 1: Failing tests: `computeBounty(2,1000)==0`, `(3,0)==150`, `(0,1500)==150`, `(10,5000)==600`; regex checks constants in `Bounty.hpp`; `HPBar.cpp` calls `computeBounty` only inside `currentSlayer->isNotFlog()` hero branch and not for guardian/tower slayers.
- [ ] Step 2: Implement: slayer `_streak++`; victim bounty computed from victim streak/coin before reset; victim `_streak=0`; iterate `getGameLayer()->_CharacterArray` heroes with `getGroup()==currentSlayer->getGroup()` → `addCoin(bonus)`; player's coin label via `getGameLayer()->setCoin`. Reset streak in `RandomDeathmatch` copy like killNum.
- [ ] Step 3: PASS; commit.

### Task 8: Bounty UI + online
**Files:** Modify `Classes/HudLayer.cpp` (`setReport` gains `uint32_t bounty`, shows "BOUNTY +N" label under banner using `nswos::kFont`), `Classes/GameLayer.{h,cpp}` setReport signature, `notifyOnlineKillReport` payload (`ev.arg3 = bounty`), client handler `GameLayer.cpp:3986` applies coin only for local player + label; Test `tools/tests/online/` existing kill report test extended.
- [ ] Step 1: Failing tests: kill-report message carries bounty; client path calls `addCoin` only when `!isOnlineHost` mirror and never double (host already paid its local units).
- [ ] Step 2: Implement; if protocol struct changes bump `kProtocolVersion` 6→7 in `Online/Proto/Messages.h`.
- [ ] Step 3: PASS, `check --all`, unittest, release build, SHA-256. User tests on phone. Merge.
