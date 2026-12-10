# E2E Bugfixes & Roster Update (Batch 2) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Resolve all 8 E2E gameplay/animation/HUD/navigation defects (`Code`, `ModeMusou`, `Mode1v1`, `Back`, `ShindenSasuke`, `MenmaUnmasked`, `NarutoHokage`/`NarutoBaryon`, `ObitoRikudou`) and swap `MechaNaruto` for `TobiramaRoninSamurai` next to `PainRoninSamurai`.

**Architecture:** Fix animation/hitbox/pivot defects at their XML/plist/C++ sources (`Code`, `NarutoBaryon` `Record2.plist` collision recovery, `ShindenSasuke` kick boxes, `MenmaUnmasked` custom meteor lifetime/spawn, `ObitoRikudou` pre-orb targeting/CC); unify single-screen containment and no-base-retreat rules under `GameLayer::isSingleScreenMode()` for `Musou` & `1v1`; standardize 1-step-back UI and Android keypad handling across all scenes; and execute the transactional importer + NSWOS UI + SOP §3.5 pipeline for `TobiramaRoninSamurai` while purging `MechaNaruto`.

**Tech Stack:** Cocos2d-x v2 (C++17), Lua 5.1 (`luac`), Python 3 (`unittest`, Pillow, `tools/narsen`, `tools/build_nswos_ui.py`, `tools/make_skill_icons.py`, `tools/ai_profile.py`), Gradle NDK release build.

**Spec:** `NarutoSenki-Blacksoul/docs/superpowers/specs/2026-12-10-e2e-bugfixes-part2-design.md`

## Global Constraints

- Working directory for all `tools/`, `Classes/`, `lua/`, `Resources/`: `NarutoSenki-Blacksoul/projects/NarutoSenki/`.
- All `.plist` atlases must pack within `<= 2048x2048` using consecutive shard names (`{H}.plist`, `{H}_2..N`); global frame names must be unique.
- All modified `attackRangeX` stats require regenerating `Classes/Data/AiProfiles.h` via `python3 tools/ai_profile.py`.
- All audio files must be genuine `OggS` Vorbis registered in `Resources/Audio/list.xml` with case-exact ASCII paths.
- Pure NSWOS UI only: never generate legacy UI files (`Resources/Select/*`, etc.); never alter locked `Resources/Select/Anko_half.png`.
- Cocos2d-x v2 uses `Vec2` aliased to `CCPoint` which lacks `Vec2::ZERO`; always write `Vec2(0, 0)`.
- Strict zero-emulator policy: never boot Android emulators or run `./narsen test`. Final gate requires `luac -p`, `python3 -m unittest discover -s tools/tests`, `./tools/narsen sync`, `./tools/narsen check --all --strict`, and `./tools/narsen build --release`.

## Review Focus

- **1VS1 Mirror Match Undo Cleanup (`Task 3`):** Picking the same hero for 1P and COM, then pressing Undo once clears `_com1Select` while keeping 1P's pick badge intact and `_pickStack` consistent.
- **Modal Stack Hardware Back Isolation (`Task 4`):** Pressing Android Back when an overlay (`_mapSelectLayer`, `OptionsOverlay`, `PauseLayer`, `GearLayer`) sits above a parent layer dismisses only the top overlay and does not bubble to exit/pop the parent scene.
- **Musou Coin Suppression & Clone Kill Credit (`Task 2`):** Earning gold or scoring kills via clones/summons in `ModeMusou` keeps `coinLabel` hidden while still updating `_musouKillLabel`.
- **Restored `Record2` & Normalized `Code` Frame Integrity (`Task 7`, `Task 8`):** Every frame referenced by `Code.xml` and `NarutoBaryon.xml` has valid `>16px` rects, zero `{0,0}` entries, and grounded `bot_y` pivots.
- **`MechaNaruto` Purge / 144-Slot Roster Alignment (`Task 9`):** Removing `MechaNaruto` and inserting `TobiramaRoninSamurai` beside `PainRoninSamurai` keeps zero orphan references across C++/Lua/tools and keeps Page 5 at exact 24 slots without shifting Page 6.

---

### Task 1: Single-Screen Arena Containment, Musou Frog Pursuit, & 1VS1 COM Anti-Retreat

**Files:**
- Modify: `Classes/CharacterBase.h:774-960`
- Modify: `Classes/CharacterBase.cpp:28-45, 445-489, 5835-5875, 6120-6186, 6268-6280`
- Modify: `Classes/Core/Warrior/Flog.hpp:148-224`
- Modify: `Classes/Core/Shinobi/GenericShinobi.hpp:144-156, 435-498`
- Modify: `Classes/GameMode/Impl/1v1.hpp:70-135`
- Create: `tools/tests/test_mode_arena_and_ai.py`

**Interfaces:**
- Uses: `GameLayer::isSingleScreenMode()` (`GameLayer.cpp:266-271`) and `GameLayer::getArenaBoundsX(GameLayer *, float &minX, float &maxX, float margin)` (`GameLayer.cpp:298-306`).
- Produces: Unified single-screen X-clamping and base-retreat suppression in `CharacterBase`; continuous full-arena player tracking (ignoring player `_isInvincible` / `!_isVisable` drop and disabling left lane walk in Musou) in `Flog::setAI`.

- [ ] **Step 1: Write failing regression tests for single-screen arena & AI containment**

Create `tools/tests/test_mode_arena_and_ai.py` testing:
1. `CharacterBase.cpp` X-clamp in `update()` and `setPosition()` gates on `GameLayer::isSingleScreenMode()` (and includes `Role::Flog` in `Musou`), plus `stepBack()`/`stepBack2()`/`stepOn()` respect single-screen bounds instead of `isTrainingMode()` only.
2. `CharacterBase.h` `isInBaseXRange`, `aiShouldBackOff`, and `needBackToTowerToRestoreHP` return `false` whenever `GameLayer::isSingleScreenMode()` is true (disabling COM retreat-to-tower healing in `1v1`).
3. `Flog.hpp` in `isSingleScreenMode()` uses full-arena search range (e.g. `1200`), retains `_mainTarget` during player `_isInvincible`/`!_isVisable`, and never falls back to blind `Vec2(-1, 0)` walking in `Musou`.
4. `GenericShinobi.hpp` `aiSightRange()` returns full arena visibility when `GameLayer::isSingleScreenMode()` is true.

