# Character manifest & per-character logic — design

Date: 2026-11-22
Project: NarutoSenki-Blacksoul (Cocos2d-x 2.2.6 + LuaJIT, Android)
Status: draft for owner approval

## Why

The owner adds characters from sprites found online or extracted from other Naruto Senki
builds. Every new character ships with bugs that are only found by playing it: missing
registration in one of many places (character not selectable, transform not working, UI
falling back to Naruto's portrait), and logic that silently misbehaves because the imported
character borrows another character's class (Mei → Neji, Onoki → Konan, Hashirama → Jugo)
or because engine code is full of `if (name == "X")` special cases.

Goal of this project: adding a character becomes "drop a folder + fill one manifest", and
character-specific behavior lives with the character, not inside the engine core. Success is
measured by the owner spending less time play-testing every new character.

## Goals

1. **One manifest per character** is the only place a character is registered.
   Everything that today lists heroes by hand is derived from manifests.
2. **Character-specific logic moves out of `CharacterBase.cpp`** (139 name checks there,
   ~271 project-wide) into the character's own class via virtual hooks.
3. **Imported characters stop silently inheriting unrelated behavior.** The class a
   character uses is an explicit, documented manifest field; a configurable generic AI
   exists for characters with no hand-written class.
4. **A manifest check** (`narsen check`) reports registration/asset problems before the
   build, so missing pieces are found without playing.

## Non-goals

- Changing gameplay, balance, or how any existing character plays.
- Rewriting the Cocos2d-x engine or the Lua UI framework.
- Changing the unit XML skill format. (A deeper skill-logic validator — unknown hit types,
  pull ordering, unbalanced setInvincible — is a later stage.)
- UI image generation/style matching (later stage).
- APK size reduction (project A, done after this one).

## Anti-goals (failure even if it "works")

- Any existing character that plays correctly today behaves differently afterwards.
- Adding a character still requires editing C++ or Lua lists.
- Two sources of truth for the same data (e.g. transforms in C++ *and* Lua).

## Constraints

- Engine: Cocos2d-x 2.2.6, C++ (NDK r21, clang) + LuaJIT/tolua++ UI. Builds via
  `./narsen sync && ./narsen build --debug|--release` (arm64-v8a + armeabi-v7a).
- TOML is already used for unit data (`Classes/Core/Utils/Parser.hpp`, `toml11` in
  `external/toml`, e.g. `Resources/Unit/Ninja/KumoNinja/KumoNinja.toml`). Lua has
  `lua/framework/json.lua` but no TOML parser.
- Git now exists (baseline commit `9ff92a3`, private remote `vourdev/naruto-senki`).
  Every step ends in a commit. *Builder's call (owner may veto):* push to `origin/main`
  at the end of each phase; the repo is private and the owner set it up for this work.
- No C++ unit-test framework exists. Verification = static comparison scripts + emulator
  E2E scripts (currently in `/tmp/e2e`, to be moved into the repo).

## Decided by the owner

- Do B (this) first, then A (size reduction).
- Git locally + private GitHub remote.
- Focus on points 1 (single registration) and 2 (logic out of engine); the playback of
  both was confirmed as correct.

## Scope decisions (builder's calls, settled after review)

- **Which name checks move.** In scope: gameplay checks in `CharacterBase.cpp`, `HPBar.cpp`,
  `Element.cpp`, `Systems/CommandSystem.hpp` → hooks on the character's class. Data-like
  checks become manifest fields instead of hooks: UI name aliasing (`ImmortalSasuke` →
  `SasukeImmortal`, `SageNaruto` → `NarutoSage` in `HudLayer`/`GameLayer`/`GameOver`),
  `CharacterRegistry::getGameOverOffset` offsets/flipX, and `LoadLayer.cpp` preload lists.
  Out of scope: checks inside a hero's own class that pick its own form (e.g. `Sasuke.hpp`
  testing `ImmortalSasuke`) — they are already "with the character".
- **Which units get a manifest.** Every name `Provider::create` can receive gets one, so
  nothing silently changes class: selectable heroes, transform forms, minions/Pain paths,
  `Dummy*`, and dormant characters still mapped in `Provider` (`Shizune`, `Rin`, `Tayuya`,
  `Jirobo`, `MadaraMusou`, `NarutoHarem`, `HinataWar`, `Choji2`, `Jugo2`, `Kimimaro2`,
  `Anko3`, `Zetsu`) with `selectable = false`. Duplicate alias folders (`NarutoSage`/
  `SageNaruto`, …) get a manifest with `alias_of = "<canonical>"`. Summons/kuchiyose/Mon
  units are not part of this system. `narsen check` therefore has no permanent warnings.
- **How a step is proven unchanged.** Pass/fail is owned by the builder, not the owner:
  (a) code-equivalence review of each diff, (b) the derived-list comparison script,
  (c) a deterministic E2E run. For (c) a **debug-build-only** fixed random seed is added
  (overrides `srand(time(0))` when a debug flag is set; compiled out of release, so no
  gameplay change). Same seed + same scripted inputs before/after a step must give
  matching screenshots/logs for the characters touched. The owner only plays the final
  build of each phase.
