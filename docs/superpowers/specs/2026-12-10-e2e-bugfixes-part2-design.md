# E2E Bugfixes & Polish Design (Batch 2)

**Date:** 2026-12-10
**Scope:** Project (9 workstreams: 8 E2E bugfix batches + roster swap removing `MechaNaruto` and adding `TobiramaRoninSamurai` beside `PainRoninSamurai`)
**Target Repo:** `NarutoSenki-Blacksoul/projects/NarutoSenki/`

---

## 1. Intent & Why

User E2E testing on the `de041712` release APK uncovered 8 remaining gameplay, animation, hitbox, AI, HUD, and navigation issues, plus a roster update:
1. **Code** blinks during `nAttack` and floats upward inconsistently across all skills.
2. **Mode Musou** frogs run off-screen toward the corner/tower lane and vanish instead of relentlessly chasing the player; top-right kill HUD still differs from the desired splatter+skull+red-number badge and leaks minimap/coin elements.
3. **Mode 1VS1** character selection can spawn a random COM when a previewed hero isn't double-tapped or when Undo clears a slot, blocks mirror matches, and lets the COM walk off the single-screen arena into the map corner to heal.
4. **Back Navigation** jumps from Character Selection straight to `StartMenu` instead of returning to Mode Selection, offline Stage Selection lacks a UI Back button, and Android hardware Back is missing on most menus/overlays.
5. **ShindenSasuke** kick frames in `nAttack` deal zero damage.
6. **MenmaUnmasked** `skill05` renders an unintended Skill-4 Rasengan explosion over Kurama and clips/cuts off the falling & exploding meteor frames.
7. **Naruto Hokage & Naruto Baryon Mode** need strict frame alignment to the `/Users/zero/Downloads/Baryon` pack (`nAttack`, `skill01–05`), recovering the genuine `Record2.plist` opening frames that previously collided with `SageNaruto.plist`, and buffing Baryon duration from 12s to **20s**.
8. **ObitoRikudou** `skill04` fails to auto-aim and hit close-range enemies when spawning the black orb (`ObitoRikudouSamba`), only connecting during the follow-up slash.
9. **Roster Swap (`MechaNaruto` -> `TobiramaRoninSamurai`):** Remove `MechaNaruto` completely and import `TobiramaRoninSamurai` from `/Users/zero/Downloads/TobiRonin`, positioned right next to `PainRoninSamurai` in character selection.

## 2. Goals, Non-Goals, and Anti-Goals

### Goals
- Eliminate visual snapping, blinking, and inconsistent vertical drifting on `Code`, `MenmaUnmasked`, `NarutoHokage`, and `NarutoBaryon`.
- Ensure single-screen arena containment and combat-focused AI for both `ModeMusou` (frogs continuously pursue the player) and `Mode1v1` (COM cannot flee off-screen to tower-heal).
- Align Mode Musou top-right HUD visually with Image 1 while keeping the 3-minute countdown readable at top-center.
- Make `Mode1v1` opponent selection intuitive (preview confirms if Start is pressed, safe Undo, mirror match allowed).
- Standardize 1-step-back navigation (UI button + Android hardware Back) across all menus, overlays, and gameplay screens.
- Fix `ShindenSasuke` kick hitboxes and `ObitoRikudou` Skill 4 orb targeting/hitbox.
- Cleanly remove `MechaNaruto` and integrate `TobiramaRoninSamurai` (balanced, `<= 2048` atlases, ASCII `OggS` audio, DeviantArt 2D NSWOS UI, and SOP §3.5 skill icons) next to `PainRoninSamurai`, preserving the 120-hero (5-page) roster.

### Non-Goals
- Sourcing or drawing brand-new external sprite packs for `Code` (user confirmed **Opsi A**: reconstruct cleanly from existing valid atlas frames).
- Modifying non-targeted characters, locked `Resources/Select/Anko_half.png`, or generating legacy UI assets.
- Changing game mode balance outside the explicitly requested Baryon duration buff (20s), hitbox/damage repairs, and required `AiProfiles.h` sync.

### Anti-Goals
- Do **not** leave `offset.y` hacks that lift characters off ground `y = 0` mid-skill to satisfy bounding-box checks.
- Do **not** disable single-screen containment only partially in `CharacterBase` (all movement/retreat paths must share `isSingleScreenMode()`).
- Do **not** run Android emulators (`AGENTS.md` §8 strict policy).