- [ ] **Step 2: Run test to verify it fails**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_mode_arena_and_ai -v`
Expected: FAIL (currently checks only `GameMode::Training` / `isTrainingMode()` and drops target on `_isInvincible`).

- [ ] **Step 3: Update `CharacterBase.h` and `CharacterBase.cpp` for `isSingleScreenMode()`**

In `Classes/CharacterBase.cpp`:
- Update `update()` (`L448-452`) and `setPosition()` (`L480-486`), `getUnitWallX()` (`L37-40`), `Gear12` flicker (`L2221`), `setMove()` (`L2588`), `stepBack()` (`L6173-6184`), `stepBack2()` (`L6268-6279`), and `stepOn()` (`L6121-6158`) to clamp `minX`/`maxX` via `GameLayer::getArenaBoundsX()` whenever `GameLayer::isSingleScreenMode()` is true (including `isFlog()` in `Musou` so frogs stay inside the screen).
- Update `CharacterBase::findEnemyBy()` (`L5836-5875`) with optional/single-screen-aware handling (or add dedicated Musou flag/search range so `Flog` still acquires invincible/invisible player targets as `_mainTarget` in `GameMode::Musou`, while `acceptAttack` damage checks keep respecting `_isInvincible`).

In `Classes/CharacterBase.h`:
- Replace `if (isTrainingMode()) return false;` with `if (GameLayer::isSingleScreenMode()) return false;` in `isInBaseXRange()`, `aiShouldBackOff()`, `needBackToTowerToRestoreHP()`, and `needBackToDefendTower()`.

- [ ] **Step 4: Update `Flog.hpp` and `GenericShinobi.hpp`**

In `Classes/Core/Warrior/Flog.hpp`:
- When `GameLayer::isSingleScreenMode()` is true: keep `_mainTarget` active even if `_mainTarget->_isInvincible || !_mainTarget->_isVisable` (`L152`, only drop if `DEAD` or same group); search full arena (`notFindHero(1200)`); and if `_mainTarget` is temporarily null in `Musou` (e.g. player mid-respawn), stand ready/idle or sweep center instead of walking off-screen left.
In `Classes/Core/Shinobi/GenericShinobi.hpp`:
- Update `aiSightRange()` (`L146`) to return full arena reach (`kAttackRange` / `640.0f`) when `GameLayer::isSingleScreenMode()` is true, and ensure `findEnemy2By` (`CharacterBase.cpp:5939`) searches full single-screen span (`640.0f`) in `OneVsOne` so COM never drops into lane `stepOn()`.
- Also verify `Mode1v1::onCharacterInit()` (`Classes/GameMode/Impl/1v1.hpp`) places COM visibly facing Player inside the single-screen center without corner spawns.

- [ ] **Step 5: Run tests to verify pass**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_mode_arena_and_ai -v`
Expected: PASS

- [ ] **Step 6: Commit**

```bash
git add projects/NarutoSenki/Classes/CharacterBase.h projects/NarutoSenki/Classes/CharacterBase.cpp projects/NarutoSenki/Classes/Core/Warrior/Flog.hpp projects/NarutoSenki/Classes/Core/Shinobi/GenericShinobi.hpp projects/NarutoSenki/Classes/GameMode/Impl/1v1.hpp projects/NarutoSenki/tools/tests/test_mode_arena_and_ai.py
git commit -m "fix(modes): lock Musou frogs and 1v1 COM inside single-screen arena"
```

---

### Task 2: Mode Musou Top-Right Kill Badge & HUD Cleanup

**Files:**
- Modify: `Resources/UI/NSWOS/hud/musou_skull.png`
- Modify: `Classes/HudLayer.cpp:495-590, 748-810, 1080-1105` (and coin popup/visibility sites)
- Modify: `tools/build_nswos_ui.py` (if `musou_skull.png` canvas changes -> regenerates `Classes/UI/NswosAssets.h`, `lua/ui/NswosAssets.lua`)
- Test: `tools/tests/test_ui_layout_fixes.py`

**Interfaces:**
- Produces: Re-authored `Resources/UI/NSWOS/hud/musou_skull.png` (zero wasted left/top margin, jagged black splatter + crimson swirl + white skull/crossbones matching Image 1 at `scratch/image1_musou_corner.png`), bold red outlined `_musouKillLabel`, top-center `gameClock`, hidden `miniLayer` & `coinLabel` in `GameMode::Musou`.

- [ ] **Step 1: Inspect Image 1 proportions & extend `tools/tests/test_ui_layout_fixes.py`**

Add failing tests in `tools/tests/test_ui_layout_fixes.py`:
- `test_musou_hud_splatter_and_hide_coin_minimap`: verify `Resources/UI/NSWOS/hud/musou_skull.png` has no large blank left/top margin (`bbox_left <= 15`, `bbox_top <= 10`, top-right splatter fills upper-right quadrant cleanly); verify `HudLayer.cpp` hides `coinLabel` (even across `setCoin`/`updateCoin` calls) and `miniLayer` when `s_GameMode == GameMode::Musou`, positions `gameClock` at top-center (`winWidth / 2`), and preserves `resolveKillCredit` -> `updateMusouKills` wiring (`HPBar.cpp`).