- **Runtime asset listing.** Android cannot list APK asset folders, so the manifest scan
  uses a generated index (`Resources/Unit/characters.index`, written by `narsen sync`).

## Design (builder's calls are marked)

### Manifest

*Builder's call:* TOML, one file per character at
`Resources/Unit/Ninja/<Name>/character.toml` (next to the existing unit XML/plists),
because the engine already parses TOML. Sketch (fields final in the plan):

```toml
name = "Onoki"
display = "Onoki"            # optional, defaults to name
selectable = true            # false for transform-only forms (SageHashirama, ObitoUnmask...)
select = { page = 2, slot = 23 }   # card position; omit for non-selectable
class = "Konan"              # C++ class used by Provider; "Generic" = configurable AI
transform = { to = "", from = "" } # e.g. Tobi: to = "ObitoUnmask"; ObitoUnmask: from = "Tobi"
ui = "single-sprites"        # "plist" (stock, frames in shared plists) or "single-sprites" (loose PNGs)
ui_overrides = { font = "ObitoUnmask_font.png" }   # e.g. Tobi shows Obito's name plate

[ai]                         # only read when class = "Generic"
attack_range = 128
flog_skill = 1
stealth_skill = 0            # skill that makes the hero invisible (stBuff), avoid spamming
```

### Loading & single source of truth

- *Builder's call:* at startup C++ (`CharacterRegistry`) scans the manifests, validates
  them, and exposes them to Lua as one table (e.g. `_G.CharacterManifest`) through the
  existing Lua bridge. Lua never keeps its own hero lists.
- Things that become derived from manifests (today hand-maintained):
  - `Classes/Data/UnitDefines.h` `kHeroList` (random COM pool, DB init)
  - `Classes/Core/Provider.hpp` name → class mapping
  - `Classes/Data/CharacterRegistry.h` transforms, base characters, custom-hero UI list
  - `Classes/LoadLayer.cpp` transform-sheet preload/unload special cases
  - `lua/utils/utils.lua` `registerCustomHeroUISprites` hero list / noSelectMenu
  - `lua/class/basic.lua` select page layout
  - `lua/ui/SkillLayer.lua` `transformList`
- Order of the select grid must stay exactly as today.
- *Builder's call:* manifests for all ~60 existing characters are **generated by a script
  from the current hard-coded tables**, and a comparison script proves the derived lists
  equal the old ones before the old lists are deleted.

### Per-character logic

- Name checks in `CharacterBase.cpp` (hotspots: Chiyo 15, Nagato 10, ImmortalSasuke 7,
  Deidara 6, Kakuzu 5, Itachi 5, …) and other engine files move into virtual hooks on
  `CharacterBase`/`Hero` overridden by that character's class (pattern already exists:
  `onAcceptAttack`, `onHit`, `onBulletHit`).
- *Builder's call:* migrate cluster by cluster (one hero family per step), each step
  behavior-preserving and committed separately.
- Checks keyed on *the other* unit (e.g. "if attacker is Kakuzu") become hooks on the
  attacker/summon/skill class, not on the victim.
- `class = "<Stock>"` stays allowed for imported characters whose XML was authored for a
  stock class (Hashirama/Jugo, SageHashirama/Kimimaro, Mei/Neji, Onoki/Konan). Moving them
  to `Generic` is decided per character only after checking their XML needs nothing from
  the borrowed class; not required by this project.
- `Generic` = today's `GenericShinobi` with its hard-coded numbers read from `[ai]`.
  `DefaultAI` (empty `perform()`, used by Yagura/Toneri and any unknown name — COM stands
  still) is replaced by `Generic`.

### Manifest check (`narsen check`)

Reports, per character, without building or playing:
- manifest errors (missing/unknown fields, duplicate select slot, transform target that
  does not exist or does not point back);
- missing required files (unit XML, plists/textures, UI images for its `ui` mode, audio
  referenced by XML);
- characters present in `Resources/Unit/Ninja` with no manifest, and vice versa.
Exit code non-zero on errors; also run by `narsen build` (warn-only for the first release).

### Verification

- Static: derived-list comparison script (old tables vs manifests) must match exactly.
- Build: debug + release both succeed.
- Emulator E2E (scripts moved from `/tmp/e2e` into `tools/e2e/`): every selectable
  character can be picked and enters battle; every transform works (Naruto, Sasuke chain,
  Jiraiya, Lee, Pain, Madara, Minato chain, Hashirama, Tobi); a random 3v3 runs ≥90 s
  without crash; skill screen shows correct portrait/labels for transform previews.
- For each logic-migration step: the characters touched are played in the E2E script and
  compared with screenshots taken before the change.

## Left to the builder

- Exact manifest field names and validation messages.
- Lua bridge mechanism (tolua binding vs pushing a table from C++).
- Order of the logic-migration clusters.
- Whether `narsen check` is Python (fits the rest of `tools/`) or C++.
