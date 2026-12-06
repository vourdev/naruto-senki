# E2E UI, Hero & Gameplay Fixes (2026-12-06) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Fix the 5 reported E2E UI/gameplay/animation bugs (Scoreboard collision & close button, transformed Ougi skill 4/5 readiness sync, Wi-Fi Battle popup-style cards, Wi-Fi Join Room 4th digit entry, Konan animation/audio remap) and replace Minato Hokage with `/Users/zero/Downloads/MINATO HOKAGE` (merged Reaper Death Seal + smooth KCM transition + regenerated skill icons for `MinatoHokage` and `MinatoEdoKcm`), then verify and build the release APK on `main`.

**Architecture:** Six cleanly scoped tasks spanning Cocos2d-x C++ HUD (`HudLayer.cpp`, `ActionButton.cpp`, `CharacterBase.cpp`, `MinatoHokage.hpp`), Lua online lobby (`OnlineWifiLayer.lua`), sprite/XML/audio assets (`Konan`, `MinatoHokage`, `MinatoEdoKcm`), and ChatGPT (`Project > Narsen`) generated UI cards & skill icons processed through `tools/make_skill_icons.py` and verified with `./narsen check --strict`, `luac -p`, and `tools/tests`.

**Tech Stack:** Cocos2d-x 2.2 (C++), Quick-Cocos2d-x (Lua 5.1 / `luac`), Python 3 (`unittest`, Pillow, NumPy, `import_lib.py`, `narsen_lint.py`, `make_skill_icons.py`), `ego-browser` (ChatGPT `Project > Narsen`), Gradle Android Release Build (`./narsen build --release`).

**Spec:** `docs/superpowers/specs/2026-12-06-e2e-ui-hero-fixes-design.md`

## Global Constraints
- Follow `/Users/zero/Projects/NARSEN/AGENTS.md` strictly: pure NSWOS UI only (no legacy UI assets), preserve locked `Resources/Select/Anko_half.png`, never copy outside XML/plist/audio manually without importer normalization/namespacing (`AGENTS.md §9`).
- All character skill icons (`Resources/UI/{Hero}_skill1..5.png`) must follow `AGENTS.md §3.5`: 3-part reference collage (Style UI Skill + S1..S5 in-game peak frames + per-slot detailed descriptions), effect-only tiles (no character faces/rings/text), sliced via `tools/make_skill_icons.py` to `176x176`.
- All UI card regeneration (`online/panel_create.png`, `online/panel_join.png`) must upload visual references (`options/panel.png` + popup dialog style) rather than text-only prompting (`AGENTS.md §3.4`).
- Every Lua edit must pass `luac -p`; every unit/asset edit must pass `./narsen check <Hero> --strict` and `./narsen sync`; `main` release merge must pass `./narsen check --all`, `tools/tests`, and `./narsen build --release`.

## Review Focus
1. **Transformed hero losing or faking Ougi lock/flash:** Transforming via `skill05` (`Borushiki -> BorutoTBV`, `MinatoHokage -> MinatoEdoKcm`, `NarutoHokage -> NarutoBaryon`, `NarutoKuramaLink -> FinalNaruto -> NarutoRikudou`) must keep LV2/LV4 locks consistent and update `_hdIconSprite` dim/bright + `_ougiRing`/`_ougiAura` immediately without spurious unlock flashes.
2. **Android IME predictive buffer / look-alike char drop on Join Room:** Typing lowercase, `0/O/1/I/L`, spaces, or 4th character on Android `Cocos2dxEditBoxDialog` (`kEditBoxInputFlagSensitive`) must never silently drop the 4th valid digit or auto-trigger `startSearch()` mid-edit.
3. **Scoreboard overflow on max-length names + `[DEAD]` + 6 gears:** Long hero names (`MINATO HOKAGE`, `UZUMAKI BORUTO (YOU)`) + 6 bought items + `[DEAD]` tag in 4v4 must fit inside each column without overlapping `K/D/F`, items, center divider, or `[X]` button.
4. **Konan & Minato Case-Sensitive Android Paths + Global Frame Uniqueness:** Every `<f>`, `setSound`, `setMon`, `setBullet` reference in `Konan.xml` and `MinatoHokage.xml` must match ASCII case-exact OGGs in `Audio/list.xml` and unique frame prefixes in `CCSpriteFrameCache`.
5. **MinatoHokage -> MinatoEdoKcm Transform Offset & Footprint Continuity:** Casting `MinatoHokage` `skill05` (`setTransform=40`) into `MinatoEdoKcm` must align anchor/foot baseline, unit height (`attackRangeY`), and golden KCM aura transition without sudden vertical snapping or HP bar clipping.