- [ ] **Step 2: Run test to verify it fails**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_ui_layout_fixes -v`
Expected: FAIL (`musou_skull.png` has 59px left padding, `coinLabel` & `miniLayer` not hidden in Musou, `gameClock` still at top-right).

- [ ] **Step 3: Craft `Resources/UI/NSWOS/hud/musou_skull.png` matching Image 1 & update `NswosAssets`**

Using Pillow / clean vector rasterization against reference `/Users/zero/.gemini/antigravity/brain/0dccb802-925a-4e1c-a8bd-29cc27246624/scratch/image1_musou_corner.png`:
- Author `musou_skull.png` (`~220x190` flush top-right transparent PNG): jagged sumi-e ink splatter with radial tendrils + deep crimson inner ring/arc, crisp clean white skull with crossbones positioned in the upper core, leaving clean dark ink backdrop beneath the skull for the red digit.
- Visually verify `musou_skull.png` via `read_file`.
- Run `python3 tools/build_nswos_ui.py` (or sync `NswosAssets.h`/`.lua`) if pixel dimensions changed.

- [ ] **Step 4: Update `Classes/HudLayer.cpp` Musou HUD layout & visibility guards**

In `Classes/HudLayer.cpp`:
- Under `if (s_GameMode == GameMode::Musou)`:
  - Size `skullItem` generously to match Image 1 (~`winHeight * 0.28f` visual height, flush `(1, 1)` at `(winWidth, winHeight)`).
  - Style `_musouKillLabel` as bold red (`ccc3(215, 25, 25)` or stylized crimson with white contrast outline/shadow via `create`/`enableShadow`/`NSWOS` bitmap or crisp bold font at `~26–28pt` scale) centered inside the lower black ink splatter directly beneath the skull.
  - Move `gameClock` to top-center (`Vec2(winWidth / 2, _killScoreY)` with anchor `(0.5f, 0.5f)`).
  - Hide `coinLabel` (`coinLabel->setVisible(false)`) and skip creating/showing `miniLayer` (`L748+`) when `s_GameMode == GameMode::Musou`.
  - Guard `setCoin` / `updateCoin` / `layoutShopButton` in `HudLayer.cpp` so `coinLabel` never becomes visible in Musou even when killing frogs awards gold internally.

- [ ] **Step 5: Run tests & visually inspect rendered result**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_ui_layout_fixes -v`
Expected: PASS

- [ ] **Step 6: Commit**

```bash
git add projects/NarutoSenki/Resources/UI/NSWOS/hud/musou_skull.png projects/NarutoSenki/Classes/HudLayer.cpp projects/NarutoSenki/Classes/UI/NswosAssets.h projects/NarutoSenki/lua/ui/NswosAssets.lua projects/NarutoSenki/tools/tests/test_ui_layout_fixes.py
git commit -m "fix(musou): match top-right splatter kill badge and hide coin/minimap"
```

---

### Task 3: Mode 1VS1 COM Selection UX, Undo Null Reset, & Mirror Matches

**Files:**
- Modify: `Classes/SelectLayer.h:14-24`
- Modify: `Classes/GameMode/IGameModeHandler.hpp:250, 297-335`
- Modify: `lua/ui/SelectLayer.lua:65-80, 195-210, 435-645`
- Modify: `lua/ui/SelectButton.lua:160-226`
- Test: `tools/tests/test_ui_layout_fixes.py`

**Interfaces:**
- Uses: `SelectLayer:showComPreview(heroId)` (`SelectLayer.lua`), `SelectLayer:setCom1Select(str)` (`Classes/SelectLayer.h`).
- Produces: `_comPreviewHero` field on `SelectLayer` tracking single-tap COM hover state cleanly; mirror-match bypass in `SelectButton:click()` when `is1v1Mode and _playerSelect and not _com1Select`; `nullptr` normalization on empty `const char*` in `SelectLayer.h`.

- [ ] **Step 1: Add failing test in `tools/tests/test_ui_layout_fixes.py` covering 1v1 selection, Undo, & mirror match**

Assert:
- `SelectLayer.h` setters (`_playerSelect`, `_com1Select`, `_com2Select`, `_com3Select`) convert `""` -> `nullptr` and `IGameModeHandler.hpp` checks non-empty strings.
- `SelectLayer.lua` tracks `_comPreviewHero` separately from `self.selectHero`, `showMapSelect()` promotes `_comPreviewHero` (not `self.selectHero`) to `_com1Select` when 1P is confirmed, and `row0Y` reclaims the skipped team bar height in `is1v1Mode`.
- `SelectButton.lua` allows clicking a picked 1P card during COM pick in `is1v1Mode`, and `onUndoSelect` clears `_com1Select` without stripping 1P's `_playerSelect`.

- [ ] **Step 2: Run test to verify it fails**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_ui_layout_fixes -v`
Expected: FAIL

- [ ] **Step 3: Fix `SelectLayer.h` & `IGameModeHandler.hpp` empty-string handling**

Add a `normalizeSelectArg(const char *var)` helper in `Classes/SelectLayer.h:16-19` (`return (var && var[0] != '\0') ? var : nullptr;`) used by `setSelectHero`, `setCom1Select`, `setCom2Select`, and `setCom3Select`, and guard `selectLayer->_com1Select[0] != '\0'` in `Classes/GameMode/IGameModeHandler.hpp`.

- [ ] **Step 4: Fix `SelectLayer.lua` & `SelectButton.lua` 1VS1 COM preview, mirror match, Undo, & layout**

In `lua/ui/SelectLayer.lua`:
- Initialize `self._comPreviewHero = nil`.
- In `setSelected(btn)` when `self._playerSelect` is already set and `not self:noComSelect()` (COM phase): set `self._comPreviewHero = chosen` on single tap (`clickTime == 1`) and `self._com1Select = chosen` + clear `_comPreviewHero = nil` on confirm (`clickTime == 2`).
- In `onUndoSelect()`: reset `self._comPreviewHero = nil` whenever undoing COM or 1P, and if a card was mirror-picked (same button appears earlier in `_pickStack`), keep the card marked/locked for 1P (`_greyMask` intact) until 1P is undone too.
- In `showMapSelect()`: if `self.is1v1Mode and self._playerSelect and not self._com1Select and self._comPreviewHero`, lock `self._com1Select = self._comPreviewHero` and call `self:setCom1Select(self._comPreviewHero)`.
- Set `row0Y = (self.enableCustomSelect and not self.is1v1Mode) and u(152) or u(188)` (`L72`).
In `lua/ui/SelectButton.lua`:
- Allow `self._selectLayer.is1v1Mode and self._selectLayer._playerSelect and not self._selectLayer._com1Select` to bypass `self._isAviable == false` on click (`L165`) and handle idempotent `spriteToGrey()` (`_greyMask` check) + safe mirror `unpick()`.

- [ ] **Step 5: Run `luac -p` and tests to verify pass**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && luac -p lua/ui/SelectLayer.lua && luac -p lua/ui/SelectButton.lua && python3 -m unittest tools.tests.test_ui_layout_fixes -v`
Expected: PASS

- [ ] **Step 6: Commit**