## 3. Constraints
- Cocos2d-x atlas limits: all `.plist` textures `<= 2048x2048`, consecutive shard naming (`{Hero}.plist`, `{Hero}_2..N`), unique global frame names (`AGENTS.md` §9.3–9.4).
- All XML edits referencing `attackRangeX` require regenerating `Classes/Data/AiProfiles.h` (`python3 tools/ai_profile.py`).
- All audio must be genuine `OggS` Vorbis registered in `Resources/Audio/list.xml` with case-exact filenames.
- Pure NSWOS UI: zero legacy UI files generated; `NswosAssets.h` / `NswosAssets.lua` rebuilt if HUD textures change dimensions.
- Verification gate before completion: `luac -p`, `python3 -m unittest discover -s tools/tests`, `./tools/narsen sync`, `./tools/narsen check --all --strict` (0 errors, 0 warnings), and `./tools/narsen build --release`.

## 4. Approaches Considered & Selected

- **Pendekatan 1 (Surgical Patch):** Edit only XML action lines without touching plist pivots, patch individual `s_GameMode == OneVsOne` checks ad-hoc, and change only `SelectLayer` UI Back. Rejected because it leaves canvas/pivot mismatches intact in `Code`, leaves retreat/lane-march leaks in `CharacterBase`, and leaves Android Back broken on other screens.
- **Pendekatan 2 (Root-Cause & Contract Cleanup — Selected by User):**
  - Re-anchor & clean `Code*.plist` + `Code.xml` (`Opsi A`), restore genuine `Record2.plist` frames & bump Baryon duration to 20s, and fix `ShindenSasuke`, `MenmaUnmasked`, and `ObitoRikudou` at their XML/C++ root causes.
  - Unify single-screen containment and no-base-retreat rules under `GameLayer::isSingleScreenMode()` for `Training`, `Musou`, and `OneVsOne`.
  - Clean up `ModeMusou` HUD (`miniLayer`/`coinLabel` hidden, splatter+skull+red kill badge enlarged/trimmed in top-right, 3:00 timer moved to top-center).
  - Unify 1-step-back navigation across Lua and C++ scenes/layers.

---

## 5. Detailed Design by Workstream

### Workstream 1 — Code (`nAttack` Blink & Vertical Skill Drift) [Opsi A]
**Root Cause:**
1. In `Code*.plist`, 7 of 12 `Code_NAttack_*` entries (`02, 05, 06, 08–11`) have empty `{{0,0},{0,0}}` rects even from initial commit `a44a2c08`, and `01, 03, 04, 12` are excluded in `tools/tests/test_code_kit.py` (`BROKEN_FRAMES`). `Code.xml` currently patches `nAttack` by mixing 9 unrelated frames across 5 different `sourceSize` canvases and extreme offsets (`Code_Skill01_09` at `offset.x = -133`, `Code_Skill04_26` 574px wide).
2. Across `Skill01–05`, frames mix different `sourceSize` canvases and negative `sourceColorRect` origins, and commit `de041712` manually shifted `offset.y` upward (`+4` to `+52 px`) on 54 frames, pushing Code's feet off `y = 0` mid-skill.

**Design:**
- Visually inspect a contact sheet of **all** existing non-empty frames across `Code.plist..Code_4.plist` (including `Code_NAttack_01/03/04/07/12`, `Code_Idle_*`, `Code_Skill01_*`, `Code_Skill02_*`, `Code_Skill03_*`, `Code_Skill04_*`, `Code_CodeUltimate_*`) to identify which frames depict clean characters/close attacks vs corrupted/sheared pixels.
- Reconstruct `nAttack` cleanly using only non-corrupted close-combat Code frames with consistent silhouette scale and centered/forward-consistent horizontal anchors (removing wide beam/claw frames like `Code_Skill04_26` and `-133` offset `Code_Skill01_09`).
- Ground-normalize sprite pivots (`spriteOffset` / trimmed rects via `tools/` or plist normalization script) across `Code_NAttack_*` and `Code_Skill01–05` / `Code_CodeUltimate_*` so Code's feet consistently sit on `y ≈ 0` (keeping only true intentional aerial-jump frames lifted if visually mid-air, rather than accidental `+52px` upward shifts) while respecting `test_frame_alignment.py` bounds (`bot_y in [-55, +20]`). Keep `BROKEN_FRAMES` / `test_code_kit.py` aligned with only verified corrupted frames.

---

