# Implementation Plan — Release Follow-up (rev. 2)

Dokumen ini untuk AI agent yang melanjutkan pekerjaan. Baca **seluruhnya** sebelum menyentuh kode.

- Repo: `/Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul` (Cocos2d-x 2.2.6, C++ + Lua 5.1/tolua, build Android ndk-build).
- Path pendek di bawah relatif ke `projects/NarutoSenki/` (`Classes/`, `Resources/`, `lua/`, `tools/`).
- **Rules wajib:** `/Users/zero/Projects/NARSEN/AGENTS.md` (di luar git): §8 (verifikasi), §9 (import + Definition of Done), §11 (roster — sudah diperbarui untuk rev. 2), §12 (pelajaran bug), §13 (balance), §14 (class & AI). Rules mengalahkan dokumen ini bila bertentangan.
- Bahasa user: Indonesia. Laporan akhir dalam Bahasa Indonesia.

---

## 0. Kondisi awal

`main` berisi (urut): `d032955` release review → `3f41530` ShindenSasuke mandiri + Naruto revamp (`NarutoKuramaLink → FinalNaruto → NarutoRikudou`) → `044a706` kamera drag 2D, roster 5 tab, MadaraMusou dihapus → `9362e51` update sprite/audio ShindenSasuke & SasukeRinnegan → `de8cc14` avatar ImmortalSasuke → `d59e770` (PR #2: review fixes + rename, lihat §1).

Sebelum mulai: `git fetch && git checkout main && git pull`, lalu buat branch `feat/release-followup-2`. Agent lain bisa aktif di repo yang sama — selalu `git status` dulu, jangan menimpa perubahan yang belum di-commit milik orang lain, rebase sebelum push.

## 1. Sudah dikerjakan di rev. 2 (jangan diulang — cukup diverifikasi)

| Perubahan | File |
|---|---|
| Nama aplikasi **火影战记** (Android launcher, iOS display name, judul jendela desktop/mac) | `proj.android-studio/app/res/values*/strings.xml`, `proj.ios/Info.plist`, `Classes/AppDelegate.cpp`, `proj.mac/AppController.mm`, `lua/window.lua` |
| Kamera: sumbu Y tidak lagi mengikuti hero (lane bawah sempat keluar layar di map 448–480 px); drag vertikal tetap bisa. Pan hanya oleh jari yang memulai. Overlay redup ougi ikut posisi Y layer | `Classes/GameLayer.cpp` |
| AUTO mode: hero tidak lagi membeku setelah ganti hero (Random Deathmatch), setelah mind-control Ino berakhir/mati saat dikontrol, saat respawn, dan unit tangkapan Ino milik pemain dijalankan AI | `GameLayer.cpp/.h` (`reapplyAutoMode`), `Core/Shinobi/Ino.hpp`, `CharacterBase.cpp`, `Core/Hero.hpp`, `GameMode/Impl/RandomDeathmatch.hpp` |
| ShindenSasuke: ougi 2 saat sudah Susanoo tidak lagi menumpuk stat (dulu +5000 DEF & nAttack 1540 permanen); berakhirnya Susanoo hanya menghapus efek Susanoo (bukan semua buff/efek skill) | `Core/Shinobi/Sasuke.hpp` (`_inSusanoo`), `CharacterBase.h` (`removeAllMonAndCleanup` juga melepas observer) |
| Tombol skill menampilkan cooldown lagi saat pemain dikontrol Ino | `ActionButton.cpp` |
| Ikon aura GroupBuff tidak dobel pada caster | `CharacterBase.cpp` |
| Antrian notifikasi kill tidak macet bila banner gagal dibuat | `HudLayer.cpp` |
| Record menang/waktu tersimpan untuk hero yang ditambahkan setelah instalasi pertama (ShindenSasuke, NarutoKuramaLink, dll.) | `MyUtils/KTools.cpp` (`initTableInDB`) |
| Sisa MadaraMusou dihapus: Mon `TengaiShinsei`, Projectile `SusanoWaveChop`, cabang kode mati | `Resources/Unit/Mon`, `Resources/Unit/Projectile`, `CharacterBase.cpp` |
| Kill-feed NarutoKuramaLink = "UZUMAKI NARUTO" (sama dengan layar seleksi) | `Classes/Data/CharacterDisplayMeta.h` |
| `balance.py` membaca cooldown seperti engine (bilangan bulat) | `tools/balance.py` |

Status rev. 2: unit test 57 OK, `narsen check --all` 0 error, build debug OK. Emulator sudah memverifikasi: launcher **火影战记**, satu match Training dengan logcat bersih, overlay ougi menutup seluruh layar. Sisanya (kamera map tinggi, AUTO mode, ougi 2 ganda ShindenSasuke, record di data lama) diverifikasi di §3 Bagian 0.

## 2. Keputusan user (final)

| Topik | Keputusan |
|---|---|
| ShindenSasuke | Hero mandiri; ougi 2 = transform Susanoo 12 s. |
| Amenotejikara (S1 SasukeRinnegan) | Murni tukar posisi: `attackValue 0`, tanpa `setAttackBox`. Disengaja. |
| Rantai Sasuke | `ImmortalSasuke → SasukeRinnegan`. |
| Nama aplikasi | 火影战记 (package `com.blacksoul.narutosenki` tidak diubah). |

---

## 3. Pekerjaan

Urutan: 0 → A → B → C → D → E → F → G → H. Setelah tiap bagian: `luac -p` (Lua yang diubah), unit test, `./narsen check --all`, `./narsen build --debug`. Commit per bagian.

### Bagian 0. Verifikasi rev. 2 di emulator (wajib dulu)
- Map tinggi (map 6–8, 17–23) dan Training: kamera tidak naik-turun saat hero melompat/terlempar; drag peta horizontal & vertikal lalu kembali mulus; ougi meredupkan seluruh layar.
- AUTO mode: Random Deathmatch (mati → ganti hero → tetap jalan sendiri), lawan Ino (Shintenshin pada pemain → selesai → AUTO tetap jalan), mati & respawn dengan AUTO.
- ShindenSasuke: ougi 2 dua kali beruntun → setelah 12 s DEF/nAttack kembali normal (cek di Training inspector HP/serangan); buff heal/chakra lain tetap tampil.
- Menang dengan ShindenSasuke di atas data lama (install tanpa uninstall) → rekor muncul.

### A. ShindenSasuke — rapikan identitas class & sisa summon
1. **Identitas class (AGENTS §14):** `ShindenSasuke.hpp` masih kosong; seluruh logika ShindenSasuke (14 referensi) ada di `Core/Shinobi/Sasuke.hpp` (`perform_ShindenSasuke`, `changeAction_/resumeAction_/setActionResume_/cleanupSusanooState_ShindenSasuke`, `_inSusanoo`). Pindahkan ke `ShindenSasuke.hpp` (override `setID`, `perform`, `changeAction`, `resumeAction`, `setActionResume`, `attack`). Perilaku identik.
2. **Sisa summon Susanoo (tidak dipakai lagi):** class `Core/Kuchiyose/ShindenSusanoo.hpp`, `SummonEnum::ShindenSusanoo`, mapping `is("ShindenSusanoo")` + include di `Provider.hpp` (~111, ~161), include di `Sasuke.hpp:3`, override `Sasuke::createClone` "Legacy createClone fallback", cabang `HeroEnum::ShindenSasuke` di `CharacterBase::setClone` (~3502), `Resources/Unit/Kuchiyose/ShindenSusanoo/ShindenSusanoo.xml`.
   - **Perhatian:** frame `ShindenSusanoo_Move_*` masih dipakai `ShindenSasuke.xml` (8×) dan `Mon/ShindenSusano.xml` (10×), dimuat lewat `addSprites(mk_kuchiyose_plist("ShindenSusanoo"))` (`LoadLayer.cpp` ~286/~420, mirror `narsen_lint.PRELOAD_EXTRAS` baris ~101). Sesuai AGENTS §12 #4: vendor frame itu ke shard ShindenSasuke berikutnya (nomor tanpa lompatan) dengan `tools/import_lib.py` (`read_sheet` + `pack`, posisi dari `offset`), verifikasi selisih posisi render 0 px, baru hapus folder Kuchiyose + cabang preload/unload + PRELOAD_EXTRAS.
3. **UI art kartu & font** (`Select/ShindenSasuke_select.png`, `_font.png`, `_half.png`) dicek terhadap AGENTS §2.B/§4 dengan contact sheet berdampingan Naruto (lihat gambarnya). Aset NSWOS ShindenSasuke salah label — jangan dipakai.
4. `python3 tools/balance.py`: ShindenSasuke (`one_form`) tanpa tanda `!`.

### B. Class sendiri untuk Guardian Han & Roshi
- Sekarang `is_or("Roshi", "Han") ptr = new Guardian();` (`Core/Provider.hpp`), class bersama `Core/Guardian/Guardian.hpp`.
- Buat `Core/Guardian/Han.hpp`, `Roshi.hpp` (`: public Guardian`), petakan masing-masing; pindahkan logika khusus nama (`grep -n '"Han"\|"Roshi"\|HeroEnum::Han\|HeroEnum::Roshi' Classes`) ke class-nya. Perilaku identik.
- Perluas lint `class` (`tools/narsen_lint.py: lint_classes`) untuk unit `Resources/Unit/Guardian/*`.
- Uji: mode HardCore 4v4 ("Story"), Han/Roshi muncul, bergerak, menyerang.

### C. Class untuk summon / monster / peluru berperilaku khusus
Sudah ber-class: Kuchiyose/Kugutsu (`Core/Kuchiyose/`: Akamaru, Centipede, DogWall, Karasu, Kurama, Mask, Parents, Sanshouuo, Saso, Slug) — mencakup Katsuyu, puppet Kankuro & Chiyo, topeng Kakuzu. **Belum:** semua `Monster` (`Classes/Element.cpp/.h`) dan `Bullet` (`Core/Projectile/Bullet.hpp`) — perilaku dipilih lewat ±180 cabang `monName == "..."` di `CharacterBase::setMon` (termasuk blok attach `ItachiSusano`/`SasukeSusano`/`ShindenSusano`) dan ±8 cabang `bulletName ==` di `CharacterBase::setBullet`.

Desain (refactor bertahap, perilaku identik):
1. Hook virtual di `Monster`: `virtual void onSpawn(CharacterBase *caster)` (posisi, anchor, attach, push ke `_monsterArray`, `attack(NAttack)`/`doAI()`); default = cabang `else` sekarang.
2. `Classes/Core/Mon/<Nama>.hpp` + factory `Core/Mon/MonProvider.hpp` (`create(behaviourKey)`); kunci = `Monster::getBehaviour()` (nama file atau `<p type="behaviour">`, sudah ada).
3. `setMon`: `MonProvider::create(...)` → `setID` → `onSpawn(this)`; isi cabang dipindah ke class.
4. Sama untuk Bullet (`Core/Projectile/<Nama>.hpp` + `BulletProvider`, termasuk cabang `Amaterasu` di `Bullet.hpp`).

Prioritas (permintaan user):

| Kelompok | Nama di XML | Pemilik |
|---|---|---|
| Segel Hiraishin | `SkillEnum::HiraishinMark` (+bullet `SpcKunai`) | Minato |
| Susano'o | `ItachiSusano`, `SasukeSusano`, `ShindenSusano` | Itachi, ImmortalSasuke, ShindenSasuke |
| Bayangan Shikamaru | `Kage`, `Kage2`, `KageFeng`, `KageHand`, `KageHands`, trap `KageBom`, `IbikiKage2` | Shikamaru, Ibiki |
| Kamui | `Shenwei` | Kakashi |
| Pasir Gaara | `Sabaku`, `SandBall`, `SandBox`, `SandHand`, `SandWave` | Gaara |
| Tinta Sai | `Mouse`, `InkBird`, `InkDragon` (+`Snake`, `Tiger`) | Sai |
| Katsuyu kecil | `SummonEnum::SmallSlug` | Tsunade |

Lint baru `mon-class`: nama prioritas wajib punya class terdaftar di `MonProvider`; cabang `monName == "<nama>"` baru di `setMon` = error. Uji regresi per hero pemilik (screenshot saat cast + 2–3 detik sesudahnya; efek tidak boleh tertinggal).

### D. Regen fountain: 800 HP/s normal, 2000 HP/s saat tower sekutu tinggal 1
- Sekarang: `CharacterBase::setRestore` → `increaseHpAndUpdateUI(800)` tiap 1 s (dijadwalkan dari `CharacterBase::update`, flag `_isRestoreScheduled` — timer sudah benar, pertahankan).
- Tambah: simpan jumlah tower per kelompok di `GameLayer` (dihitung di `GameLayer::checkTower`, iterasi `_TowerArray`), `setRestore` pakai 2000 bila tower kelompok unit == 1. Mode tanpa tower tetap 800.
- Bug terkait: di `checkTower` `isBaseDanger` hanya di-set true (tidak pernah reset), hanya untuk COM, dan untuk Akatsuki hanya di HardCore. Tetapkan aturan konsisten (kedua kelompok, semua mode bertower, pemain AUTO juga) dan dokumentasikan.
- Uji: hancurkan tower sekutu sampai sisa 1 → log `[NARSEN_HEAL]` menunjukkan +2000/detik.

### E. Bot menjaga tower terakhir + bot diam saat diserang di base
- Sekarang (`CharacterBase.h` `needBackToTowerToRestoreHP`, state `Healing`): bot hanya keluar bila `isBaseDanger && HP >= 45% && checkBase()`; selain itu `idle()` sampai HP penuh, **termasuk saat musuh menyerangnya di base**.
- Tambah sinyal `GameLayer::isLastTowerUnderAttack(Group)` (tower sekutu tersisa 1 **dan** menerima damage dalam ~3 s terakhir — catat waktu di jalur damage tower, `Core/Tower/Tower.hpp`).
- Aturan baru: bila `isLastTowerUnderAttack` → bot `Healing` langsung keluar dan bertahan di tower (tanpa syarat HP minimal; boleh Kawarimi/ramen bila kritis). Bila hero musuh menyerang bot di zona heal (dalam ~150 px) → bot melawan, tidak `idle()`.
- Uji: 3v3 dengan COM sekutu; bot mundur ke fountain dengan HP rendah; musuh serang tower terakhir → bot keluar ≤1 s.

### F. Taktik AI
Helper bersama di `CharacterBase.h` (sejajar `tryUseGear6`, `needBackToDefendTower`), dipakai `GenericShinobi` lalu hero tulisan tangan (minimal Naruto/NarutoKuramaLink, keluarga Sasuke, Itachi, Kakashi):
1. **Follow-up CC:** target `KNOCKDOWN`/`FLOAT`/`AIRHURT`/`_isSticking` atau baru terkena CC sekutu dalam ~200 px → bot terdekat mengejar dan memakai skill damage terkuat yang siap; jangan buang ougi ke target yang tak bisa kena.
2. **Kawarimi (Gear06) lebih cerdas:** sekarang hanya "kena hit & HP < 50%". Tambah: CC berat dengan ≥2 musuh dekat, atau HP < 30% saat ditarget ougi; jangan dipakai di fountain/kondisi aman.
3. **Waspada tower musuh:** jangan mengejar hero musuh di jangkauan tower musuh kecuali minion sekutu sedang ditembak tower atau HP target < ~25%; mundur bila sendirian di bawah tower musuh.
- Log debug `[NARSEN_AI]` dengan alasan (`followup`, `kawarimi`, `tower-avoid`). Uji 4v4 semua COM ±3 menit, statistik dari logcat, tidak ada bot "bunuh diri" ke tower.

### G. Hapus opsi Preload suara
- Tombol sudah tidak tampil (`soundMenu` hanya BGM & Voice) tetapi kode masih ada: `pre_btn` & `PauseLayer::onPreload` (`PauseLayer.cpp` ~125–135, ~227–234), deklarasi `PauseLayer.h` ~59, `save.isPreload()` (`lua/utils/save.lua:118`), aset `Resources/Options/preload_on/off.png` (hapus bila tak dipakai di tempat lain).
- `KTools::prepareFileOGG` (`MyUtils/KTools.cpp`) membaca `isPreload`: tetapkan satu perilaku (rekomendasi: tanpa preload/lazy load = default sekarang), hapus pembacaan `UserDefault`. Suara tetap berbunyi sama.

### H. Temuan review rev. 2 yang belum dikerjakan
1. **NarutoKuramaLink tanpa suara:** nAttack & skill01–05 tidak punya `setSound`; hurt/dead meminjam `Audio/Naruto/` (terdaftar untuk Naruto, tidak di-preload). NarutoKuramaLink & NarutoRikudou tidak punya `Audio/Ougis/<Hero>_ougis.ogg`. Cari audio dari sumber paket aslinya (lihat commit `3f41530`); bila tidak ada, **tanya user** sebelum meminjam audio hero lain. Daftarkan di `Audio/list.xml` (`src="<Hero>"`).
2. **Cooldown pecahan:** engine membaca `cd` dengan `uintValue()` (Ashura 18.5/27.5, FinalNaruto 14.5/18.5, HinataWar, Izuna, Kaguya, …) → dibulatkan ke bawah diam-diam. Pilih salah satu: (a) ubah engine ke float (`_sAttackCD1..7` + jadwal `enableSkillN` + tampilan cooldown HUD/ActionButton), atau (b) tambah lint `cd-fraction` (warning) dan bulatkan data. Rekomendasi (b) — lebih kecil risikonya; konfirmasi ke user bila memilih (a).
3. **Label seksi roster menimpa kartu** ±3 px (`lua/ui/SelectLayer.lua` ~208–238, label baris 1–2 di `rowTop+1..+11`). Geser ke atas; verifikasi screenshot kelima tab.
4. **Biaya `refreshBuffIndicators`:** membangun ulang semua ikon + label baru tiap detik per buff berwaktu. Perbarui teks label yang ada alih-alih membuat ulang.
5. **Atlas masih memuat frame MadaraMusou** (`Select.plist`, `UI.plist`) — boleh dibiarkan (atlas asli), catat saja.

---

## 4. Larangan & catatan
- Jangan ubah perilaku hero lain di luar lingkup bagian terkait (AGENTS §7). Refactor C harus identik perilakunya.
- Jangan tambah entri `tools/lint_allowlist.toml` untuk hal baru; jangan menulis ke file milik unit lain (§12 #1).
- Lua hanya API cocos2d-x 2.2 tolua (§12 #9). Error data pakai `Diagnostics::*`.
- Emulator `Narsen_Test`; jika `screencap` hitam/putih restart dengan `-gpu swiftshader_indirect`; landscape `adb shell settings put system user_rotation 1`; double tap `adb -s <id> shell "input tap X Y; input tap X Y"`; matikan emulator setelah selesai.

## 5. Verifikasi akhir (wajib, dengan bukti)
1. `python3 -m unittest discover -s projects/NarutoSenki/tools/tests` → OK.
2. `./narsen check --all` → 0 error; `--strict` untuk ShindenSasuke, SasukeRinnegan, ImmortalSasuke, NarutoKuramaLink, FinalNaruto, NarutoRikudou, Han, Roshi.
3. `luac -p` untuk Lua yang diubah; `./narsen build --debug` sukses.
4. Emulator per bagian; logcat bersih dari `NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV`.
5. Commit per bagian; **jangan merge** sebelum user setuju.

## 6. Laporan akhir
A. Masalah diselesaikan · B. Root cause · C. File diubah/dibuat/dihapus · D. Class baru (hero, guardian, Mon, Bullet) · E. Perubahan ShindenSasuke · F. Hasil uji per kategori **PASS / FAILED / NOT TESTED** (PASS hanya bila diuji di gameplay) · G. Sisa masalah.
