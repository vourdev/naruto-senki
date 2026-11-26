# NSWOS reskin — progress & decisions

Analysis/roadmap: https://claude.ai/artifact/A4wjXCbs43nWjehfZdbUc8
Branch `feat/nswos-ui-phase1` in worktree `/Users/zero/Projects/NARSEN/wt-nswos` (main checkout is used by another agent).
Testing: **only on the user's phone** (POCO X7 Pro 2712x1220, wireless adb, check `adb devices`); never the emulator.

## User decisions (2026-11-26)
1. Logo 火影战记 — user art `raw_assets/branding/logo_title.png`.
2. Title texts keep "Naruto Senki War of Shinobi".
3. Main menu items follow NSWOS: Free Battle / Options / Credits / Exit.
4. Replicate NSWOS exactly; screens NSWOS lacks (training popup, options, ...) designed from NSWOS art by us.
5. Asset density 2x design. 6. Adopt all NSWOS motion (brush transition, fog, leaves, pulses).
Goal set by user: implement ALL UI incl. character select → battlefield, verify on the phone.

## Pipeline
- `tools/build_nswos_ui.py` → `Resources/UI/NSWOS/<group>/<key>.png` + ratio tables `lua/ui/NswosAssets.lua`, `Classes/UI/NswosAssets.h`.
- Runtime helpers: `Classes/UI/NswosTheme.hpp`, `lua/ui/nswos.lua` (K = 320/352; `scale(key, nswosScale)`).
- NSWOS layout source of truth: Ninja Legends Lua `raw_assets/nswos_ninja_legends_extracted/_raw_assets/lua/ui/*.lua`
  (GameScene, MainMenu, StartMenu, CreditsMenu, LoadingLayer, SelectLayer, SelectButton). 1.0.2 has assets only.
- Hero name map BlackSoul→NSWOS: `tools/nswos_hero_map.json` (48 heroes; ImmortalSasuke excluded: NSWOS art is Taka costume, AGENTS §11 requires war costume).
- Ninja Legends per-hero art is mislabeled for 16+ heroes: never use it by file name.

## Status (all verified on the POCO X7 Pro, 2712x1220)
- [x] Phase 0–2: theme pipeline, title, loading, main menu, options, credits, mode select, brush transition, immersive mode.
- [x] Phase 3: character select — NSWOS 7x3 diamond grid in roster order (no group labels, user request), 1P/COM brackets, full-body preview + gold rings, heroname font, COM silhouette, page arrows, team bar, paw seal.
- [x] Phase 4: stage select (user reference screenshots: preview, toad name bar, 10x4 grid, bamboo, paw seal starts), battle loading (NSWOS tips zoom), Record screen chrome.
- [x] Phase 5: battle HUD — NSWOS status panel + head, HP/EXP bars, score/timer top centre, minimap frame, attack button, joystick, skill rings; BlackSoul button sizes kept.
- [x] Phase 6: pause + options, confirm dialogs, gear shop, training popup, result screen (frame overrides, tools/nswos_overrides.py).
- [x] Mode select: 4 cards per page with arrows (user reference screenshot).

Known gaps / decisions:
- Record screen keeps the BlackSoul rank card (NSWOS has no such screen; the card colour shows the win rank).
- Heroes without NSWOS art: diamonds/heads generated from BlackSoul _half (tools/nswos_heroes.py); previews use the BlackSoul bust.
- Forms without head art (SageNaruto, RikudoNaruto, SageJiraiya, RockLee, DanzoAwakened) keep the old HUD avatar.
- Stage icons/previews are BlackSoul maps (cropped to the NSWOS aspect) because the battles use BlackSoul maps.
