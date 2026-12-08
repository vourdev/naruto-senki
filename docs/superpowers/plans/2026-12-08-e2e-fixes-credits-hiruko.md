# E2E Fixes, NSWOS Scrolling Credits & Chimera Hiruko Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Fix sprite animation/alignment bugs on `NarutoHokage` (skill04), `NarutoBaryon` (skill01–05), and `Eida` / `EidaDaemon`; upgrade `EidaDaemon` to autonomous puppet AI; implement NSWOS-style scrolling `CreditsLayer`; and import & ship playable **Chimera Hiruko** (`Hiruko`) on Page 5 slot 21.

**Architecture:** Use deterministic Python plist/XML frame normalization for sprite alignment without degrading pixel art, subclass/override `EidaDaemon::perform()` while leaving `Parents` untouched for `Chiyo`, refactor `CreditsLayer` onto `NswosTheme` + `CCClippingNode` scrolling, and stage + import `/Users/zero/Downloads/Hiruko` through `./narsen import` with `Hiruko.hpp` (`cBuff 17` skill swap).

**Tech Stack:** Cocos2d-x 2.x C++, Lua, Python 3 (Pillow, xml.etree, plistlib, unittest), `./narsen` CLI, Android NDK/Gradle.

**Spec:** `docs/superpowers/specs/2026-12-08-e2e-fixes-credits-hiruko-design.md`

## Global Constraints
- Pure NSWOS UI only — never generate legacy `Select/`, `Record/`, `Result/`, `Report/`, `Ougis/`, `{Hero}_avatar.png`, or `{Hero}_font.png`.
- All `./narsen check --all` checks must finish with `0 error(s), 0 warning(s)` (zero new allowlist entries).
- All Lua edits validated with `luac -p`, all unit tests pass under `python3 -m unittest discover -s projects/NarutoSenki/tools/tests -v`.
- Mandatory `./narsen build --release` on `main` after merge, and `adb emu kill` after any emulator checks.

## Review Focus
1. Corrupted `0x0` frames (`NarutoBaryon_Skill04_01..13`) or `0x0` dummy bullet frames (`Hiruko` `Ndasmu.png`) must not be left in `XML` / `plist`.
2. Normalized `plist` `offset` + `sourceColorRect` + `sourceSize` must stay mathematically consistent (`anchor (0.5, 0)`) and not break frame packing `<= 2048x2048`.
3. `EidaDaemon` must respect both autonomous puppet combat and `Eida` ride (`skill03` -> `setMonAttack 2` -> `skill11`), while `Parents` for `Chiyo` retains its existing tests & behavior.
4. `CreditsLayer` must loop smoothly without leaking timers/actions and preserve `CREDITS_MUSIC` + `backButton` + Android `keyBackClicked` -> `CreditsLayer_BackToStartMenu`.
5. `Hiruko` must have normalized ASCII `.ogg` audio, `cBuff 17` stance duration `<= skill03 cd`, drawn-reach caps (`getAttackReach`), calibrated `user_hero_faces.json` / `select_diamond_faces.json` entries, and 5 `§3.5` ringed skill icons.

---

### Task 1: Fix `NarutoHokage` (Skill 4) & `NarutoBaryon` (Skill 1–5) Anchors & Dead Frames

**Files:**
- Create: `projects/NarutoSenki/tools/tests/test_e2e_fixes_credits_hiruko.py`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/NarutoHokage/NarutoHokage*.plist`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/NarutoBaryon/NarutoBaryon*.plist`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/NarutoBaryon/NarutoBaryon.xml`

- [ ] **Step 1: Write failing regression tests** asserting:
  - Zero `0x0` or sub-8px corrupted frames referenced in `NarutoBaryon.xml` (`Skill04_01..13` purged/clean).
  - `NarutoHokage` `skill04` frames keep `boxY_bottom` within `[-40, +30]` (no `+118px` sky float or `-86..-90px` sink).
  - `NarutoBaryon` `skill01..05` frames keep `boxY_bottom` within `[-65, +35]` and `abs(center_x) <= 95` (no `-159..-205px` drop or `+226px` horizontal teleport), and `BW_Move` stays centered around the character/screen band rather than `-205px` underground.
- [ ] **Step 2: Run test to verify FAIL** (`unittest ...test_e2e_fixes_credits_hiruko`).
- [ ] **Step 3: Clean `NarutoBaryon.xml` & normalize `.plist` `offset`/`sourceColorRect` on `NarutoHokage` `Skill04_*` and `NarutoBaryon` `Skill01..05`**, then visually inspect updated contact sheets against `Idle_01`.
- [ ] **Step 4: Run test + `./narsen check NarutoHokage --strict` + `./narsen check NarutoBaryon --strict` -> PASS**, commit.

---

### Task 2: Fix `Eida` & `EidaDaemon` Skill Frames + Upgrade `EidaDaemon` to Autonomous Puppet AI

**Files:**
- Modify: `projects/NarutoSenki/Classes/Core/Kuchiyose/EidaDaemon.hpp`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Eida/Eida.xml`
- Modify: `projects/NarutoSenki/Resources/Unit/Ninja/Eida/Eida*.plist`
- Modify: `projects/NarutoSenki/Resources/Unit/Kugutsu/EidaDaemon/EidaDaemon.xml`
- Modify: `projects/NarutoSenki/Resources/Unit/Kugutsu/EidaDaemon/EidaDaemon.plist`
- Test: `projects/NarutoSenki/tools/tests/test_e2e_fixes_credits_hiruko.py`