---

### Task 1: Scoreboard Two-Line Row Layout & Inner `[X]` Close Button

**Files:**
- Modify: `projects/NarutoSenki/Classes/HudLayer.cpp:2458-2521, 2585-2707`

**Interfaces:**
- Modifies `HudLayer::openScoreboardModal()` and `HudLayer::rebuildScoreboardRows()` (`ScoreboardFrame`, `_scoreboardTitleClock`, `_scoreboardHeaderScore`).

- [ ] **Step 1: Reposition `[X]` close button and header clock inside `openScoreboardModal()`**

Update `HudLayer.cpp` (`openScoreboardModal` lines ~2472-2511) so `closeItem` sits cleanly inside the top-right inner bevel corner (`x = frame.inRight - kCloseSz * 0.5f + 4.0f`, `y = headerY`) using `kCloseSz = 22.0f`, and shift `_scoreboardTitleClock` anchor-right to `closeX - kCloseSz * 0.5f - 8.0f` so the timer and `[X]` never collide. Keep `dividerY = headerY - 12.0f`.

- [ ] **Step 2: Convert `rebuildScoreboardRows()` player rows to two-line cards**

Update `HudLayer.cpp` (`rebuildScoreboardRows` lines ~2585-2707):
- Keep `avatar` vertically centered on the left (`avSz = MIN(rowH - 10.0f, 34.0f)`), text region starting at `textLeft = colLeft + avSz + 10.0f`, width `textMaxW = colW - (textLeft - colLeft) - 6.0f`.
- **Top line (`yTopLine = ryMid + rowH * 0.21f`):** Draw hero name + ` (YOU)` / ` [DEAD]` clamped smoothly via horizontal scale check (`MIN(baseScale, textMaxW / rawWidth)`) so no name ever truncates harshly or crosses column bounds.
- **Bottom line (`yBotLine = ryMid - rowH * 0.21f`):** Draw `K` (`kill_icon` + value), `D` (`dead_icon` + value), `F` (`frog_icon` + value) evenly spaced in the left 54% of `textMaxW`, and right-align up to 6 bought gear icons in the remaining right 46%. Align column sub-headers (`K`, `D`, `F`, `ITEMS`) on `contentTop` directly above those exact X coordinates (or drop cramped overlapping `K/D/F` header labels if redundant alongside the icons, keeping `KONOHA` / `AKATSUKI` crisp).

- [ ] **Step 3: Compile-check / lint C++ syntax cleanly**

Run: `cd /Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul && python3 projects/NarutoSenki/tools/narsen check --all` (and verify clean compile during release/debug build task).

---

### Task 2: Active Skill 4 & 5 Readiness Sync Across All Transformed Characters

**Files:**
- Modify: `projects/NarutoSenki/Classes/ActionButton.cpp:82-135, 687-717, 774-832`
- Modify: `projects/NarutoSenki/Classes/ActionButton.h:53-60`
- Modify: `projects/NarutoSenki/Classes/HudLayer.cpp:1674-1690, 1783-1853`
- Modify: `projects/NarutoSenki/Classes/CharacterBase.cpp:4434-4483`
- Modify (if ring/aura contrast tuned): `projects/NarutoSenki/tools/make_ougi_fx.py`, `Resources/UI/ougi_ring.png`, `Resources/UI/ougi_aura.png`

**Interfaces:**
- Adds `void ActionButton::resetOugiTransitionState()` (clears `_ougiWasReady` before a silent form sync).
- Ensures `HudLayer::updateSkillButtons()` synchronizes `skill4Button` / `skill5Button` lock + readiness after frame swap.

- [ ] **Step 1: Trace and fix `ActionButton::applyIconFrame()` & `syncOugiReadiness()`**

