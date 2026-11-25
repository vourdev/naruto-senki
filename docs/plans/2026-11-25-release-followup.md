# Implementation Plan — Release Follow-up (ShindenSasuke standalone, class per unit, base regen, AI)

Dokumen ini untuk AI agent yang melanjutkan pekerjaan. Baca **seluruhnya** sebelum menyentuh kode.

- Repo: `/Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul` (Cocos2d-x 2.2.6, C++ + Lua 5.1/tolua, build Android ndk-build).
- Path pendek di bawah relatif ke `projects/NarutoSenki/` (`Classes/`, `Resources/`, `lua/`, `tools/`).
- **Rules wajib:** `/Users/zero/Projects/NARSEN/AGENTS.md` (di luar git). Terutama §8 (verifikasi), §9 (import + Definition of Done), §12 (pelajaran bug), §13 (balance), §14 (class & AI). Aturan di sana mengalahkan dokumen ini bila bertentangan.
- Bahasa user: Indonesia. Laporan akhir dalam Bahasa Indonesia.

---

## 0. Kondisi awal (per 2026-11-25)

- `main` = `d032955` (sudah di-push). Berisi: class per hero roster, AI berbasis data (`GenericShinobi`), perbaikan pivot sprite, Training popup (player-only, beli/lepas gear), AUTO/AI mode, ShindenSasuke ougi 2 = **transform Susanoo 12 s** (bukan summon).
- **Working tree punya pekerjaan BELUM di-commit dari agent lain** (jangan dibuang):
  1. **ShindenSasuke jadi hero mandiri** (sebagian besar sudah): `Classes/Core/Shinobi/ShindenSasuke.hpp` (baru), Provider/CharacterRegistry/LoadLayer/UnitDefines/basic.lua/SkillLayer.lua/utils.lua, `setTransform` dihapus dari akhir skill05 `SasukeRinnegan.xml`, aset `Select/ShindenSasuke_select.png` + `_font.png`, `balance.py` (ShindenSasuke = `one_form`, SasukeRinnegan = `two_form_final`).
  2. **Naruto revamp**: `NarutoKuramaLink → FinalNaruto → NarutoRikudou` (unit, Mon, audio, UI, class `NarutoKuramaLink.hpp`). Mengganti `Naruto` di slot roster & `kHeroList`.
- Status working tree saat ini: unit test 57 OK, `narsen check --all` 0 error, `--strict` ShindenSasuke/SasukeRinnegan/ImmortalSasuke 0 error. **Belum** di-build/diuji emulator.

**Langkah pertama wajib:** buat branch `feat/release-followup` dari `main`, lalu commit dua pekerjaan di atas **terpisah** (commit 1: ShindenSasuke standalone; commit 2: Naruto revamp) setelah memastikan masing-masing lolos test/lint. Jangan campur dengan pekerjaan di dokumen ini.

---

## 1. Keputusan user (final, jangan diubah)

| Topik | Keputusan |
|---|---|
| ShindenSasuke | **Karakter mandiri** (bisa dipilih), bukan form transform SasukeRinnegan. Ougi 2 tetap transform Susanoo 12 s. |
| Amenotejikara (S1 SasukeRinnegan, juga S1 ShindenSasuke) | **Murni tukar posisi**: `attackValue 0`, tanpa `setAttackBox`. Disengaja. Balance menganggapnya skill utility (di bawah `UTILITY_FRAC`). Jangan "memperbaiki" damage-nya. |
| Rantai Sasuke | `ImmortalSasuke → SasukeRinnegan` (2 form). |

---

## 2. Pekerjaan

Urutan disarankan: A → B → C → D → E → F → G. Setelah tiap bagian: `luac -p` (Lua yang diubah), unit test, `narsen check --all`, `narsen build --debug`. Commit per bagian.

### A. Selesaikan ShindenSasuke sebagai karakter mandiri

Sisa pekerjaan dari WIP:

1. **Identitas class (AGENTS §14).** Saat ini `ShindenSasuke.hpp` kosong (`class ShindenSasuke : public Sasuke {}`) dan semua logikanya masih di `Sasuke.hpp` (13 referensi `ShindenSasuke`: `setAIHandler(perform_ShindenSasuke)`, `changeAction_/resumeAction_/setActionResume_ShindenSasuke`, `cleanupSusanooState_ShindenSasuke`). Pindahkan logika itu ke `ShindenSasuke.hpp` (override `setID`, `changeAction`, `resumeAction`, `setActionResume`, `attack`, `perform`) supaya Sasuke.hpp hanya berisi keluarga ImmortalSasuke/SasukeRinnegan. Perilaku harus identik.
2. **Susanoo = transform → hapus sisa summon.** Yang sudah tidak dipakai: class `Classes/Core/Kuchiyose/ShindenSusanoo.hpp`, `SummonEnum::ShindenSusanoo`, mapping `is("ShindenSusanoo")` di `Provider.hpp`, `#include "Kuchiyose/ShindenSusanoo.hpp"` di `Sasuke.hpp`, override `Sasuke::createClone` (komentar "Legacy createClone fallback"), cabang `summonOwnAttack`/`HeroEnum::ShindenSasuke` di `CharacterBase::setClone` (~baris 3509), `Resources/Unit/Kuchiyose/ShindenSusanoo/ShindenSusanoo.xml`.
   - **Perhatian:** frame `ShindenSusanoo_Move_*` masih dipakai (`ShindenSasuke.xml` baris ~319, ~351, dan `Resources/Unit/Mon/ShindenSusano.xml`) dan dimuat lewat `addSprites(mk_kuchiyose_plist("ShindenSusanoo"))` di `LoadLayer.cpp`. Sesuai AGENTS §12 #4 (self-contained): **vendor** frame tersebut ke shard milik hero (`Unit/Ninja/ShindenSasuke/ShindenSasuke_<N>.plist`, nomor berikutnya tanpa lompatan) memakai `tools/import_lib.py` (`read_sheet` + `pack`, posisi dari `offset`), lalu hapus folder Kuchiyose dan cabang preload/unload `mk_kuchiyose_plist("ShindenSusanoo")` di `LoadLayer.cpp` + `narsen_lint.PRELOAD_EXTRAS`. Verifikasi selisih posisi render 0 px (lihat skrip perbandingan di §5).
3. **Cek UI art kartu & font** (`Select/ShindenSasuke_select.png`, `_font.png`) terhadap AGENTS §2.B & §4 dan Naruto SoT: mata y≈26–29 di kartu, font 2 baris (kanji `fztc.ttf` gradasi tan + romaji `njnaruto.ttf`), tinggi 58. Buat contact sheet berdampingan dengan Naruto **dan lihat gambarnya**. Perhatian: aset NSWOS `heroHalf/ShindenSasuke.png`, `halfResult/ShindenSasuke_half.png`, `Record/ShindenSasuke_full.png` (234×213 kosong), `Ougis2/ShindenSasuke_CutIn.png` di `raw_assets/nswos_ninja_legends_extracted` **salah label (karakter perempuan lain)** — jangan dipakai.
4. **Balance.** Sudah `one_form`, HP 6500. Jalankan `python3 tools/balance.py` — semua skill ShindenSasuke harus tanpa tanda `!`. Ougi 2 transform dihitung lewat `BUFF_TRANSFORM_ATTACK` (`skill11` × ayunan selama `attackRangeY` detik).
5. **AGENTS.md §11** (file di luar repo, edit langsung): ubah baris "ShindenSasuke" → hero mandiri di halaman 4 (slot setelah MadaraMusou), ougi 2 transform Susanoo 12 s, S1 Amenotejikara murni swap; ubah baris "SasukeRinnegan" bahwa rantai berhenti di SasukeRinnegan. Tambah catatan Amenotejikara = swap tanpa damage (disengaja).

**Selesai bila:** `narsen check ShindenSasuke --strict` 0, lint `class` 0 error, emulator: ShindenSasuke bisa dipilih dari halaman 4, S1–S5 + transform Susanoo 12 s jalan, kaki tidak melompat, SasukeRinnegan tidak lagi berubah jadi ShindenSasuke.

### B. Class sendiri untuk Guardian Han & Roshi

- Sekarang: `is_or("Roshi", "Han") ptr = new Guardian();` (`Provider.hpp` ~194), class bersama `Classes/Core/Guardian/Guardian.hpp`.
- Buat `Classes/Core/Guardian/Han.hpp` dan `Roshi.hpp` (`class Han : public Guardian {}` dst.), petakan masing-masing di Provider. Pindahkan logika khusus nama (cari `HeroEnum::Han`, `"Han"`, `"Roshi"` di `CharacterBase.cpp`, `GameLayer.cpp`, `LoadLayer.cpp`) ke class masing-masing bila ada. Perilaku identik.
- Perluas lint `class` (`tools/narsen_lint.py: lint_classes`) agar juga mencakup unit di `Resources/Unit/Guardian/*` (wajib class bernama sama, header di `Classes/Core/Guardian/`).
- **Uji:** mode HardCore 4v4 (kartu "Story"), pastikan Han/Roshi muncul, bergerak, menyerang (`[NARSEN_AI]` hanya mencatat COM hero; tambahkan log debug serupa untuk guardian bila perlu).