- [ ] **Step 1: Add failing tests** asserting:
  - `EidaDaemon.hpp` overrides `perform()` cleanly with puppet leash (`kAttackRange - 48`), Hero/Flog/Tower targeting, active chase (`!_skillChangeBuffValue`), and autonomous `SKILL1` + `nAttack` without gating behind `_master->isFreeState()`, while `Parents.hpp` stays intact for `Chiyo`.
  - `Eida.xml` `skill05` contains zero leftover `Eida_S3_*`/`Eida_S2_*`/`Eida_Wake_*` frames, and `Eida` `S4` + `EidaDaemon` `Skill01`/`nAttack` offsets keep `boxY_bottom` grounded (`>= -35`, no `-75..-84px` sink), and `EidaDaemon.xml` `nAttack` has `attackValue > 0`.
- [ ] **Step 2: Run test to verify FAIL**.
- [ ] **Step 3: Implement `EidaDaemon::perform()`, clean `Eida.xml` (`skill01..05`), normalize `Eida`/`EidaDaemon` `.plist` offsets, and update `EidaDaemon.xml`**, visually verifying contact sheets.
- [ ] **Step 4: Run tests + `./narsen check Eida --strict` + `./narsen check EidaDaemon --strict` -> PASS**, commit.

---

### Task 3: Implement NSWOS-Style Scrolling `CreditsLayer`

**Files:**
- Modify: `projects/NarutoSenki/Classes/CreditsLayer.h`
- Modify: `projects/NarutoSenki/Classes/CreditsLayer.cpp`
- Test: `projects/NarutoSenki/tools/tests/test_e2e_fixes_credits_hiruko.py`

- [ ] **Step 1: Add failing test** verifying `CreditsLayer.h` / `CreditsLayer.cpp` implement scrolling credits (`startScrolling`, `restartCredits`), use `NswosTheme` helpers (`menu/menu_bg`, `addFogs`, `menu/brush`, `kFont` / `kColorWarmGold`, `backButton`), credit Original Naruto Senki (`Zakume`, `BlackIsle`), NSWOS (`Donquixote Senki`, `Rudi Gm`), and Blacksoul/NARSEN/V5–V12 contributors without legacy static `credits01`/`credits02`.
- [ ] **Step 2: Run test to verify FAIL**.
- [ ] **Step 3: Implement scrolling `CreditsLayer`** with `CCClippingNode` viewport, smooth `MoveTo` + `CallFunc` loop (`restartCredits`), bottom fade/hint, `CREDITS_MUSIC`, and `backButton`/`keyBackClicked` calling `CreditsLayer_BackToStartMenu`.
- [ ] **Step 4: Run tests -> PASS**, commit.

---

### Task 4: Import Chimera `Hiruko`, Implement `Hiruko.hpp`, Wire Page 5 Slot 21, Balance & AI

**Files:**
- Create: `projects/NarutoSenki/Resources/Unit/Ninja/Hiruko/*` (via `./narsen import`)
- Create: `projects/NarutoSenki/Resources/Unit/Mon/HirukoShenwei.xml`
- Create: `projects/NarutoSenki/Resources/Unit/Projectile/HirukoWaterCanon.xml`
- Create: `projects/NarutoSenki/Resources/Audio/Hiruko/*.ogg`, `Audio/Intro/Hiruko.ogg`, `Audio/Ougis/Hiruko_ougis.ogg`
- Create: `projects/NarutoSenki/Classes/Core/Shinobi/Hiruko.hpp`
- Modify: `Classes/Enums/HeroEnum.h`, `Classes/Core/Provider.hpp`, `Classes/Data/UnitDefines.h`, `Classes/Data/CharacterRegistry.h`, `Classes/Data/CharacterDisplayMeta.h`, `Classes/Data/AiProfiles.h`, `lua/class/basic.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/utils/utils.lua`, `tools/balance.py`
- Test: `projects/NarutoSenki/tools/tests/test_e2e_fixes_credits_hiruko.py`