In `ActionButton.cpp`:
- Update `applyIconFrame()` so changing frames on `_hdIconSprite` or base `Sprite` immediately propagates current `getColor()` and `getOpacity()`, and ensure `syncOugiReadiness()` uses high-contrast dimming (`ccc3(115, 115, 115)` when charging vs `ccWHITE` when ready) so ready vs charging state is unmistakable at a glance.
- Add `resetOugiTransitionState()` on `ActionButton` to prevent spurious ready flash animations when `CharacterBase::setTransform()` or `Hero::reborn()` reloads icons.

- [ ] **Step 2: Synchronize `skill4Button` & `skill5Button` inside `HudLayer::updateSkillButtons()` and `getOugisEnable()`**

In `HudLayer.cpp`:
- In `HudLayer::getOugisEnable(bool isCKR2)`: outside `GameMode::Training`, enforce both chakra threshold AND unlock gate (`player->getLV() >= 2 || player->_isCanOugis1` for Ougi 1; `player->getLV() >= 4 || player->_isCanOugis2` for Ougi 2).
- In `HudLayer::updateSkillButtons()`:
  - Call `updateSpecialSkillButtons()` AND unlock/sync `skill4Button` & `skill5Button` (unless explicitly locked by a stance like `NarutoKuramaLink` `_isOnlySkillLocked`).
  - Swap `skill4` / `skill5` frames (`updateOugiButtonInfo`), call `btn->resetOugiTransitionState()`, call `setCKRLose(false)` & `setCKRLose(true)` **after** frame swap so `setProgressMark()` / `syncOugisOverlays()` always reflects the post-transform hero state, and guard `CustomHUD` alignment with `syncOverlays()`.
- Verify `CharacterBase::setTransform()` (`CharacterBase.cpp:4473-4482`) orders `setHP/CKR` state updates cleanly before calling `updateSkillButtons()` once (instead of calling `setCKRLose` while `Hero::setID` triggers an intermediate `updateSkillButtons()` with mismatched state).

- [ ] **Step 3: Audit all transform heroes' `skill04`/`skill05` XML & C++ readiness hooks**

Verify every hero in `CharacterRegistry::getTransformTarget` (`BorutoTBV`, `NarutoBaryon`, `NarutoRikudou`, `FinalNaruto`, `MinatoEdoKcm`, `SasukeRinnegan`, `ObitoZetsu`, `KawakiAdult`, `KabutoSageMode`, `MomoshikiImmortal`, `SageHashirama`, `DanzoAwakened`, `MadaraUchiha`, `MadaraSixPaths`, `SageNaruto`, `RikudoNaruto`, `SageJiraiya`, `RockLee`) has valid `_skill4`/`_skill5` buttons and icons (`Resources/UI/<Hero>_skill4.png` / `_skill5.png`).

---

### Task 3: Regenerate Wi-Fi Battle Cards in NSWOS Popup Dialog Style & Fix Join Room 4th Digit Bug

**Files:**
- Modify: `projects/NarutoSenki/Resources/UI/NSWOS/online/panel_create.png`
- Modify: `projects/NarutoSenki/Resources/UI/NSWOS/online/panel_join.png`
- Modify: `projects/NarutoSenki/lua/online/OnlineWifiLayer.lua:1-245`
- Test: `projects/NarutoSenki/tools/tests/test_online_wifi.py` (new Python unit test validating `sanitizeCode` + `OnlineWifiLayer.lua` invariants)

**Interfaces:**
- `OnlineWifiLayer:buildCodeBoxes(cx, y)`, `OnlineWifiLayer:setCode(code, submitted)`

- [ ] **Step 1: Prepare visual reference collage & generate popup-matched Wi-Fi cards via ChatGPT `Project > Narsen`**

Build reference collage from `Resources/UI/NSWOS/options/panel.png` + `media_1796546772031_81b0a7bc.jpg` (NSWOS Pause popup dialog) showing the exact matte charcoal slate interior (`#23272E`), silver-grey double bevel border, and subtle top-right / bottom-left swirl ornaments. Open `ego-browser` -> ChatGPT `Project > Narsen`, upload collage, and generate clean 2D NSWOS `panel_create` and `panel_join` cards (`646x858` aspect `3:4`, **zero gold frame, zero AI medallion/red cloud clutter**, clean header zone & slate popup dialog matching `options/panel.png`). Resize/verify transparency cleanly into `Resources/UI/NSWOS/online/panel_create.png` and `panel_join.png` and inspect visually.

