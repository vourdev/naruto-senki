# Design Spec: E2E Combat, Modes, Audio, Asset & UI Fixes (2026-12-10)

**Date:** 2026-12-10  
**Target Repo:** `/Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul` (`projects/NarutoSenki`)  
**Scope:** 13 fixes covering combat crash/hitbox/animation bugs, Android audio & loading music, Obito Rikudou sprite/icon replacement, Musou & 1v1 mode reworks, and HUD/Scoreboard/Select UI layout.

---

## 1. Intent & Why

Post-release E2E testing surfaced 13 regressions and mode-design gaps across gameplay stability (`PainRoninSamurai` skill 3 SIGSEGV), character feel (`MenmaUnmasked`, `Code`, `ShindenSasuke`, `ImmortalSasuke`, `ObitoRikudou`), audio reliability (character skill voices dropping out, missing loading-screen audio), game modes (`Musou`, `1vs1`), and HUD/menu polish (`HPBar`/`CKRBar`, `Scoreboard`, `START` button). Resolving these in one cohesive pass aligns gameplay behavior, mode rules, audio fidelity, and NSWOS UI polish with user expectations before the next release APK.

---

## 2. Goals, Non-Goals & Anti-Goals

### Goals
1. Eliminate the `PainRoninSamurai` Skill 3 native SIGSEGV (`HPBar::loseHP` dangling `_secMaster`/`_slayer` pointer).
2. Fix character skill animations, frame ordering, vertical alignment, and hitboxes for `MenmaUnmasked` (Skill 5), `Code` (Skills 1–5), `ShindenSasuke` (nAttack & Skills 1–5), and `ImmortalSasuke` (Skill 5 Amaterasu target tracking).
3. Replace `ObitoRikudou` battle sprites, summons/projectiles, audio, and `ObitoRikudou_skill1..5.png` (NSWOS ring SOP) from `/Users/zero/Downloads/Obito Rikudou`, while retaining existing NSWOS UI portraits and `ObitoZetsu` transform link.
4. Fix intermittent missing skill character voices in `Cocos2dxSound.java` and play `loading_music.ogg` during `LoadLayer`.
5. Rework **Musou** (3-min countdown, Lv 1, Gear off, single-screen arena, 5v5 frog waves at left/right edges, top-right skull + kill counter, defeat on death / victory on timer end) and **1vs1** (single-screen arena, center face-off spawn, towers & flogs off, Lv 6, 5000 gold, 3-min countdown highest-kill win).
6. Fix `HudLayer` HP/CKR bar parallelogram fill & label spacing, `Scoreboard` `KONOHA`/`AKATSUKI` vs `K D F` collision, and raise `SelectLayer` `START` button position.