```bash
git add projects/NarutoSenki/Classes/SelectLayer.h projects/NarutoSenki/Classes/GameMode/IGameModeHandler.hpp projects/NarutoSenki/lua/ui/SelectLayer.lua projects/NarutoSenki/lua/ui/SelectButton.lua projects/NarutoSenki/tools/tests/test_ui_layout_fixes.py
git commit -m "fix(1v1): confirm previewed COM on Start, fix Undo nulling, and allow mirror matches"
```

---

### Task 4: Global 1-Step Back Navigation Across All Screens & Android Hardware Back

**Files:**
- Modify: `Classes/SelectLayer.h`, `Classes/SelectLayer.cpp`
- Modify: `Classes/Constants/UiFlowKeys.hpp`
- Modify: `../../tools/tolua++/game/NarutoSenki.pkg` & regenerated/updated Lua binding `Classes/Lua/LuaNarutoSenki.cpp` (verify exact binding path during execution)
- Modify: `Classes/StartMenu.h`, `Classes/StartMenu.cpp`, `Classes/UI/NswosOptions.hpp`
- Modify: `Classes/UI/GameModeLayer.h`, `Classes/UI/GameModeLayer.cpp`
- Modify: `Classes/GameLayer.h`, `Classes/GameLayer.cpp`, `Classes/PauseLayer.h`, `Classes/PauseLayer.cpp`, `Classes/GearLayer.h`, `Classes/GearLayer.cpp`, `Classes/GameOver.h`, `Classes/GameOver.cpp`
- Modify: `lua/ui/NswosSelect.lua`, `lua/ui/SelectLayer.lua`, `lua/ui/SkillLayer.lua`
- Modify: `lua/online/OnlineMenu.lua`, `lua/online/OnlineWifiLayer.lua`, `lua/online/RoomLayer.lua`, `lua/online/OnlineSelectLayer.lua`
- Test: `tools/tests/test_ui_layout_fixes.py` (or `tools/tests/test_back_navigation.py`)

**Interfaces:**
- Produces: `SelectLayer::backToModeSelect()` (`lua_call_func` target / `backToModeSelect()` in `SelectLayer.lua`), `UiFlowKeys::kBackToModeSelect`, hardware `keyBackClicked()` / Lua `onKeypad` handlers on all interactive screens.

- [ ] **Step 1: Write failing tests in `tools/tests/test_back_navigation.py` for 1-step Back routing & keypad coverage**

Assert:
- `NswosSelect.lua` & `SelectLayer.cpp` `keyBackClicked()` route Back to Mode Selection (`backToModeSelect` / `GameModeLayer`), NOT `StartMenu`.
- `SelectLayer.lua:showMapSelect()` passes `showBack = true` with an `onCancel` closing `_mapSelectLayer`.
- Every interactive C++ layer (`StartMenu`, `GameModeLayer`, `GameLayer`, `PauseLayer`, `GearLayer`, `GameOver`) calls `setKeypadEnabled(true)` and overrides `keyBackClicked()`; `StartMenu` closes `OptionsOverlay` first or triggers `nswos::createConfirmDialog` for quitting.
- Every interactive Lua layer (`SkillLayer`, `OnlineMenu`, `OnlineWifiLayer`, `RoomLayer`, `OnlineSelectLayer`) registers `onKeypad` (`enableKeypad(true)`) returning cleanly 1 screen up.

- [ ] **Step 2: Run test to verify it fails**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_back_navigation -v`
Expected: FAIL

- [ ] **Step 3: Wire `SelectLayer -> GameModeLayer` Back & Offline Stage Select UI Back**

- Expose `GameModeLayer::create()` (or `SelectLayer::enterModeSelect()`) via `NarutoSenki.pkg` / `LuaNarutoSenki.cpp` (check exact Lua bridge file in `Classes/`).
- Update `UiFlowKeys::kBackToModeSelect` (`SelectLayer::keyBackClicked()` calls `backToModeSelect()`).
- In `lua/ui/SelectLayer.lua` & `lua/ui/NswosSelect.lua`: replace `backToStartMenu()` with `backToModeSelect()` which closes `layer._mapSelectLayer` if open (`setKeypadEnabled(true)`), otherwise cleans up `_G.mode`/intro audio and replaces scene with `GameModeLayer` via `TransitionFade`. Pass `showBack = true` and `onCancel` callback in `SelectLayer:showMapSelect()`.

- [ ] **Step 4: Enable Android Hardware Back (`keyBackClicked` / `onKeypad`) Across All Menus & Battle Overlays**

- `StartMenu.cpp`: `setKeypadEnabled(true)` in `onEnter()`, `setKeypadEnabled(false)` in `onExit()`; in `keyBackClicked()`, close `OptionsOverlay` if open, else show `nswos::createConfirmDialog` confirming app exit via `onExitCallBack()`. Also give `OptionsOverlay` clean outside/Back dismissal.
- `GameModeLayer.cpp`: `setKeypadEnabled(true)` on `onEnter()`, override `keyBackClicked()` -> `backToMenu(nullptr)`.
- `GameLayer.cpp`, `PauseLayer.cpp`, `GearLayer.cpp`, `GameOver.cpp`: enable keypad and route `keyBackClicked()` cleanly 1 step back (`GameLayer` opens Pause only if no modal overlay active; `PauseLayer` calls `onResume(nullptr)`; `GearLayer` calls `onResume(nullptr)`; `GameOver` runs exit confirmation/back handler), restoring keypad cleanly when modals close.
- `lua/ui/SkillLayer.lua`, `lua/online/OnlineMenu.lua`, `lua/online/OnlineWifiLayer.lua`, `lua/online/RoomLayer.lua`, `lua/online/OnlineSelectLayer.lua`: enable `onKeypad` with `key == "back"` matching their exact UI Back handlers (`SkillLayer:onCancel()`, `online_backToStartMenu()`, `online_backToModeMenu()`, `RoomLayer` close `_mapSelectLayer` or `online_backToOnlineMenu()`, `OnlineSelectLayer` `online_backToOnlineMenu()`). Ensure modal dismiss resets parent keypad focus without double-triggering.

- [ ] **Step 5: Run `luac -p` and `test_back_navigation` to verify pass**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && luac -p lua/ui/SelectLayer.lua lua/ui/NswosSelect.lua lua/ui/SkillLayer.lua lua/online/OnlineMenu.lua lua/online/OnlineWifiLayer.lua lua/online/RoomLayer.lua lua/online/OnlineSelectLayer.lua && python3 -m unittest tools.tests.test_back_navigation -v`
Expected: PASS

