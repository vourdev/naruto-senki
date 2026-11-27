# Batch hero: Obito Zetsu, Deidara ET, Itachi ET, Chidori Amaterasu, Adult Naruto — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ganti dan tambah hero dari paket `~/Downloads/Game & Naruto Mods/NSWOS Assets Updated/Sprite Character` lewat importer resmi. Semua UI art yang belum ada dibuat (ChatGPT). Hasilnya lolos `narsen check --strict`, balance, dan build.

**Architecture:**
- Semua unit masuk lewat `./tools/narsen import` (transaksi + lint + rollback).
- Setiap hero punya class `Core/Shinobi/<Nama>.hpp` turunan `GenericShinobi` (AGENTS §14).
- UI art dibuat lewat `tools/make_hero_ui.py` (UI BlackSoul) dan `tools/nswos_heroes.py` (art NSWOS) dari potret 2D yang di-generate di ChatGPT.
- Ikon skill hanya menampilkan jurus, tanpa wajah (aturan user), dengan ring ikon resmi.

**Tech Stack:** importer Python (`tools/import_lib.py`), C++ cocos2d-x 2.2.6, Lua, `tools/balance.py`, ChatGPT via ego-browser.

**Spec:** keputusan user di percakapan 2026-11-27 (lihat di bawah); aturan `/Users/zero/Projects/NARSEN/AGENTS.md` §2–§4, §9, §12–§14.

## Keputusan user (mengikat)

1. **ObitoUnmask dan ObitoRikudou dihapus total.** Penggantinya **ObitoZetsu** (paket "Obito Under Zetsu Control", slot Jugo), di slot roster ObitoUnmask. Audio paket lengkap, hanya penamaan yang belum sesuai: petakan nama.
2. **Deidara** diganti paket "Deidara ET" (slot Jiraiya). **Itachi** diganti paket "Itachi ET" (slot Jiraiya).
3. **SasukeRinnegan skill02** diganti **Chidori Amaterasu + Rinne-sharingan** (skill01 paket "Sasuke Rinnegan", slot Sai). Aksi lain SasukeRinnegan tidak berubah.
4. **Hero baru `NarutoHokage` → transform `NarutoBaryon`.**
   - Ougi 2 Hokage = serangan ougi Hokage sendiri (47 frame), lalu animasi Kurama menjulurkan tangan (`NarutoBaryonMode_Skill05`, 40 frame), lalu `setTransform`.
   - Ougi 2 Baryon = animasi Kurama yang sama sebagai serangan, **tanpa** addHP/setCounter.
5. **UI art yang tidak ada di-generate lewat ChatGPT** (avatar, CutIn, half, select, record, ikon skill, dll.). Hero tanpa art sama sekali: NarutoHokage, NarutoBaryon, ObitoZetsu. Deidara dan Itachi tetap memakai art lama, tetapi ikon skill dibuat ulang karena jurusnya baru.
6. Label nama: NarutoHokage/NarutoBaryon "うずまきナルト / UZUMAKI NARUTO". ObitoZetsu "うちはオビト / UCHIHA OBITO".

## Global Constraints

- Hanya lewat importer (AGENTS §9.1). Jangan menyalin XML/plist/audio manual ke `Resources/`.
- Hero baru dan hero yang kitnya diganti wajib masuk kurva `tools/balance.py`:
  - ObitoZetsu, Deidara, Itachi = `one_form`;
  - NarutoHokage = `two_form_base`, NarutoBaryon = `two_form_final`.
  - Cooldown skill01 8–20, skill02 10–25, skill03 15–40, ougi `cd 1`, HP hero select ≤ 6500.
  - Deidara dan Itachi keluar dari `NOT_ON_CURVE` karena kitnya baru; ini bukan menambah hero ke daftar beku.
