# V12 & MWF Characters, Replacements, and Suigetsu Diamond Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add `Eida` (+ `EidaDaemon` companion), `Mamushi`, and `Namida` from Sprite Character V12, replace `Raikage3` (`MWF Danzo`) and `Toneri` (`MWF Kushina` Tenseigan Chakra Mode), normalize all folder/file/audio names, regenerate 5 skill icon sets + 4 portrait sets, and align `Suigetsu`'s select diamond (`hero/sel/Suigetsu.png`) with his `branding` art.

**Architecture:** Stage all source packs into clean NARSEN-named folders (renaming `Chiyo`→`Eida`, `Parents`→`EidaDaemon`, `Sanbao`→`EidaSanbao`, `DmnFx`→`EidaDmnFx`, `Orochimaru`→`Mamushi`, `Blt/`→`Projectile/`, `Sumire`→`Namida`, `AUdio/`→`Audio/`, `Danzo`→`Raikage3`, `Kushina`→`Toneri`) and import via `./narsen import` / `--replace`. Generalize the `Chiyo`/`Parents` guardian companion mechanics into shared predicates (`HeroEnum::isGuardianMaster`, `KugutsuEnum::isGuardianPuppet`) and shared `GuardianMaster`/`GuardianPuppet` templates for `Eida` + `EidaDaemon`, register `Mamushi`/`Namida`/`Raikage3`/`Toneri` as `GenericShinobi` with `getDrawnAttackReach` hitbox caps, and build pure NSWOS portraits + 5 skill icon sheets following `AGENTS.md §2–§3`.

**Tech Stack:** C++11 (Cocos2d-x 3.x), LuaJIT (`luac`), Python 3 (`tools/narsen`, `tools/import_lib.py`, `tools/balance.py`, `tools/ai_profile.py`, `tools/nswos_heroes.py`, `tools/build_nswos_ui.py`, `tools/make_select_diamond.py`, `tools/make_skill_icons.py`), `ffmpeg` (Ogg Vorbis transcoding), Gradle/NDK (`./narsen build --release`), Android `adb` emulator.