- [ ] **Step 6: Commit**

```bash
git add projects/NarutoSenki/Classes/ projects/NarutoSenki/lua/ NarutoSenki-Blacksoul/tools/tolua++/ projects/NarutoSenki/tools/tests/test_back_navigation.py
git commit -m "fix(nav): route SelectLayer Back to ModeSelect and enable hardware Back across all screens"
```

---

### Task 5: ShindenSasuke Kick Hitbox & ObitoRikudou Skill 4 Auto-Aim Black Orb

**Files:**
- Modify: `Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml`
- Modify: `Classes/Core/Shinobi/ShindenSasuke.hpp:13-25`
- Modify: `Resources/Unit/Ninja/ObitoRikudou/ObitoRikudou.xml:295-360`
- Modify: `Resources/Unit/Projectile/ObitoRikudouSamba.xml` (or convert to `Unit/Mon/ObitoRikudouSamba.xml` + `Classes/Core/Projectile/`)
- Modify: `Classes/Data/AiProfiles.h` (via `python3 tools/ai_profile.py`)
- Modify: `tools/tests/test_pain_ronin_and_sasuke_xml.py` & `tools/tests/test_obito_kit.py`

**Interfaces:**
- Produces: Kick `setAttackBox` events + calibrated `nAttack` reach on `ShindenSasuke`; pre-orb `findTarget` + target-aligned facing + effective `ObitoRikudouSamba` hitbox/CC on `ObitoRikudou` `skill04`.

- [ ] **Step 1: Add failing assertions in `test_pain_ronin_and_sasuke_xml.py` and `test_obito_kit.py`**

- In `test_pain_ronin_and_sasuke_xml.py`: assert `ShindenSasuke.xml` `nAttack` has a `<e type="setAttackBox">` in the kick segment (`NAttack_08..11` / after `Kick.ogg` and before `NAttack_14`), and `ShindenSasuke::getAttackReach(true)` for `NATTACK` accommodates close kick & sword drawn contact (`>= 96.0f`).
- In `test_obito_kit.py`: assert `ObitoRikudou.xml` `skill04` invokes `<e type="setCommand">findTarget</e>` **before** `<e type="setBullet">ObitoRikudouSamba</e>` (or `setMon`) and before blind `setChargeB` overshoot (`<= 120` or post-`findTarget`), and `ObitoRikudouSamba` delivers full targeted damage & CC (`Mon` with `attackRangeX >= 50` or registered targeting `Bullet`).

- [ ] **Step 2: Run tests to verify failure**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_pain_ronin_and_sasuke_xml tools.tests.test_obito_kit -v`
Expected: FAIL

- [ ] **Step 3: Inspect `ShindenSasuke_NAttack_*` & `ObitoRikudou_Skill041_*` bounding boxes and fix XMLs/C++**

- Inspect `ShindenSasuke` `nAttack` frame rects in `ShindenSasuke*.plist`. Add `<e type="setAttackBox">n_hit</e>` at the kick impact frames (`NAttack_09`/`NAttack_10`), set `attackRangeX` appropriately (keeping back reach `<= 32.0f` in `ShindenSasuke.hpp` to prevent behind-the-back hits, while allowing full close/front blade reach e.g. `MIN(drawn, front ? 115.0f : 32.0f)`).
- Inspect `ObitoRikudou.xml` `skill04`: place `<e type="setCommand">findTarget</e>` and `<e type="setCommand">setTransport</e>` (or target-facing alignment without flying past the target) at the start of Phase 1 before the black orb charges/spawns, trim excess blind `setChargeB` overshoot (`580 -> targeted / short approach`), and convert `ObitoRikudouSamba` to spawn via `setMon` (`Effect` behaviour in `Unit/Mon/ObitoRikudouSamba.xml` after removing `Unit/Projectile/ObitoRikudouSamba.xml`, updating any Mon refs cleanly) — OR register a custom `ObitoSambaBullet` — so `ObitoRikudouSamba` spawns at target ground height and triggers full damage + `f_hit` hitstun at close range! Confirm via `./tools/narsen check ObitoRikudou --strict` & `ShindenSasuke --strict`.
- Regenerate `Classes/Data/AiProfiles.h` via `python3 tools/ai_profile.py`.

- [ ] **Step 4: Run tests & `narsen check --strict`**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen check ShindenSasuke --strict && ./tools/narsen check ObitoRikudou --strict && python3 -m unittest tools.tests.test_pain_ronin_and_sasuke_xml tools.tests.test_obito_kit tools.tests.test_ai_profile -v`
Expected: PASS, 0 errors, 0 warnings.

- [ ] **Step 5: Commit**

```bash
git add projects/NarutoSenki/Resources/Unit/Ninja/ShindenSasuke projects/NarutoSenki/Classes/Core/Shinobi/ShindenSasuke.hpp projects/NarutoSenki/Resources/Unit/Ninja/ObitoRikudou projects/NarutoSenki/Resources/Unit/Mon projects/NarutoSenki/Resources/Unit/Projectile projects/NarutoSenki/Classes/Data/AiProfiles.h projects/NarutoSenki/tools/tests/
git commit -m "fix(combat): add ShindenSasuke kick hitbox and ObitoRikudou skill04 orb targeting"
```

---

### Task 6: MenmaUnmasked Skill 5 (Remove Rasengan & Render Full Kurama + Meteor)

**Files:**
- Modify: `Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml:340-415`
- Modify: `Resources/Unit/Projectile/MenmaUnmaskedMenmaEnd5.xml`
- Create: `Classes/Core/Projectile/MenmaMeteorBullet.hpp`
- Modify: `Classes/Core/Projectile/BulletProvider.hpp`
- Test: `tools/tests/test_ui_layout_fixes.py` (or extend `tools/tests/test_frame_alignment.py`)

**Interfaces:**
- Produces: `MenmaMeteorBullet` subclass of `Bullet` overriding `onSpawn(CharacterBase *)` to position at ground/target height (removing `+257px` Kurama-half lift and competing horizontal `+192` flight) with lifetime `>= 2.3f` seconds so all 22 `MenmaUnmasked_BijuDama_01..22` frames play through `<e type="setDetonation">0</e>`.

- [ ] **Step 1: Add failing test for MenmaUnmasked Skill 5 & meteor lifetime**