### C. Class sendiri untuk summon / monster / peluru berperilaku khusus

**Kondisi sekarang.** Kuchiyose/Kugutsu sudah ber-class (`Classes/Core/Kuchiyose/`: Akamaru, Centipede, DogWall, Karasu, Kurama, Mask, Parents, Sanshouuo, Saso, Slug) — mencakup Katsuyu (`Slug`), puppet Kankuro (`Karasu`, `Sanshouuo`, `Saso`), puppet Chiyo (`Parents`), topeng Kakuzu (`Mask`). **Belum:** semua `Monster` (`Classes/Element.cpp/.h`) dan `Bullet` (`Classes/Core/Projectile/Bullet.hpp`) masih satu class generik; perilakunya dipilih lewat ±180 cabang `monName == "..."` di `CharacterBase::setMon` (~baris 3336–3860, termasuk blok attach `ItachiSusano`/`SasukeSusano` setelahnya) dan 9 cabang `bulletName ==` di `CharacterBase::setBullet` (~3306).

**Desain (refactor bertahap, perilaku identik):**
1. Tambah hook virtual di `Monster` (Element.h): `virtual void onSpawn(CharacterBase *caster)` (posisi, anchor, attach ke caster, push ke `_monsterArray`, `attack(NAttack)`/`doAI()`), default = perilaku cabang `else` saat ini.
2. `Classes/Core/Mon/<Nama>.hpp` per perilaku khusus, + factory `Classes/Core/Mon/MonProvider.hpp`: `Monster *MonProvider::create(const string &behaviour)` → subclass atau `Monster` biasa. Kunci = `Monster::getBehaviour()` (nama file atau `<p type="behaviour">`; sudah ada).
3. `CharacterBase::setMon`: `auto monster = MonProvider::create(behaviourKeyOf(monFile)); monster->setID(...); monster->onSpawn(this);` — pindahkan isi tiap cabang ke `onSpawn` class terkait. Cabang yang tersisa harus 0 untuk daftar prioritas di bawah.
4. Sama untuk Bullet: `Classes/Core/Projectile/<Nama>.hpp` + `BulletProvider`, migrasi 9 cabang `setBullet` (+ cabang `Amaterasu` di `Bullet.hpp`).

**Daftar prioritas (permintaan user) — nama unit di XML:**

| Kelompok | Nama Mon/Bullet | Pemilik |
|---|---|---|
| Segel Hiraishin | `SkillEnum::HiraishinMark` | Minato (+`SpcKunai` bullet) |
| Susano'o | `ItachiSusano`, `SasukeSusano`, `ShindenSusano` (transform ShindenSasuke) | Itachi, ImmortalSasuke, ShindenSasuke |
| Bayangan Shikamaru | `Kage`, `Kage2`, `KageFeng`, `KageHand`, `KageHands`, trap `KageBom` | Shikamaru, Ibiki (`IbikiKage2`) |
| Kamui | `Shenwei` (= 神威/Kamui) | Kakashi |
| Pasir Gaara | `Sabaku`, `SandBall`, `SandBox`, `SandHand`, `SandWave` | Gaara |
| Tinta Sai (tikus/burung/naga) | `Mouse`, `InkBird`, `InkDragon` (+`Snake`, `Tiger`) | Sai |
| Katsuyu kecil | `SummonEnum::SmallSlug` (Monster dengan `doAI`, maks 3) | Tsunade |

Setelah daftar ini, migrasikan cabang lain bertahap (boleh di PR terpisah; catat sisa di laporan).

**Lint:** tambah cek `mon-class`: setiap nama di daftar prioritas wajib punya `Classes/Core/Mon/<Nama>.hpp` terdaftar di `MonProvider`; cabang `monName == "<nama>"` baru di `setMon` = error (tegaskan di AGENTS §14).

**Uji regresi wajib (emulator):** pakai setiap hero pemilik di Training, pakai semua skill terkait, bandingkan dengan build `main` (screenshot saat cast + 2–3 detik sesudahnya): posisi spawn, attach Susano'o di belakang hero, durasi/hilangnya efek, damage muncul. Tidak boleh ada efek yang tertinggal (lihat AGENTS §12 #2).

### D. Regen fountain: +800 HP/s normal, +2000 HP/s saat tower sekutu tinggal 1

