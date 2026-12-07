# V12 & MWF Character Additions, Replacements, and Suigetsu Diamond Fix — Design Specification

**Date:** 2026-12-07  
**Status:** Draft (pending Builder Check & User Approval)  
**Target Branch:** `feat/v12-mwf-characters` (from `main`)

---

## 1. Intent & Why

Expand the playable roster with 3 new characters from `/Users/zero/Downloads/1/Sprite Character V12` (**Eida**, **Mamushi**, **Namida**), replace **Raikage3** and **Toneri** with their upgraded combat kits from `/Users/zero/Projects/NARSEN/raw_assets/mwf_senki_fixed_extracted/_raw_assets` (**MWF `Danzo` → `Raikage3`**, **MWF `Kushina` → `Toneri` Tenseigan Chakra Mode**), align all non-standard folder/file/audio names to NARSEN conventions, regenerate matching NSWOS UI assets & skill icons, and align **Suigetsu**'s select diamond (`hero/sel/Suigetsu.png`) with the rest of his `branding` portrait set.

## 2. Goals, Non-Goals, & Anti-Goals

### Goals
1. **Normalize & import 3 new V12 characters** into unique NARSEN namespaces via `./narsen import`:
   - **`Eida`** (source `Eida/Chiyo`, companion **`EidaDaemon`** from `Eida/Parents`, Mon **`EidaSanbao`** from `Eida/Mon/Sanbao.xml`, Daemon bullet **`EidaDmnFx`** resolved cleanly from `Parents`/`mwf_senki_fixed_extracted`).
   - **`Mamushi`** (source `Mamushi/Orochimaru`, Mons `MamushiAkar`/`MamushiCakarX` from `Mamushi/Mon/`, Projectiles `MamushiBlt01`/`MamushiBlt02` from `Mamushi/Blt/`).
   - **`Namida`** (source `Namida/Sumire`, Projectiles `NamidaKunai`/`NamidaSRK` from `Namida/Projectile/`, `AUdio/` normalized to `Audio/`).
2. **Replace `Raikage3` and `Toneri`** cleanly via `./narsen import --replace`:
   - **`Raikage3`** replaced with MWF `_raw_assets/Unit/Ninja/Danzo` (`3th Raikage`) + `Audio/ARaikage` / `Audio/Rkg` cues, keeping existing `Raikage3` portrait set (`sel`/`half`/`head`/`slain`/`small`/`CutIn`) and regenerating its **5 skill icons** (`Raikage3_skill1..5.png`).
   - **`Toneri`** replaced with MWF `_raw_assets/Unit/Ninja/Kushina` (Tenseigan Chakra Mode cyan cloak + Truth-Seeking Orb aura/bullets `Aura1..4`, `WalkAura`, `2T`, `Bullet2T`, `Wos3`, `Audio/ToneriPS`), **updating all 6 NSWOS UI portraits (`sel`, `half`, `head`, `slain`, `small`, `CutIn`) to Tenseigan Chakra Mode (cyan)** (`Opsi A`) and regenerating its **5 skill icons** (`Toneri_skill1..5.png`).
3. **Wire C++ & Lua roster registration (`Opsi B`)**:
   - Place **`Eida`** and **`Mamushi`** into the 2 remaining `_None` slots on **Page 6 (`EXTRA`)** without shifting any existing Page 6 hero.
   - Place **`Namida`** into **Page 5 (`UNDERRATED`, `Row 2 Col 3`)** right after `TobiExtermination`.
   - Implement **`Eida`** as a shared Kugutsu guardian master (`Chiyo`-style `setMonAttack:1/2` controlling `EidaDaemon` + ally `GroupBuff`) and keep `Mamushi`, `Namida`, `Raikage3`, and `Toneri` on `GenericShinobi` (`AiProfiles.h`).
