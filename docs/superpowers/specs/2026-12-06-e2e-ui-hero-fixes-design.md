# E2E UI, Hero & Gameplay Fixes (2026-12-06) — Design Spec

Source: User E2E testing feedback across Android build (`dc92ce8c`) and asset update request for `MinatoHokage` -> `MinatoEdoKcm`. All repo paths are relative to `projects/NarutoSenki/` unless noted otherwise.

## Intent
Resolve 5 E2E UI/gameplay/animation regressions and replace `MinatoHokage` with the updated `/Users/zero/Downloads/MINATO HOKAGE` kit (plus smooth KCM transformation frames and freshly generated NSWOS skill icons for both forms), keeping visual consistency with NSWOS popup panels and passing `./narsen check --strict`, `luac -p`, unit tests, and release APK build on `main`.

---

## Decided Requirements

### 1. Live Scoreboard Modal Layout (`Classes/HudLayer.cpp`)
- **Problem:**
  1. Hero names (`nameLbl`) and `K / D / F` counters sit on the same `ryMid` baseline, and `K` begins at `colLeft + colW * 0.46f`, so 12-char names + ` (YOU)` / ` [DEAD]` collide directly into the `K` sword icon and kill digit.
  2. Top-right `[X]` close button (`buttons/icon`) is positioned at `(frame.right - 14*(w/493), frame.top - 10*(h/200))`, which lands on the outer transparent/bevel corner outside the inner card frame.
- **Design:**
  - Two-line card layout per player row inside `rowH`:
    - **Top half of row:** Hero name + ` (YOU)` / ` [DEAD]` right of the small portrait (`colLeft + rowH + 2`), scaled/clamped to `colLeft + colW - 8` so it never truncates or collides with any stat column.
    - **Bottom half of row:** `K` (sword icon + count), `D` (skull icon + count), `F` (frog icon + count), and right-aligned up to 6 gear icons cleanly aligned along the bottom baseline.
    - Remove or realign column header titles (`K`, `D`, `F`, `ITEMS`) to match the bottom stat x-positions cleanly without cramping `KONOHA` / `AKATSUKI`.
  - Move `[X]` close button **inside** the panel's top-right inner bezel (`x = frame.inRight - kCloseSz * 0.5f + 4`, aligned vertically with `headerY`), shifting `_scoreboardTitleClock` left cleanly (`x = closeX - kCloseSz * 0.5f - 8.0f`) so clock and `[X]` never overlap.

### 2. Active Skill 4 & 5 Readiness Sync Across All Transformed Characters (`Classes/ActionButton.cpp`, `Classes/HudLayer.cpp`, `Classes/CharacterBase.cpp`)
- **Problem:**
  - During `CharacterBase::setTransform()`, `Hero::setID()` calls `updateHudSkillButtons()` **before** `setCKRLose()` runs, `HudLayer::updateSkillButtons()` only swaps sprite frames (`updateOugiButtonInfo`) without syncing `skill4Button`/`skill5Button` lock state or Ougi readiness overlays, and `HudLayer::updateSpecialSkillButtons()` only calls `unLock()` on `skill1..3`.
  - On transformed forms (`BorutoTBV`, `NarutoBaryon`, `NarutoRikudou`, `MinatoEdoKcm`, `SasukeRinnegan`, `ObitoZetsu`, `KawakiAdult`, `KabutoSageMode`, `MomoshikiImmortal`, `SageHashirama`, `MadaraUchiha`/`MadaraSixPaths`, `DanzoAwakened`, `SageNaruto`/`RikudoNaruto`, `SageJiraiya`, `RockLee`), `skill4` / `skill5` can retain stale lock/dim/flash state, skip syncing `_hdIconSprite` color/opacity on frame swap, or fail to clearly distinguish ready vs charging vs locked.
