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

## Status
- [x] Phase 0–2: theme pipeline, title, loading, main menu, options, credits, mode select, brush transition, immersive mode (commit ecaaf30, verified on phone).
- [ ] Phase 3: character select (NSWOS SelectLayer.lua: diamond grid, 1P/COM marks, full-body preview + Circle rings, heroname font, unknown COM silhouette, page arrows, START).
      Heroes without NSWOS art: diamond/team icons generated from BlackSoul avatar (standardised face framing) inside the NSWOS frame; preview falls back to BlackSoul `_half`.
- [ ] Phase 4: stage select, loading screen, skill info (Record).
- [ ] Phase 5: battle HUD.
- [ ] Phase 6: pause/options, gear shop, training popup, result/game over.
- [ ] Phase 8: phone QA of every screen, AGENTS.md update.
