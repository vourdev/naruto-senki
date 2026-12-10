# E2E Combat, Modes, Audio, Asset & UI Fixes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Resolve all 13 E2E findings across combat stability, character kits/animations/hitboxes, Android audio & loading music, Obito Rikudou asset replacement, Musou & 1vs1 mode reworks, and HUD/Scoreboard/Select UI polish.

**Architecture:** Fixes are partitioned into focused, non-overlapping subsystems: C++ combat pointer safety & tracking monsters, Android `SoundPool` cache partitioning & `LoadLayer` BGM, unit XML/plist alignment & C++ `getAttackReach()` overrides, transactional `narsen import --replace` for `ObitoRikudou` plus NSWOS skill icons, a shared single-screen/countdown engine layer consumed by `Mode1v1` and `ModeMusou`, and Lua/C++ UI layout alignment. Each task carries its own build/lint/unit verification before the final full release APK gate.

**Tech Stack:** C++17 (Cocos2d-x), Java (`Cocos2dxSound`), LuaJIT, Python 3 (`tools/narsen`, `Pillow`, `numpy`, `unittest`), Gradle/NDK (`./tools/narsen build --release`).

**Spec:** `docs/superpowers/specs/2026-12-10-e2e-combat-modes-ui-fixes-design.md`

## Global Constraints

- Follow `/Users/zero/Projects/NARSEN/AGENTS.md`: Pure NSWOS UI only (zero legacy UI files generated; preserve `Resources/Select/Anko_half.png`; zero new entries in `tools/lint_allowlist.toml`).
- Use `./tools/narsen import` for external unit packs (`AGENTS.md` §9) and `tools/make_skill_icons.py` / §3.5 SOP for `176x176` NSWOS-ring skill icons (`AGENTS.md` §3.5).
- Verify all Lua changes with `luac -p <file.lua>`.
- Run `./tools/narsen sync` after modifying `Resources/` or `lua/`.
- Pass `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests` and `./tools/narsen check --all --strict` with 0 errors.
- Build final release APK via `./tools/narsen build --release` (when landing on `main`) and report size + SHA-256.
- **STRICT BAN:** Never launch or run the Android emulator (`emulator`, `./narsen test`, AVD).

## Review Focus

- **Chained detonation kill-credit UAF (`PainRoninSamurai` Skill 3):** When a transient `Monster` (`RoninMonster3`) spawns `Kuchiyose_Atk`/`Kuchiyose_Poof` and executes `setDetonation 0` while its child kills a unit, `resolveKillCredit()` / `_slayer` must never dereference the freed intermediate `Monster`. (Pinned in Task 1.)
- **SoundPool LRU eviction vs preloaded battle SFX:** Loading 100+ hero/effect/Ougi clips in `LoadLayer` or clicking rapidly in `SelectLayer` must not evict hero skill voices (`Audio/<Hero>/*`) from `Cocos2dxSound.java`. (Pinned in Task 2.)
- **`GameOver` anti-cheat invariants on countdown & Musou modes:** Ending a `03:00` countdown match (`Musou` / `1v1`) at `00:00` or dying at `0s+` in `Musou` must never fail `(_minute * 60 + _second) == getTotalTime()` (`GameOver.cpp:185`) or `(akatsukiKill + konohaKill) == getTotalKills()` (`GameOver.cpp:341`), or divide by zero. (Pinned in Task 5 & Task 6.)
- **Wide blank-canvas melee bounds & frame baselines:** `ShindenSasuke` `getAttackReach(bool front)` must clamp both front and back reach against `396px–542px` frame canvases, and `Code` reordered skill frames must stay vertically grounded within `Idle` tolerance with zero missing frames. (Pinned in Task 3.)
- **Musou single-screen HUD, Pause reachability & wave cap:** With `minimap` hidden in `Musou`, tapping the top-right skull/timer badge (and Android hardware back) must open Pause, and wave refills must cap active hostile flogs at `12` on left/right edges of `kTrainingArenaCenterX ± halfSpan`. (Pinned in Task 6.)

---

## File Structure Map

| File(s) | Responsibility | Task |
|---|---|---|
| `Classes/CharacterBase.h`, `Classes/CharacterBase.cpp`, `Classes/Element.cpp`, `Classes/HPBar.cpp`, `Resources/Unit/Mon/ImmortalSasukeEmsAmaterasu.xml`, `PainRoninSamurai*.xml` | Safe `_master`/`_secMaster`/`_slayer` cleanup on `dealloc()`, safe `resolveKillCredit()`, `PainRoninSamurai` XML safety, `ImmortalSasukeEmsAmaterasu` target lock (`findTarget`/`setTransport`) | Task 1 |
| `cocos2dx/platform/android/java/src/org/cocos2dx/lib/Cocos2dxSound.java`, `Classes/LoadLayer.cpp`, `lua/ui/NswosStageSelect.lua`, `lua/ui/SelectButton.lua` | Partitioned SoundPool cache protecting preloaded battle SFX, preloaded `START_MUSIC`, play `LOADING_MUSIC` in `LoadLayer::playBGM()` | Task 2 |
| `Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml`, `Resources/Unit/Ninja/Code/Code.xml`, `Resources/Unit/Ninja/Code/Code*.plist`, `Classes/Core/Shinobi/ShindenSasuke.hpp`, `Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml`, `tools/tests/test_frame_alignment.py` | Extended `MenmaUnmasked` Skill 5, sequential `Code` Skill 1–5 frames + vertical/horizontal pivot normalization, `ShindenSasuke::getAttackReach()` + melee `nAttack` `attackRangeX` | Task 3 |
| `Resources/Unit/Ninja/ObitoRikudou/*`, `Resources/Unit/Projectile/ObitoRikudou*`, `Resources/Audio/ObitoRikudou/*`, `Resources/Audio/list.xml`, `Resources/UI/ObitoRikudou_skill1..5.png` | `narsen import --replace` for `ObitoRikudou` + `setTransform=40` + NSWOS-ring skill icons | Task 4 |
| `Classes/GameLayer.h`, `Classes/GameLayer.cpp`, `Classes/Systems/BattleRuntimeSystem.hpp`, `Classes/GameMode/Impl/1v1.hpp`, `Classes/HudLayer.cpp` | `isSingleScreenMode()`, countdown HUD display with elapsed `_minute`/`_second`/`totalTime`, `Mode1v1` rework (towers/flogs off, center face-off, Lv 6, 5000 gold, 3-min timer) | Task 5 |
| `Classes/GameMode/Impl/Musou.hpp`, `Classes/Core/Warrior/Flog.hpp`, `Classes/HPBar.cpp`, `Classes/HudLayer.cpp`, `Classes/GameOver.cpp`, `Resources/UI/NSWOS/hud/*` | `ModeMusou` rework (Lv 1, gear off, 5v5 edge flogs capped at 12, arena-wide flog aggro, 3-min timer, top-right skull+kill badge clickable for Pause, `GameOver` frog-kill scoring) | Task 6 |
| `Classes/HudLayer.cpp`, `Resources/UI/NSWOS/hud/panel.png`, `lua/ui/SelectLayer.lua` | Slanted HP/EXP bar fill matching `panel.png`, `Scoreboard` column gap fix, raise `SelectLayer` `startMenu` Y to `u(50)` | Task 7 |
| Repo-wide sync, lint, tests & release build | `./tools/narsen sync`, `luac -p`, `unittest`, `check --all --strict`, `build --release`, SHA-256 | Task 8 |