- **Design:**
  - Unify Ougi readiness synchronization across initial spawn, `setCKRLose()`, `Training` mode, `reborn()`, and `CharacterBase::setTransform()`:
    - In `HudLayer::updateSkillButtons()`: update `skill4Button` / `skill5Button` unlock state (matching `skill1..3` unless locked by a stance), reset `_ougiWasReady` cleanly on form switch so transforming never fires false ready flashes or leaves stale dim/aura, call `setCKRLose(false)` & `setCKRLose(true)` **after** swapping icons, and invoke `skill4Button->syncOugisOverlays()` / `skill5Button->syncOugisOverlays()`.
    - In `ActionButton::applyIconFrame()`: sync `_hdIconSprite` color/opacity from parent `ActionButton` immediately upon frame swap (respecting `ccc3(120,120,120)` when charging, `ccc3(110,110,110)` when locked, `ccWHITE` when ready) so transformed icons match readiness immediately.
    - Improve visual contrast between charging and ready states in `ActionButton::syncOugiReadiness()` & `tools/make_ougi_fx.py`: darker dim (`ccc3(115, 115, 115)`) + crisp `ougi_ring` radial chakra progress arc when charging, and full-brightness icon + unmistakable `ougi_aura` when ready (`ready = !_isLock && getOugisEnable(isOugi2)`).
    - Add LV-gate consistency check in `HudLayer::getOugisEnable()`: outside `GameMode::Training`, require `player->_isCanOugis1 || player->getLV() >= 2` for Ougi 1 and `player->_isCanOugis2 || player->getLV() >= 4` for Ougi 2, preventing premature readiness on any transformed/cloned state.

### 3. Wi-Fi Battle Cards Redesigned in NSWOS Popup Dialog Style (`Resources/UI/NSWOS/online/panel_create.png`, `panel_join.png`, `lua/online/OnlineWifiLayer.lua`)
- **Problem:** Existing `online/panel_create.png` (`646x858`) and `online/panel_join.png` (`645x858`) use ornate gold frames, medallions, and red clouds that look AI-generated and clash with the dark slate double-bevel style of NSWOS popup dialogs (`options/panel.png`).
- **Design:**
  - Generate clean 2D NSWOS-style `online/panel_create.png` and `online/panel_join.png` via ChatGPT (`Project > Narsen` via `ego-browser`) using `options/panel.png` and Pause/Scoreboard dialog screenshots as visual reference collages (`AGENTS.md §3.4`):
    - Dark matte charcoal-slate fill (`~#1C2026` to `#2A2F37`), silver-grey double bevel border with subtle NSWOS corner scroll motifs matching `options/panel.png`, clean subtle top header emblem/divider without chunky gold borders or noisy AI clouds.
  - Adjust `OnlineWifiLayer.lua` title/hint/button anchor colors and layout fractions (`at(f)`) to harmonize cleanly with the dark slate cards (gold section headings or off-white headings, crisp contrast).

### 4. Wi-Fi Battle Join Room 4th Digit Input Fix (`lua/online/OnlineWifiLayer.lua`)
- **Problem:** Players sometimes cannot type/commit the 4th digit in `OnlineWifiLayer:buildCodeBoxes`:
  - `CCEditBox` uses `kEditBoxInputFlagInitialCapsAllCharacters` (allowing Android IME predictive composing/autocorrect buffering) + `setMaxLength(12)`, sits at `z = 5` behind 4 `z = 6` `buttons/icon` sprites (`fontSize = 4`), silently discards invalid look-alike characters (`0, O, 1, I, L`), and `CCEditBoxImplAndroid.cpp` fires `changed -> ended -> return` sequentially in one callback so `setCode` immediately triggers `startSearch()` before the user can review or fix a typo.
