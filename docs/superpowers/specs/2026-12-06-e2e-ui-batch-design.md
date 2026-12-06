# E2E UI batch (2026-12-06) — design

Source: user E2E report on the phone (Pakura stance fire, buff tooltip width, online card
size, Wi-Fi Battle / Join Room screens, in-game scoreboard). Repo paths are relative to
`projects/NarutoSenki/`.

## Intent
Make the screens the player touches most often read cleanly and feel like one product:
fix visual bugs found in play, and turn the two-step Wi-Fi Battle -> Join Room flow into a
single modern lobby panel in the existing NSWOS style.

## Goals
1. **Pakura skill 3 stance fire** spawns at Pakura's body, not below her feet.
2. **Active buff/skill tooltip** (`Classes/HudLayer.cpp` ~1366, fixed `cardW = 212`) sizes to
   its text (min width for short entries, padding on both sides).
3. **Online mode cards** (`lua/online/OnlineMenu.lua`, `cardScale = 194/496`) are the same
   on-screen size as the offline Game Mode cards (`Classes/UI/GameModeLayer.cpp`).
4. **Wi-Fi Battle = one screen (option B, chosen by the user):**
   ```
   ┌──────────── WI-FI BATTLE ────────────┐
   │ NINJA NAME [Player 67 ✎]             │
   │ ┌──CREATE ROOM──┐ ┌──JOIN ROOM────┐  │
   │ │ card art strip│ │ [K][7][Q][X]  │  │
   │ │ 1-line hint   │ │ status line   │  │
   │ │ [   HOST   ]  │ │ [  SEARCH  ]  │  │
   │ └───────────────┘ └───────────────┘  │
   │  i  All phones on the same Wi-Fi / hotspot │
   └──────────────────────────────────────┘
   ```
   - The separate JOIN ROOM screen goes away; its logic (`online.join`, `poll` events
     `joined` / `notFound` / `rejected`, manual-IP fallback) moves into the join panel.
   - Room code: four letter boxes. One editbox drives them (tap the row to type); input
     is uppercased, filtered to the allowed alphabet, auto-searches on the 4th character.
   - On `notFound` the panel shows the host-IP field + CONNECT inline.
   - Errors / "connection lost" messages show inside the panel they belong to, not as a
     floating red line over the cards.
5. **Scoreboard** (`HudLayer.cpp` ~2380, `_scoreboardModal` z 4900): drawn above every HUD
   element (z above AUTO 5000, toasts 5100, ougi/cut-in excluded), panel proportional to
   the screen, title row not overlapping the HUD head panel, `[X]` as a proper close
   button, K/D/F and ITEMS headers aligned with their value columns.
6. **Ougi (skill 4/5) readiness** (`Classes/ActionButton.cpp` `updateProgressMark`, today a
   `FadeOut`-loop blink mask that snaps back, icon equally bright either way):
   ```
    not ready              ready                    ready x2
    ╭─────╮               ╭═════╮  gold ring        ╭═════╮
    │ ░░░ │ dimmed icon   ║ ███ ║  smooth pulse     ║ ███ ║ [x2]
    ╰──◔──╯ chakra arc    ╰═════╯  (1.2 s sine)     ╰═════╯
   ```
   - Not ready: icon ~55 % brightness, ring arc filled by chakra progress.
   - Ready: full-colour icon + soft breathing gold ring replacing the snap blink.
   - Becoming ready: one short flash, no sound.
   - Ougi 1 stacks (15 000 chakra each, up to 45 000): `x2` / `x3` badge.
   - Level locks (LV2/LV4) unchanged. Everything follows Custom HUD position/scale
     (`syncOverlays`).

## Non-goals
- No change to online protocol, lobby rules, or Classic (still "coming soon").
- No new heroes/kits; no balance changes.

## Anti-goals
- Wi-Fi screen must not look like a generic web form: keep NSWOS panels, fonts
  (`nswos_1` / reggae / serif), gold/red palette and card art.
- Nothing may be hidden behind the scoreboard or overlap it.

## Approaches (Wi-Fi Battle)
- A. Polish the current two-card + separate Join screen (cheap, keeps 2 steps).
- **B. Single lobby panel with inline join (chosen).** One less screen, clearer code entry.
- C. Full-screen list of discovered rooms (rejected: needs protocol/discovery changes).

## Decided by the user
- Option B for Wi-Fi Battle / Join.

## Builder's calls (stated, correctable)
- Reuse existing art (`online/card_create`, `online/card_join` as panel header strips,
  NSWOS buttons/panels). Generate new art with ChatGPT only if a component is missing.
- Pakura: confirm the fire source in game first (stance nAttack bullets
  `PakuraYado/Soba/Bakso` or stance frames) and fix spawn offset in data/class, never by
  editing imported frame offsets (AGENTS §12 #17).
- Verify on the phone: each item screenshotted; `check --all`, tests, `luac -p`,
  release build after merge to main.