**Spec:** [2026-12-07-v12-mwf-characters-design.md](file:///Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/docs/superpowers/specs/2026-12-07-v12-mwf-characters-design.md)

## Global Constraints

- Only `./narsen import` (no manual asset copy); unique prefixes (`Eida_`, `EidaDaemon_`, `Mamushi_`, `Namida_`, `Raikage3_`, `Toneri_`), format-2 plists ≤ 2048×2048, ASCII lowercase `.ogg` audio registered in `Resources/Audio/list.xml` with exact Android filename casing.
- Zero Legacy UI outputs; pure NSWOS UI (`hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, `OugisNSWOS/*_CutIn`, `UI/*_skill1..5.png`, `HeroDisplayConfig.lua`).
- `AGENTS.md §3.4`: Search DeviantArt / official 2D cel-shaded renders via `search_web` first for `Eida`, `Mamushi`, `Namida`, and `Toneri` TCM; request explicit user approval before any ChatGPT portrait generation fallback.
- `AGENTS.md §3.5`: Generate all 5 skill icon sets (`Eida`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`) using labeled reference collages (`Style UI Skill` + peak frames `S1..S5`), per-slot jutsu prompt details, and `tools/make_skill_icons.py` (`176x176`).
- `AGENTS.md §8`: Zero errors/warnings in `./narsen check --all` (zero new allowlist entries), `tools/tests` unittest 100% pass, `luac -p` pass on all `.lua`, emulator E2E verified then killed (`adb emu kill`), mandatory `./narsen build --release` when merged to `main`.

## Review Focus

- **Orphaned `.mp3`/`.wav`, uppercase `Audio/`/`AUdio/` or `"none"` sound cues breaking Android audio:** Pinned by `test_v12_mwf_all_audio_ascii_ogg_and_cased` checking every imported XML `<e type="setSound">` & `Audio/list.xml` entry is lowercase-ASCII `.ogg` and exists with exact filesystem case.
- **Eida companion `EidaDaemon` + `EidaDmnFx` missing `Parents` C++ hooks or missing `DmnFx` sprite resolution:** Pinned by `test_eida_daemon_companion_and_hooks` verifying `Eida.hpp`/`EidaDaemon.hpp` share guardian master/puppet logic, `CharacterBase.cpp` routes `isGuardianMaster`/`isGuardianCompanion`, `LoadLayer.cpp` preloads `EidaDaemon`, and `EidaDmnFx` frames resolve inside `EidaDaemon.plist`.
- **Legacy transform leftovers (`Namida` `skill09..12` calling `setMonAttack:1`, `Mamushi` `skill10`, `MWF Danzo` orphaned `Projectile/Danzo.xml`):** Pinned by `test_v12_mwf_no_orphan_actions_or_subunits` asserting `Namida` and `Mamushi` have cleanly trimmed action sets without phantom `setMonAttack`, and unused `Danzo.xml` projectile is absent.
- **Unbounded `contentSize.width / 2` melee/skill hitboxes on wide canvases (`Raikage3`, `Toneri`, `Mamushi`, `Namida`, `Eida`):** Pinned by `test_v12_mwf_drawn_reach_caps` verifying `getAttackReach(bool front)` overrides + `getDrawnAttackReach(front)` caps and tight `attackRangeX` bounds.
- **`Opsi B` Page 5/6 roster slots + `Suigetsu` diamond `"branding"` consistency:** Pinned by `test_roster_layout_opsi_b_and_suigetsu_diamond` checking exact Page 5/6 indices in `basic.lua` (`Namida` Page 5 slot 20, `Mamushi` Page 6 slot 16, `Eida` Page 6 slot 24) and `select_diamond_faces.json["Suigetsu"][3] == "branding"`.

---

## File Structure

- **Tools & Tests:**
  - `projects/NarutoSenki/tools/tests/test_v12_mwf_roster.py` (New regression suite covering all 5 Review Focus modes)
  - `projects/NarutoSenki/tools/select_diamond_faces.json`, `projects/NarutoSenki/tools/user_hero_faces.json`, `projects/NarutoSenki/tools/nswos_heroes.py`
  - `projects/NarutoSenki/tools/tests/test_avatar.py` (verified untouched/passing)
- **C++ Engine & Headers:**
  - `Classes/Enums/HeroEnum.h`, `Classes/Enums/KugutsuEnum.h`, `Classes/CharacterBase.cpp` (shared guardian master/puppet predicates & `Hero` hooks)
  - `Classes/Core/Shinobi/Chiyo.hpp`, `Classes/Core/Kuchiyose/Parents.hpp` (shared `GuardianMaster` / `GuardianPuppet` templates)
  - `Classes/Core/Shinobi/{Eida,Mamushi,Namida}.hpp` (New), `Classes/Core/Kuchiyose/EidaDaemon.hpp` (New)
  - `Classes/Core/Shinobi/{Raikage3,Toneri}.hpp` (Updated `getAttackReach` overrides)
  - `Classes/Core/Provider.hpp`, `Classes/LoadLayer.cpp`, `Classes/Data/{CharacterRegistry.h,UnitDefines.h,CharacterDisplayMeta.h,AiProfiles.h}`
- **Lua UI & Roster:**
  - `lua/class/basic.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/utils/utils.lua`, `lua/ui/{NswosAssets.lua,Classes/UI/NswosAssets.h}` (auto-updated by `build_nswos_ui.py`)
- **Resources:**
  - `Resources/Unit/Ninja/{Eida,Mamushi,Namida,Raikage3,Toneri}/*`
  - `Resources/Unit/Kuchiyose/EidaDaemon/*`
  - `Resources/Unit/Mon/{EidaSanbao,MamushiAkar,MamushiCakarX,...}.xml`
  - `Resources/Unit/Projectile/{EidaDmnFx,MamushiBlt01,MamushiBlt02,NamidaKunai,NamidaSRK,Toneri*}.xml`
  - `Resources/Audio/{Eida,EidaDaemon,Mamushi,Namida,Raikage3,Toneri}/*`, `Resources/Audio/list.xml`
  - `Resources/UI/NSWOS/**`, `Resources/OugisNSWOS/*_CutIn.png`, `Resources/UI/*_skill1..5.png`

---

### Task 1: Feature Branch Setup, Design Doc Commit, and Shared Guardian Companion Helpers (`C++`)

**Files:**
- Modify: `projects/NarutoSenki/Classes/Enums/HeroEnum.h:1-237`
- Modify: `projects/NarutoSenki/Classes/Enums/KugutsuEnum.h:1-12`
- Modify: `projects/NarutoSenki/Classes/Core/Shinobi/Chiyo.hpp:1-188`
- Modify: `projects/NarutoSenki/Classes/Core/Kuchiyose/Parents.hpp:1-161`
- Modify: `projects/NarutoSenki/Classes/CharacterBase.cpp` (`HeroEnum::Chiyo` & `KugutsuEnum::Parents` sites)
- Create: `projects/NarutoSenki/Classes/Core/Shinobi/Eida.hpp`
- Create: `projects/NarutoSenki/Classes/Core/Kuchiyose/EidaDaemon.hpp`
- Test: `projects/NarutoSenki/tools/tests/test_v12_mwf_roster.py`

**Interfaces:**
- Produces: `HeroEnum::Eida`, `KugutsuEnum::EidaDaemon`, `HeroEnum::isGuardianMaster(const string &)`, `KugutsuEnum::isGuardianCompanion(const string &)`, template base `GuardianMaster<MasterTag, PuppetClass, PuppetTag>` in `Chiyo.hpp`, template base `GuardianPuppet<PuppetClass>` in `Parents.hpp`.

- [ ] **Step 1: Create feature branch and commit approved design spec**

```bash
git -C NarutoSenki-Blacksoul checkout -b feat/v12-mwf-characters
git -C NarutoSenki-Blacksoul add docs/superpowers/specs/2026-12-07-v12-mwf-characters-design.md docs/superpowers/plans/2026-12-07-v12-mwf-characters.md
git -C NarutoSenki-Blacksoul commit -m "docs: add V12 & MWF 5-character design spec and implementation plan"
```

- [ ] **Step 2: Write the failing unit tests in `tools/tests/test_v12_mwf_roster.py`**

Include tests covering all 5 Review Focus conditions (`test_eida_daemon_companion_and_hooks`, `test_v12_mwf_all_audio_ascii_ogg_and_cased`, `test_v12_mwf_no_orphan_actions_or_subunits`, `test_v12_mwf_drawn_reach_caps`, `test_roster_layout_opsi_b_and_suigetsu_diamond`).

- [ ] **Step 3: Run test to verify failure**

Run: `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -p test_v12_mwf_roster.py -v`  
Expected: FAIL (heroes, headers, and assets not added yet).

- [ ] **Step 4: Refactor `Chiyo` & `Parents` into parameterized templates + shared predicates**

Add `HeroEnum::Eida`, `HeroEnum::Mamushi`, `HeroEnum::Namida`, and `inline bool HeroEnum::isGuardianMaster(const std::string &name)` in `HeroEnum.h`; add `KugutsuEnum::EidaDaemon` and `inline bool KugutsuEnum::isGuardianCompanion(const std::string &name)` in `KugutsuEnum.h`. Update all 16 `HeroEnum::Chiyo` / `KugutsuEnum::Parents` checks in `CharacterBase.cpp` to call those predicates so `Eida` and `EidaDaemon` share `-25%` damage mitigation, `GroupBuff` ally stun protection, idle facing sync, and `setMonAttack` routing cleanly without copying `Chiyo.hpp` or `Parents.hpp`. Extract template base `GuardianMaster` in `Chiyo.hpp` and `GuardianPuppet` in `Parents.hpp`; implement `Eida.hpp` and `EidaDaemon.hpp` using them.

- [ ] **Step 5: Run C++ test & syntax check (`test_eida_daemon_companion_and_hooks`)**

Run: `python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_v12_mwf_roster.py -k test_eida_daemon -v` (will partially pass C++ header checks once XML/assets land in Task 2).

- [ ] **Step 6: Commit Task 1**

```bash
git -C NarutoSenki-Blacksoul add -A
git -C NarutoSenki-Blacksoul commit -m "feat(v12): add shared guardian companion templates and C++ hooks for Eida + EidaDaemon"
```

---

### Task 2: Stage, Normalize Audio/XML, and Import V12 Characters (`Eida` + `EidaDaemon`, `Mamushi`, `Namida`)

**Files:**
- Create: `Resources/Unit/Ninja/{Eida,Mamushi,Namida}/*`
- Create: `Resources/Unit/Kuchiyose/EidaDaemon/*`
- Create: `Resources/Unit/Mon/{EidaSanbao,MamushiAkar,MamushiCakarX}.xml`
- Create: `Resources/Unit/Projectile/{EidaDmnFx,MamushiBlt01,MamushiBlt02,NamidaKunai,NamidaSRK}.xml`
- Create/Modify: `Resources/Audio/{Eida,EidaDaemon,Mamushi,Namida}/*`, `Resources/Audio/list.xml`
- Create/Modify: `Classes/Core/Shinobi/{Mamushi,Namida}.hpp`

**Interfaces:**
- Produces: Imported XML/plists/audio for `Eida`, `EidaDaemon`, `Mamushi`, `Namida` with normalized ASCII filenames, `GenericShinobi` classes `Mamushi` and `Namida` overriding `getAttackReach(bool front)`.

- [ ] **Step 1: Prepare temporary staging directory under `brain/.../scratch/v12_stage/`**

Normalize all non-standard folder names and audio files cleanly before calling `./narsen import`:
1. `Eida`: rename `Chiyo/` → `Eida/`, `Parents/` → `EidaDaemon/`, copy `raw_assets/mwf_senki_fixed_extracted/_raw_assets/Unit/Projectile/DmnFx.xml` into `Projectile/DmnFx.xml`, rename `Mon/Sanbao.xml` → `Mon/EidaSanbao.xml`, convert all `.mp3`/`.wav` in `Audio/Daemon`, `Audio/Eida`, `Audio/Effect` to ASCII lowercase `.ogg` (`ffmpeg -y -i ... -c:a libvorbis -q:a 4`), rename audio dirs/paths to `Audio/Eida/` & `Audio/EidaDaemon/`, update XML `<e type="setSound">` paths + `<e type="setMon">EidaSanbao</e>` + `<e type="setBullet">EidaDmnFx</e>`. Also ensure any missing shared SFX referenced (e.g., `BEAM.ogg`) exists in `Resources/Audio/Effect/` or `Audio/Eida/`.
2. `Mamushi`: rename `Orochimaru/` → `Mamushi/`, `Blt/` → `Projectile/`, fix `action value=` → `action name=` in `MamushiBlt01/02.xml`, inspect/resolve `MamushiNol` placeholder inside `MamushiAkar.xml`/`MamushiCakarX.xml` (use transparent 1x1 `Mamushi_none` frame in sheet), remove dead `skill10` from `Mamushi.xml`, transcode `.mp3` → lowercase ASCII `.ogg` under `Audio/Mamushi/`.
3. `Namida`: rename `Sumire/` → `Namida/`, `AUdio/` → `Audio/`, fix `action value=` → `action name=` in `NamidaSRK.xml`, rename `KunaiNamida` → `NamidaKunai`, strip legacy `Sumire` transform actions `skill09..12` from `Namida.xml`, transcode `.mp3` → lowercase ASCII `.ogg` under `Audio/Namida/`.

- [ ] **Step 2: Dry-run and execute `./narsen import` for `Eida`, `EidaDaemon`, `Mamushi`, `Namida`**

Run: `./narsen import ... --dry-run` first for each unit; inspect every warning; run actual `./narsen import` into `Resources/`.

- [ ] **Step 3: Audit frame opaque extents & add `Mamushi.hpp` / `Namida.hpp` / `Eida.hpp` hitbox reach caps**

Run Python opaque frame bound inspector on `Eida`, `EidaDaemon`, `Mamushi`, `Namida` (`nAttack`, `skill01..05`, Mons, Projectiles). Override `getAttackReach(bool front)` in `Mamushi.hpp`, `Namida.hpp`, and `Eida.hpp` using `getDrawnAttackReach(front)` caps + tune `attackRangeX` in XML so hitboxes match visual strikes.

- [ ] **Step 4: Run `./narsen check` per imported hero**

Run: `./narsen check Eida --strict && ./narsen check EidaDaemon --strict && ./narsen check Mamushi --strict && ./narsen check Namida --strict` (once C++ registration is added in Task 4, expect 0 errors/warnings; right now confirm asset/XML/audio checks report zero missing frames or sound case errors).

- [ ] **Step 5: Commit Task 2 assets**

```bash
git -C NarutoSenki-Blacksoul add projects/NarutoSenki/Resources/ projects/NarutoSenki/Classes/Core/Shinobi/Mamushi.hpp projects/NarutoSenki/Classes/Core/Shinobi/Namida.hpp
git -C NarutoSenki-Blacksoul commit -m "feat(v12): import normalized Eida (+EidaDaemon), Mamushi, and Namida sprites & kits"
```

---

### Task 3: Stage and Replace MWF `Raikage3` (`Danzo`) and `Toneri` (`Kushina` TCM)

**Files:**
- Modify/Replace: `Resources/Unit/Ninja/{Raikage3,Toneri}/*`
- Create/Modify: `Resources/Unit/Projectile/Toneri*`, `Resources/Audio/{Raikage3,Toneri}/*`, `Resources/Audio/list.xml`
- Modify: `Classes/Core/Shinobi/{Raikage3,Toneri}.hpp`

**Interfaces:**
- Produces: Replaced `Raikage3` (`3th Raikage` from `MWF Danzo`) and `Toneri` (`Toneri TCM` from `MWF Kushina`), zero collisions with existing units, updated `getAttackReach` bounds.

- [ ] **Step 1: Inspect & stage `MWF Danzo` (`Raikage3`) and `MWF Kushina` (`Toneri TCM`)**

1. `Raikage3`: Stage `mwf_senki_fixed_extracted/_raw_assets/Unit/Ninja/Danzo/*` + `Audio/ARaikage` + `Audio/Rkg` (`Listrik.wav`, `.mp3` → ASCII lowercase `.ogg` under `Audio/Raikage3/`); strip `<e type="setSound">*/none</e>`; fix `KnockDownDown` typo → `KnockDown`; exclude orphaned `_raw_assets/Unit/Projectile/Danzo.xml`.
2. `Toneri`: Stage `mwf_senki_fixed_extracted/_raw_assets/Unit/Ninja/Kushina/*` + merge `ToneriEx.plist/.png` + bullets (`Aura1..4`, `WalkAura`, `2T`, `Bullet2T`, `Wos3` renamed to `ToneriAura1..4`, `ToneriWalkAura`, `Toneri2T`, `ToneriBullet2T`, `ToneriWos3`) + `Audio/ToneriPS/` (`*.mp3/*.ogg` → lowercase ASCII `.ogg` under `Audio/Toneri/`). Audit `Kushina.xml` `Idle`/`Walk` `Aura1..4` spawns & `skill10..12`: drop dead `skill10..12` if no buff triggers them and keep `Aura` spawns clean without excessive bullet churn or hitbox spam (`attackValue=0` on cosmetic aura).

- [ ] **Step 2: Run `./narsen import --replace` for `Raikage3` and `Toneri`**

Verify zero frame collisions, plist ≤ 2048×2048, and clean removal of obsolete `Toneri` / `Raikage3` shards not used by the replacement kits.

- [ ] **Step 3: Audit frame opaque extents & add `getAttackReach` caps in `Raikage3.hpp` & `Toneri.hpp`**

Measure opaque sprite reach for every skill & projectile; override `getAttackReach(bool front)` in `Raikage3.hpp` and `Toneri.hpp` using `getDrawnAttackReach(front)` caps + tune XML `attackRangeX`.

- [ ] **Step 4: Commit Task 3 replacements**

```bash
git -C NarutoSenki-Blacksoul add -A
git -C NarutoSenki-Blacksoul commit -m "feat(mwf): replace Raikage3 (Danzo slot) and Toneri (Kushina TCM slot)"
```

---

### Task 4: Wire C++ Registry, Preloading, Lua Roster (`Opsi B`), Balance, & AI Profiles

**Files:**
- Modify: `Classes/Core/Provider.hpp`, `Classes/Data/{CharacterRegistry.h,UnitDefines.h,CharacterDisplayMeta.h,AiProfiles.h}`, `Classes/LoadLayer.cpp`
- Modify: `lua/class/{basic.lua,HeroDisplayConfig.lua}`, `lua/utils/utils.lua`
- Modify: `tools/balance.py` (only if any curve group list needs `Eida`/`Mamushi`/`Namida`), run `--fit` on all 5 kits

**Interfaces:**
- Consumes: Task 1 C++ classes (`Eida`, `EidaDaemon`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`), Tasks 2–3 imported XMLs.
- Produces: Playable + COM selectable `Eida`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`; passing `test_v12_mwf_roster.py`, `test_balance.py`, `test_ai_profile.py`, `./narsen check --all`, and `luac -p`.

- [ ] **Step 1: Register C++ heroes/kugutsu (`Provider.hpp`, `CharacterRegistry.h`, `UnitDefines.h`, `CharacterDisplayMeta.h`, `LoadLayer.cpp`)**

Wire `Eida`, `Mamushi`, `Namida` across `Provider.hpp` + `EidaDaemon` Kugutsu factory + `kHeroList` + `CharacterRegistry::getCustomHeroes` + `CharacterDisplayMeta.h` + `LoadLayer.cpp` (`Eida` preloads & unloads `EidaDaemon` sprites/audio cleanly alongside `Chiyo`/`Parents`).

- [ ] **Step 2: Register Lua roster (`basic.lua` `Opsi B`, `HeroDisplayConfig.lua`, `utils.lua`)**

Place `Namida` in Page 5 (`Row 2 Col 3` after `TobiExtermination`), `Mamushi` in Page 6 (`Row 1 Col 7`), and `Eida` in Page 6 (`Row 2 Col 7`), updating Page 5/6 section headings in `ns.RosterPages` without shifting existing Page 6 heroes; add `HeroDisplayConfig.lua` entries and `utils.lua` `heroes` table entries (`Eida`, `Mamushi`, `Namida`). Verify via `luac -p`.

- [ ] **Step 3: Fit `one_form` power curve & regenerate `AiProfiles.h`**

Run:
```bash
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py --fit Eida Mamushi Namida Raikage3 Toneri
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/ai_profile.py
```

- [ ] **Step 4: Run `test_v12_mwf_roster.py` (C++, Audio, Actions, Reach, Layout) + `test_balance.py` + `test_ai_profile.py` + `./narsen check --all`**

Run:
```bash
./narsen check --all
python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_v12_mwf_roster.py NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_balance.py NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_ai_profile.py -v
```
Expected: 0 errors/warnings; all tests PASS.

- [ ] **Step 5: Commit Task 4**

```bash
git -C NarutoSenki-Blacksoul add -A
git -C NarutoSenki-Blacksoul commit -m "feat(roster): wire C++/Lua registration, Page 5/6 Opsi B slots, AI profiles, and balance for V12 & MWF"
```

---

### Task 5: Source 2D UI Renders, Regenerate Portraits (`Eida`, `Mamushi`, `Namida`, `Toneri` TCM), & Fix `Suigetsu` Diamond

**Files:**
- Create/Update: `/Users/zero/Projects/NARSEN/raw_assets/branding/heroes/{Eida,Mamushi,Namida,Toneri}.png` (and matching `OugisNSWOS/{Hero}_CutIn.png`)
- Modify: `tools/{user_hero_faces.json,select_diamond_faces.json,nswos_heroes.py}`
- Modify: `Resources/UI/NSWOS/hero/{sel,half,head,slain}/*`, `Resources/UI/NSWOS/result/small/*`, `Classes/UI/NswosAssets.h`, `lua/ui/NswosAssets.lua`

- [ ] **Step 1: Search & download 2D cel-shaded renders via `search_web` (`AGENTS.md §3.4`)**

Inspect DeviantArt transparent renders for **Eida**, **Mamushi**, **Namida Suzumeno**, and **Toneri Tenseigan Chakra Mode (cyan)** using `search_web` + `curl`/`ego-browser` (checking transparency, 2D cel-shaded anime style, open face, no flat cuts/excess background). **If any character lacks a usable DeviantArt 2D render, pause and ask user permission before generating via ChatGPT.**

- [ ] **Step 2: Calibrate `[ex, ey, s, source]` + rebuild targeted NSWOS UI + `Suigetsu` diamond**

Update `tools/user_hero_faces.json` for `Eida`, `Mamushi`, `Namida`, `Toneri`, and update `tools/select_diamond_faces.json` (`Suigetsu` changed from `bs_half` to `[190.0, 224.0, 2.2, "branding"]`; calibrated `Eida`, `Mamushi`, `Namida`, `Toneri`). Set `SLAIN_TUNE` entries if needed. Run:
```bash
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/make_select_diamond.py Suigetsu Eida Mamushi Namida Toneri
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/build_nswos_ui.py --heroes Suigetsu,Eida,Mamushi,Namida,Toneri
```
Also regenerate `OugisNSWOS/{Eida,Mamushi,Namida,Toneri}_CutIn.png` (`tools/nswos_user_cutin.py`).

- [ ] **Step 3: Visually inspect all regenerated portraits side-by-side against `Naruto` SoT**

Read `sel`, `half`, `head`, `slain`, and `CutIn` images in `Resources/UI/NSWOS/` to verify framing, eye alignment `(118, 98)`, zero clipping, and `Suigetsu` diamond consistency. Run `test_avatar.py` and `test_v12_mwf_roster.py`.

- [ ] **Step 4: Commit Task 5**

```bash
git -C NarutoSenki-Blacksoul add -A
git -C NarutoSenki-Blacksoul commit -m "ui(portraits): add Eida/Mamushi/Namida/Toneri TCM NSWOS portraits and align Suigetsu diamond"
```

---

### Task 6: Generate 5 Skill Icon Sets (`Eida`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`) (`AGENTS.md §3.5`)

**Files:**
- Create/Replace: `Resources/UI/{Eida,Mamushi,Namida,Raikage3,Toneri}_skill1..5.png`

- [ ] **Step 1: Audit XML + extract peak frames `S1..S5` per character & build 5 labeled collages**

Build one labeled collage per hero containing `Style UI Skill` (e.g., `UI/BijuuNaruto_skill1.png`) + extracted peak sprite frames `S1..S5` with exact jutsu names.

- [ ] **Step 2: Generate 5 horizontal 3:1 sheets in ChatGPT (`Project > Narsen` via `ego-browser`)**

Upload each hero's reference collage + explicit per-slot jutsu VFX prompt (`2172×724` 5-tile white background `#FFFFFF`, 2D cel-shaded, zero faces/heads/rings/text). Save raw sheets into `raw_assets/branding/skill_icons/{Hero}_icons_raw.png`.

- [ ] **Step 3: Slice, pad, vignette, & apply official NSWOS ring (`tools/make_skill_icons.py`)**

Run `python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/make_skill_icons.py <Hero> raw_assets/branding/skill_icons/<Hero>_icons_raw.png --slots 1,2,3,4,5` for `Eida`, `Mamushi`, `Namida`, `Raikage3`, and `Toneri`. Clean temporary collages.

- [ ] **Step 4: Visually inspect all 25 generated skill icons & run `./narsen sync && ./narsen check --all`**

- [ ] **Step 5: Commit Task 6**

```bash
git -C NarutoSenki-Blacksoul add -A
git -C NarutoSenki-Blacksoul commit -m "ui(skills): generate NSWOS skill1..5 icons for Eida, Mamushi, Namida, Raikage3, and Toneri"
```

---

### Task 7: Final Full Verification, Release APK, Emulator E2E Test, Merge to `main`, & Push (`AGENTS.md §8`)

**Files:**
- Build output (gitignored): `projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk`

- [ ] **Step 1: Run complete test & lint suite on feature branch**

Run:
```bash
./narsen sync
./narsen check --all
find NarutoSenki-Blacksoul/projects/NarutoSenki/lua -name '*.lua' -exec luac -p {} +
python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -v
```
Expected: 0 errors, 0 warnings, 100% tests PASS.

- [ ] **Step 2: Build release APK and verify E2E on Android emulator (`Pixel_Spoof`)**

Run `./narsen build --release`, boot `Pixel_Spoof`, install APK (`adb install -r ...`), navigate Page 2 (`Suigetsu` diamond), Page 4 (`Raikage3`), Page 5 (`Namida`, `Toneri`), Page 6 (`Eida`, `Mamushi`), test detail screens + live battle (`Eida` + `EidaDaemon`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`), inspect `adb logcat` (`NARSEN_ERR|NARSEN_WARN|FATAL|SIGSEGV` == empty), then shut down emulator (`adb -s emulator-5554 emu kill`, verify `adb devices` is empty).

- [ ] **Step 3: Merge `feat/v12-mwf-characters` to `main`, run mandatory post-merge verification & release APK (`§8.3`), and push**

Run `./narsen check --all`, `luac -p`, `tools/tests`, `./narsen build --release` on `main`, record exact APK size and SHA-256, and push both `main` and `feat/v12-mwf-characters` to `origin`.

---

## Self-Review

1. **Spec coverage:** Every item in the design spec (`Eida` + `EidaDaemon` + `EidaSanbao` + `EidaDmnFx`, `Mamushi`, `Namida`, `Raikage3` ← `MWF Danzo`, `Toneri TCM` ← `MWF Kushina`, `Suigetsu` diamond `"branding"`, `Opsi B` Page 5/6 roster layout, DeviantArt 2D search-first portraits, 5 skill icon sets via `make_skill_icons.py`, folder/audio normalization, and E2E + release APK gates) maps cleanly to Tasks 1–7.
2. **Step scan & granularity:** Every task ends in a checkable command/commit; exact file paths, C++ predicates/templates, CLI commands, and test assertions are specified without leaving ambiguous TBDs.
3. **Type consistency:** `HeroEnum::Eida`, `HeroEnum::Mamushi`, `HeroEnum::Namida`, `KugutsuEnum::EidaDaemon`, `HeroEnum::isGuardianMaster`, `KugutsuEnum::isGuardianCompanion`, `EidaSanbao`, `EidaDmnFx`, `MamushiAkar`, `MamushiCakarX`, `MamushiBlt01`, `MamushiBlt02`, `NamidaKunai`, `NamidaSRK` match consistently across all tasks.
4. **Review Focus check:** All 5 uncovered failure modes (audio `.mp3`/case/"none", `EidaDaemon`+`EidaDmnFx` C++ hooks, legacy orphan actions/subunits, wide-canvas hitboxes, `Opsi B` + `Suigetsu` diamond) are explicitly pinned in `test_v12_mwf_roster.py` (Task 1 → Task 4/5).
5. **Proportion:** Concise plan organized around bite-sized deliverables without dumping full code transcripts.