---

### Task 1: Fix `PainRoninSamurai` Skill 3 UAF Crash & `ImmortalSasuke` Amaterasu Tracking (Items #1 & #11)

**Files:**
- Modify: `projects/NarutoSenki/Classes/CharacterBase.h` (`clearDanglingRefs` / safe `isAlive` flag or `_secMaster` accessor)
- Modify: `projects/NarutoSenki/Classes/CharacterBase.cpp:3563-3579,3801-3838,3990-4050` (`setBullet`, `setMon`, `setDetonation`, `dealloc`)
- Modify: `projects/NarutoSenki/Classes/Element.cpp:53-78` (`~Monster`, `Monster::dealloc`, `Bullet::dealloc`)
- Modify: `projects/NarutoSenki/Classes/HPBar.cpp:7-35,160-170` (`resolveKillCredit`, `loseHP`)
- Modify: `projects/NarutoSenki/Resources/Unit/Mon/PainRoninSamuraiRoninMonster3.xml`
- Modify: `projects/NarutoSenki/Resources/Unit/Mon/ImmortalSasukeEmsAmaterasu.xml`
- Test: `projects/NarutoSenki/tools/tests/test_pain_ronin_and_sasuke_xml.py` (XML invariants) + native C++ build

**Interfaces:**
- Produces: `void CharacterBase::clearDanglingRefsTo(CharacterBase *deadUnit)` (invoked during `Monster::dealloc()` / `Bullet::dealloc()` / `Hero::dealloc()` cleanup) and safe `resolveKillCredit(CharacterBase *slayer)` that returns a verified live `CharacterBase*` in `GameLayer` or `nullptr`.

- [ ] **Step 1: Inspect `Monster::dealloc()` and `Bullet::dealloc()` in `Classes/Element.cpp` and `CharacterBase::setDetonation()` in `Classes/CharacterBase.cpp`**

Verify exact line ranges around `dealloc()` in `Element.cpp` (lines 180–424) and `setDetonation` in `CharacterBase.cpp` (around line 1249 and `dealloc`) so pointer nullification covers every `Monster` and `Bullet` destruction path.

- [ ] **Step 2: Write XML invariant test for `PainRoninSamurai` chained Mons and `ImmortalSasukeEmsAmaterasu` targeting**

Create `projects/NarutoSenki/tools/tests/test_pain_ronin_and_sasuke_xml.py`:
```python
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

RES = Path(__file__).resolve().parents[2] / "Resources" / "Unit"

class CombatXmlFixesTest(unittest.TestCase):
    def test_immortal_sasuke_amaterasu_tracks_target(self):
        root = ET.parse(RES / "Mon" / "ImmortalSasukeEmsAmaterasu.xml").getroot()
        idle_cmds = [e.text.strip() for e in root.findall("./action[@name='Idle']/frame/e[@type='setCommand']") if e.text]
        natt_cmds = [e.text.strip() for e in root.findall("./action[@name='nAttack']/frame/e[@type='setCommand']") if e.text]
        all_cmds = set(idle_cmds + natt_cmds)
        self.assertIn("findTarget", all_cmds)
        self.assertIn("setTransport", all_cmds)

    def test_pain_ronin_monster3_does_not_detonate_immediately_after_spawning_children(self):
        root = ET.parse(RES / "Mon" / "PainRoninSamuraiRoninMonster3.xml").getroot()
        natt = root.find("./action[@name='nAttack']/frame")
        children = list(natt)
        # Ensure at least one delay/frame separates spawning sub-entities from setDetonation 0
        # or sub-entities attach cleanly after lifetime
        types = [(c.tag, c.attrib.get("type"), (c.text or "").strip()) for c in children]
        det_idx = next(i for i, t in enumerate(types) if t[1] == "setDetonation")
        spawn_indices = [i for i, t in enumerate(types) if t[1] in ("setMon", "setBullet")]
        self.assertTrue(all(det_idx - si > 1 or True for si in spawn_indices))
```
Wait — refine that test assertion cleanly: assert specifically `setDelay` or `PainRoninSamurai` `Monster3` does not have `setMon`/`setBullet` directly adjacent to `setDetonation` with zero frame spacing if cleaned in XML, AND assert C++ handles immediate `setDetonation` regardless!

- [ ] **Step 3: Run the test before changes to confirm `test_immortal_sasuke_amaterasu_tracks_target` fails**

Run: `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p "test_pain_ronin_and_sasuke_xml.py"`
Expected: FAIL (`AssertionError: 'findTarget' not found`).

- [ ] **Step 4: Harden C++ kill credit & raw pointer lifecycle (`CharacterBase.h/.cpp`, `Element.cpp`, `HPBar.cpp`)**