Assert:
- `MenmaUnmasked.xml` `skill05` does NOT reference `MenmaUnmaskedMenmaMaS4`.
- `BulletProvider.hpp` maps `"MenmaUnmaskedMenmaEnd5"` to `MenmaMeteorBullet`.
- `MenmaMeteorBullet.hpp` overrides `onSpawn` without `caster->getContentSize().height / 2` and schedules duration `>= 2.25f` (`>= 22 * 0.1f`).

- [ ] **Step 2: Run test to verify failure**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_ui_layout_fixes -v`
Expected: FAIL

- [ ] **Step 3: Inspect Kurama & BijuDama contact sheet + update XML and `MenmaMeteorBullet`**

- Remove `<e type="setMon">MenmaUnmaskedMenmaMaS4</e>` from `Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml` `skill05`.
- Inspect pixel bounding boxes of `MenmaUnmasked_Kurama_01..32`, `MenmaUnmasked_Skill05_01..14`, and `MenmaUnmasked_BijuDama_01..22` to confirm all Kurama frames stay within visible screen bounds (normalize extreme `+471px` vertical offset if clipped above viewport while keeping feet grounded!).
- Create `Classes/Core/Projectile/MenmaMeteorBullet.hpp` (registered in `BulletProvider.hpp`) overriding `onSpawn(CharacterBase *caster)` so `MenmaUnmaskedMenmaEnd5` spawns at `caster->getPositionX() + (caster->_isFlipped ? -offsetX : offsetX), caster->getPositionY()` (aligned cleanly to target/ground level so falling frames `01..22` sweep visibly downward from sky to ground impact without top-edge clipping) and cleans up after full `2.3s` (`22` frames at 10fps + detonation).

- [ ] **Step 4: Run tests & `./tools/narsen check MenmaUnmasked --strict`**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen check MenmaUnmasked --strict && python3 -m unittest tools.tests.test_ui_layout_fixes tools.tests.test_frame_alignment -v`
Expected: PASS, 0 errors, 0 warnings.

- [ ] **Step 5: Commit**

```bash
git add projects/NarutoSenki/Resources/Unit/Ninja/MenmaUnmasked projects/NarutoSenki/Resources/Unit/Projectile/MenmaUnmaskedMenmaEnd5.xml projects/NarutoSenki/Classes/Core/Projectile/MenmaMeteorBullet.hpp projects/NarutoSenki/Classes/Core/Projectile/BulletProvider.hpp projects/NarutoSenki/tools/tests/
git commit -m "fix(MenmaUnmasked): remove skill04 Rasengan from skill05 and render full Kurama meteor"
```

---

### Task 7: Code `nAttack` Clean Reconstruction & Skill Pivot Normalization [Opsi A]

**Files:**
- Modify: `Resources/Unit/Ninja/Code/Code.xml`
- Modify: `Resources/Unit/Ninja/Code/Code.plist`, `Code_2.plist`, `Code_3.plist`, `Code_4.plist` (plus PNGs if repacked via `tools/narsen` / helper)
- Modify: `tools/tests/test_code_kit.py`, `tools/tests/test_frame_alignment.py`

**Interfaces:**
- Produces: Non-blinking close-combat `Code.xml` `nAttack` sequence using only verified clean frames, and ground-normalized (`y ≈ 0`) pivots across `Skill01–05` & `CodeUltimate`.

- [ ] **Step 1: Visually audit every non-empty frame across `Code*.plist` via scratch contact sheet**

Render a labeled contact sheet of ALL non-empty frames in `Code.plist..Code_4.plist` (including `Code_NAttack_01/03/04/07/12`, `Code_Float_*`, `Code_AirHurt_*`, `Code_Idle_*`, `Code_Skill01..04_*`, `Code_CodeUltimate_*`) to `<artifactDir>/scratch/code_audit.png` and inspect it visually with `read_file`. Record which frames are corrupted vs clean close-combat frames vs aerial frames.

- [ ] **Step 2: Tighten failing assertions in `test_code_kit.py`**

Update `tools/tests/test_code_kit.py` to assert:
- `nAttack` uses no frames with extreme canvas mismatch (`sourceSize.width > 200`) or extreme X drift (`|offset.x| > 65`), and every `nAttack` frame is non-empty with consistent scale (`worldY` bottom `[-8, +8]`).
- All non-aerial skill frames across `skill01..05` maintain grounded feet pivots (`bot_y` variance without artificial `+20..+52px` sky shifts).

- [ ] **Step 3: Run test to verify failure**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_code_kit -v`
Expected: FAIL

- [ ] **Step 4: Reconstruct `Code.xml` `nAttack` & re-normalize `Code*.plist` pivots**

- Rewrite `Code.xml` `nAttack` cleanly using verified non-broken close-combat `Code` frames (aligned SFX + `setAttackBox` + consistent cadence, eliminating wide `574px` beam frames and `-133px` offset snaps).
- Remove the erratic manual `offset.y` lifts in `Code*.plist` (`+4..+52px`) and anchor every grounded action frame consistently at ground `y = 0` relative to `Code_Idle_01..04` silhouette scale. Verify visually via before/after contact sheet of `nAttack` and `skill01..05`!
- Keep `AiProfiles.h` in sync if `attackRangeX` changes.

- [ ] **Step 5: Run tests & `./tools/narsen check Code --strict`**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen check Code --strict && python3 -m unittest tools.tests.test_code_kit tools.tests.test_frame_alignment -v`
Expected: PASS, 0 errors, 0 warnings.

- [ ] **Step 6: Commit**

```bash
git add projects/NarutoSenki/Resources/Unit/Ninja/Code projects/NarutoSenki/Classes/Data/AiProfiles.h projects/NarutoSenki/tools/tests/test_code_kit.py projects/NarutoSenki/tools/tests/test_frame_alignment.py
git commit -m "fix(Code): rebuild clean nAttack sequence and ground-normalize skill pivots"
```

---

### Task 8: Naruto Hokage & Naruto Baryon Mode Sync (`/Users/zero/Downloads/Baryon`) + 20s Duration