- Sekarang: `CharacterBase::setRestore` (~2172) → `increaseHpAndUpdateUI(800)` per tick, dijadwalkan 1.0 s dari `CharacterBase::update` (~350–362, flag `_isRestoreScheduled`) selama `isInBaseHealZone()`. Timer sudah benar (tidak dobel jadwal) — pertahankan.
- Tambahkan: jumlah tower sekutu dihitung di `GameLayer::checkTower` (~761: `konohaTowerCount`/`akatsukiTowerCount`, iterasi `_TowerArray`). Simpan sebagai field `GameLayer` (mis. `int towerCount(Group)` atau dua int) yang di-update saat tower hancur; `setRestore` memakai `2000` bila tower kelompok unit == 1, selain itu `800`. Berlaku untuk player dan COM. Mode tanpa tower (Musou/Deathmatch dsb.: `enableKonohaTowers/enableAkatsukiTowers` false) tetap 800.
- **Catatan bug terkait:** `isBaseDanger` di `checkTower` hanya di-set `true` (tidak pernah di-reset) dan untuk Akatsuki hanya di mode HardCore. Periksa dan perbaiki bila memang tidak disengaja (dokumentasikan keputusannya).
- **Uji:** Training/3v3 → hancurkan tower sekutu sampai sisa 1 → HP naik 2000/detik di fountain (log `[NARSEN_HEAL]` sudah ada); sebelum itu 800/detik.

### E. Bot menjaga tower terakhir (dan bug "bot diam saat isi HP")

- Sekarang (`CharacterBase.h` `needBackToTowerToRestoreHP`, state `AIHealState::Healing`, ~688–717): bot yang sedang regen hanya keluar bila `isBaseDanger && getHpPercent() >= 0.45f && checkBase()`. Di bawah 45% HP bot tetap `idle()` walau tower terakhir diserang → bug yang dilaporkan user.
- Tambahkan sinyal "tower terakhir sedang diserang": catat waktu terakhir tower menerima damage (di `Tower` — `Classes/Core/Tower/Tower.hpp` — atau di jalur damage `CharacterBase` untuk target tower), expose `GameLayer::isLastTowerUnderAttack(Group)` = tower sekutu tersisa 1 **dan** menerima damage dalam ~3 detik terakhir.
- Aturan baru: bila `isLastTowerUnderAttack(group)` → bot yang `Healing` **langsung** keluar ke `Normal` dan menuju tower (pakai `needBackToDefendTower`/`checkBase`), tanpa syarat HP minimal (opsional: tetap pakai Kawarimi/ramen bila HP kritis). Regen +2000 (D) membuat bot cepat pulih saat kembali.
- **Uji:** 3v3 sekutu COM, biarkan bot mundur ke fountain dengan HP rendah, serang tower terakhir sekutu dengan musuh → bot keluar dalam ≤1 detik dan bertarung di tower (log state `[NARSEN_HEAL]` + screenshot).

### F. Peningkatan taktik AI (di `GenericShinobi` + hero tulisan tangan)

Implementasikan sebagai helper bersama di `CharacterBase.h` (sejajar `tryUseGear6`, `needBackToDefendTower`) supaya semua class (GenericShinobi dan hero lama) bisa memakai:

1. **Follow-up CC:** bila target sedang `KNOCKDOWN`/`FLOAT`/`AIRHURT`/`_isSticking` atau terkena CC dari sekutu (hero sekutu dalam radius ~200 px baru saja `attack()` dengan skill), bot terdekat mengejar dan memakai skill damage terkuat yang siap. Hindari membuang ougi ke target yang sedang invincible/knockdown tak bisa kena (aturan `targetOpen` sudah ada di `GenericShinobi::aiEngageHero`).
2. **Kawarimi (Gear06) lebih cerdas:** `tryUseGear6` sekarang: sedang kena hit + HP < 50%. Tambah: pakai saat terkena CC berat (KNOCKDOWN/FLOAT/AIRHURT) dengan ≥2 musuh dekat, atau HP < 30% saat ditarget ougi; jangan dipakai bila sedang di fountain/aman.
3. **Waspada tower musuh:** jangan mengejar/menyerang hero musuh yang berada dalam jangkauan tower musuh kecuali ada minion sekutu yang sedang ditembak tower atau HP target < ~25%; mundur bila sendirian di bawah tower musuh. Jangkauan tower: lihat logika serangan di `Classes/Core/Tower/Tower.hpp`.

Terapkan di `GenericShinobi` (otomatis ke 36+ class turunannya) lalu tambahkan pemanggilan helper yang sama di hero tulisan tangan secara bertahap (minimal: Naruto, Sasuke family, Itachi, Kakashi). Debug log `[NARSEN_AI]` (sudah ada untuk pemakaian skill) — tambahkan alasan, mis. `followup`, `kawarimi`, `tower-avoid`.