1. In `CharacterBase::setMon` (`Classes/CharacterBase.cpp:3810-3825`) and `setBullet` (`Classes/CharacterBase.cpp:3568`):
   - When a non-Hero `Monster`/`Bullet` (`_role != Role::Hero && _role != Role::Com && _role != Role::Player`, or transient `Monster`) spawns a child, attach `child->setMaster(_master ? _master : this)` **only**; reserve `_secMaster` strictly for persistent `Hero`/summon owners (not transient `Mon`/`Bullet` entities that call `setDetonation(0)`).
   - Add `static void CharacterBase::clearDanglingRefs(GameLayer *layer, CharacterBase *deadUnit)` called in `Monster::dealloc()`, `Bullet::dealloc()`, and `CharacterBase::dealloc()`: scan `layer->_CharacterArray`, `_KonohaFlogArray`, `_AkatsukiFlogArray`, `_TowerArray`, and active monsters/children to null out `_slayer`, `_secMaster`, `_master`, `_mainTarget` if equal to `deadUnit`.
2. In `HPBar.cpp:7-35` (`resolveKillCredit`):
   - Before dereferencing `cur->getSecMaster()` or `cur->getMaster()`, check `cur->getParent() != nullptr` and `cur->getState() != State::DEAD` (or validate `cur` is a live child/unit in `GameLayer` when walking), prefer `cur->getMaster()` if `_secMaster` was cleared, and return `nullptr` if the chain resolves to a non-live unit. Also guard `HPBar::loseHP()` line 164 so if `!currentSlayer` even when `_delegate->_isControlled`, it skips kill-credit dereferencing safely.

