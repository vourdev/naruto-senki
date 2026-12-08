# E2E Fixes (NarutoHokage, NarutoBaryon, Eida/Daemon), NSWOS Scrolling Credits & Chimera Hiruko — Design Specification

**Date:** 2026-12-08  
**Status:** Approved by user  
**Target Branch:** `feat/e2e-fixes-credits-hiruko` (from `main`)

---

## 1. Intent & Why

Address 4 post-release E2E findings reported by the user and integrate 1 new character (**Hiruko** Chimera Kekkei Genkai):
1. **`NarutoHokage` Skill 4:** Fix severe sprite anchor offsets where `Skill04_01` floats `+118px` above ground and `Skill04_02..26` drop `-86..-90px` below the lane anchor `(0.5, 0)`.
2. **`NarutoBaryon` Skill 1–5 (`Opsi A`):** Preserve the combined `NarutoHokage -> NarutoBaryon` kit while purging broken/corrupted `0x0` & micro-sliver `Skill04_01..13` frames and normalizing all `skill01..05` frame anchors (`boxX`/`boxY`) so the character & VFX remain grounded and hitbox-aligned.
3. **`Eida` & `EidaDaemon`:** Give `EidaDaemon` full autonomous puppet AI (`kAttackRange - 48` leash, Hero → Flog → Tower auto-chase & attack, autonomous `SKILL1`, optional `Eida skill02/03` mount compatibility) decoupled from `Parents` (`Chiyo` unchanged); align `Eida` & `EidaDaemon` skill sprite anchors and remove leftover `Chiyo_S2`/`Chiyo_S3`/`Wake_02` preamble frames from `Eida.skill05`.
4. **NSWOS Scrolling `CreditsLayer`:** Upgrade `Classes/CreditsLayer.{h,cpp}` from static legacy `credits01.png`/`credits02.png` to an NSWOS-styled auto-scrolling loop (`startScrolling`/`restartCredits`) matching `NswosTheme`, honoring Original Naruto Senki (Zakume / BlackIsle), NSWOS (`Donquixote Senki`, `Rudi Gm`), and NARSEN/mod creators.
5. **Add Chimera `Hiruko` (`/Users/zero/Downloads/Hiruko`):** Normalize legacy `Kakashi` slot/names/broken XML/mixed audio into unique `Hiruko` namespaces via `./narsen import`, wire `Hiruko.hpp` (`cBuff 17` Dark Release `skill10`/`skill11` swap + `getAttackReach` caps), register on **Page 5 slot 21 (`CLASSIC`)**, and build official-style NSWOS portraits + 5 skill icons.

## 2. Constraints

- **Import & Asset Integrity (`AGENTS.md §8–§9`):** `./narsen import` only, ASCII lowercase `.ogg` (`OggS`) registered in `Resources/Audio/list.xml`, format-2 atlases `<= 2048x2048`, zero allowlist additions, `0` errors / `0` warnings on `./narsen check --all`.
- **UI & Skill Icons (`AGENTS.md §2–§4`):** Pure NSWOS UI only (`sel`, `half`, `head`, `slain`, `result/small`, `OugisNSWOS/Hiruko_CutIn`, `UI/Hiruko_skill1..5.png` via `§3.5`). Use `search_web` 2D transparent anime render first for `Hiruko` portraits (no ChatGPT portrait fallback without user confirmation).
- **Mandatory Main Verification (`AGENTS.md §8.3, §8.6`):** After merging into `main`, run `./narsen check --all`, `luac -p`, `tools/tests` unittest, and `./narsen build --release`; kill any emulator instance (`adb emu kill`) before finishing.
