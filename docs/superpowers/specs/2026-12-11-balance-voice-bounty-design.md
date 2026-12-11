# Balance stance/CC, voice reliability, bounty — design

Date: 2026-12-11. Approved by user in chat. Three independent tasks, done in order, one branch each:
`fix/stance-balance` → `fix/voice-reliability` → `feat/bounty`.

## Why
- ImmortalSasuke skill03 (Susanoo, `cBuff 17`, 25 s) one-shots enemies: `Sasuke.hpp changeAction_SasukeImmortal`
  sets nAttack 80 → 1160 with 8 attack boxes (~9k per swing vs ~5k HP); stance `skill12` = 2000 × 6 boxes.
  `tools/balance.py` treats buff skills as utility (0 damage), so damage applied by C++ during stances is never checked.
  Other stance heroes likely share the problem.
- Voice randomly missing: kill notification, ougi voice, battle start, etc.
- Want comeback mechanic: killing a "rich" enemy rewards the killer's whole team.

## Goals / non-goals
- Goal: no single hit/swing can kill a full-HP hero; stance and CC kits on curve like everything else.
- Goal: every cue (kill, streak, ougi, battle start, skill voice) plays reliably on Android.
- Goal: bounty gold to killer's team.
- Non-goal: reworking kits, art, adding new skills. Anti-goal: nerfing heroes into uselessness; hiding sounds by lowering volume.

## Task 1 — Stance & CC balance
Approach picked: extend `balance.py` (data-driven, test-enforced) rather than per-hero hand tuning.
- `balance.py` computes **stance damage**: per-swing value (XML or C++ hardcoded nAttack override, e.g. 1160) ×
  boxes × swings in buff duration (`attackRangeY`), plus stance special actions (skill10–12). Hardcoded C++ values move to
  data the script can read (XML stance action `attackValue`) or are mirrored in a table the test keeps in sync.
- Stance total must hit skill03 curve target (±25%); **per-swing cap ≈ 15% of target max HP** (lint/test).
- CC-heavy skills (stun/launch/pull flags already in `ai_profile.py`) on curve get 10–20% damage cut.
- Audit all roster heroes; report table before/after. Run `--fit`, `check --all`, tests.

## Task 2 — Voice reliability
Approaches considered: (a) preload all match audio + queue fixes (picked), (b) switch to streaming MediaPlayer for cues (heavier, latency), (c) only re-encode clips (doesn't fix queue drops).
- Add single-kill sound in kill report path.
- `LoadLayer` preloads every audio file referenced by heroes in the match (closure: hero/Mon/Projectile XML, Intro, Ougis, Menu kill/battle clips).
- `Cocos2dxSound`: queue never drops Menu/Ougis cues; raise queue cap; log drops as `NARSEN_WARN`.
- Re-encode clips > 300 KB to mono 22 kHz Ogg (keep peak ≥ −10 dB, §12 #37).
- Verify with logcat on user's phone (`NARSEN_WARN sound`); no emulator.

## Task 3 — Bounty
- Rich = victim kill streak (kills since last death) ≥ 3 **or** coin ≥ 1500.
- Bonus to **each living/dead member of killer team**: `min(600, 50 × streak + 10% victim coin)`. Victim loses nothing.
- Banner kill shows "BOUNTY +N". Hook in death reward path (same as kill report); online: host computes, mirrored.
- Needs a streak counter reset on death (killNum is total).

## Left to builder
Exact file hooks, curve constants for stance, label art/text styling, online message field.