### Workstream 2 — Mode Musou (Frog Pursuit AI & Top-Right Kill HUD)
**Root Cause:**
1. `Flog::setAI()` (`Classes/Core/Warrior/Flog.hpp`) calls `notFindHero(0)`, which falls back to `kAttackRange = 288 px` (`CharacterBase.cpp:5868`) — smaller than the 1-screen arena width — and drops `_mainTarget` whenever the player is temporarily invincible (`_isInvincible`) or invisible during a skill (`Flog.hpp:152`). When `_mainTarget == nullptr`, `Group::Akatsuki` frogs walk left toward Konoha (`Vec2(-1, 0)`), and since `CharacterBase::update()` / `setPosition()` only clamp `getArenaBoundsX()` for `GameMode::Training`, frogs walk off the left edge to `x = 0`, stay alive, and starve `kMaxActiveFlogs = 12`.
2. In `Classes/HudLayer.cpp`, `miniLayer` (created unconditionally at L748+) and `coinLabel` (not part of `_shopMenu`, plus updated on gold gain) remain visible in Musou; `musou_skull.png` (`200x160`) has `59px` empty left / `33px` empty bottom padding and renders at only `78px` box width (`~53px` visible); and `gameClock` sits under the badge at `winHeight - 66`.

**Design:**
- **Frog AI & Bounds:**
  - Extend arena X-clamping in `CharacterBase::update()`, `CharacterBase::setPosition()`, `getUnitWallX()`, `stepBack()`, `stepBack2()`, `stepOn()`, and `setMove()` to cover `GameLayer::isSingleScreenMode()` (with safe margin for flogs inside `getArenaBoundsX`).
  - In `ModeMusou`, pass full-arena search range (e.g. `1200` or screen-width-derived range) in `Flog::setAI()`, allow Musou target tracking to **acquire and retain** the nearest opposing Hero even while that hero has temporary skill `_isInvincible` / `!_isVisable` (damage resolution in `acceptAttack` still honors invincibility as normal, while frogs keep pursuing the player everywhere on screen). Disable lane-march fallback away from the player in Musou so frogs never wander toward non-existent towers.