4. **Fix `Suigetsu` diamond portrait (`hero/sel/Suigetsu.png`)**:
   - Switch [select_diamond_faces.json](file:///Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki/tools/select_diamond_faces.json) for `Suigetsu` from `bs_half` to `"branding"` (`raw_assets/branding/heroes/Suigetsu.png`) so `sel`, `half`, `head`, `slain`, `small`, and `CutIn` share one consistent 2D anime artwork calibrated to Naruto SoT.
5. **UI Art & Skill Icons (`AGENTS.md §2–§3`)**:
   - Fetch transparent 2D anime renders from DeviantArt / official sources via `search_web` first (`Eida`, `Mamushi`, `Namida`, `Toneri` TCM); obtain explicit user permission before any ChatGPT portrait fallback if a render is unavailable.
   - Generate 5 new skill icon sets (`Eida`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`) strictly following `AGENTS.md §3.5` (composite collage of reference frames + official NSWOS style tile + slot-by-slot jutsu specification -> `tools/make_skill_icons.py`).

### Non-Goals
- Modifying locked or unrelated characters (`Anko`, `Utakata`, `Mifune`, `Indra`, `Shisui`, `Suigetsu` kit, etc.).
- Generating any Legacy UI files (`Resources/Select/*`, `Resources/Record/*`, `Resources/Result/*`, `Resources/Report/*`, `Resources/Ougis/*`, `{Hero}_avatar.png`, `{Hero}_font.png`).
- Adding a Page 7 to the select screen.
- Importing orphaned/unused helper XMLs inside the raw packs (e.g., MWF `Projectile/Danzo.xml` not referenced by `MWF Danzo/Danzo.xml`, or legacy `Sumire.xml` `skill09..12` Nue calls not present in `Namida`).

### Anti-Goals
- Leaving legacy slot names (`Chiyo`, `Parents`, `Orochimaru`, `Sumire`, `Danzo`, `Kushina`), typo folders (`AUdio`, `Blt`), spaces/uppercase audio mismatches, `.mp3`/`.wav` files, or `"none"` placeholder sound events in `Resources/`.
- Shipping uncalibrated HUD heads/diamonds or giant uncropped sprite hitboxes (`contentSize.width / 2`) without `getDrawnAttackReach` bounds.

---

## 3. Constraints

1. **Strict Import Protocol (`AGENTS.md §9`):** All sprites, XMLs, Mons, Projectiles, Kuchiyose, and Audio must flow through `./narsen import` into unique `{Hero}_` frame/unit prefixes, format-2 plists ≤ 2048x2048, ASCII lowercase `.ogg` audio registered in `Resources/Audio/list.xml`, exact Android filename casing, damage < 100000, cooldown > 0 (and ≥ 6s where Gear05 `-5s` applies per `test_balance.py`), and balanced to the `one_form` power curve (`tools/balance.py`).
2. **UI Standards (`AGENTS.md §2–§4`):** Pure NSWOS UI (`hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, `OugisNSWOS/*_CutIn`, `UI/*_skill1..5.png`), `HeroDisplayConfig.lua` text names (`CharacterDisplayMeta.h` synced), Naruto SoT eye alignment (`HEAD_EYES = (118, 98)` in `748x206`), strict `[ex, ey, s, source]` in `tools/user_hero_faces.json` and `tools/select_diamond_faces.json`.
3. **Verification Gate (`AGENTS.md §8`):** Zero errors/warnings on `./narsen check --all` (zero new allowlist entries), `./narsen sync`, `luac -p` pass on all Lua files, `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests`, emulator E2E smoke test with clean `logcat` followed by `adb emu kill`, and mandatory `./narsen build --release` when merging into `main`.

---

## 4. Approaches Considered & Chosen

1. **Pendekatan 1 (Chosen) — `./narsen import` Pipeline + `GenericShinobi` + Shared Guardian Companion (`Eida`):**
   Stage normalized V12/MWF folders cleanly, run `./narsen import` / `--replace`, generalize `Chiyo`/`Parents` guardian companion checks into reusable helpers for `Eida`+`EidaDaemon`, use `GenericShinobi` (`AiProfiles.h` + `getDrawnAttackReach` reach caps where needed) for `Mamushi`, `Namida`, `Raikage3`, and `Toneri`, and produce all NSWOS UI & skill icons via `search_web` + `make_skill_icons.py` + `build_nswos_ui.py`.
   - *Trade-off:* Minimal C++ duplication, transactional rollback safety, full `narsen_lint` and balance curve compliance from day one; requires a lightweight staging script to rename `Blt/` → `Projectile/`, `AUdio/` → `Audio/`, and stage companion `DmnFx` before `import`.
2. **Pendekatan 2 (Rejected) — Custom `Hero::perform()` State Machines per Character:**
   Write bespoke C++ AI state machines for all 5 heroes.
   - *Trade-off:* Adds ~600+ lines of boilerplate AI likely to drift from `AiProfiles.h`, while 4 of the 5 kits (`Mamushi`, `Namida`, `Raikage3`, `Toneri`) are linear XML kits already handled cleanly by `GenericShinobi`.

---

## 5. Architecture & Detailed Design

### 5.1 Asset Normalization & Import Staging (`scratch/` staging → `./narsen import`)

1. **V12 `Eida` → `Eida` (`Ninja`), `EidaDaemon` (`Kuchiyose`), `EidaSanbao` (`Mon`), `EidaDmnFx` (`Projectile`):**
   - Normalize audio filenames (`dmn thats right.mp3` etc. → ASCII snake_case `.ogg`, e.g., `dmn_thats_right.ogg`; `AUdio` → `Audio`) and transcode all `.mp3`/`.wav` to Ogg Vorbis.
   - Resolve missing `DmnFx` frames/XML from `raw_assets/mwf_senki_fixed_extracted/_raw_assets/Unit/Projectile/DmnFx.xml` + MWF sheets (`Parents` / `Toneri` / `Eida` plists) into `EidaDaemon` / `EidaDmnFx` so `Parents.xml`'s `<e type="setBullet">DmnFx</e>` validates with zero missing sprites.
   - Rename `Chiyo` → `Eida`, `Parents` → `EidaDaemon`, `Sanbao` → `EidaSanbao`, `DmnFx` → `EidaDmnFx` with unique frame prefixes (`Eida_`, `EidaDaemon_`, `EidaSanbao_`).
   - Preload `EidaDaemon` sheet & audio alongside `Eida` inside `LoadLayer::perloadCharIMG` (matching the existing `Chiyo` → `Parents` pattern, including clean unload).

2. **V12 `Mamushi` → `Mamushi` (`Ninja`), `MamushiAkar` & `MamushiCakarX` (`Mon`), `MamushiBlt01` & `MamushiBlt02` (`Projectile`):**
   - Stage `Mamushi/Blt/` as `Projectile/` and convert legacy `action value=` / missing `MamushiNol` placeholder cleanly before `./narsen import`.
   - Verify whether `skill01` (`attackRangeX=700`, spawning `MamushiBlt01`/`02`) or `skill10` (`attackValue=0`, unused transform) should be cleaned: strip dead `skill10` (so `Mamushi` stays a clean 13-action `one_form` kit) and keep projectile damage/hitbox balanced via `MamushiBlt01`/`02` (`attackRangeX` clamped to visual reach).

3. **V12 `Namida` → `Namida` (`Ninja`), `NamidaKunai` & `NamidaSRK` (`Projectile`):**
   - Stage `AUdio/` as `Audio/`, rename `Sumire` → `Namida`, `KunaiNamida` → `NamidaKunai`, `NamidaSRK` → `NamidaSRK`, fix `action value=` XML attributes.
   - Inspect `Namida/Sumire/Sumire.xml`: strip orphaned legacy `Sumire` transform actions (`skill09..12`, where `skill12` mistakenly calls `setMonAttack:1` without any companion summon) so Namida is a clean 13-action `one_form` shinobi (`Idle..skill05`) using her real Sound/Water/Suiton animations.

4. **MWF `Danzo` → Replace `Raikage3`:**
   - Run `./narsen import --replace` from staged MWF `Danzo` (`3th Raikage`) + `Audio/ARaikage` + `Audio/Rkg` + `Audio/Effect` (`Listrik.wav` → `.ogg`, remove dead `"none"` sound tags, decode/repack `Danzo.plist` + `Danzo_Skill.plist` as `Raikage3.plist`..`_N`).
   - Exclude unused `_raw_assets/Unit/Projectile/Danzo.xml` (`Snake`/`TodonPillar`) because `Danzo.xml` does not spawn it.
   - Normalize hitboxes (`getDrawnAttackReach` cap in `Raikage3.hpp` if sprites use wide canvases) and fit `one_form` balance curve (`tools/balance.py`).

5. **MWF `Kushina` → Replace `Toneri` (Tenseigan Chakra Mode):**
   - Run `./narsen import --replace` from staged MWF `Kushina` (`Toneri TCM`) + `ToneriEx` (`Sliced_Sprites/ToneriEx` / `ToneriEx.plist`) + bullets (`Aura1..4`, `WalkAura`, `2T`, `Bullet2T`, `Wos3` renamed cleanly to `ToneriAura1..4`, `ToneriWalkAura`, `Toneri2T`, `ToneriBullet2T`, `ToneriWos3`) + `Audio/ToneriPS/`.
   - Note: `MWF Kushina.xml` defines `skill10..12` and spawns `Aura1..4` on `Idle`/`Walk`. During implementation, audit whether `Kushina` triggers `skill10..12` via any buff or if `Aura1..4` spawns too many bullets/frames; strip unreachable `skill10..12` if untriggered and throttle/clean `Idle`/`Walk` `Aura` spawns if they hurt FPS or hitboxes while keeping the cyan TCM visual faithful.
   - Regenerate all 6 NSWOS UI portraits (`sel`, `half`, `head`, `slain`, `small`, `CutIn`) with a **Toneri Tenseigan Chakra Mode (cyan)** 2D render (`Opsi A`), plus `Toneri_skill1..5.png`.

### 5.2 C++ Engine & Gameplay Architecture

- **`HeroEnum.h`, `KugutsuEnum` / `HeroEnum.h`, `UnitDefines.h`, `CharacterRegistry.h`, `CharacterDisplayMeta.h`, `Provider.hpp`, `LoadLayer.cpp`:**
  - Register `Eida`, `Mamushi`, `Namida` (`HeroEnum` + `kHeroList` + `CharacterRegistry::getCustomHeroes` + `Provider.hpp` + `CharacterDisplayMeta.h` + `AiProfiles.h`).
  - Extract clean helper predicates `isGuardianMaster(name)` (`Chiyo` or `Eida`) and `isGuardianCompanion(name)` (`Parents` or `EidaDaemon`) so `CharacterBase.cpp` (damage shield `-25%`, ally stun shield on `GroupBuff`, `setMonAttack` routing, idle flip sync) and a templated/shared `GuardianMaster` / `GuardianPuppet` implementation in `Chiyo.hpp`/`Eida.hpp` and `Parents.hpp`/`EidaDaemon.hpp` share one code path without copy-pasting `Chiyo` & `Parents`.
  - Preload `EidaDaemon` sheets & audio on `HeroEnum::Eida` selection in `LoadLayer.cpp`.
- **`Mamushi.hpp`, `Namida.hpp`, `Raikage3.hpp`, `Toneri.hpp`:**
  - Inherit from `GenericShinobi` (`AiProfiles.h` regenerated via `tools/ai_profile.py`) and override `getAttackReach(bool front)` with `getDrawnAttackReach(front)` caps after measuring visual bounds of every skill frame.

### 5.3 Roster Selection Layout (`Opsi B`, `lua/class/basic.lua`, `HeroDisplayConfig.lua`, `lua/utils/utils.lua`)

- **Page 5 (`UNDERRATED`, `Row 2`):**  
  `ObitoWar`, `PainRoninSamurai`, `TobiExtermination`, **`Namida`**, `_None`, `_None`, `_None`, `_None`
- **Page 6 (`EXTRA`):**
  - Keep Rows 0–1 unchanged except filling Row 1 Col 7 OR keeping **Otsutsuki** cleanly on Row 1 (`cols 0..6`) and placing **`Eida`** and **`Mamushi`** into the two `_None` slots:
    - Exact slot mapping (`Opsi B`, shifting zero existing heroes):
      - `Page 6` Row 1 Col 7 (`after Urashiki`) and Row 2 Col 7 (`after HimawariTBV`): place **`Eida`** (e.g., Row 2 Col 7 alongside `Two Blue Vortex` / `Kara` where `HimawariTBV` is!) and **`Mamushi`** (Row 1 Col 7 -> or even cleaner visually within Page 6 without shifting any existing hero's row if keeping Otsutsuki distinct vs grouping `Eida`+`HimawariTBV` on TBV & `Mamushi` with Kara/Shinju: move `_None` slots to `Mamushi` in Row 1 Col 7 & `Eida` in Row 2 Col 7, updating `RosterPages` Page 6 section label for `(row=1, col=7, cols=1)` = `'SHINJU'` or swapping `Matsuri`/`Urashiki`? Wait: user selected **Opsi B** *"tanpa menggeser karakter Page 6 mana pun"* — so existing slots 1..15 and 17..23 stay in their exact indices; **`Mamushi`** takes slot 16 `[row 1, col 7]` and **`Eida`** takes slot 24 `[row 2, col 7]`, with `ns.RosterPages[6].sections` labeling `[row=1, col=7, cols=1, label='SHINJU']` and `[row=2, col=6, cols=2, label='TWO BLUE VORTEX']`).
- **`HeroDisplayConfig.lua` & `CharacterDisplayMeta.h`:**
  - Add Kanji + English display names for `Eida` (`エイダ` / `EIDA`), `Mamushi` (`マムシ` / `MAMUSHI`), `Namida` (`雀乃なみだ` / `SUZUMENO NAMIDA`).

### 5.4 NSWOS Portraits, `Suigetsu` Diamond, & Skill Icons

- **`Suigetsu` diamond (`hero/sel/Suigetsu.png`):** Update [select_diamond_faces.json](file:///Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki/tools/select_diamond_faces.json) `"Suigetsu"` entry to `[190.0, 224.0, 2.2, "branding"]` so all `Suigetsu` portraits use the same `raw_assets/branding/heroes/Suigetsu.png` render; rebuild via `make_select_diamond.py` / `build_nswos_ui.py --heroes Suigetsu` and compare with Naruto SoT.
- **2D Renders (`Eida`, `Mamushi`, `Namida`, `Toneri` TCM):** Retrieve transparent 2D anime renders from DeviantArt/official game cutouts found via `search_web`; inspect visually for 2D cel-shading, clean alpha transparency, open face, no flat-cut limbs/props, and Naruto SoT alignment. If any render is unusable/missing after browsing DeviantArt, request user permission before ChatGPT fallback (`§3.4`).
- **5 Skill Icon Sets (`Eida`, `Mamushi`, `Namida`, `Raikage3`, `Toneri`):** Extract peak in-game skill frames S1..S5, compose labeled reference collages (`Style UI Skill` + `S1..S5` frames), generate 3:1 white-background 5-tile sheets in ChatGPT (`Project > Narsen` via `ego-browser`) with explicit per-slot jutsu details, slice/pad/ring via `tools/make_skill_icons.py`, visually verify, and clean temporary collages (`§3.5`).

---

## 6. Left to the Builder

- Exact per-frame hitbox reach caps (`getAttackReach` constants) after measuring opaque pixel extents of the newly imported sprite frames.
- Exact `user_hero_faces.json`, `select_diamond_faces.json`, and `SLAIN_TUNE` numeric tuples tuned visually side-by-side against `Naruto` SoT.
- Exact `attackValue` / `cd` balance adjustments via `tools/balance.py` so every skill passes `test_balance.py` and `test_ai_profile.py`.
- Exact staging script logic to convert `.mp3`/`.wav` → `.ogg`, fix `action value=` XML attributes, strip dead `"none"` sound refs, and merge MWF `Kushina`/`ToneriEx`/`Danzo` atlases.