- **Design:**
  - Keep the 4 visual code boxes UI (`self._codeBoxes`), and fix input handling in `OnlineWifiLayer:buildCodeBoxes`:
    - Switch `edit` to `kEditBoxInputFlagSensitive` (disables Android IME predictive/composing buffer that holds/drops trailing characters) with `kEditBoxInputModeSingleLine` and `setMaxLength(16)` so Android `LengthFilter` never blocks typing before `sanitizeCode` runs cleanly, while `sanitizeCode` upper-cases and keeps the first 4 valid chars (`[A-Z2-9]` excluding `O, I, L`).
    - When raw input loses characters to filtering (`raw ~= ''` stripped `0/O/1/I/L`), show explicit feedback in `_status`: `'Skipped 0 O 1 I L (not used in room codes)'` instead of failing silently.
    - Stop auto-firing `startSearch()` during `'changed'` events; only trigger `startSearch()` on explicit `'return'` keyboard submit (if `not self._searching` and `#code == 4`) or tapping the `SEARCH` button. Ensure `self._searching` resets cleanly if the code is edited, and give `edit` full hit-area priority (`z = 8` transparent overlay or clear hit box matching the 4-box strip with visible fallback text kept hidden only by color/opacity cleanly) so tapping any of the 4 boxes reliably opens the keyboard.

### 5. Konan V8 Sprite & Animation Remap (`Resources/Unit/Ninja/Konan/Konan.xml`, `Konan.plist`, `Konan_Mon*.xml`, `Resources/Audio/Konan/`)
- **Decision:** Keep V8 Konan artwork (`Konan.plist` has 183 frames) and fix all animation sequences, unused projectile/monster assets, and audio paths.
- **Root causes found in `konan_contact_sheet.png`, `Konan.xml`, and `Audio/list.xml`:**
  1. `Walk` repeats `Konan_Walk_01` 3x (`Konan.plist` only has 1 `Walk_01` frame, causing rigid sliding).
  2. `skill02` and `skill05` BOTH reuse `Konan_NAttack_11, 10, 08, 09, 10, 11` verbatim instead of distinct casting poses.
  3. `skill04` uses `Konan_Skill11_01..06` + `Konan_Skill10_01` (forward flying wing dash) without utilizing `Konan_Mon4..7` paper lances.
  4. `Konan.xml` references `Audio/Konan/hurt.ogg`, `dead.ogg`, `combo.ogg`, while `Resources/Audio/Konan/` only contains `konan_hurt.ogg`, `konan_dead.ogg`, `konan_combo.ogg`, `konan_skill1..5.ogg`, etc. (plus `Mon2`/`PaperRain` use `wind.ogg`/`ougis1.ogg` which must be verified/transcoded or mapped to existing valid OGGs in `Audio/Konan/` and `Audio/list.xml`).
- **Design:**
  - Synthesize smooth 4-frame wing-glide / cloak-flutter `Walk` (`Konan_Walk_01..04`) derived natively from `Konan_Walk_01` + Konan's wing poses in `Konan.plist` (or clean subtle wing-flap delta variants matching `Konan_Walk_01` baseline and anchor, preserving V8 art style) so `Walk` reads smoothly.
  - Remap `nAttack`, `skill01..05` in `Konan.xml` and `Mon/Konan*.xml` cleanly:
    - `skill02`: Paper Shuriken/Explosive Pillar barrage (`Skill03` / throw startup frames + `Konan_Mon2` explosion + `Konan_Mon4..7` paper lances as `Konan_Mon4` projectile/bullet or `skill02` burst, instead of `NAttack_08..11` loop!).
    - `skill04`: Angelic Paper Wing Lance Dash (`Skill10_01` gather -> `Skill11_01..06` multi-hit wing dash + `Konan_Mon4..7` piercing trail).
    - `skill05`: Shikigami Paper Ocean / Paper Rain (`Skill03_01..04` wind-up -> `Skill01_01..05` paper dispersion -> `KonanPaperRain` `Mon8_01..27` bomb storm -> `Skill01_05..01` reform, removing duplicate `NAttack` loop).
  - Verify & align **every** `setSound` path against `Resources/Audio/Konan/*.ogg` and `Audio/list.xml` (case-exact ASCII filenames, genuine `OggS` Vorbis headers), and pass `./narsen check Konan --strict`.