- Semua Mon/Projectile hasil import punya `behaviour` (class atau `Effect`); tidak boleh ada `mon-default-ai` untuk hero ini.
- `./tools/narsen check <Hero> --strict` 0 error untuk: ObitoZetsu, Deidara, Itachi, SasukeRinnegan, NarutoHokage, NarutoBaryon. `check --all` 0 error.
- UI art dinilai dari isi gambar (AGENTS §12 #8):
  - contact sheet berdampingan dengan Naruto SoT;
  - kostum sama dengan sprite battle;
  - 2D cel-shaded, background transparan.
- Commit per task di branch `feat/new-heroes-batch`. Push dan merge hanya bila user meminta.

## Review Focus

1. **Sisa ObitoUnmask/ObitoRikudou** di salah satu registrasi atau aset (Lua select, SkillLayer, LoadLayer, NSWOS map, balance, allowlist). Game harus tetap jalan tanpa referensi gantung. Dites: `grep -rn "ObitoUnmask\|ObitoRikudou" Classes lua tools Resources` → 0, plus `check --all`.
2. **Transform NarutoHokage → NarutoBaryon setelah respawn atau saat COM:** form dan AI harus tetap benar (AGENTS §12 #14). Dites: `check NarutoHokage --strict` (`transform-unregistered`, preload) + smoke.
3. **Audio ObitoZetsu yang namanya dipetakan:** setiap referensi XML harus menunjuk file Ogg asli dengan nama case-exact. Dites: `check ObitoZetsu --strict` (`sound-missing`, `sound-case`, `sound-format`) = 0.
4. **SasukeRinnegan skill lain tidak ikut berubah:** S1 tetap Amenotejikara (utility), transform chain ImmortalSasuke → SasukeRinnegan tetap. Dites: diff XML selain `skill02` = kosong.
5. **Itachi/Deidara class lama memakai aksi skill10–12 dan Mon lama** (ClayBird, Tsukuyomi, ItachiSusano). Class baru tidak boleh mereferensikan aksi atau Mon yang sudah tidak ada. Dites: `check --strict` + `grep` nama Mon lama di class.

---

### Task 1: Hapus ObitoUnmask + ObitoRikudou

**Files:**
- Delete: `Resources/Unit/Ninja/{ObitoUnmask,ObitoRikudou}/`, `Resources/Audio/{ObitoUnmask,ObitoRikudou}/`, Mon/Projectile berprefix `ObitoUnmask`/`ObitoRikudou`, UI art `Resources/{Select,UI,Ougis,Record,Report,Result}/Obito{Unmask,Rikudou}_*`, art NSWOS hasil `nswos_heroes.py`, `Classes/Core/Shinobi/ObitoUnmask.hpp`.
- Modify: `HeroEnum.h`, `Provider.hpp`, `Element.h`, `LoadLayer.cpp`, `CharacterRegistry.h`, `UnitDefines.h`, `CharacterDisplayMeta.h`, `lua/ui/SkillLayer.lua`, `lua/utils/utils.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/class/basic.lua` (slot diberi `None` sementara; diisi ObitoZetsu di Task 2), `Resources/Audio/list.xml`, `tools/nswos_hero_map.json`, `tools/balance.py`, `tools/lint_allowlist.toml`, `tools/narsen_lint.py` (`PRELOAD_EXTRAS`), `tools/tests/test_import_lib.py`.

- [ ] Hapus semua referensi.
- [ ] Verifikasi:
  - `grep -rn "ObitoUnmask\|ObitoRikudou" Classes lua tools/*.py tools/*.json tools/*.toml Resources/Audio/list.xml` → kosong;
  - `./tools/narsen check --all` → 0 error;
  - `python3 -m unittest discover -s tools/tests` → OK.
- [ ] Commit `feat(roster): remove ObitoUnmask and ObitoRikudou`.

### Task 2: ObitoZetsu (paket Obito Under Zetsu Control)

- [ ] **Petakan audio:** setiap `setSound` di `Jugo.xml` dan Mon/Bullet dicocokkan ke file di `Audio/ObitoHalf/` (nama tanpa ekstensi, case-insensitive, lalu kemiripan nama).
  - Salin paket ke `scratchpad/pkg_obito` dengan nama file yang sesuai referensi.
  - Bila ada referensi tanpa pasangan, catat dan pakai suara efek bawaan yang setara.
- [ ] **Import:**

  ```bash
  ./tools/narsen import "<scratch>/pkg_obito" --unit "Obito Rep Jugo/Jugo.xml=ObitoZetsu" --dry-run
  ```

  lalu jalankan tanpa `--dry-run`. Opsi `--max-actions ObitoZetsu:13` hanya bila aksi skill06+ tidak dipakai.
- [ ] **Registrasi (AGENTS §9.8):**
  - HeroEnum, Provider (`Core/Shinobi/ObitoZetsu.hpp`, turunan `GenericShinobi`), `getCustomHeroes {"ObitoZetsu", true}`, `utils.lua`;
  - slot ObitoUnmask lama di `basic.lua`, `kHeroList`, DisplayMeta (`UCHIHA OBITO`).
- [ ] **Mon/Bullet:** `Jibaku`, `BijiKau`, `NgebulGoblok`, `Primitip` (sudah berprefix importer) diberi behaviour class atau `Effect`.
- [ ] **Balance:** `python3 tools/balance.py --fit ObitoZetsu` (`one_form`).
- [ ] **Verifikasi:** `./tools/narsen check ObitoZetsu --strict` → 0 error, unittest OK.
- [ ] **Commit:** pesan memuat perintah import lengkap (AGENTS §9.1).

### Task 3: Deidara ET (replace)

- [ ] Import:

  ```bash
  ./tools/narsen import "<pkg>/Deidara" --unit "Deidara ET Rep Jiraiya/Jiraiya.xml=Deidara" --replace
  ```

  (dry-run sebelumnya: 0 error, 247 frame, Mon `DeidaraTanahLiatPeledak`).
- [ ] **Class:** tulis ulang `Core/Shinobi/Deidara.hpp` sebagai `GenericShinobi`. Hapus logika ClayBird, skill10–12, dan `DeidaraBom`, beserta Mon lama yang tidak lagi direferensikan siapa pun (cek dengan `grep`).
- [ ] **Balance:** Deidara keluar dari `NOT_ON_CURVE`, masuk `HEROES` `one_form`, lalu `--fit`.
- [ ] **Verifikasi:** `check Deidara --strict` 0 error. Commit dengan perintah import.

### Task 4: Itachi ET (replace)

- [ ] Import:

  ```bash
  ./tools/narsen import "<pkg>/ITACHI EDOTENSEI" --unit "ITACHI ET [ARAY_YUNIOR_DARMIANTO_ANZPDRA]/Jiraiya.xml=Itachi" --replace
  ```

  Audio paket ada di `AUDIO/Itachi ET`; struktur di-stage bila importer tidak menemukannya.
- [ ] **Mon:**
  - `ItachiET_Bunshin` (+ Sword1/2) dan `ItachiET_Amaterasu` mendapat class `Core/Mon/<Nama>.hpp` (`MonProvider`, AGENTS §14.5);
  - pola bunshin: berjalan/menyerang, lalu hilang setelah durasi; pola Amaterasu: efek api di tempat;
  - `mon-default-ai` = 0.
- [ ] **Class Itachi:** tulis ulang sebagai `GenericShinobi`; hapus Tsukuyomi, ItachiSusano, dan skill09–12 bila tidak dipakai unit lain.
- [ ] **Balance + verifikasi** seperti Task 3.

### Task 5: SasukeRinnegan skill02 = Chidori Amaterasu

- [ ] Import paket "Sasuke Rinnegan" sebagai `SasukeRinnegan --replace`, dengan `--graft-from SasukeRinnegan=<salinan bersih unit sekarang>` dan slot map:
  - semua aksi dasar dan skill01, skill03–05, skill06+ = `@SasukeRinnegan`;
  - `skill02 = skill01` paket.

  Bila importer tidak bisa meng-graft aksi dasar, ledger ruling: import paket sebagai unit sementara `SasukeChidoriSrc`, vendor frame skill01 + audio ke shard SasukeRinnegan, lalu ganti hanya `<action name="skill02">` di XML. Unit sementara dihapus.
- [ ] Damage dan cooldown skill02 di-fit ke kurva `two_form_final` (cd 10–25).
- [ ] **Verifikasi:** diff XML selain skill02 kosong; `check SasukeRinnegan --strict` 0 error; `pivot-drift` 0.

### Task 6: NarutoHokage → NarutoBaryon

- [ ] **Stage paket:** pindahkan `Adult Naruto/Effect1` ke `Audio/Effect1` milik tiap unit. `ougis.mp3` → `ougis.ogg` yang ada; `damage_l.mp3` → suara bawaan `Audio/Effect/damage_l` (atau yang terdekat).
- [ ] **Import:**

  ```bash
  ./tools/narsen import "<scratch>/pkg_naruto" --unit "Naruto Hokage/Naruto/Naruto.xml=NarutoHokage" --unit "Naruto Baryon Mode/Naruto/Naruto.xml=NarutoBaryon" \
      --append-event NarutoHokage:skill05:setTransform=40
  ```

- [ ] **skill05 Hokage:** setelah 47 frame serangan, tambah 40 frame `NarutoBaryonMode_Skill05` (frame di-vendor ke shard Hokage), lalu `setTransform`. Aksi `skill09` paket (transform tersembunyi, event `setSkillEffect1` yang tidak dikenal) dikosongkan.
- [ ] **skill05 Baryon:** buang addHP/setCounter (importer sudah), lalu beri hitbox serangan pada frame Kurama mencakar.
- [ ] **Registrasi:**
  - HeroEnum ×2, Provider (kedua nama → class `NarutoHokage`, AI per-form via `setAIHandler` di `setID`);
  - `getCustomHeroes {"NarutoHokage", true}, {"NarutoBaryon", false}`;
  - `getTransformTarget`/`getBaseCharacter`;
  - `LoadLayer` preload + unload NarutoBaryon, `PRELOAD_EXTRAS`;
  - `SkillLayer.lua` transformList, `basic.lua` slot (halaman roster terakhir), `kHeroList`, DisplayMeta.
- [ ] **Balance:** `two_form_base` / `two_form_final`, lalu `--fit` keduanya.
- [ ] **Verifikasi:** `check NarutoHokage --strict` dan `check NarutoBaryon --strict` → 0 error.

### Task 7: UI art (ChatGPT) + ikon skill

- [ ] **Potret 2D full art (ChatGPT, background polos)** untuk NarutoHokage, NarutoBaryon, ObitoZetsu. Kostum mengikuti sprite battle; acuan = contact sheet frame Idle/Skill.
- [ ] **`tools/make_hero_ui.py --hero <H> --main <art> --cutin <art2>`** → select, half, avatar, CutIn, record, rp, small, font (kanji di §Keputusan 6).
- [ ] **Art NSWOS** (diamond select, preview, kepala HUD) lewat `tools/nswos_heroes.py` + `nswos_hero_map.json`.
- [ ] **Ikon skill hanya jurus** (ChatGPT, 5 per sheet, ring resmi) untuk NarutoHokage, NarutoBaryon, ObitoZetsu, Deidara, Itachi, plus satu untuk SasukeRinnegan skill02.
- [ ] **Verifikasi:**
  - contact sheet berdampingan dengan Naruto (garis mata dan mulut);
  - `check <H> --strict` tanpa `ui-missing` dan `ui-skill-icon`;
  - ukuran sesuai AGENTS §2.B.

### Task 8: Verifikasi akhir + dokumen

- [ ] `./tools/narsen check --all` 0 error; unittest OK; `./tools/narsen build --debug` sukses.
- [ ] Smoke di HP **hanya bila user menyatakan HP bebas** (agent lain sedang E2E):
  - pilih tiap hero → skill 1–5, ougi;
  - transform Hokage → Baryon;
  - respawn;
  - logcat tanpa `NARSEN_ERR|FATAL|SIGSEGV`.
- [ ] **AGENTS.md §11:**
  - ObitoUnmask/ObitoRikudou dihapus, diganti ObitoZetsu;
  - Deidara/Itachi = versi ET;
  - SasukeRinnegan S2 = Chidori Amaterasu;
  - NarutoHokage → NarutoBaryon.
- [ ] **Checklist tes user:** `docs/plans/2026-11-27-new-heroes-device-test.md`.