- [ ] **Step 1: Add failing tests** for `Hiruko` registration (`HeroEnum::Hiruko`, `UnitDefines`, `Provider`, `basic.lua` Page 5 slot 21, `Hiruko.hpp` stance buff-17 & `getAttackReach` caps, ASCII OggS audio, zero orphan actions/units).
- [ ] **Step 2: Run test to verify FAIL**.
- [ ] **Step 3: Stage `/Users/zero/Downloads/Hiruko` cleanly**, normalize XML (`line 14` fix, strip cheats, rename `Kakashi`/`Shenwei`/`WaterCanon`/`Ndasmu` -> `Hiruko`/`HirukoShenwei`/`HirukoWaterCanon`/`Hiruko_Empty`, fix `skill03` `attackRangeY=15 <= cd=20`, normalize skill offsets), run `./narsen import`, create `Hiruko.hpp`, wire C++/Lua/balance/AI.
- [ ] **Step 4: Run `luac -p`, tests (`test_balance`, `test_ai_profile`, `test_e2e_fixes_credits_hiruko`), and `./narsen check Hiruko --strict` -> PASS**, commit.

---

### Task 5: Hiruko NSWOS UI Portraits (`search_web`) & 5 Skill Icons (`§3.5`)

**Files:**
- Modify: `projects/NarutoSenki/tools/user_hero_faces.json`
- Modify: `projects/NarutoSenki/tools/select_diamond_faces.json`
- Modify: `projects/NarutoSenki/lua/ui/NswosAssets.lua`, `projects/NarutoSenki/Classes/UI/NswosAssets.h`
- Create: `projects/NarutoSenki/Resources/UI/NSWOS/{hero/sel,hero/half,hero/head,hero/slain,result/small}/Hiruko.png`
- Create: `projects/NarutoSenki/Resources/OugisNSWOS/Hiruko_CutIn.png`
- Create: `projects/NarutoSenki/Resources/UI/Hiruko_skill1..5.png`

- [ ] **Step 1: Download & verify clean 2D anime render of Hiruko** (`Toroi-san` DeviantArt), save to `/Users/zero/Projects/NARSEN/raw_assets/branding/heroes/Hiruko.png`, calibrate `[ex, ey, s, "branding"]` in `user_hero_faces.json` & `select_diamond_faces.json`, run `build_nswos_ui.py` & `nswos_user_cutin.py` (preserving `load/` & `online/`), visually inspect portraits alongside `Naruto` SoT.
- [ ] **Step 2: Generate `Hiruko_skill1..5.png` per `AGENTS.md §3.5`** (extract peak S1–S5 Hiruko frames -> labeled collage -> ChatGPT `Project > Narsen` -> `tools/make_skill_icons.py`), inspect all 5 icons, clean temp scratch files.
- [ ] **Step 3: Run `./narsen sync`, `./narsen check Hiruko --strict`, `test_avatar`, and `test_e2e_fixes_credits_hiruko` -> PASS**, commit.

---

### Task 6: Whole-Branch Review, E2E Release APK Check, Merge to `main` & Push

- [ ] **Step 1: Run full local verification suite** (`./narsen sync`, `./narsen check --all`, `luac -p`, `python3 -m unittest discover -s projects/NarutoSenki/tools/tests -v`, `./narsen build --release`).
- [ ] **Step 2: Dispatch fresh `pro` code reviewer on `main..HEAD`**, fix any Critical/Important findings cleanly with TDD.
- [ ] **Step 3: Boot `Pixel_Spoof` emulator**, install release APK, spot-check Credits, `NarutoHokage`, `NarutoBaryon`, `Eida + EidaDaemon`, `Hiruko` + check `logcat`, then kill emulator (`adb emu kill`).
- [ ] **Step 4: Merge `feat/e2e-fixes-credits-hiruko` into `main`**, re-run `./narsen check --all`, `luac -p`, `unittest`, and **mandatory post-merge `./narsen build --release` on `main`**, then push `origin main` & feature branch.