### 6. Minato Hokage Sprite Replacement, KCM Transform Continuity, and Skill Icons (`MinatoHokage` -> `MinatoEdoKcm`)
- **Sources in `/Users/zero/Downloads/MINATO HOKAGE/`:**
  - `Element/Jugo/Jugo.xml` + `Jugo.plist/png` (156 frames) + `Element/Skills/Jugo_Skill.plist/png` (35 frames) + `Bullet/YKF.xml`, `Bullet/Ssk.xml`, `Monster/JibakuEX.xml` + `Audio/Jugo/*`.
  - `Element/Kimimaro/Kimimaro.xml` + `Kimimaro.plist/png` (73 frames) containing matching Hokage-coat Minato sprite, complete 21-frame **Shiki Fujin (Reaper Death Seal)** `Skill05` with `setTransform=40`, plus golden KCM walk/idle frames (`Skill10_01..04`, `Skill11_01..06`).
- **Design:**
  - **Import & merge clean `MinatoHokage` kit:**
    - Import base Minato Hokage via `tools/import_lib.py` / importer rules (`AGENTS.md §9`, namespace prefix `MinatoHokage_`, MaxRects `<= 2048` shards, Ogg Vorbis transcode from WAV/MP3 in `Audio/Jugo/` registered in `Audio/list.xml` under `src="MinatoHokage"`, strip any cheat stats/events):
      - `Idle`, `Walk`, `Hurt`, `AirHurt`, `KnockDown`, `Float`, `Dead`, `nAttack` from `Jugo`
      - `skill01..04`, `skill12` (Hiraishin Kunai `YKF` dash/mark, Hiraishin Rasengan drop, Golden Flash stance `spBuff 17` + blitz `skill12`, Rasengan Explosion `JibakuEX`) from `Jugo` + `Jugo_Skill`
      - `skill05` (Ougi 2): **Shiki Fujin / Reaper Death Seal** from `Kimimaro.xml` (`Kimimaro_Skill05_02..27` renamed `MinatoHokage_Skill05_*`, ending with golden KCM awakening flash `Skill10_01..04` + `setTransform=40` into `MinatoEdoKcm`) so transforming visually bridges from Hokage white coat -> golden KCM chakra aura -> `MinatoEdoKcm`!
    - Update `Classes/Core/Shinobi/MinatoHokage.hpp` so C++ stance/AI/attack-reach handling matches the new `skill01..05` & `skill10..12` kit cleanly (keeping `HeroEnum::MinatoHokage -> HeroEnum::MinatoEdoKcm` in `CharacterRegistry.h` and preloading both in `LoadLayer.cpp`).
    - Align `MinatoHokage` and `MinatoEdoKcm` idle height (`attackRangeY`), sprite foot baseline/offset, and `changeAction` / initial transition entry so transforming in battle has smooth HP-bar alignment and visual continuity into golden KCM.
  - **Regenerate Skill Icons (`AGENTS.md §3.5`):**
    - Generate `MinatoHokage_skill1..5.png` AND `MinatoEdoKcm_skill1..5.png` (`176x176` NSWOS ringed circles) via ChatGPT (`Project > Narsen` in `ego-browser`) from labeled reference collages combining `BijuuNaruto_skill1.png` (NSWOS style ref) + exact in-game peak frames of `skill01..05` for each form, then slice & ring with `tools/make_skill_icons.py`.

---

## Verification Criteria
- `./narsen check --all --strict` (or `--all` with 0 errors and 0 new warnings) and `./narsen check Konan --strict`, `./narsen check MinatoHokage --strict`, `./narsen check MinatoEdoKcm --strict`, `./narsen check Borushiki --strict`, `./narsen check BorutoTBV --strict` pass cleanly.
- `luac -p` passes on all edited `.lua` files.
- `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests` passes (including new unit tests added for Konan/Minato checks & online code sanitization).
- Visual verification via contact sheets for Konan animations, Minato Hokage + MinatoEdoKcm animations & skill icons, and Wi-Fi Battle `panel_create` / `panel_join`.
- Merge to `main`, run `./narsen sync` & `./narsen build --release`, and confirm `narutosenki-release.apk` size + SHA-256 (plus on-device emulator/phone check if device is connected, killing emulator cleanly afterward).