- [ ] **Step 2: Fix `OnlineWifiLayer.lua` code box Android IME & submit flow + align typography to new cards**

In `lua/online/OnlineWifiLayer.lua`:
- Update `addPanel` / caption colors (`nswos.COLORS.text` / warm off-white & subtle slate divider `OnlineUi.divider`) so text fits the dark slate popup cards cleanly.
- Fix `OnlineWifiLayer:buildCodeBoxes(cx, y)`:
  - Set `edit:setInputFlag(kEditBoxInputFlagSensitive)` + `kEditBoxInputModeSingleLine` + `edit:setMaxLength(16)` so Android `Cocos2dxEditBoxDialog` does not apply predictive composing buffering or prematurely block trailing characters.
  - Put `edit` on full hit-area z-layer (`z = 8` with transparent/subtle inset or reliable touch routing above decorative sprites) while rendering the 4 crisp `buttons/icon` tiles cleanly (`label` + `underline`).
  - Update `sanitizeCode(text)` to return `(code, hadInvalid)` where `hadInvalid` flags stripped `0/O/1/I/L` or non-alphanumeric chars; show explicit status error `'0, O, 1, I, L cannot be used'` in `_status` when characters are stripped so digit rejection is never silent.
  - In `registerScriptEditBoxHandler` and `setCode(code, submitted)`: ONLY invoke `self:startSearch()` when `event == 'return'` (`submitted == true` and `#code == 4`) or when tapping the `SEARCH` button — never auto-fire `startSearch()` mid-`'changed'` event when `CCEditBoxImplAndroid` emits `changed -> ended -> return` back-to-back. Reset `self._searching = false` if user edits the code again after a failed/idle state.

- [ ] **Step 3: Write failing test & verify Lua syntax + tests**

Create `tools/tests/test_online_wifi.py` testing `OnlineWifiLayer.lua` (`kEditBoxInputFlagSensitive`, `startSearch` not called unconditionally on `'changed'`, `0/O/1/I/L` feedback, asset existence/dimensions of `panel_create.png` & `panel_join.png`), run `luac -p projects/NarutoSenki/lua/online/OnlineWifiLayer.lua`, and run `python3 -m unittest discover -s projects/NarutoSenki/tools/tests`.

---

### Task 4: Fix Konan V8 Animations, Unused Effects, and Case-Exact Audio

**Files:**
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Konan/Konan.plist` & `Konan.png` (via `pack-sprites` / sheet rebuild cleanly from extracted frames)
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Konan/Konan.xml`
- Modify/Create: `projects/NarutoSenki/Resources/Unit/Mon/Konan_Mon2.xml`, `KonanPaperRain.xml`, `Konan_Mon4.xml` (if `Mon4..7` lance projectile activated)
- Modify (if needed): `projects/NarutoSenki/Resources/Audio/Konan/*.ogg` & `Resources/Audio/list.xml`
- Test: `projects/NarutoSenki/tools/tests/test_konan_kit.py` (or check via `narsen_lint.py` test)

- [ ] **Step 1: Audit Konan plist frames & audio mismatches**

Verify all files in `Resources/Audio/Konan/` vs `Konan.xml`, `Konan_Mon2.xml`, and `KonanPaperRain.xml` by running `./narsen check Konan --strict`. Inspect `Konan_Mon1..8`, `Konan_Skill01`, `Konan_Skill03`, `Konan_Skill10`, `Konan_Skill11`, `Konan_Float_01..03`, `Konan_Walk_01`.

- [ ] **Step 2: Generate smooth V8 `Konan_Walk_01..04` wing-glide frames & remap `Konan.xml`**

- Generate clean 4-frame `Konan_Walk_01..04` gliding/wing-flap cycle matching `Konan_Walk_01`'s exact V8 pixel style, anchor (`0.5, 0`), and canvas alignment (using `Konan_Walk_01` + subtle wing/paper-cape flap interpolation, verified on contact sheet so no jitter/jumping occurs), and repack `Konan.plist` + `Konan.png` (≤ 2048x2048, format 2, no duplicate names).
- Remap `Konan.xml`:
  - `Idle`: smooth wing hover (`Konan_Idle_01..04` + optional reverse loop `03, 02`)
  - `Walk`: smooth 4-frame wing glide (`Konan_Walk_01..04`) with movement steps
  - `skill02`: replace duplicate `NAttack_08..11` loop with distinct cast pose (`Konan_Skill03_01..02` / forward cast + `Konan_Mon2` explosive paper pillar & `Konan_Mon4..7` piercing paper lance bullet `Konan_Mon4`)
  - `skill04`: angelic paper-wing dash (`Konan_Skill10_01` -> `Konan_Skill11_01..06` with properly timed `setChargeB`/`setAttackBox` hits + piercing lance VFX)
  - `skill05`: Shikigami Paper Rain (`Konan_Skill03_01..04` gather -> `Konan_Skill01_01..05` dispersion into paper storm -> spawn `KonanPaperRain` -> `Konan_Skill01_05..01` reform, removing duplicate `NAttack_08..11`)