**Uji:** 4v4 HardCore semua COM, ±3 menit, kumpulkan statistik `adb logcat | grep NARSEN_AI` (jumlah follow-up/kawarimi/tower-avoid per hero), tidak ada crash, bot tidak bunuh diri ke tower musuh (screenshot).

### G. Hapus opsi Preload suara di menu pause

- Tombol sebenarnya sudah tidak tampil (`soundMenu = Menu::create(bgm_btn, voice_btn, nullptr)` di `PauseLayer.cpp` ~237), tapi kode masih ada: `pre_btn` (~227, ~233), `PauseLayer::onPreload` (~125–135), deklarasi di `PauseLayer.h` (~59), `save.isPreload()` di `lua/utils/save.lua:118`.
- Hapus semua itu dan aset `Resources/Options/preload_on.png`/`preload_off.png` bila tidak dipakai di tempat lain (`grep` dulu).
- Perilaku suara: `KTools::prepareFileOGG` (`MyUtils/KTools.cpp` ~261) membaca `isPreload`. Tentukan satu perilaku tetap (rekomendasi: **tanpa preload, lazy load** = default saat ini karena `isPreload` default `false`), hapus pembacaan `UserDefault`. Suara harus tetap berbunyi sama.
- **Uji:** buka menu pause → Options, tidak ada tombol Preload; skill/intro/ougi tetap bersuara (logcat tanpa `NARSEN_WARN Missing audio` baru).

### H. (Ditemukan saat analisa) Record hero baru tidak tersimpan

- `KTools::initTableInDB` (`MyUtils/KTools.cpp` ~200–215) hanya `insert` baris `CharRecord` untuk `kHeroList` **saat tabel masih kosong** (instalasi pertama). Hero yang ditambahkan kemudian (ShindenSasuke, NarutoKuramaLink, dll.) tidak punya baris → `saveSQLite`/`readSQLite` di `GameOver.cpp` (~401–459) dan `KTools.cpp` (~499, ~511) gagal diam-diam (jumlah menang & rekor waktu tidak tersimpan).
- Perbaiki: setiap start, `insert or ignore` untuk setiap nama di `kHeroList` (nama di-encode sama seperti sekarang). Pastikan tidak mereset data lama.
- **Uji:** install di atas data lama, menang dengan ShindenSasuke → skor muncul di Hall of Fame / layar skill.

---

## 3. Larangan & catatan

- Jangan mengubah perilaku hero lain di luar lingkup bagian terkait (AGENTS §7). Refactor C (Monster/Bullet) harus identik perilakunya.
- Jangan menambah entri `tools/lint_allowlist.toml` untuk hal baru.
- Jangan menulis ke file milik unit lain (AGENTS §12 #1).
- Kode Lua: hanya API cocos2d-x 2.2 tolua (AGENTS §12 #9).
- Error data pakai `Diagnostics::*` (tampil di release), bukan `CCLOG`.
- Emulator: `Narsen_Test`. Jika `screencap` hitam/putih, restart dengan `-gpu swiftshader_indirect`. Landscape: `adb shell settings put system user_rotation 1`. Double tap via satu perintah shell device: `adb -s <id> shell "input tap X Y; input tap X Y"`. Matikan emulator setelah selesai (`adb -s <id> emu kill`).

## 4. Verifikasi akhir (wajib, dengan bukti)

1. `python3 -m unittest discover -s projects/NarutoSenki/tools/tests` → OK.
2. `./narsen check --all` → 0 error; `--strict` untuk ShindenSasuke, SasukeRinnegan, ImmortalSasuke, Han, Roshi.
3. `luac -p` untuk semua Lua yang diubah.
4. `./narsen build --debug` sukses.
5. Emulator, per bagian A–H seperti di atas; logcat bersih dari `NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV`.
6. Commit per bagian di branch `feat/release-followup`; **jangan merge** sebelum user menyetujui.

## 5. Laporan akhir (format)

A. Masalah yang diselesaikan · B. Root cause · C. File diubah/dibuat/dihapus · D. Daftar class baru (hero, guardian, Mon, Bullet) · E. Perubahan ShindenSasuke · F. Hasil uji per kategori: **PASS / FAILED / NOT TESTED** (jangan tulis PASS tanpa benar-benar diuji di gameplay) · G. Sisa masalah.

### Skrip bantu (contoh)

Perbandingan posisi render engine frame lama vs baru (selisih harus 0 px) — format-2: posisi kiri-bawah rect di sourceSize = `offset + (sourceSize - rect)/2`, ditambah celah transparan bawah. Lihat implementasi `_frame_foot` di `tools/narsen_lint.py` dan test `PivotTest` di `tools/tests/test_import_lib.py`.