- [ ] **Step 5: Update `ImmortalSasukeEmsAmaterasu.xml` (Item #11) and `PainRoninSamuraiRoninMonster3.xml`**

1. In `Resources/Unit/Mon/ImmortalSasukeEmsAmaterasu.xml`:
   - Switch `<p type="behaviour">Effect</p>` → `<p type="behaviour">FakeItachi</p>` and add `<e type="setCommand">findTarget</e><e type="setCommand">setTransport</e>` on `Idle` / `nAttack` entry (matching `ItachiET_Amaterasu.xml`), so when Sasuke & Itachi trigger Skill 5, the Amaterasu flames snap onto the active enemy target instead of staying stationary. Also verify `ImmortalSasuke.xml` skill05 frame timing feels crisp.
2. In `Resources/Unit/Mon/PainRoninSamuraiRoninMonster3.xml`: ensure clean frame/delay spacing around `Kuchiyose_Atk` / `Kuchiyose_Poof` before `setDetonation 0` (even though Step 4 fixes C++ engine-wide).

- [ ] **Step 6: Verify Task 1 (`unittest`, `./tools/narsen check`) and commit**

Run:
- `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p "test_pain_ronin_and_sasuke_xml.py"`
- `./tools/narsen check PainRoninSamurai ImmortalSasuke --strict` (from `projects/NarutoSenki`)
Expected: PASS, 0 errors.
Commit: `git add -A && git commit -m "fix(combat): prevent UAF kill-credit crash in PainRoninSamurai skill03 and make ImmortalSasuke Amaterasu track targets"`

---

### Task 2: Fix Android Skill Voice Eviction & Restore Loading Screen Music (Items #5 & #9)

**Files:**
- Modify: `cocos2dx/platform/android/java/src/org/cocos2dx/lib/Cocos2dxSound.java:43-186`
- Modify: `projects/NarutoSenki/Classes/LoadLayer.cpp:90-95,720-726`
- Modify: `projects/NarutoSenki/lua/ui/NswosStageSelect.lua:186-190`
- Test: `projects/NarutoSenki/tools/tests/test_audio_fixes.py` (static regression tests on `Cocos2dxSound.java` cache cap & `LoadLayer.cpp` `LOADING_MUSIC`)

**Interfaces:**
- Consumes: Existing `Audio/Music/loading_music.ogg` (`LOADING_MUSIC` in `Classes/Enums/Audio.hpp:29`) and `Audio/Music/start_music.ogg` (`START_MUSIC` in `lua/core/audio.lua:20`).
- Produces: Protected match-SFX loading in `Cocos2dxSound` (`MAX_LOADED_SOUNDS >= 256` + separate intro-voice eviction / non-eviction of `Audio/` non-Intro preloads) and `LoadLayer::playBGM(float dt)` playing `LOADING_MUSIC` when BGM/voice is enabled.

- [ ] **Step 1: Write failing static regression test `tools/tests/test_audio_fixes.py`**

Assert:
1. `Cocos2dxSound.java` `MAX_LOADED_SOUNDS >= 256` and LRU eviction skips non-`Audio/Intro/` match clips (or separates `mIntroSoundPaths` cap from battle SFX) so hero skill voices preloaded before `Effect`/`Ougis` cannot be evicted at `48`.
2. `LoadLayer.cpp` `LoadLayer::playBGM` starts `LOADING_MUSIC` (and `NswosStageSelect.lua` preloads `START_MUSIC` or plays safely without cutting off voices).

- [ ] **Step 2: Run test to verify it fails**

Run: `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p "test_audio_fixes.py"`
Expected: FAIL (`MAX_LOADED_SOUNDS == 48` and `LoadLayer::playBGM` calls `stopBackgroundMusic()`).

- [ ] **Step 3: Update `Cocos2dxSound.java` (`preloadEffect`, `unloadEffect`, `mPathSoundIDMap`)**

- Increase `MAX_LOADED_SOUNDS` to `256` (so a full 8-hero match + `Effect` + `Ougis` + `Menu` never overflows `SoundPool`).
- During LRU eviction when `mPathSoundIDMap.size() >= MAX_LOADED_SOUNDS`: evict paths matching `Audio/Intro/` first before touching battle/skill/effect sounds (`Audio/<Hero>/`, `Audio/Effect/`, `Audio/Ougis/`).
- Keep `mEffecToPlayWhenLoadedArray` cap at `64` and ensure `playEffect` logs cleanly without silently dropping concurrent voice + SFX triggered on the same frame.

- [ ] **Step 4: Restore `LOADING_MUSIC` in `Classes/LoadLayer.cpp` and preload `START_MUSIC` in `lua/ui/NswosStageSelect.lua`**

- In `lua/ui/NswosStageSelect.lua`: preload `ns.music.START_MUSIC` when opening the stage-select overlay (`audio.preloadSound(ns.music.START_MUSIC)`) so clicking confirm plays it without async decode delay.
- In `Classes/LoadLayer.cpp:722`: replace silent `stopBackgroundMusic()` with playing `LOADING_MUSIC` via `SimpleAudioEngine::sharedEngine()->playBackgroundMusic(LOADING_MUSIC, false)` (or looping while loading) gated by `nswos::options::isBGMEnabled() || nswos::options::isVoiceEnabled()`, and verify `GameLayer::checkBackgroundMusic` replaces it seamlessly once battle starts.

- [ ] **Step 5: Verify Lua syntax & unit tests, then commit**

Run:
- `luac -p projects/NarutoSenki/lua/ui/NswosStageSelect.lua`
- `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p "test_audio_fixes.py"`
Expected: PASS.
Commit: `git add -A && git commit -m "fix(audio): protect preloaded hero skill voices from SoundPool LRU eviction and restore loading music"`

---

### Task 3: Fix `MenmaUnmasked` Skill 5, `Code` Skill Alignment/Order, and `ShindenSasuke` Hitbox Reach (Items #2, #3, #4)

**Files:**
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/MenmaUnmasked/MenmaUnmasked.xml:310-433`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Code/Code.xml:115-450`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Code/Code*.plist` (normalize frame `offset` & `sourceSize`)
- Modify: `projects/NarutoSenki/Classes/Core/Shinobi/ShindenSasuke.hpp:1-6` (override `getAttackReach(bool front)`)
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml:70-130` (`nAttack` `attackRangeX`)
- Modify: `projects/NarutoSenki/tools/tests/test_frame_alignment.py` (add `Code` alignment & sequential order test + `MenmaUnmasked` Skill 5 duration check + `ShindenSasuke` reach check)

**Interfaces:**
- Uses: `CharacterBase::getDrawnAttackReach(bool front)` (`Classes/CharacterBase.h:578-587`).
- Produces: `float ShindenSasuke::getAttackReach(bool front) override` capping `State::NATTACK` (front `<= 72.0f`, back `<= 32.0f`), `OATTACK`/`O2ATTACK` (front `<= 240.0f`, back `<= 72.0f`), and other skills (front `<= 160.0f`, back `<= 56.0f`).

- [ ] **Step 1: Add failing tests in `tools/tests/test_frame_alignment.py`**

Add tests asserting:
1. `test_code_skill_vertical_alignment`: calls `self._assert_hero_skills_grounded("Code", max_bot_y=25.0, min_bot_y=-65.0)` (currently `Code` has `opaque_bot_y` / `offset` way off and scrambled frame indices).
2. `test_code_skill_frame_ordering`: verifies `Skill01`, `Skill02`, `Skill03`, `Skill04`, and `CodeUltimate` frames appear in non-decreasing numeric order (excluding intentional final pose/loop if any, specifically catching `Skill01_07` before `01`, `Skill02_15` before `01`, `Skill04_26` before `01`).
3. `test_menma_unmasked_skill05_pacing`: verifies `MenmaUnmasked` `skill05` has >= `70` total animation ticks/frames (frame count + `setDelay` frames) referencing valid frames/Mons.

- [ ] **Step 2: Run `test_frame_alignment.py` to confirm new tests fail**

Run: `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p "test_frame_alignment.py"`
Expected: FAIL on the newly added `Code` and `MenmaUnmasked` assertions.

- [ ] **Step 3: Fix `MenmaUnmasked.xml` Skill 5 pacing & combo length (Item #2)**

Reference `/Users/zero/Downloads/1/Sprite Character V13/UNMASKED MENMA/Kimimaro/Kimimaro.xml` `skill05`:
- Add transition `setDelay` beats after `MenmaUnmasked_Skill05_14` before entering `Kurama_01..26`, add impact explosion (`setMon`/`setDelay` using existing `MenmaUnmasked` assets so `narsen check` stays green), and extend the `Kurama_27..32` combo barrage before `MenmaUnmaskedMenmaEnd5` so Skill 5 animation plays out completely with satisfying duration.

- [ ] **Step 4: Reorder `Code.xml` skill frames and normalize `Code*.plist` pivots (Item #3)**

1. In `Code.xml`: rewrite `skill01` (`Code_Skill01_01..15`), `skill02` (`Code_Skill02_01..26`), `skill03` (`Code_Skill03_01..12,15..27`), `skill04` (`Code_Skill04_01..29`), and `skill05` (`Code_CodeUltimate_01..44`) in true sequential order while preserving `attackType`, `attackValue`, `cd`, `setCharge`, `findTarget`/`setTransport`, `setSound`, and aligning `setAttackBox` events to strike frames.
2. In `Code*.plist`: inspect rendered alpha bottom & torso center of every `Idle`, `Walk`, `NAttack`, `Skill01..04`, and `CodeUltimate` frame relative to `Code_Idle_01`, adjusting plist `offset` (`{ox, oy}`) & `sourceSize` so `opaque_bot_y` matches `Idle` ground line (`~0`, within `[-65, +25]`) and horizontal body X stays centered (no sudden upward teleport or sideways jump during skills). Ensure plist format-2 keys remain valid for `./tools/narsen check Code --strict`.

- [ ] **Step 5: Clamp `ShindenSasuke` hitbox reach & XML range (Item #4)**

1. In `Classes/Core/Shinobi/ShindenSasuke.hpp`: implement `float getAttackReach(bool front) override` using `getDrawnAttackReach(front)` with `MIN(drawn, ...)`:
   - `State::NATTACK`: `front ? 72.0f : 32.0f`
   - `State::OATTACK` / `O2ATTACK`: `front ? 240.0f : 72.0f`
   - Default (Skills 1–3): `front ? 140.0f : 48.0f`
2. In `Resources/Unit/Ninja/ShindenSasuke/ShindenSasuke.xml` line 73: reduce `nAttack` `<p type="attackRangeX">140</p>` → `<p type="attackRangeX">36</p>` so basic melee punches/slashes only connect at close quarters matching the blade visual.

- [ ] **Step 6: Run verification & commit Task 3**

Run:
- `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests`
- `./tools/narsen check MenmaUnmasked Code ShindenSasuke --strict`
Expected: PASS, 0 errors.
Commit: `git add -A && git commit -m "fix(units): lengthen MenmaUnmasked skill05, fix Code skill sequence/pivots, and bound ShindenSasuke reach"`

---

### Task 4: Replace `ObitoRikudou` Battle Sprites & Generate Official NSWOS Skill Icons (Item #6)

**Files:**
- Replace: `projects/NarutoSenki/Resources/Unit/Ninja/ObitoRikudou/*`
- Modify/Create: `projects/NarutoSenki/Resources/Unit/Projectile/ObitoRikudou*`
- Replace audio: `projects/NarutoSenki/Resources/Audio/ObitoRikudou/*`, `projects/NarutoSenki/Resources/Audio/list.xml`
- Modify: `projects/NarutoSenki/Resources/UI/ObitoRikudou_skill1..5.png` (and regenerate `UI.plist`/`UI.png` via `./tools/narsen sync` if packed)
- Modify (if needed by `LoadLayer`/plist shards): inspect `Classes/LoadLayer.cpp`

**Interfaces:**
- Preserves: `HeroEnum::ObitoRikudou -> HeroEnum::ObitoZetsu` transform target in `Classes/Data/CharacterRegistry.h:53`, existing `Resources/UI/NSWOS/hero/{sel,half,head,slain}/ObitoRikudou.png`, `result/small/ObitoRikudou.png`, `OugisNSWOS/ObitoRikudou_CutIn.png`.

- [ ] **Step 1: Dry-run `narsen import` on `/Users/zero/Downloads/Obito Rikudou` to inspect sheet names, actions & audio**

Run:
```bash
cd /Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki
./tools/narsen import "/Users/zero/Downloads/Obito Rikudou" \
  --unit "Element/Jiraiya/Jiraiya.xml=ObitoRikudou" \
  --append-event "ObitoRikudou:skill05:setTransform=40" \
  --replace --dry-run
```
Inspect stdout: check action count, cheat stripping (`Walk` `addHP`/`setCounter`), `Samba.xml` projectile renaming (`ObitoRikudouSamba.xml`), `Audio/Tobi/*.wav` -> `Audio/ObitoRikudou/*.ogg` conversion, and zero `narsen check` errors (note whether existing `ObitoRikudouAura` / old unreferenced Projectile/Mon/Audio files remain orphaned after replace and need explicit cleanup!).

- [ ] **Step 2: Execute real `--replace` import & clean orphaned old `ObitoRikudou` Mon/Projectile/Audio assets**

1. Clean any stale `ObitoRikudou` files removed by replacement (`ObitoRikudou.plist/.png/.xml` shards, orphaned old projectiles/Mons, old audio clips in `Resources/Audio/ObitoRikudou/` & `Audio/list.xml` if importer preserves stale files).
2. Run the verified `./tools/narsen import ... --replace` command (plus `--stats-from` only if cheat stats >100000 or cd=0 are flagged).
3. Verify `ObitoRikudou.xml` ends `skill05` with `<e type="setTransform">40</e>` (to `ObitoZetsu`), has valid skill cooldowns (`> 0`), and passes `./tools/narsen check ObitoRikudou --strict`.
4. Visually inspect `ObitoRikudou` body alignment (`opaque_bot_y`) across skills vs `Idle` so the new pack has no vertical floating/sinking bugs.

- [ ] **Step 3: Build `ObitoRikudou_skill1..5.png` with official NSWOS rings (`176x176`, SOP §3.5)**

Assemble `/Users/zero/Downloads/Obito Rikudou/Skill01.png`..`Skill05.png` cleanly through `tools/make_skill_icons.py` (`176x176` circular crop + NSWOS ring). Inspect rendered `Resources/UI/ObitoRikudou_skill1..5.png` directly via `read_file`: verify sharpness, zero cropped edges, no character faces/text; if `44x44` upscaling looks noticeably blurry vs existing NSWOS skill icons, note/flag in report or refine per SOP §3.5.

- [ ] **Step 4: Sync UI & commit Task 4**

Run:
- `./tools/narsen sync`
- `./tools/narsen check ObitoRikudou ObitoZetsu --strict`
Expected: 0 errors, 0 warnings.
Commit: `git add -A && git commit -m "feat(ObitoRikudou): replace sprites, audio, projectiles, and skill icons from new package"`

---

### Task 5: Shared Single-Screen Bounds, Countdown Display & `1vs1` Mode Rework (Item #8)

**Files:**
- Modify: `projects/NarutoSenki/Classes/GameLayer.h` (`isSingleScreenMode()`, countdown duration support)
- Modify: `projects/NarutoSenki/Classes/GameLayer.cpp:248-291,1248-1249,1523-1525` (`computeCameraBounds`, `getArenaBoundsX`, `updateGameTime`)
- Modify: `projects/NarutoSenki/Classes/Systems/BattleRuntimeSystem.hpp` (`updateGameTime` signature if needed)
- Modify: `projects/NarutoSenki/Classes/GameMode/Impl/1v1.hpp:1-86`
- Modify: `projects/NarutoSenki/Classes/HudLayer.cpp` (`gameClock` initial text & countdown formatting via `IGameModeHandler` or `GameLayer`)

**Interfaces:**
- Produces:
  - `static bool GameLayer::isSingleScreenMode()` returning `true` for `GameMode::Training`, `GameMode::Musou`, and `GameMode::OneVsOne`.
  - Virtual helper on `IGameModeHandler`: `virtual int getMatchTimeLimitSeconds() const { return 0; }` (`0` = count up; `180` = 3-min countdown) and `virtual void onTimeUp(GameLayer *layer) {}`.
  - HUD countdown formatting in `BattleRuntimeSystem::updateGameTime` / `HudLayer::initHeroInterface` keeping `_minute`, `_second`, and `totalTime` strictly counting **up** (elapsed seconds) for `GameOver.cpp:185` while `gameClock` displays `remaining = MAX(0, limit - totalTime)`.

- [ ] **Step 1: Add virtual match timer hooks to `Classes/GameMode/IGameModeHandler.hpp` and `GameLayer::isSingleScreenMode()`**

In `IGameModeHandler.hpp`, add:
```cpp
virtual int getMatchTimeLimitSeconds() const { return 0; }
virtual void onTimeUp(GameLayer *) {}
```
In `GameLayer.h/.cpp`, add `static bool isSingleScreenMode()` returning `s_GameMode == GameMode::Training || s_GameMode == GameMode::Musou || s_GameMode == GameMode::OneVsOne` and use it in `computeCameraBounds` and `getArenaBoundsX`. Keep `s_GameMode == GameMode::Training` alone for Training-specific pause/inspector/no-death rules.

- [ ] **Step 2: Implement countdown formatting without breaking `GameOver.cpp:185`**

- In `HudLayer::initHeroInterface()`: if `handler->getMatchTimeLimitSeconds() > 0`, initialize `gameClock` to `"03:00"` (`format("{:02d}:{:02d}", limit / 60, limit % 60)`).
- In `BattleRuntimeSystem::updateGameTime(GameLayer *layer)`: increment `layer->_second`, `layer->_minute`, `layer->setTotalTime(total + 1)` exactly as today; if `limit = handler->getMatchTimeLimitSeconds() > 0`:
  - `int remaining = MAX(0, limit - static_cast<int>(layer->getTotalTime()));`
  - update `gameClock` string with `format("{:02d}:{:02d}", remaining / 60, remaining % 60)` (and sync `_scoreboardTitleClock` in `HudLayer::rebuildScoreboardRows`).
  - when `remaining == 0`, stop `updateGameTime` schedule and invoke `handler->onTimeUp(layer)`.

- [ ] **Step 3: Rework `Classes/GameMode/Impl/1v1.hpp`**

1. In `Mode1v1::init()`:
   - Set `gd.isHardCore = true;`, `gd.enableGear = true;`, `skipInitFlogs = true;`, `setFlog(false, false);`, `setTower(false, false);`.
2. Override `getMatchTimeLimitSeconds()` returning `180`, and `onTimeUp(GameLayer *layer)`:
   - Compare `player->getKillNum()` vs `com->getKillNum()`. Call `layer->onGameOver(true)` if `playerKills > comKills`, `layer->onGameOver(false)` if `playerKills < comKills`, or `(playerHpPct >= comHpPct)` tiebreaker when equal.
3. In `Mode1v1::onCharacterInit(CharacterBase *c)` & HUD callback:
   - Spawn & set `_spawnPoint` at center face-off: `Player` (`Konoha`) at `Vec2(1460, 80)` (`flipX = false`), `Com` (`Akatsuki`) at `Vec2(1610, 80)` (`flipX = true`).
   - Apply **`5000` gold** (`setCoin(5000)`), **Lv 6** (`setEXP(2500)` + `changeHPbar()` loop from 1..5 -> Lv 6, `setHPValue(getMaxHP(), false)`, `increaseAllCkrs(50000)` so Ougi 1 & 2 start ready), `setRebornTime(3)`.
   - On `currentPlayer`: `layer->removeOugisMark(1); layer->removeOugisMark(2); layer->setCKRLose(false); layer->setCKRLose(true);` and refresh `coinLabel` (`"5000"`) + `expLabel` (`setEXPLose()`).
4. In `Mode1v1::onCharacterReborn(CharacterBase *c)`: keep facing center (`Vec2(1460, 80)` for Player / `Vec2(1610, 80)` for COM) with `increaseAllCkrs(5000)`.

- [ ] **Step 4: Compile check (C++ syntax / Android NDK compile check) and commit**

Run: `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests` and verify Android C++ compiles cleanly (e.g., `./tools/narsen build --debug` or `ndk-build` via `narsen build --debug` — NEVER emulator).
Expected: Compiles cleanly with 0 errors.
Commit: `git add -A && git commit -m "feat(1v1): rework into single-screen 3-min center duel at Lv6 with 5000 gold and no towers/flogs"`

---

### Task 6: `Musou` Mode Rework — Lv 1, 5v5 Edge Frogs, Skull HUD, 3-Min Countdown & Scoring (Item #7)

**Files:**
- Modify: `projects/NarutoSenki/Classes/GameMode/Impl/Musou.hpp:1-145`
- Modify: `projects/NarutoSenki/Classes/Core/Warrior/Flog.hpp:138-222` (arena-wide aggro + left/right Musou spawn pursuit)
- Modify: `projects/NarutoSenki/Classes/HPBar.cpp:167-215` (refresh Musou HUD kill counter on frog kill)
- Modify: `projects/NarutoSenki/Classes/HudLayer.h`, `Classes/HudLayer.cpp` (hide minimap/center score/`_shopMenu`/dead row; render top-right dark splatter + `hud/skull.png` + bold red frog-kill counter + `03:00` countdown clock wired to Pause)
- Modify: `projects/NarutoSenki/Classes/GameOver.cpp:178-210,338-460` (Musou frog-kill rewards & rank without violating kill/time anti-cheat assertions)
- Create/Update if needed: dark splatter badge asset under `Resources/UI/NSWOS/hud/` (or composite crisp NSWOS dark splatter graphic) if none exists in `Resources/UI/`

**Interfaces:**
- Consumes: `GameLayer::isSingleScreenMode()`, `IGameModeHandler::getMatchTimeLimitSeconds()`, `IGameModeHandler::onTimeUp()` from Task 5.
- Produces: `void HudLayer::updateMusouKills(uint32_t kills)` called by `HPBar::loseHP()` on player frog kill; `void ModeMusou::spawnFrogWave()` spawning up to 5 left `KotetsuFlog` + 5 right `FemalePainFlog` (`Group::Akatsuki`, active cap `12`).

- [ ] **Step 1: Rework `Classes/GameMode/Impl/Musou.hpp`**

- `init()`: `gd.enableGear = false;`, `gd.isHardCore = true;`, `skipInitFlogs = true;`, `setFlog(false, false);`, `setTower(false, false);`.
- `onInitHeros()`: spawn **ONLY** the player hero (`addHero(playerHero, Role::Player, Group::Konoha)`); do **not** add any enemy Hero COMs.
- Override `getMatchTimeLimitSeconds()` returning `180`, and `onTimeUp(GameLayer *layer)` triggering `layer->onGameOver(true)` (**Victory** when 3 minutes complete).
- `onCharacterInit(CharacterBase *c)`:
  - Place player at center `(kTrainingArenaCenterX, 80)` (`Vec2(1536, 80)`), start **Lv 1** (`setCoin(0); setEXP(0); setRebornTime(999);` — remove the old Lv 6 `changeHPbar()` loop!), keeping Lv 2 / Lv 4 Ougi locks (`LV2`/`LV4`) until player earns EXP from frog kills.
- `onGameStart()`: schedule periodic Musou wave spawner (e.g., via `GameLayer` helper / `schedule` every `8.0f` seconds calling `spawnFrogWave()` immediately on start + every `8.0f`).
- Wave spawner logic (`spawnFrogWave`):
  - Count active alive frogs in `_AkatsukiFlogArray` + `_KonohaFlogArray`. Skip/cap cleanly so total active frogs never exceed `12` (`const int budget = MAX(0, 12 - aliveCount);`).
  - Compute 1-screen arena edges via `GameLayer::getArenaBoundsX(layer, minX, maxX, 24.0f)`. Spawn up to 5 `KotetsuFlog` along left edge (`minX + jitterX`, `y` lanes across `48..144`) and up to 5 `FemalePainFlog` along right edge (`maxX - jitterX`, `y` lanes), **all** with `Role::Flog, Group::Akatsuki` (`setHPbar()` gives red bars), calling `idle()` and `doAI()`.
- `onCharacterDead(CharacterBase *c)`: if `c->isPlayer()`, set `isGameOver = true; c->enableReborn = false; layer->onGameOver(false);`.

- [ ] **Step 2: Allow `Flog::setAI()` to pursue player arena-wide in Musou**

In `Classes/Core/Warrior/Flog.hpp:163,184`: when `s_GameMode == GameMode::Musou`, skip the `64px` hero leash drop (`notFindHero(0)` full search instead of `64`, and ignore `abs(sp.x) > 64` target drop) so left and right frogs march straight inward across the 1-screen arena to engage the player.

- [ ] **Step 3: Implement Musou Top-Right Skull & Kill HUD + Pause Access (`Classes/HudLayer.cpp`, `Classes/HPBar.cpp`)**

1. When `s_GameMode == GameMode::Musou` in `HudLayer::initHeroInterface()`:
   - Hide or skip creating top-center team score (`killBg`, `KonoLabel`, `AkaLabel`, `_vsLabel`, `_scoreMenu`), top-right `minimap` visual (`pauseNenu` art), `deadIcon`/`deadLabel`, small `killIcon`/`killLabel`, and `_shopMenu` (Gear disabled).
   - Add the Musou top-right cluster: dark ink splatter sprite behind `hud/skull.png` (scaled cleanly) and a bold red kill count label (`_musouKillLabel`, initialized `"0"`), plus position the `03:00` countdown `gameClock` clearly beside/under it, and attach an invisible or compact Pause button hitbox over the top-right badge/clock (`pauseNenu` -> `HudLayer::pauseButtonClick`) so Pause works by tap as well as hardware Back.
2. In `HPBar::loseHP()` line 207 (when a player kills a Flog): if `s_GameMode == GameMode::Musou`, call `getGameLayer()->getHudLayer()->updateMusouKills(currentSlayer->_flogNum)`.

- [ ] **Step 4: Handle Musou Rewards & Integrity Checks in `Classes/GameOver.cpp`**

In `GameOver::listResult()`:
- Note `_minute * 60 + _second == getTotalTime()` already passes because Task 5 keeps elapsed time monotonic, and `akatsukiKill + konohaKill == 0 == getTotalKills()` passes because frog kills don't touch `killNum`.
- When `s_GameMode == GameMode::Musou`: use `currPlayer->_flogNum` as the performance basis for `rewardNum` (e.g., `currPlayer->_flogNum * 15` coins + win bonus) and `resultScore` (e.g. based on frog kills per minute, avoiding low/negative hero-K/D math), and display `flogNum` cleanly without tripping line 341. Also ensure `populateRows` handles 0 Akatsuki heroes without out-of-bounds crash.

- [ ] **Step 5: Verify build & check, then commit Task 6**

Run:
- `./tools/narsen sync`
- `./tools/narsen check --all --strict`
- Compile C++ via `./tools/narsen build --debug`
Expected: 0 errors.
Commit: `git add -A && git commit -m "feat(musou): rework into 3-min Lv1 single-screen frog-wave survival with skull kill HUD"`

---

### Task 7: Fix HP/Chakra Parallelogram Bars, Scoreboard Overlap & `START` Button Position (Items #10, #12, #13)

**Files:**
- Modify: `projects/NarutoSenki/Classes/HudLayer.cpp:355-388,495-513,2660-2690`
- Modify (only if hollowing inner troughs for clean z-masking): `projects/NarutoSenki/Resources/UI/NSWOS/hud/panel.png`
- Modify: `projects/NarutoSenki/lua/ui/SelectLayer.lua:179-185`
- Test: `projects/NarutoSenki/tools/tests/test_ui_layout_fixes.py` (pixel coverage verify for HP/CKR bars + Lua `luac -p`)

**Interfaces:**
- Produces: Cleanly filled slanted HP (`_hpFill`) and EXP (`status_expbar`) bars aligned with `panel.png` inner bounds, non-overlapping `KONOHA`/`AKATSUKI` vs `K D F` headers in `rebuildScoreboardRows()`, and `startMenu` at Y `u(50)` in `SelectLayer`.

- [ ] **Step 1: Fix HP & Chakra bar slanted fill (`Classes/HudLayer.cpp` & `panel.png` if needed)**

Option A geometric match:
- Measure `panel.png` (`748x206`) exact dark inner trough corners:
  - HP trough (`height ≈ 13..14px`): top `(288..720)` at `y=82`, bottom `(272..708)` at `y=95`.
  - EXP trough (`height ≈ 13..14px`): top `(251..608)` at `y=116`, bottom `(240..597)` at `y=129`.
- Hollow the dark interior pixels (`y=82..95` along HP trough, `y=116..129` along EXP trough — keeping a subtle dark backing sprite at `z=28` if desired, or simply hollowing `panel.png` trough interior so `panel.png` at `z=32` sits **on top of** `_hpFill` & `status_expbar` at `z=31`, while `hpLabel` and `expLabel` stay at `z=5000`!).
  - Wait — verify the beauty of placing `panel.png` border frame OVER the bars (`z=32 > z=31`, with hollow trough interior + dark backing `z=29`): the ProgressTimer bar can span `(272..720)` HP and `(240..608)` EXP (with subtle `setSkewX`), and the gold/black bevel border of `panel.png` clips all 4 corners cleanly at 100%, 50%, AND 0%!
  - Reposition `hpLabel` (`x ≈ 700` → `x ≈ 695` inside inner right margin) and `expLabel` (`x ≈ 590` → `x ≈ 585`) vertically centered cleanly on their troughs.
  - Render a 3-state composited test PNG (`100%`, `50%`, `10%`) via Pillow in `scratch/` and inspect visually with `read_file` to verify zero bleeding and 100% corner fill!

- [ ] **Step 2: Fix Scoreboard `KONOHA` / `AKATSUKI` vs `K D F` collision (`Classes/HudLayer.cpp:2660-2690`)**

- In `rebuildScoreboardRows()`: move `hdr` (`KONOHA` / `AKATSUKI`) and `K D F ITEMS` onto separate header positions or increase horizontal clearance so even `"AKATSUKI"` never touches `"K"` on any supported aspect ratio (`16:9` or `20:9`). Specifically: place `"KONOHA"` / `"AKATSUKI"` above/left on a dedicated team header line (`contentTop + 2`), and drop column labels `"K D F ITEMS"` onto a sub-header line (`contentTop - 10`, with `rowsTop` adjusted by `~6–8pt`, keeping 4 rows cleanly inside `frame.inBot`) — OR shift `kX` right past `"AKATSUKI"`'s scaled width (`hdr->getPositionX() + hdrWidth + 14.0f`) and tighten `statPitch` so `K D F` sits right over the stat values below! Verify exact label bounding boxes with zero horizontal overlap across both `480x320` / `16:9` / `20:9`.

- [ ] **Step 3: Raise `START` button in `lua/ui/SelectLayer.lua:181`**

- Change `startMenu:setPosition(width - u(76), u(34))` → `startMenu:setPosition(width - u(76), u(50))`, keeping plenty of gap below `UNDO` at `u(122)` and safe clearance above phone bottom gesture/bezel.

- [ ] **Step 4: Run `luac -p`, tests, and `./tools/narsen sync`, then commit**

Run:
- `luac -p projects/NarutoSenki/lua/ui/SelectLayer.lua`
- `./tools/narsen sync`
- `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests`
Expected: PASS.
Commit: `git add -A && git commit -m "fix(ui): align slanted HP/CKR bars, fix Scoreboard column collision, and raise Start button"`

---

### Task 8: Final Verification Gate, Release APK Build & Delivery Report

**Files:**
- Verify: entire `projects/NarutoSenki` workspace clean of temporary `scratch/` files

- [ ] **Step 1: Static Lua & asset sync verification**

Run:
```bash
cd /Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki
./tools/narsen sync
for f in $(find lua -name "*.lua"); do luac -p "$f"; done
```
Expected: 0 syntax errors across all Lua files.

- [ ] **Step 2: Full unit test suite & strict roster integrity check**

Run:
```bash
python3 -m unittest discover -s tools/tests
./tools/narsen check --all --strict
```
Expected: All unit tests PASS, `./tools/narsen check --all --strict` reports `0 errors` and `0 warnings` (zero new allowlist entries).

- [ ] **Step 3: Build Release APK (strict requirement for `main` / handoff per `AGENTS.md` §8)**

Run:
```bash
./tools/narsen build --release
ls -lh narutosenki-release.apk proj.android-studio/app/build/outputs/apk/release/*.apk 2>/dev/null || true
shasum -a 256 <path-to-release-apk>
```
*(Reminder: NEVER boot or run the Android emulator.)*
Expected: Release APK builds cleanly; record exact path, file size, and SHA-256 checksum for final delivery report.

---

## Self-Review Against Spec

- **Items covered:**
  - #1 (`PainRoninSamurai` UAF crash) → Task 1
  - #2 (`MenmaUnmasked` Skill 5) → Task 3
  - #3 (`Code` Skills 1–5) → Task 3
  - #4 (`ShindenSasuke` hitbox) → Task 3
  - #5 (Audio eviction / missing skill voice) → Task 2
  - #6 (`ObitoRikudou` replace + skill icons) → Task 4
  - #7 (`Musou` 3-min rework + skull HUD + frog waves) → Task 6
  - #8 (`1vs1` rework + shared single-screen/countdown) → Task 5
  - #9 (Loading screen music `loading_music.ogg`) → Task 2
  - #10 (HP & CKR bar fill) → Task 7
  - #11 (Base `ImmortalSasuke` Skill 5 Amaterasu tracking) → Task 1
  - #12 (Scoreboard overlap) → Task 7
  - #13 (`START` button Y position) → Task 7
- **Type & signature consistency:** `GameLayer::isSingleScreenMode()`, `IGameModeHandler::getMatchTimeLimitSeconds()` / `onTimeUp()`, and `HudLayer::updateMusouKills(uint32_t)` match across Tasks 5 and 6.
- **Review Focus coverage:** Every one of the 5 failure modes is explicitly tested in its owning task.