- Fix every `setSound` path in `Konan.xml`, `Konan_Mon2.xml`, and `KonanPaperRain.xml` to existing lowercase/exact `OggS` Vorbis files in `Resources/Audio/Konan/` and ensure `Resources/Audio/list.xml` lists every file.

- [ ] **Step 3: Visually inspect Konan contact sheet & run `./narsen check Konan --strict`**

Render animated contact strip per action (`Walk`, `nAttack`, `skill01..05`) to PNG, inspect via `read_file`, and confirm `./narsen check Konan --strict` reports 0 errors and 0 warnings.

---

### Task 5: Replace `MinatoHokage` Sprite/Kit from `/Users/zero/Downloads/MINATO HOKAGE` & Align Transform to `MinatoEdoKcm`

**Files:**
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/MinatoHokage/MinatoHokage.xml` (+ `.plist`/`.png` shards)
- Create/Update Mon/Projectile: `projects/NarutoSenki/Resources/Unit/Projectile/MinatoHokage_YKF.xml`, `MinatoHokage_Ssk.xml`, `Resources/Unit/Mon/MinatoHokage_JibakuEX.xml` (removing/cleaning unused legacy MinatoHokage mon/bullet if orphaned)
- Modify: `projects/NarutoSenki/Resources/Audio/MinatoHokage/*` & `Resources/Audio/list.xml`
- Modify: `projects/NarutoSenki/Classes/Core/Shinobi/MinatoHokage.hpp`
- Modify (if entry transition/height/anchor tuned): `projects/NarutoSenki/Resources/Unit/Ninja/MinatoEdoKcm/MinatoEdoKcm.xml`

- [ ] **Step 1: Import & merge `Jugo` (base Minato) + `Kimimaro` (`skill05` Shiki Fujin + KCM bridge) via `import_lib.py` / `./narsen import`**

- Use `tools/import_lib.py` / `./narsen import` cleanly with namespace `MinatoHokage_`:
  - Base actions (`Idle`, `Walk`, `Hurt`, `AirHurt`, `KnockDown`, `Float`, `Dead`, `nAttack`, `skill01..04`, `skill12`) from `/Users/zero/Downloads/MINATO HOKAGE/Element/Jugo/Jugo.xml` (+ `Jugo_Skill`, `Bullet/YKF.xml`, `Bullet/Ssk.xml`, `Monster/JibakuEX.xml`).
  - `skill05` (Ougi 2): import 21-frame **Shiki Fujin (Reaper Death Seal)** from `/Users/zero/Downloads/MINATO HOKAGE/Element/Kimimaro/Kimimaro.xml` + golden KCM transformation transition frames (`Kimimaro_Skill10_01..04` golden KCM cloak awakening right before `<e type="setTransform">40</e>`), plus `skill10`/`skill11` KCM stance sprites for `spBuff 17` (`skill03`) and post-seal blitz.
  - Decode/repack all sheets into MaxRects `<= 2048x2048` format-2 atlases matching `LoadLayer::perloadCharIMG` (`MinatoHokage.plist`, `MinatoHokage_2..`, `MinatoHokage_Skill.plist`), transcode all referenced `.wav`/`.mp3` SFX from `/Users/zero/Downloads/MINATO HOKAGE/Audio/Jugo/` into valid `OggS` Vorbis `.ogg` files with ASCII names under `Resources/Audio/MinatoHokage/`, and register them in `Resources/Audio/list.xml`.
  - Sanitize stat ranges (verify damage `< 100000`, cooldowns `> 0`, no `setCounter`/cheat heal in `Idle`).

- [ ] **Step 2: Update `MinatoHokage.hpp` & smooth `MinatoHokage -> MinatoEdoKcm` transition**

- Inspect `MinatoHokage.hpp` AI/buff logic: update `MinatoHokage` stance handling (`skill03` `spBuff 17` -> golden blitz `skill10/11/12` vs `cBuff 18`) and AI skill ranges/priorities so both manual player and COM AI use the new `skill01..05` kit reliably without `HiraishinMark` null/missing assumptions if `skill01` is now projectile kunai teleport strike (`YKF`).
- Check vertical anchor & HP bar `attackRangeY` (`80`) and foot alignment between `MinatoHokage` final `skill05` golden KCM transition frames (`MinatoHokage_Skill10_*`) and `MinatoEdoKcm` `Idle_01` so `setTransform()` reads as a continuous golden KCM transformation.

- [ ] **Step 3: Verify via contact sheets & `./narsen check MinatoHokage --strict` + `MinatoEdoKcm --strict`**

Render Minato Hokage + Shiki Fujin + KCM transition contact sheet, inspect with `read_file`, and verify 0 errors on `./narsen check MinatoHokage --strict` and `./narsen check MinatoEdoKcm --strict`.

---

### Task 6: Regenerate `MinatoHokage` & `MinatoEdoKcm` Skill Icons (`AGENTS.md §3.5`), Merge & Release Build

**Files:**
- Modify: `projects/NarutoSenki/Resources/UI/MinatoHokage_skill1..5.png`
- Modify: `projects/NarutoSenki/Resources/UI/MinatoEdoKcm_skill1..5.png`

- [ ] **Step 1: Build labeled reference collages (`Style UI Skill` + `S1..S5` in-game peak frames)**

- Collage A (`MinatoHokage`): `BijuuNaruto_skill1.png` (NSWOS style reference) + extracted peak frames from new `MinatoHokage` `skill01` (Hiraishin Kunai Dash Slash), `skill02` (Hiraishin Rasengan Drop), `skill03` (Golden Chakra Aura Awakening), `skill04` (Rasengan Burst Dash), `skill05` (Shiki Fujin / Reaper Death Seal Spirit).
- Collage B (`MinatoEdoKcm`): `BijuuNaruto_skill1.png` + extracted peak frames from `MinatoEdoKcm.xml` `skill01..skill05` (Golden Flash Kunai Teleport, KCM Rasengan Slam, Golden Chakra Barrage, Giant Bijuu/Odama Rasengan, Kurama Avatar / Tailed Beast Bomb Barrage).

- [ ] **Step 2: Generate 5-tile sheets via ChatGPT `Project > Narsen` (`ego-browser`) & process with `tools/make_skill_icons.py`**

- Upload Collage A & Collage B in fresh `Project > Narsen` chats with explicit per-slot skill descriptions (`AGENTS.md §3.5`, pure jutsu VFX/weapons/spirits only, `#FFFFFF` solid background, no faces/heads/rings/text).
- Process each generated sheet via:
  ```bash
  python3 projects/NarutoSenki/tools/make_skill_icons.py MinatoHokage raw_assets/branding/skill_icons/MinatoHokage_icons_raw.png --slots 1,2,3,4,5
  python3 projects/NarutoSenki/tools/make_skill_icons.py MinatoEdoKcm raw_assets/branding/skill_icons/MinatoEdoKcm_icons_raw.png --slots 1,2,3,4,5
  ```
- Inspect all 10 output `176x176` icons visually against the in-game peak frames and remove temporary collage/scratch files.

- [ ] **Step 3: Full Verification, Sync, Release APK Build & Final Report (`AGENTS.md §8`)**

1. Run `luac -p` on all modified Lua files (`lua/online/OnlineWifiLayer.lua`).
2. Run `python3 -m unittest discover -s projects/NarutoSenki/tools/tests`.
3. Run `./narsen check --all` (0 errors) + `--strict` checks on `Konan`, `MinatoHokage`, `MinatoEdoKcm`, `Borushiki`, `BorutoTBV`.
4. Run `./narsen sync`.
5. Merge/commit cleanly on `main`, then run `./narsen build --release` to produce `narutosenki-release.apk` and report exact APK file size and `shasum -a 256` hash (plus test on connected device/emulator if available, and `adb emu kill` afterward if emulator is launched).