**Files:**
- Modify: `Resources/Unit/Ninja/NarutoHokage/NarutoHokage.xml` & `NarutoHokage*.plist` / `.png` (if frame changes require shard repack)
- Modify: `Resources/Unit/Ninja/NarutoBaryon/NarutoBaryon.xml` & `NarutoBaryon*.plist` / `.png`
- Modify: `Classes/Core/Shinobi/NarutoHokage.hpp:4-28`
- Modify: `tools/tests/test_e2e_fixes_credits_hiruko.py:51-88`, `tools/tests/test_frame_alignment.py`

**Interfaces:**
- Produces: `NarutoHokage` and `NarutoBaryon` `nAttack` & `skill01–05` fully synced with `/Users/zero/Downloads/Baryon` (`Record2.plist` winning all collisions over `SageNaruto.plist`, `BNW_01..03` restored on `NarutoHokage`, `Skill04_01..13` & `Skill05_01..04` restored on `NarutoBaryon`), cheats removed, `kBaryonDuration = 20.0f`.

- [ ] **Step 1: Update failing test assertions in `test_e2e_fixes_credits_hiruko.py` & `NarutoHokage` duration check**

- Update `test_e2e_fixes_credits_hiruko.py`: instead of asserting `Skill04_01..13` are missing, assert **every** frame in `/Users/zero/Downloads/Baryon` `SageNaruto.xml` (`Skill04_01..80`, `Skill05_01..16`, `Baryon_Skill*`, etc.) and `Naruto.xml` (`nAttack`, `skill01..05`, including `BNW_01..03`) exists in `NarutoBaryon` / `NarutoHokage` with valid `>16px` genuine Baryon dimensions (from `Record2.plist`, NOT tiny `72x85`), grounded pivots, and `NarutoHokage::kBaryonDuration == 20.0f` + `"20s"` buff text.

- [ ] **Step 2: Run test to verify failure**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_e2e_fixes_credits_hiruko -v`
Expected: FAIL (`Skill04_01..13` currently stripped, `kBaryonDuration == 12.0f`).

- [ ] **Step 3: Re-extract colliding `Record2.plist` frames, repack `<= 2048` shards, & align `NarutoHokage`/`NarutoBaryon` XMLs**

- Extract `SageNaruto_Skill04_01..13.png` and `SageNaruto_Skill05_01..04.png` cleanly from `/Users/zero/Downloads/Baryon/Record2.png` + `Record2.plist` (verifying via contact sheet that every frame renders genuine Baryon sprites cleanly).
- Diff every action (`nAttack`, `skill01–05`) between `/Users/zero/Downloads/Baryon/Element/Naruto/Naruto.xml` vs `NarutoHokage.xml` and `SageNaruto.xml` vs `NarutoBaryon.xml`, synchronizing all legitimate frame sequences (including `BNW_01..03`, `Skill04_01..80`, `Skill05_01..16`, etc.) and repacking `NarutoHokage*.plist` / `NarutoBaryon*.plist` `<= 2048x2048` with consistent ground-aligned pivots (`y ≈ 0`). Preserve cheat removal (`addHP`/`setCounter` stripped), balanced stats/cooldowns (`balance.py`), valid `heaa.ogg` audio, and `setOugis 10`.
- Update `Classes/Core/Shinobi/NarutoHokage.hpp`: set `kBaryonDuration = 20.0f;` and update comment & `"20s"` active buff string.
- Regenerate `Classes/Data/AiProfiles.h` if ranges changed.

- [ ] **Step 4: Run tests & `./tools/narsen check --strict`**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen check NarutoHokage --strict && ./tools/narsen check NarutoBaryon --strict && python3 -m unittest tools.tests.test_e2e_fixes_credits_hiruko tools.tests.test_frame_alignment tools.tests.test_balance -v`
Expected: PASS, 0 errors, 0 warnings.

- [ ] **Step 5: Commit**

```bash
git add projects/NarutoSenki/Resources/Unit/Ninja/NarutoHokage projects/NarutoSenki/Resources/Unit/Ninja/NarutoBaryon projects/NarutoSenki/Classes/Core/Shinobi/NarutoHokage.hpp projects/NarutoSenki/Classes/Data/AiProfiles.h projects/NarutoSenki/tools/tests/
git commit -m "feat(NarutoBaryon): sync genuine Record2 frames from Baryon pack and buff duration to 20s"
```

---

### Task 9: Roster Swap — Purge `MechaNaruto` & Add `TobiramaRoninSamurai` beside `PainRoninSamurai`

**Files:**
- Delete: `Classes/Core/Shinobi/MechaNaruto.hpp`, `Resources/Unit/Ninja/MechaNaruto/`, `Resources/Audio/MechaNaruto/`, `Resources/Audio/Intro/MechaNaruto.ogg`, `Resources/Audio/Ougis/MechaNaruto_ougis.ogg`, `Resources/OugisNSWOS/MechaNaruto_CutIn.png`, `Resources/UI/MechaNaruto_skill1..5.png`, `Resources/UI/NSWOS/**/{MechaNaruto}.png`
- Create: `Classes/Core/Shinobi/TobiramaRoninSamurai.hpp` (plus any custom water-trail walk/Mon handler if needed), `Resources/Unit/Ninja/TobiramaRoninSamurai/`, `Resources/Unit/Mon/TobiramaRoninSamurai*`, `Resources/Unit/Projectile/TobiramaRoninSamurai*`, `Resources/Audio/TobiramaRoninSamurai/`, `Audio/Intro/TobiramaRoninSamurai.ogg`, `Audio/Ougis/TobiramaRoninSamurai_ougis.ogg`, `Resources/OugisNSWOS/TobiramaRoninSamurai_CutIn.png`, `Resources/UI/TobiramaRoninSamurai_skill1..5.png`, `Resources/UI/NSWOS/**/{TobiramaRoninSamurai}.png`
- Modify: `Resources/Audio/list.xml`, `Classes/Core/Provider.hpp`, `Classes/Enums/HeroEnum.h`, `Classes/Data/UnitDefines.h`, `Classes/Data/CharacterRegistry.h`, `Classes/Data/CharacterDisplayMeta.h`, `Classes/Data/AiProfiles.h`, `lua/class/basic.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/utils/utils.lua`, `tools/balance.py`, `tools/nswos_heroes.py`, `tools/build_nswos_ui.py`, `tools/user_hero_faces.json`, `Classes/UI/NswosAssets.h`, `lua/ui/NswosAssets.lua`
- Test: `tools/tests/test_ui_layout_fixes.py` (or `tools/tests/test_roster_tobirama_swap.py`)