### Non-Goals
- Do **not** restore the 429 unused audio clips removed in commit `1c93d7e2` unless a specific missing runtime clip is hit by `lint`/testing.
- Do **not** regenerate `ObitoRikudou` NSWOS UI portraits (`hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, `OugisNSWOS/*_CutIn`).
- Do **not** modify characters outside the 13 requested items (preserve locked assets such as `Resources/Select/Anko_half.png`).
- Do **not** generate legacy UI assets (`Select/*`, `Record/*`, `Result/*`, `Ougis/*`, `*_font.png`).

### Anti-Goals
- Patching only `PainRoninSamurai` XML while leaving dangling raw `_secMaster`/`_slayer` pointers unguarded in C++.
- Increasing `MAX_LOADED_SOUNDS` slightly without protecting preloaded battle SFX from being evicted by later preloads (`Effect`, `Ougis`) or intro voices.
- Stretching rectangular HP/EXP bars blindly past `panel.png` borders instead of matching the slanted parallelogram geometry.
- Running the Android emulator during verification (`AGENTS.md` §8 strict ban).

---

## 3. Constraints

- **Repo & UI:** Follow `AGENTS.md` Pure NSWOS UI rules, §3.5 Skill Icon SOP (176×176 with official NSWOS ring, pure VFX/item art, no character faces/text/UI rings from AI) and §9 importer workflow (`./tools/narsen import ... --replace`) for `ObitoRikudou`.
- **Verification Gates:**
  - `luac -p` on all modified `.lua` files.
  - `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests` (add frame alignment regression test for `Code` and unit coverage where appropriate).
  - `./tools/narsen sync` after `Resources/` or `lua/` changes.
  - `./tools/narsen check --all --strict` with 0 errors and no new `lint_allowlist.toml` entries.
  - `./tools/narsen build --release` producing `narutosenki-release.apk` with reported size & SHA-256.
- **No Emulator:** Never boot Android emulator / `./narsen test`.

---

## 4. Approaches Considered & Selected

For every multi-option subsystem, **Option A** was selected by user confirmation:

1. **PainRoninSamurai Crash (#1):**
   - *Considered:* (A) Fix C++ `CharacterBase`/`Monster`/`HPBar` pointer lifecycle & `resolveKillCredit()` + clean XML chain vs (B) Edit `PainRoninSamurai` XML only.
   - *Selected:* **Option A** — prevents use-after-free across all chained `Mon -> Mon/Bullet -> setDetonation 0` skills engine-wide.
2. **Audio Eviction & Loading Music (#5, #9):**
   - *Considered:* (A) Partition/protect preloaded match SFX vs `Audio/Intro/` in `Cocos2dxSound.java` + enable `LOADING_MUSIC` in `LoadLayer.cpp` (and preload `START_MUSIC`) vs (B) Bumping global `MAX_LOADED_SOUNDS` alone.
   - *Selected:* **Option A** — eliminates LRU eviction of hero skill voices when `LoadLayer` preloads `Effect`/`Ougis`.
3. **HP & CKR Bar Fill (#10):**
   - *Considered:* (A) Match slanted parallelogram geometry of `panel.png` (`setSkewX` or masked/layered underlay under hollowed `panel.png`) + reposition labels vs (B) Extending rectangular `x1` only.
   - *Selected:* **Option A** — fills both left and right slanted inner corners cleanly without overlapping the gold frame.
4. **Musou & 1vs1 Reworks (#7, #8):**
   - *Considered:* (A) Mode-specific handlers using a shared `isSingleScreenMode()` arena helper + Musou frog-wave/skull-HUD/3-min countdown + 1v1 towerless/flogless 3-min duel vs (B) Keeping full map & adding timer only.
   - *Selected:* **Option A** — reuses proven single-screen clamping from `ModeTraining` cleanly.
5. **Hero Assets, Hitboxes, Amaterasu & Layout (#2, #3, #4, #6, #11, #12, #13):**
   - *Selected:* **Option A** across all: `narsen import --replace` for `ObitoRikudou` + NSWOS ring skill icons; sequential `Code` skill frames + baseline normalization; extended `MenmaUnmasked` `skill05`; `ShindenSasuke` `getAttackReach()` override + reduced `nAttack` range; `ImmortalSasukeEmsAmaterasu` target acquisition (`findTarget` + `setTransport` / tracking); `Scoreboard` column realignment; raised `START` button Y coordinate.

---

## 5. Detailed Design

### 5.1 Combat Crash Fix: `PainRoninSamurai` Skill 3 (`HPBar::loseHP` UAF) — Item #1
- **Root Cause:** During `skill03` (`setBuff 17` → `skill12`), `PainRoninSamuraiRoninMonster3` spawns `PainRoninSamuraiKuchiyose_Atk` and `PainRoninSamuraiKuchiyose_Poof`, then immediately executes `<e type="setDetonation">0</e>` (calling `dealloc()`). Because `CharacterBase::setMon` sets `child->_secMaster = monster3`, when `Kuchiyose_Atk`/`Poof` kills a target, `resolveKillCredit(_slayer)` in `Classes/HPBar.cpp` climbs `_secMaster` (freed `Monster3`) instead of `_master` (`PainRoninSamurai`), dereferencing corrupted vtable memory at `changeHPbar()`.
- **Design:**
  1. In `CharacterBase`: track live instances or nullify dependent raw pointers on `dealloc()` / destruction (e.g., maintain safe `clearReferencesTo(CharacterBase *)` across `GameLayer` active units / monsters / bullets, or store `_secMaster` safely / clear `_secMaster` & `_slayer` when a transient `Monster`/`Bullet` deallocates). Specifically:
     - When a transient `Monster` or `Bullet` spawns another child via `setMon`/`setBullet`, if parent `_master` is already a `Hero`, do not leave dangling `_secMaster` pointing to a soon-to-detonate `Monster`; and in `resolveKillCredit(CharacterBase *slayer)`, validate non-null live state and walk `_master` if `_secMaster` is cleared/dead.
     - In `Monster::dealloc()` / `Bullet::dealloc()` / `~CharacterBase()`, clear any `_slayer` references on units in `GameLayer` pointing to `this` (or retain/release or replace with resolved `Hero*` owner upon `setDamage`/`acceptAttack` when storing `_slayer`!). Note: resolving/storing `resolveKillCredit(attacker)` when setting `_slayer` on `Hero`/`Flog`/`Tower` (or only holding a live `Hero*` or `retain`/`release`) guarantees `_slayer` never outlives a transient `Monster`! *Builder check note: keep `_slayer` semantics compatible with `Hiraishin` / `Controlled` / kill attribution.*
  2. Audit `PainRoninSamurai` XMLs (`PainRoninSamuraiRoninMonster2/3`, `KingOfHell`, `Kuchiyose_Atk`) so chained spawns don't trigger unnecessary post-detonation state transitions.

### 5.2 Audio Fixes: Skill Voices & Loading Music — Items #5 & #9
- **Root Cause (#5):** `Cocos2dxSound.java` (commit `8d7c8bbc`) introduced `MAX_LOADED_SOUNDS = 48` globally. `LoadLayer` preloads hero voice/skill `.ogg`s first (`prepareFileOGG(heroName)`), and then calls `prepareFileOGG("Effect")` + `prepareFileOGG("Ougis")` last, evicting hero voice/skill sound IDs out of `SoundPool` before battle starts; mid-battle `playEffect` reloads evicted voices asynchronously while concurrent skill SFX fill the queue or evict adjacent voices.
- **Design (#5):**
  1. In `cocos2dx/platform/android/java/src/org/cocos2dx/lib/Cocos2dxSound.java`:
     - Raise `MAX_LOADED_SOUNDS` substantially (e.g. `256`) **and** distinguish `preloadEffect` vs transient intro clips (or pin `Audio/<Hero>/`, `Audio/Effect/`, `Audio/Ougis/`, `Audio/Menu/` preloaded battle effects / evict `Audio/Intro/` first when trimming LRU), so battle hero voices are never evicted by `Effect`/`Ougis` preloads or rapid select clicks.
     - Ensure `playEffect` handles simultaneous voice + SFX triggers on the same XML frame without dropping voices (`mEffecToPlayWhenLoadedArray` + `MAX_SIMULTANEOUS_STREAMS_DEFAULT`, e.g. `24` or `32`).
     - Verify `SelectButton.lua` (`clearIntroVoice` / `unloadSound`) still prevents `Audio/Intro/*` exhaustion on rapid clicking.
- **Root Cause (#9):** `LoadLayer::playBGM()` in `Classes/LoadLayer.cpp` only executes `stopBackgroundMusic()`, silently discarding `LOADING_MUSIC` (`Resources/Audio/Music/loading_music.ogg`), while `NswosStageSelect.lua` plays `START_MUSIC` un-preloaded right before scene replacement.
- **Design (#9):**
  1. Preload `START_MUSIC` before `NswosStageSelect` confirm (or ensure it finishes cleanly) and in `LoadLayer::preloadAudio()` / `LoadLayer::playBGM()`, play `LOADING_MUSIC` (`Audio/Music/loading_music.ogg`) via `SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOADING_MUSIC, true)` (respecting `nswos::options::isBGMEnabled()` / voice settings so it plays audibly on entry to the loading screen and stops cleanly when battle BGM starts in `GameLayer`).

### 5.3 Character Kits, Animations & Hitboxes — Items #2, #3, #4, #6, #11

#### Item #2: `MenmaUnmasked` Skill 5 Duration
- Inspect `/Users/zero/Downloads/1/Sprite Character V13/UNMASKED MENMA/Kimimaro/Kimimaro.xml` `skill05` vs `Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml`:
  - Restore the impact/timing pauses (`setDelay`) and complete `Kurama` attack sequence (including `MenmaUnmasked_Skill05_*`, `Kurama_01..26` with proper pacing, explosion Mon/effect if present in `MenmaUnmasked`, and longer `Kurama_27..32` combo barrage) so Skill 5 lasts the full cinematic duration rather than cutting off quickly. Verify all referenced frames/Mons/Audio exist in `MenmaUnmasked` and pass `narsen check MenmaUnmasked --strict`.

#### Item #3: `Code` Skill 1–5 Alignment & Frame Order
- **Frame Order (`Code.xml`):** Reorder `skill01`, `skill02`, `skill03`, `skill04`, and `skill05` (`CodeUltimate`) `<f>` entries to follow their true animation sequence (`Skill01_01..15`, `Skill02_01..26`, `Skill03_01..27` skipping missing 13/14 cleanly, `Skill04_01..29`, `CodeUltimate_01..44`), retaining attack boxes, sound cues, `findTarget`/`setTransport` / `setCharge` mechanics, damage, and cooldowns. (Builder decides exact placement of `setAttackBox`/`setSound`/`setCommand` events aligned to the reordered key poses.)
- **Vertical & Horizontal Pivot Normalization (`Code*.plist`):** Fix the large negative Y `offset` values (`-55.5` .. `-164.5`) and oversized source sizes so each frame's drawn feet/bottom baseline (`opaque_bot_y`) matches `Code_Idle_01` (keeping `X` centered cleanly on torso like `realign_frames.py`), preventing Code from teleporting upward/downward mid-skill. Add a `Code` test case to `tools/tests/test_frame_alignment.py`.

#### Item #4: `ShindenSasuke` Hitbox & Reach
- In `Classes/Core/Shinobi/ShindenSasuke.hpp`, override `getAttackReach(bool front)` using `getDrawnAttackReach(front)` bounded by tight per-state caps (`MIN(drawn, ...)`, following `Toneri.hpp` / `Raikage3.hpp`), specifically tightening `State::NATTACK` (e.g. front `~64–72px`, back `~28–32px`) and reasonable skill caps (`skill01..05`).
- In `Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml`, lower `nAttack` `<p type="attackRangeX">` from `140` to melee range (`32`–`48`, builder call tuned with drawn extent) so `ShindenSasuke` cannot strike distant targets with basic attacks or wide blank-canvas frames.

#### Item #6: `ObitoRikudou` Replacement (`/Users/zero/Downloads/Obito Rikudou`)
- Import cleanly via `./tools/narsen import "/Users/zero/Downloads/Obito Rikudou" --unit "Element/Jiraiya/Jiraiya.xml=ObitoRikudou" --replace` (cleaning legacy `<animation>` tags, stripping `Walk` `addHP`/`setCounter` cheats, renaming `Jiraiya_*` frames, `Samba.xml` projectile → `ObitoRikudouSamba.xml` / namespace, and `Audio/Tobi/*.wav` → `Audio/ObitoRikudou/*.ogg` registered in `Audio/list.xml`, repacking MaxRects ≤ 2048).
- Preserve `CharacterRegistry.h` transform chain `ObitoRikudou -> ObitoZetsu` (`setTransform=40` at end of `skill05` if the new pack lacks `setTransform`, matching `AGENTS.md` §9) and `LoadLayer` form preloading.
- Keep existing `ObitoRikudou` NSWOS portraits (`hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, `OugisNSWOS/ObitoRikudou_CutIn.png`).
- **Skill Icons:** Process `/Users/zero/Downloads/Obito Rikudou/Skill01..05.png` through `tools/make_skill_icons.py` (checking visual sharpness from `44x44`; if clean/acceptable with NSWOS ring at `176x176`, ship them; if badly pixelated/non-compliant with SOP §3.5, pause or refine per SOP before shipping).

#### Item #11: Base Sasuke (`ImmortalSasuke`) Skill 5 Amaterasu Target Tracking
- Update `ImmortalSasuke.xml` `skill05` / `Resources/Unit/Mon/ImmortalSasukeEmsAmaterasu.xml`:
  - Replace static `Effect` behaviour with `FakeItachi` behaviour (`findTarget` + `setTransport`) — or target-seeking velocity/snap in `Monster` (`ImmortalSasukeEmsAmaterasu`) — so when Sasuke & Itachi unleash Amaterasu, the black flame spawns onto/chases the active enemy target instead of remaining stationary at Sasuke's cast coordinates.

### 5.4 Game Modes: Musou (3 min) & 1vs1 Reworks — Items #7 & #8

#### Shared Single-Screen Helper & Countdown Clock (`Classes/GameLayer.cpp`, `Classes/GameOver.cpp`)
- Generalize the `s_GameMode == GameMode::Training` single-screen boundary checks in `GameLayer::computeCameraBounds` and `GameLayer::getArenaBoundsX` (and camera pan/clamp behavior) into `GameLayer::isSingleScreenMode()` covering `Training`, `Musou`, and `OneVsOne`, centered around `kTrainingArenaCenterX`.
- **Elapsed vs Countdown Time Integrity (`GameOver.cpp:185`):** `BattleRuntimeSystem::updateGameTime()` MUST keep incrementing `_minute`, `_second`, and `_totalTime` (elapsed seconds) so `GameOver::listResult()`'s integrity check (`(_minute * 60 + _second) == getGameLayer()->getTotalTime()`, plus `resultScore` division by `_totalSecond`) never triggers an exit or division-by-zero at `00:00`. For `Musou` and `OneVsOne` (180s match duration), only the HUD `gameClock` label formats `remaining = MAX(0, 180 - totalTime)` (`03:00` → `00:00`).

#### Item #7: Musou Mode (`Classes/GameMode/Impl/Musou.hpp`, `Classes/Core/Warrior/Flog.hpp`, `Classes/HudLayer.cpp`, `Classes/GameOver.cpp`)
- **Rules & Level Progression (per Screenshot Image 1):**
  - Player starts at **Lv 1** (`0` EXP, normal Lv 1 HP/NAttack; `LV2`/`LV4` Ougi buttons start locked), **Gear disabled** (`gd.enableGear = false`), **no towers** (`setTower(false, false)`), **no enemy Hero COMs** in `onInitHeros()` (only the selected `Role::Player` on `Group::Konoha`).
  - Killing frogs awards standard `+10 EXP` (`+12` for Naruto/SageNaruto) and `+10` coin via `HPBar::loseHP()`, naturally leveling the player during the 3-minute survival run so Ougi 1 (Lv 2) and Ougi 2 (Lv 4) unlock mid-match (`EXP` bar visible on Image 1).
- **Frog Waves (10 per Wave, Single-Screen Edges):**
  - Initial wave + periodic wave every `8.0s` (capping active alive frogs at **`12`** max, spawning up to `5` on the left edge and `5` on the right edge of the 1-screen arena `kTrainingArenaCenterX ± (halfSpan - margin)`). *(Resolved call: cap active flogs at 12 and spawn every 8s so a Lv 1 hero is challenged without infinite frame-lock stunlock.)*
  - Left edge uses `KotetsuFlog` (blue Konoha ninja sprites) and right edge uses `FemalePainFlog` (red Akatsuki ninja sprites), **both** instantiated on `Group::Akatsuki` (red HP bars, hostile to the player, matching Image 1). Stock flog stats; override `Flog::setAI()` detection range in `GameMode::Musou` so spawned frogs actively pursue the player across the full 1-screen width instead of ignoring targets > `64px` away.
- **Timer & Win/Defeat Conditions:**
  - `3-minute` (`180s`) countdown: when elapsed `totalTime >= 180`, trigger `onGameOver(true)` (**Victory**). If the player dies before `00:00`, set `enableReborn = false` and trigger `onGameOver(false)` (**Defeat / Game Over**).
- **HUD Layout (Image 1) & Pause Access (`Classes/HudLayer.cpp`):**
  - Hide top-center team score pill (`killBg`/`KonoLabel`/`AkaLabel`/`_vsLabel`), hide `_shopMenu` (gear is disabled), hide top-right `minimap`, `deadIcon`/`deadLabel`, and small `killIcon`.
  - Replace top-right with the Musou kill badge (dark ink splatter backdrop + `Resources/UI/NSWOS/hud/skull.png` + bold red frog-kill counter reading `currPlayer->_flogNum`, updated live from `HPBar::loseHP`) plus a clickable `03:00` countdown clock positioned cleanly beside/below it. Wire tapping the top-right Musou badge/clock (as `pauseNenu`, alongside Android hardware Back) to open the Pause menu so Pause remains reachable without the minimap.
- **Musou `GameOver` Scoring (`Classes/GameOver.cpp`):**
  - Because `Musou` has `0` hero kills (`killNum == 0`, `akatsukiKill + konohaKill == 0 == totalKills` passes line 341 safely), update `GameOver::listResult()` when `s_GameMode == GameMode::Musou`: base coin reward and performance rank (`S/A/B/C`) on `currPlayer->_flogNum` (`frog kills`) + survival duration rather than `realKillNum = 0`.

#### Item #8: 1vs1 Mode (`Classes/GameMode/Impl/1v1.hpp`, `Classes/GameLayer.cpp`, `Classes/HudLayer.cpp`)
- **Rules:**
  - **Towers & Flogs Disabled:** `setTower(false, false)`, `skipInitFlogs = true`, `setFlog(false, false)`.
  - **Single-Screen Arena & Center Face-Off:** Lock camera/bounds via `isSingleScreenMode()` around `kTrainingArenaCenterX`. Spawn player (`Konoha`, facing right at `(1460, 80)`) and COM opponent (`Akatsuki`, facing left at `(1610, 80)`), and respawn fallen combatants on their center-screen side after **`3s`** (`_spawnPoint` already set to `1460`/`1610`). *(Resolved call: `3s` respawn keeps the 3-minute duel active.)*
  - **Starting State:** **Lv 6** (`setLV(6)` / `EXP = 2500` + `changeHPbar()` stat/UI updates, Ougi 1 & 2 unlocked immediately with `removeOugisMark` + `setCKRLose`) and **5000 starting gold** (`setCoin(5000)` + update `coinLabel`) for both player and COM (gear shop remains enabled).
  - **3-Minute Timed Highest-Kill Win (`180s` countdown):** Display `03:00` → `00:00` on `gameClock` while keeping elapsed `_minute`/`_second`/`totalTime` accurate for `GameOver.cpp:185`. When `totalTime >= 180`, compare `player->getKillNum()` vs `com->getKillNum()`: `playerKills > comKills` → `onGameOver(true)`, `playerKills < comKills` → `onGameOver(false)`; on equal kills, higher HP% wins (`playerHpPct >= comHpPct`). *(Resolved call: HP% tiebreaker avoids arbitrary loss on 0–0 or tied score.)*

### 5.5 UI Fixes: HUD Bars, Scoreboard & Start Button — Items #10, #12, #13

#### Item #10: HP Bar & Chakra Bar Slanted Fill (`Classes/HudLayer.cpp`, `Resources/UI/NSWOS/hud/`)
- **Design:** Align `_hpFill` and `status_expbar` inside `status_bar` (`panel.png`, `748x206`):
  - Preferred clean implementation (verify visually via generated PNG preview / unit check): set exact parallelogram geometry & `setSkewX` (matching `panel.png`'s `16px/13px` HP slant and `11px/13px` EXP slant with full left/right endpoints `x0=272..720` HP and `x0=240..608` EXP — **or** carve transparent trough windows in `panel.png` and draw `_hpFill`/`status_expbar` behind the bevel layer `z=29 < z=30` so the gold frame crisply masks every corner even mid-drain). Reposition `hpLabel` and `expLabel` cleanly right-aligned within/beside the inner border so text does not obscure the bar's beveled corner.

#### Item #12: Scoreboard Header vs Column Overlap (`Classes/HudLayer.cpp`)
- Fix `drawColumn` in `HudLayer::rebuildScoreboard()`:
  - Separate `hdr` (`KONOHA` / `AKATSUKI`) and `K D F ITEMS` horizontally (either move `kX` rightwards clear of `"AKATSUKI"` width while tightening `statPitch`, **or** place `KONOHA` / `AKATSUKI` centered/left on its own header sub-row `y` slightly above `K D F ITEMS`, keeping vertical row heights comfortably within the modal inner frame).

#### Item #13: Start Button Vertical Position (`lua/ui/SelectLayer.lua`)
- Raise `startMenu` in `SelectLayer` from `u(34)` to `u(50)` (`~16` scaled units higher) so the bottom edge of `select/start` clears rounded screen corners & gesture navigation bars while keeping comfortable clearance below `UNDO` at `u(122)`.

---

## 6. Left to the Builder

- **Builder Calls (Minor Details):**
  - Exact `<e type="setDelay">`, `<e type="setAttackBox">`, and `<e type="setSound">` frame indices after reordering `Code.xml` Skills 1–4.
  - Exact 1v1 respawn seconds (`3s` suggested for 3-minute timed duel) and HP%-based tiebreaker when 1v1 ends tied on kills.
  - Exact pixel offsets / `zOrder` layering (`skewX` vs hollowed `panel.png` mask) verified on cropped composite preview of HUD panel at 100%, 50%, 0%.
  - Exact coordinate spacing for Scoreboard `hdr` vs `K D F` checked at narrowest `winSize` aspect ratios (16:9 & 20:9).
  - Inspecting upscaled `ObitoRikudou` `44x44` skill icons at `176x176` with NSWOS rings; flagging to user if pixelation requires ChatGPT SOP §3.5 regeneration.