- **Top-Right Musou HUD & Top-Center Timer:**
  - Hide `miniLayer` and `coinLabel` in `HudLayer` when `s_GameMode == GameMode::Musou` (and guard coin/gold callbacks so `coinLabel` and `+coin` popups never reappear in Musou).
  - Re-author `Resources/UI/NSWOS/hud/musou_skull.png` (referencing `/Users/zero/.gemini/antigravity/brain/0dccb802-925a-4e1c-a8bd-29cc27246624/scratch/image1_musou_corner.png` / user's Image 1) so the texture is flush top-right with **zero** empty left/top margin: a dramatic jagged dark sumi-e ink splatter + subtle deep-crimson circular swirl halo extending ~28% of viewport height (`~90–105 pt` at 320p UI height, ~`110–125 pt` wide), topped by a crisp clean white skull & crossbones (`~28–32 pt` wide) centered in the core splatter, leaving dark splatter space directly beneath the skull for the kill counter. Run `build_nswos_ui.py` / update `NswosAssets.h` & `.lua` if asset pixel dimensions change.
  - Render `_musouKillLabel` as bold crimson-red stylized/outlined digits (`~24–28 pt` effective height, crisp white edge/stroke or high-contrast bold bitmap/TTF font matching Image 1's `"5"`) centered directly inside the dark splatter beneath the skull (`HudLayer.cpp`), keeping the splatter badge tappable to open `PauseLayer`.
  - Reposition `gameClock` to **top-center** (`Vec2(winWidth / 2, _killScoreY)` with `(0.5f, 0.5f)` anchor), occupying the space freed by hiding `killBg` / team score labels.

---

### Workstream 3 — Mode 1VS1 (COM Selection UX, Mirror Match, & Arena Lock)
**Root Cause:**
1. **Selection:** `SelectLayer.lua` already switches to green `com_select` cursor after 1P double-tap, **however**: (a) single-tapping a COM previews it on the right without setting `_com1Select`, so pressing `START` spawns a random hero (`showMapSelect()` only auto-locks `_playerSelect`, not `_com1Select`); (b) `SelectLayer:onUndoSelect()` passes `''` instead of null, and `SelectLayer.h` stores `""` raw pointer which `IGameModeHandler::initHeros()` treats as non-null (`selectLayer->_com1Select`); (c) `SelectButton:click()` sets `_isAviable = false`, blocking mirror matches.
2. **Battle COM Corner Retreat:** `CharacterBase::isTrainingMode()` only checks `GameMode::Training`. Consequently, in `GameMode::OneVsOne`:
   - `getArenaBoundsX()` clamping is never applied in `update()`/`setPosition()`/`stepBack()`/`stepOn()`.
   - `aiShouldBackOff()`, `needBackToTowerToRestoreHP()`, and `isInBaseHealZone()` stay enabled, causing COM to retreat off-screen to `x <= 304` or `x >= mapW - 304` and heal to 100% HP when `< 30%` HP or when skills are on cooldown.
   - `GenericShinobi::aiSightRange()` is limited (`128..256`) and `findEnemy2By()` stops at `kAttackRange = 288`, so COM may fall through to `stepOn()` lane march off-screen.

**Design:**
- **Selection (`SelectLayer.lua`, `SelectLayer.h`, `SelectButton.lua`, `NswosSelect.lua`):**
  - Track `self._comPreviewHero` separately from `self.selectHero` (reset to `nil` when entering COM pick after 1P confirms and on `Undo`). Tapping any hero card once during the COM step sets `self._comPreviewHero` and shows `showComPreview(heroId)`; double-tapping locks `self._com1Select`.
  - In `showMapSelect()` (when pressing `START` in `is1v1Mode`): if `self._playerSelect` is confirmed and `self._com1Select` is unset, lock `self._comPreviewHero` as `_com1Select` when non-nil; if the player never tapped a COM card (`_comPreviewHero == nil`, COM still shows `"?"`), leave `_com1Select` nil so `initHeros(1, 1)` picks a random opponent.
  - Fix `SelectLayer::setSelectHero` / `setCom1Select..3Select` (convert `""` -> `nullptr` in C++ setters and guard `strlen > 0` in `IGameModeHandler.hpp`) so `Undo` cleanly clears the slot to null instead of storing `""`.
  - Allow **mirror matches in Mode 1VS1**: keep 1P's card clickable during COM selection (do not lock 1P's card to `_isAviable = false` in `is1v1Mode`; restore card availability properly on `Undo`). Also reclaim the unnecessary `36u` vertical grid offset in `SelectLayer.lua` when `is1v1Mode` skips the team bar.
- **1VS1 Arena Lock & AI (`CharacterBase.h`, `CharacterBase.cpp`, `GenericShinobi.hpp`):**
  - Introduce/use `isSingleScreenMode()` (`Training || Musou || OneVsOne`) across `CharacterBase`:
    - Clamp horizontal movement inside `getArenaBoundsX()` in `update()`, `setPosition()`, `getUnitWallX()`, `stepBack()`, `stepBack2()`, `stepOn()`, and `setMove()`.
    - Return `false` in `needBackToTowerToRestoreHP()` and `aiShouldBackOff()` (or disable base-retreat / tower-heal `isInBaseHealZone()` cleanly) for `isSingleScreenMode()` so COM fights inside the 1-screen arena instead of fleeing to corners to heal.
    - Give COM full-arena player detection in `OneVsOne` (`GenericShinobi::aiSightRange()` / `findEnemy2By()` / hero `perform()`) so COM never falls back to blind `stepOn()` lane marching away from the battle screen. Note: when skills are on cooldown inside the arena, normal kiting (`stepBack2` clamped within arena bounds) or basic attacks should keep COM visibly engaged on screen.

---

### Workstream 4 — Global 1-Step Back Navigation (UI + Android Hardware Back)
**Root Cause:**
`SelectLayer` UI Back (`NswosSelect.lua:79`) and `SelectLayer::keyBackClicked()` (`SelectLayer.cpp:66-71`) call `backToStartMenu()`, jumping straight to `StartMenu` and skipping `GameModeLayer`. Offline `NswosStageSelect` passes `showBack = false` (`SelectLayer.lua:621`). Android hardware Back (`setKeypadEnabled(true)` + `keyBackClicked()`/`onKeypad`) is absent on `StartMenu` (Android `#else` is a no-op), `OptionsOverlay`, `GameModeLayer`, `SkillLayer`, `OnlineMenu`, `OnlineWifiLayer`, `RoomLayer`, `OnlineSelectLayer`, `GameLayer`, `PauseLayer`, `GearLayer`, and `GameOver`.

**Design:**
- Bind `GameModeLayer` (or `SelectLayer::backToModeSelect()` / `GameModeLayer::create()` in `tools/tolua++/game/NarutoSenki.pkg` + `LuaNarutoSenki` binding) and add `UiFlowKeys::kBackToModeSelect` (or update `SelectLayer` back callback `backToModeSelect()`) so UI Back & Android Back in `SelectLayer` close `_mapSelectLayer` if open, otherwise return to `GameModeLayer`.
  - Wait: check if entering `SelectLayer` from `PauseLayer` ("Return to Character Selection" -> `GameLayer::onReturnToSelect`) also works cleanly when pressing Back to `GameModeLayer`: yes, `GameModeLayer` tracks mode state and cleanly replaces scene via `TransitionFade`.
- Enable `showBack = true` + `onCancel` callback in offline `NswosStageSelect.create()` (`SelectLayer.lua:618-625`) so tapping Back on Stage Select closes the modal overlay and returns to Character Selection.
- Enable Android hardware Back (`keyBackClicked` / Lua `onKeypad`) across every interactive layer/scene to pop/close **exactly one step**:
  - `StartMenu`: if `OptionsOverlay` is open, Back closes `OptionsOverlay`; otherwise Android Back opens an exit confirmation dialog (`nswos::createConfirmDialog`) to confirm quitting cleanly via `onExitCallBack()`.
  - `GameModeLayer` -> `StartMenu`
  - `SelectLayer` -> closes `_mapSelectLayer` if open, else `GameModeLayer`
  - `SkillLayer` -> `onCancel()` (`popScene()` back to `SelectLayer`)
  - `OnlineMenu` -> `StartMenu` (`online_backToStartMenu`)
  - `OnlineWifiLayer` -> `OnlineMenu` (`online_backToModeMenu`)
  - `RoomLayer` -> closes `_mapSelectLayer` if open, else `OnlineWifiLayer` (`online_backToOnlineMenu`)
  - `OnlineSelectLayer` -> `OnlineWifiLayer` (leaves match cleanly via `online_backToOnlineMenu`)
  - `GameLayer` -> if `GearLayer` / `TrainingInspectorLayer` is open, let modal handle it; if `PauseLayer` is NOT open, opens `PauseLayer` (`onPause()`).
  - `PauseLayer` -> resumes battle (`onResume`), returning 1 step to active battle screen.
  - `GearLayer` -> `onResume()` (`closeGear()`), returning to battle.
  - `GameOver` -> triggers same return flow as its UI back button (`popScene()` -> exit to menu).
- Keep keypad focus/priority clean when overlays (like `OptionsOverlay`, `_mapSelectLayer`, `GearLayer`, `PauseLayer`, `TrainingInspectorLayer`) sit above parent layers so pressing Back once dismisses only the top-most overlay without bubbling to the underlying layer.

---

### Workstream 5 — ShindenSasuke (`nAttack` Kick Hitbox & Reach)
**Root Cause:**
In `Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml:88-99`, frames `ShindenSasuke_NAttack_06..13` (where `Audio/ShindenSasuke/Kick.ogg` plays at L91 and kicks animate on `NAttack_08..11`) contain **zero `<e type="setAttackBox">` events**. Damage is only dispatched via `CharacterBase::setAttackBox`. Additionally, `nAttack` `attackRangeX` was reduced to `36` (`ShindenSasuke.xml:73`) and `ShindenSasuke::getAttackReach(true)` (`ShindenSasuke.hpp:16-20`) clamps `State::NATTACK` front reach to `72.0f` and back reach to `32.0f`, while forward `setMove` steps (`35+18+13`) can push past very close enemies.

**Design:**
- Inspect `ShindenSasuke_NAttack_01..31` frame bounding boxes & visual weapon/kick reaches across all combo hits (punch, kick, sword slash, Eiso spear).
- Add `<e type="setAttackBox">n_hit</e>` (or appropriate hit type matching combo cadence, e.g. at peak kick contact frame(s) `NAttack_09`/`10`) right alongside the kick animation so the kick reliably applies damage & hitstun.
- Calibrate `ShindenSasuke::getAttackReach()` and `ShindenSasuke.xml` `attackRangeX` for `nAttack` so close-range kicks (`offset.x` around `-6..-12`) and drawn sword/spear strikes register cleanly in front without restoring behind-the-back phantom hits (`back` reach stays tight, front reach covers true close/drawn contact including zero-gap close-range tolerance). Regenerate `AiProfiles.h`.

---

### Workstream 6 — MenmaUnmasked (`skill05` Remove Rasengan + Full Kurama & Meteor Render)
**Root Cause:**
1. `Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml:364` explicitly spawns `<e type="setMon">MenmaUnmaskedMenmaMaS4</e>` (the Dai-Rasenringu explosion from `skill04`), drawing `617x552`/`771x667` Rasengan frames on top of `MenmaUnmasked_Kurama_20..32`.
2. `MenmaUnmasked.xml:397` spawns `<e type="setBullet">MenmaUnmaskedMenmaEnd5</e>`, which is not registered in `BulletProvider.hpp` and uses base `Bullet::create()`:
   - Base `Bullet::onSpawn` (`Bullet.hpp:105-106`) anchors Y at `casterY + caster->getContentSize().height / 2` (`+257 px` for `727x514` `Kurama_32`), pushing `BijuDama_01..04` (`worldY = 114..360`) up to `+371..+617 px` off the top of the viewport, and `setMove(+192, 2.0f)` fights `MenmaUnmaskedMenmaEnd5.xml`'s downward `22 * setMove(-9.5)`.
   - Base `Bullet` runs `setMove(..., 2.0f)` + `dealloc()` at `2.0s`, killing `MenmaUnmaskedMenmaEnd5` **before** its 22-frame (`2.2s` at 10fps) animation plays `BijuDama_21` & `BijuDama_22` explosion frames and `<e type="setDetonation">0</e>`.

**Design:**
- Remove `<e type="setMon">MenmaUnmaskedMenmaMaS4</e>` from `MenmaUnmasked.xml` `skill05` so no Rasengan effect renders during Skill 5.
- Inspect visual bounding boxes & frame rects of all `MenmaUnmasked_Kurama_01..32`, `MenmaUnmasked_Skill05_01..14`, and `MenmaUnmasked_BijuDama_01..22` frames:
  - Ensure all Kurama & Skill05 wind-up frames render cleanly within visible screen heights (grounded cleanly at `y ≈ 0`, not clipped above screen).
  - Add a dedicated `Bullet` subclass / handler in `Classes/Core/Projectile/` (registered in `BulletProvider.hpp`) — or convert to `Mon` if appropriate, wait: keeping `MenmaUnmaskedMenmaEnd5` as a custom `Bullet` subclass (like `NarutoBaryonBullet`) OR checking how `BulletProvider` handles non-2.0s projectiles cleanly: in `BulletProvider.hpp`, custom `Bullet` subclass overrides `onSpawn` / lifetime so:
    1. Spawn position starts grounded/calibrated relative to target or caster ground `baseY` (no `+257 px` half-Kurama lift, and no competing horizontal `+192` flight opposing `setMove(-9.5)` vertical drop — ensure meteor visibly descends cleanly into the target area).
    2. Lifetime exceeds the full `2.2s` animation (`22` frames + `<e type="setDetonation">0</e>`) so **all** 22 falling + impact explosion frames (`BijuDama_01..22`) render to completion before detonation cleanup.

---

### Workstream 7 — Naruto Hokage & Naruto Baryon Mode (`/Users/zero/Downloads/Baryon` Sync + 20s Duration)
**Root Cause:**
1. Current `NarutoHokage` & `NarutoBaryon` were previously imported from `/Users/zero/Downloads/Baryon`, **but** in that source pack `Element/SageNaruto/SageNaruto.plist` and `Record2.plist` collide on 17 frame names (`SageNaruto_Skill04_01..13.png` and `SageNaruto_Skill05_01..04.png`), where `SageNaruto.plist` holds stale small `72x85`/`334x150` sprites while `Record2.plist` (`4052x4091`) holds the genuine `464x291`/`492x469` Baryon animations. Earlier commits mis-loaded the small frames and then stripped `Skill04_01..13` (`abbaa243`) instead of pulling them from `Record2.plist`.
2. In `Naruto.xml` vs `NarutoHokage.xml`, `skill04` omitted `BNW_01..03` and `skill05` omitted `FakeKisame`.
3. `NarutoHokage::kBaryonDuration` (`Classes/Core/Shinobi/NarutoHokage.hpp:12`) is `12.0f` seconds (and tooltip text says `"12s"`).

**Design:**
- Extract the colliding `SageNaruto_Skill04_01..13.png` and `SageNaruto_Skill05_01..04.png` frames directly from `/Users/zero/Downloads/Baryon/Record2.png` + `Record2.plist` (plus verify every single frame of `Naruto.xml` & `SageNaruto.xml` `nAttack` and `skill01..05` against `NarutoHokage*.plist` / `NarutoBaryon*.plist`, re-slicing & repacking shards `<= 2048x2048` with `Record2.plist` taking precedence over `SageNaruto.plist` for colliding keys).
- Inspect visual contact sheets & foot pivots for all `NarutoHokage` and `NarutoBaryon` `nAttack` + `skill01–05` frames so every frame matches `/Users/zero/Downloads/Baryon` `Naruto.xml` / `SageNaruto.xml` sequences (restoring `BNW_01..03` in `NarutoHokage` `skill04`, restoring full `NarutoBaryon_Skill04_01..80` & `Skill05` opening frames from `Record2`, converting any WAV/MP3 sound files if needed — already valid `OggS` in repo), while **retaining** cheat removals (`addHP`/`setCounter` in Idle/Walk removed, balanced cooldowns/damage preserved, `Nin.ogg` fallback `heaa.ogg` preserved) and keeping ground-aligned anchors (`test_frame_alignment.py` & `test_e2e_fixes_credits_hiruko.py` updated for the restored `Record2` frames!).
- Update `Classes/Core/Shinobi/NarutoHokage.hpp`: change `kBaryonDuration` from `12.0f` to **`20.0f`** and update the active buff description string (`"20s"`).

---

### Workstream 8 — ObitoRikudou (`skill04` Black Orb Auto-Targeting & Hitbox)
**Root Cause:**
In `Resources/Unit/Ninja/ObitoRikudou/ObitoRikudou.xml:295-359`:
1. `findTarget` and `setTransport` are only fired at L336–337 **after** the black-orb phase, right before the slash (`Skill042_01`).
2. Phase 1 blindly runs 6 `setChargeB` steps totaling `580` (`~217.5 px` forward in whatever direction Obito initially faced) with `attackType = oAttack` and `attackRangeX = 0` (back reach capped at `72.0f` in `ObitoRikudou.hpp`), overshooting close-range enemies so they end up behind him (`inFront == false` -> 0 hits).
3. `ObitoRikudouSamba` spawns afterward via `setBullet` (not registered in `BulletProvider`), placing the orb `+32 px` further ahead and `+160 px` upward, flying `+192 px` away while `Bullet` ignores `ObitoRikudouSamba.xml`'s `attackRangeX=50`, `attackRangeY=50`, `cAttack`, and `f_hit` CC.

**Design:**
- Trigger `<e type="setCommand">findTarget</e>` (and face/align toward the acquired target cleanly) **before** the black-orb attack & `ObitoRikudouSamba` spawn — not only before the final slash.
- Prevent Phase 1 (`Skill041_*`) from blindly dashing `~217 px` past close-range enemies (adjust `setChargeB` / `findTarget` + `setTransport` or keep dash/spacing anchored near the enemy, plus switch `skill04` to appropriate non-backstab-failing hitbox/timing or close-range forward alignment so `Skill041` hits register cleanly at close range).
- Upgrade `ObitoRikudouSamba` handling so when the black orb appears:
  - Either register `ObitoRikudouSamba` in `BulletProvider` with ground-aligned spawn, short/targeted homing or stationary placement right at the enemy/in front of Obito, OR convert `ObitoRikudouSamba` to a `Mon` (`Effect` / `setMon`, like `ObitoRikudouTuji`) spawned after `findTarget` + facing/transport so its `attackType`, `attackRangeX/Y`, and `f_hit` crowd-control apply full damage & hitstun reliably whenever Obito triggers the black orb near an enemy! Verify both `ObitoRikudou_Skill041_*` frame offsets and `ObitoRikudouSamba` visual alignment.

---

### Workstream 9 — Roster Swap: Delete `MechaNaruto` & Add `TobiramaRoninSamurai`
**Context:**
User requested removing `MechaNaruto` and adding `TobiramaRoninSamurai` (from `/Users/zero/Downloads/TobiRonin`) into the selectable roster immediately adjacent to `PainRoninSamurai` (preserving the 120-hero / 5-page roster count).
- `/Users/zero/Downloads/TobiRonin` contains legacy `Tobirama.xml` (with Idle `addHP`/`setCounter` cheats, `cd=0`/`1` skills, `setBuff 17` + `skill10` water-trail walk, and `setBullet`/`setMon` refs `5end`, `SLASH1`, `shui`, `wtrkncok`, `SuiRyuDan`, `Suijin`), two giant sheets (`Tobirama.png` `3831x3670`, `Tobirama_Skill.png` `4096x4096`), non-ASCII frame names (`流水涟漪斩_00..54.png`) + spaces (`Tobirama _Skill04_*`), and non-ASCII/MP3 audio under `Audio/扉武/` & `Audio/Tobirama/`.
- `search_web` found 2D DeviantArt renders matching `Tobirama Ronin Samurai` (`DragonulRed`: "Naruto Mobile Tobirama Senju (Ronin) Render", `PutrASense1`: "NZC TOBIRAMA RONIN/SAMURAI").

**Design:**
- **Delete `MechaNaruto` cleanly (`AGENTS.md` §9.2):**
  - Remove `Resources/Unit/Ninja/MechaNaruto/`, `Resources/Audio/MechaNaruto/`, `Audio/Intro/MechaNaruto.ogg`, `Audio/Ougis/MechaNaruto_ougis.ogg`, `Audio/list.xml` entries, `Resources/OugisNSWOS/MechaNaruto_CutIn.png`, `Resources/UI/MechaNaruto_skill1..5.png`, all `UI/NSWOS/**/{MechaNaruto}.png`, `Classes/Core/Shinobi/MechaNaruto.hpp`.
  - Unregister from `Provider.hpp`, `HeroEnum.h`, `UnitDefines.h`, `CharacterRegistry.h`, `CharacterDisplayMeta.h`, `AiProfiles.h`, `lua/class/basic.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/utils/utils.lua`, `tools/balance.py`, `tools/nswos_heroes.py`, `tools/build_nswos_ui.py`, `tools/user_hero_faces.json`, `Classes/UI/NswosAssets.h`, `lua/ui/NswosAssets.lua`.
- **Import & Integrate `TobiramaRoninSamurai` (`AGENTS.md` §9.1–9.8):**
  - Import via `./narsen import /Users/zero/Downloads/TobiRonin --unit "Tobirama/Tobirama.xml=TobiramaRoninSamurai"` (handling `流水涟漪斩_*` non-ASCII frames & `Tobirama _*` spaces cleanly, repacking to `<= 2048x2048` shards, stripping Idle cheats, transcoding `.mp3`/WAV audio from `Audio/Tobirama/` & `Audio/扉武/` into ASCII `.ogg` (`OggS`) registered in `Resources/Audio/list.xml`).
  - Wire C++ class (`Classes/Core/Shinobi/TobiramaRoninSamurai.hpp` or `StanceShinobi`/`GenericShinobi` subclass — handle `setBuff 17` + `skill10` water-trail walk animation/effect if applicable, e.g. stance/buff walk toggle), register in `HeroEnum.h`, `UnitDefines.h`, `CharacterRegistry.h`, `CharacterDisplayMeta.h`, `Provider.hpp`, `LoadLayer.cpp` (if custom), `tools/balance.py` (`one_form` cooldowns & damages synced, replacing `SuiRyuDan` `1000` dmg & `cd=0/1`), and regenerate `Classes/Data/AiProfiles.h`. Inspect animation contact sheets so no frames float or clip.
  - Register in Lua right next to `PainRoninSamurai`: in `lua/class/basic.lua` (`HEROLIST`, adjacent to `'PainRoninSamurai'`) and `lua/utils/utils.lua` (alongside `'PainRoninSamurai'` where applicable), plus `lua/class/HeroDisplayConfig.lua`.
  - **NSWOS Visual UI & Intro/Ougis Audio (`AGENTS.md` §3.4):** Use the DeviantArt 2D render (`DragonulRed` / `PutrASense1`) after visual verification against Naruto SoT (if DeviantArt download fails or fails §2.A quality rules, stop and confirm with user before using ChatGPT). Calibrate `user_hero_faces.json` `[ex, ey, s, source]` and `build_nswos_ui.py` for `sel`, `half`, `head`, `slain`, `result/small`, and `OugisNSWOS/TobiramaRoninSamurai_CutIn.png`. Generate/reuse valid `Audio/Intro/TobiramaRoninSamurai.ogg` and `Audio/Ougis/TobiramaRoninSamurai_ougis.ogg`.
  - **Skill Icons (`AGENTS.md` §3.5):** Run the strict 5-stage SOP — audit `TobiramaRoninSamurai.xml` `skill01–05`, build the labeled visual collage (NSWOS style reference + `S1..S5` peak battle/anime frames), generate via ChatGPT `Project > Narsen` (`ego-browser`), slice/ring-composite via `tools/make_skill_icons.py TobiramaRoninSamurai`, and clean temporary scratch collages.

---

## 6. Verification Plan & Left-to-Builder Details

### Builder Discretion
- Exact Python helper script layout for inspecting/re-anchoring `Code*.plist` and re-extracting `Record2.plist` -> `NarutoBaryon*.plist`.
- Exact visual proportions/asset raster details for `musou_skull.png` (as long as it matches Image 1's splatter+skull+red kill badge aesthetic cleanly and passes `build_nswos_ui.py` / `NswosAssets`).
- Exact `lua_call_func` / `tolua++` exposure mechanism for `SelectLayer` -> `GameModeLayer` (`NarutoSenki.pkg` vs direct method on `SelectLayer`).

### Mandatory Verification Gates (Post-Final Edit)
1. `luac -p` on all Lua files in `projects/NarutoSenki/lua/`.
2. `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests` -> 0 failures (updating tests where intentional spec changes apply, e.g. `NarutoBaryon` `Skill04_01..13` restored from `Record2`, `Code` non-broken frames, `Musou`/`1v1`/`Back` checks).
3. `./tools/narsen sync`
4. `./tools/narsen check --all --strict` -> `0 error(s), 0 warning(s)` (confirming zero `MechaNaruto` leftovers and clean `TobiramaRoninSamurai` assets/UI/audio/registrations).
5. Visually inspect `head/*.png` contact sheet (`Naruto.png` SoT) + `TobiramaRoninSamurai_skill1..5.png` + `Code` + `NarutoBaryon` frames.
6. `./tools/narsen build --release` -> `BUILD SUCCESSFUL` + report APK size and SHA-256 (do **not** launch Android emulator).