**Interfaces:**
- Produces: Clean removal of `MechaNaruto` across every asset/code registry; playable, balanced `TobiramaRoninSamurai` registered adjacent to `PainRoninSamurai` in `lua/class/basic.lua` (`HEROLIST` Page 5) and `lua/utils/utils.lua`, passing all lint/balance/NSWOS checks.

- [ ] **Step 1: Add failing test verifying `MechaNaruto` purge & `TobiramaRoninSamurai` placement**

Create `tools/tests/test_roster_tobirama_swap.py` asserting:
- Zero `"MechaNaruto"` files/entries remain across `Resources/`, `Classes/`, `lua/`, `tools/` (excluding git history/unrelated docs).
- `"TobiramaRoninSamurai"` appears immediately next to `"PainRoninSamurai"` in `lua/class/basic.lua` (`ns.CharactersLayout`), keeping exact `144` total layout slots (`24 * 6` pages, no shift of Page 6).
- All 6 NSWOS UI assets + 5 `TobiramaRoninSamurai_skill1..5.png` icons exist with exact expected dimensions.

- [ ] **Step 2: Run test to verify failure**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest tools.tests.test_roster_tobirama_swap -v`
Expected: FAIL

- [ ] **Step 3: Purge `MechaNaruto` completely**

Remove every `MechaNaruto` asset file and unregister all `MechaNaruto` entries from `Audio/list.xml`, C++ headers/registries, Lua configs, and `tools/` files.

- [ ] **Step 4: Transactional Import of `/Users/zero/Downloads/TobiRonin` -> `TobiramaRoninSamurai`**

- Run `./tools/narsen import /Users/zero/Downloads/TobiRonin --unit "Tobirama/Tobirama.xml=TobiramaRoninSamurai"` (staging clean UTF-8 / ASCII filenames if importer needs clean mapping for `流水涟漪斩_*` or spaces `Tobirama _*` and transcoding all `.mp3`/WAV audio in `Audio/Tobirama` + `Audio/扉武` to valid `OggS` Vorbis registered in `Audio/list.xml`).
- Strip Idle `addHP`/`setCounter` cheats, fix zero cooldowns (`skill01..05` balanced using `tools/balance.py` `one_form` profile, capping `SuiRyuDan` `1000` raw dmg & multi-hit `skill05` bursts), handle `setBuff 17` / `skill10` water-trail walk cleanly (`TobiramaRoninSamurai.hpp` or Stance/GenericShinobi behavior), and inspect sprite contact sheets for clean `y ≈ 0` alignment.
- Register `TobiramaRoninSamurai` in C++ (`HeroEnum.h`, `UnitDefines.h`, `CharacterRegistry.h`, `CharacterDisplayMeta.h`, `Provider.hpp`), Lua (`lua/class/basic.lua` immediately next to `'PainRoninSamurai'` in `'MechaNaruto'`'s freed slot count, `lua/utils/utils.lua`, `lua/class/HeroDisplayConfig.lua`), `tools/balance.py`, and regenerate `Classes/Data/AiProfiles.h`.
- Check `Audio/Intro/TobiramaRoninSamurai.ogg` and `Audio/Ougis/TobiramaRoninSamurai_ougis.ogg` (valid `OggS`, using voice/ougi clip from pack).

- [ ] **Step 5: NSWOS Visual UI (`AGENTS.md` §3.4) & Skill Icons (`AGENTS.md` §3.5)**

- Fetch the DeviantArt 2D renders found via `search_web` (`DragonulRed` "Naruto Mobile Tobirama Senju (Ronin) Render" / `PutrASense1` "NZC TOBIRAMA RONIN/SAMURAI") and visually inspect transparent background, face visibility, costume consistency, and proportions against `Naruto.png` SoT (stop & ask user before ChatGPT ONLY if downloads are broken/unsuitable).
- Calibrate `tools/user_hero_faces.json` `[ex, ey, s, source]` + `tools/build_nswos_ui.py` + `tools/nswos_user_cutin.py` for `sel`, `half`, `head`, `slain`, `result/small`, and `OugisNSWOS/TobiramaRoninSamurai_CutIn.png`. Visually verify `head/TobiramaRoninSamurai.png` alongside `head/Naruto.png` SoT.
- Execute the 5-stage `AGENTS.md` §3.5 SOP for `Resources/UI/TobiramaRoninSamurai_skill1..5.png`: extract S1..S5 peak frames -> build labeled collage with NSWOS UI style -> generate via ChatGPT `Project > Narsen` (`ego-browser`) with explicit per-slot jutsu details -> slice & composite rings via `tools/make_skill_icons.py TobiramaRoninSamurai` -> clean scratch collages -> visually inspect output icons.

- [ ] **Step 6: Run tests & `./tools/narsen check TobiramaRoninSamurai --strict`**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen check TobiramaRoninSamurai --strict && python3 -m unittest tools.tests.test_roster_tobirama_swap tools.tests.test_balance tools.tests.test_ai_profile -v`
Expected: PASS, 0 errors, 0 warnings.

- [ ] **Step 7: Commit**

```bash
git add -A
git commit -m "feat(roster): remove MechaNaruto and add TobiramaRoninSamurai next to PainRoninSamurai"
```

---

### Task 10: Full-Repo Static Verification & Release APK Build (`AGENTS.md` §8)

**Files:**
- Output: `proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk`

- [ ] **Step 1: Validate all Lua syntax**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && find lua -name '*.lua' -print0 | xargs -0 -n 1 luac -p`
Expected: Exit code 0 with zero errors.

- [ ] **Step 2: Run full Python test suite**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && python3 -m unittest discover -s tools/tests`
Expected: 0 failures.

- [ ] **Step 3: Sync assets & run strict full-roster check**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen sync && ./tools/narsen check --all --strict`
Expected: `0 error(s), 0 warning(s)`.

- [ ] **Step 4: Build Release APK & compute SHA-256 (NO emulator!)**

Run: `cd NarutoSenki-Blacksoul/projects/NarutoSenki && ./tools/narsen build --release && ls -lh proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk && shasum -a 256 proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk`
Expected: `BUILD SUCCESSFUL`; report exact APK byte size and SHA-256 to user before committing/pushing final state.
