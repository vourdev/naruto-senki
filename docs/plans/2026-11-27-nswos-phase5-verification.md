# NSWOS UI Fase 5 — Checklist Verifikasi (untuk agent Gemini)

Tanggal: 2026-11-27. Ditulis oleh Claude setelah implementasi fase 5. Fase ini **belum dites di HP** dan **belum di-commit**.
Atas permintaan user, verifikasi sejauh ini hanya lewat kode, gambar, build, lint, dan unit test.
Tugas Gemini: verifikasi di HP, lalu laporkan PASS / FAIL per item beserta screenshot.

Wajib dibaca dulu:
- `/Users/zero/Projects/NARSEN/AGENTS.md`, terutama §8 (verifikasi dan emulator) dan §12 (pelajaran).
- `docs/plans/2026-11-26-nswos-reskin-handoff.md` (arsitektur reskin NSWOS).

---

## 0. Lokasi dan state

| Item | Nilai |
| :--- | :--- |
| Worktree | `/Users/zero/Projects/NARSEN/wt-nswos` |
| Project | `projects/NarutoSenki` |
| Branch | `feat/nswos-ui-phase5`, dibuat dari `origin/main` @ `fb0bbf2`; perubahan masih di working tree (belum di-commit) |
| Build | `./tools/narsen build --debug` → sukses (APK debug 472 MB) |
| Lint | `./tools/narsen check --all` → **0 error** |
| Unit test | `python3 -m unittest discover -s tools/tests` → 57 OK |
| Gambar referensi | `/Users/zero/Projects/NARSEN/raw_assets/branding/refs/phase5/` (lihat §3) |

**Jangan commit, push, atau merge** sebelum user meminta.

## 1. Permintaan user (kutipan, ringkas)

1. Posisi default ikon skill, basic attack, dan active gear belum sesuai. Tombol gold terlalu mepet dengan baris di atasnya.
2. Ikon active buff terlalu kecil.
3. Implementasikan aset "frog" (minion) dan HP bar karakter dari NSWOS.
4. Hero yang belum punya ikon skill: generate lewat ChatGPT sesuai skill dan gaya UI. Sesuaikan ulang ikon skill Minato.
5. DETAIL dan UNDO jangan berjauhan. Keduanya di pojok kanan, agak ke bawah (boleh menutupi UI COM), supaya START terlihat jelas.
6. Huruf "C" pada RANK sedikit diperbesar. RANK C dan tombol FORM diturunkan sedikit agar di tengah band header.

## 2. Perubahan dan cara verifikasi

### A. Layout default tombol aksi (mobile)

**Implementasi**
- Posisi default sekarang mengikuti HUD battle NSWOS: `raw_assets/branding/refs/phase5/nswos_ingame_layout.jpg`. Screenshot 1280×575 itu setara 711×320 unit desain, sama dengan HP POCO.
- Tabel posisi: `Classes/HudLayer.h` → `kHudDefaultSlots` dan `hudDefaultPosition()`.
- Dipakai oleh `HudLayer::initActionButtons` (cabang Android/iOS) dan `PauseLayer::onHudReset` (tombol "Reset UI" di editor HUD).

| Tombol | Pusat (jarak dari tepi kanan, tinggi) | Skala |
| :--- | :--- | :--- |
| Attack | (63, 57) | 1.00 |
| Skill 1 | (117, 82), kiri attack | 0.80 |
| Skill 2 | (80, 114), atas-kiri | 0.80 |
| Skill 3 | (30, 108), atas-kanan | 0.80 |
| Ougi 1 (LV2) | (130, 32) | 0.86 |
| Ougi 2 (LV4) | (182, 32) | 0.86 |
| Item 1 (ramen) | (28 dari **kiri**, 161) | 0.90 |
| Item 2 / 3 / 4 (gear aktif) | (30, 152) / (234, 32) / (168, 84) | 0.80 |

- Simulasi numerik: tidak ada tombol yang bertumpuk (jarak antar-tepi ≥ 6 unit). Celah ke tepi kanan minimal ±10 unit, ke tepi bawah minimal ±11 unit.
- Layout custom yang sudah tersimpan tetap dipakai. Posisinya hanya di-clamp ke margin `kHudMarginRight`/`kHudMarginBottom` = 8 unit.

**Cek di HP**
1. Pause → editor HUD → **Reset UI** → **Simpan UI**. Langkah ini perlu kalau HP punya layout custom lama: layout custom menimpa default, sehingga posisi default tidak akan terlihat tanpa reset.
2. Bandingkan screenshot battle dengan `nswos_ingame_layout.jpg`. Yang dicek: tombol attack besar di kanan-bawah; skill 1–3 melengkung di sekitarnya; LV2/LV4 sebaris di kiri bawah; tidak ada ring yang bertumpuk. Masalah sebelumnya ada di `user_skill_buttons_before.jpg`.
3. Ring hitam skill (`syncSkillRings`) dan aura ougi (`syncOugisOverlays`) harus ikut skala dan posisi tombol.
4. Beli gear aktif (Training → popup → beli Ninja Boots dll.). Tombol item 2–4 harus muncul di slotnya tanpa menutupi skill.

### B. Jarak tombol gold

**Implementasi:** `Classes/HudLayer.cpp`, `_shopItem->setPosition(... rowY - 17)` (sebelumnya `rowY - 9`).

**Cek di HP:** jarak antara baris kill/dead/jam dan tombol gold sekitar 10 unit (±38 px di HP), seperti referensi NSWOS.

### C. Ikon buff aktif lebih besar

**Implementasi:** `HudLayer::refreshBuffIndicators`. Slot 26 → 32 unit, jarak antar-slot 29 → 36, label detik 0.26 → 0.32.

**Cek di HP:** pakai skill buff (mis. Minato S1, Danzo S3) atau gear aktif. Ikon bulat di bawah panel profil (kiri atas) harus lebih besar, angka hitung mundur terbaca, dan tidak menabrak slot gear.

### D. Minion NSWOS (ninja, menggantikan kodok)

**Implementasi**
- `tools/import_nswos_flogs.py` mengimpor 6 unit `Resources/Unit/Flog/{KotetsuFlog, IzumoFlog, KakashiFlog, PainFlog, FemalePainFlog, ObitoFlog}` dari `raw_assets/nswos_1.0.2_extracted/_raw_assets/Element/Flog`:
  - frame di-repack ke `.png/.plist` (format 2); `.pvr.ccz` lama dihapus.
  - XML legacy dikonversi; daftar frame dan delay mengikuti NSWOS.
  - stat tetap stat BlackSoul. Satu-satunya pengecualian: `attackRangeY` pada Idle, yang dipakai engine sebagai tinggi unit untuk posisi HP bar. Nilainya diambil dari tinggi frame idle NSWOS + 4.
- Hasil: Kotetsu = ninja bandana merah, Izumo = abu, Kakashi = biru tua, Pain/FemalePain = clone putih (Zetsu), Obito = makhluk bersayap.
- Lint `narsen check` **tidak mencakup Flog**, jadi cek manual wajib.

**Cek di HP**
1. Mode 3v3 → tunggu minion keluar. Minion harus ninja, bukan kodok, dan tidak ada sprite yang hilang atau blink.
2. Animasi jalan, serang (frame NAttack 6–10), kena pukul, terlempar, dan mati: semua harus tampil. Tidak boleh ada "melompat" posisi (pivot).
3. Logcat bersih dari `NARSEN_ERR`, `FATAL`, `SIGSEGV`, dan `Get data from file(Unit/Flog`.

### E. HP bar NSWOS (lingkaran level + bar)

**Implementasi**
- Aset dari `tools/build_nswos_hpbar.py`, output `Resources/UI/NSWOS/hpbar/`. Sumbernya `nswos_1.0.2 Sliced_Sprites/UI/Plist/hpBar`.
- `HPBar::registerNswosFrames()` mendaftarkan aset di atas nama frame BlackSoul (`hp_bar*.png`, `hp_bottom*.png`, `flog_bar*.png`, `flog_bar_buttom.png`).
- HPBar menggambar art itu di node `_art` dengan skala `kHpBarArtScale = 0.2`: hero ±58 unit, minion ±16 unit.
- API baru:
  - `HPBar::setBottomFrame()` menyinkronkan posisi bar di dalam trough: (79,23) untuk plate berlevel, (4,23) untuk plate polos, (4,4) untuk minion.
  - `HPBar::getDisplayWidth()` untuk centering.
- Call site yang diubah: `Hero.hpp`, `Element.cpp`, `Training.hpp`, `TrainingInspectorLayer.cpp`, `CharacterBase.cpp` (centering), `Tower.hpp` (posisi bar lama dihapus).
- Hero menampilkan lingkaran level sejak level 1.

**Cek di HP**
1. Pemain: lingkaran "1" + bar hijau. Sekutu COM: bar biru. Musuh: bar merah. Bandingkan dengan `nswos_ingame_layout.jpg`.
2. Saat level naik, angka di lingkaran ikut naik dan bar tetap pas di dalam trough. Di Training, MAX LV harus menampilkan "6".
3. Kena damage: bar menyusut dari kanan dan tetap rata kiri di dalam trough.
4. Tower dan summon (Monster): plate tanpa lingkaran, bar terpusat di atas unit.
5. Minion: bar kecil hijau/merah di atas kepala, tidak menembus kepala.

### F. Ikon skill, avatar & CutIn

Aturan dari user: **ikon skill hanya menampilkan jurusnya (elemen, efek, senjata), tanpa wajah atau badan karakter**, seperti ikon resmi v1.27/BlackSoul. Sesuai AGENTS §3, aset resmi dipakai dulu; generate ChatGPT hanya untuk hero yang tidak punya aset resmi yang cocok.

| Hero | Sumber | File |
| :--- | :--- | :--- |
| **Mei** | Sebelumnya placeholder (wajah + angka). Ikon "Mei" di v1.27 ternyata salah label (ular, milik Anko), jadi **generate ChatGPT, efek saja**: lava, naga air, ombak, pilar air + bom lava, kabut asam | `Resources/UI/Mei_skill1..5.png` (dimuat lewat `getCustomHeroes`) |
| **Ay** | Masalah sama dengan Mei (wajah + angka). Kit identik dengan NSWOS Ay, jadi pakai **ikon resmi NSWOS** (`nswos_1.0.2_extracted/_raw_assets/UI/SkillButton/Ay_skill*.png`); art bagian dalam diberi ring BlackSoul | `Resources/UI/Ay_skill1..5.png` |
| **Minato** (base) | **Generate ChatGPT, efek saja**: bola chakra teal, kunai Hiraishin, Rasengan, formasi kunai + kilat, ledakan Hiraishin Lv2 | `Resources/UI/Minato_skill1..5.png` + `addSingleSprite` (menimpa frame atlas) |
| **DanzoAwakened** | Ikon **resmi v1.27** (`v1.27_beta4_sliced/.../UI/DanzoAwakened_skill*.png`) | `Resources/UI/DanzoAwakened_skill1..5.png` |
| **DanzoAwakened** avatar & CutIn | Dari render 2D resmi `raw_assets/branding/heroes/DanzoAwakened.png` (bukan ChatGPT, sesuai prioritas §3). Avatar dibuat dengan `tools/make_hero_ui.py`: mata y≈34, pusat x≈53. CutIn: crop bust close-up 200×200 dengan fade bawah | `Resources/UI/DanzoAwakened_avatar.png`, `Resources/Ougis/DanzoAwakened_CutIn.png` |
| **SageNaruto**, **RikudoNaruto** | Ikon **resmi v1.27** | `Resources/UI/{SageNaruto,RikudoNaruto}_skill1..5.png` + `addSingleSprite` |
| **RockLee** | Kit = Lee (file suara sama), jadi pakai **ikon resmi Lee** dari atlas | `Resources/UI/RockLee_skill1..5.png` + `addSingleSprite` |
| **SageJiraiya** (form Jiraiya) | Kit = JiraiyaSage, jadi pakai art atlas resmi JiraiyaSage | `UI/SageJiraiya_skill1..5.png`, `UI/SageJiraiya_avatar.png`, `Ougis/SageJiraiya_CutIn.png` |
| **Temari** | **Tidak diubah di game.** Di atlas, S3 ≠ S5. Yang sama (3 = 5) hanya file lepas lama yang tidak dimuat; file itu sekarang disamakan dengan atlas | `Resources/UI/Temari_skill1..5.png` |

- Scan kemiripan ikon seluruh roster (67 hero berbasis file): hanya **Mei** dan **Ay** yang berupa placeholder wajah + angka. Keduanya sudah diperbaiki. `narsen check`: warning `ui-skill-icon` = 0.
- Pratinjau: `raw_assets/branding/refs/phase5/`. Raw ChatGPT: `raw_assets/branding/skill_icons/` (`mei_fx_raw.png`, `minato_fx_raw.png`).
- Masih kosong (unit tidak terjangkau di roster): avatar/CutIn SageNaruto, RikudoNaruto, RockLee.

**Cek di HP**
1. Mei, Ay, Minato → battle: HUD menampilkan ikon baru (efek, tanpa wajah). Layar DETAIL juga menampilkan ikon yang sama.
2. Danzo → skill05 (transform): ikon HUD berganti ke ikon resmi DanzoAwakened, avatar HUD menampilkan wajah Danzo awakened (mata Sharingan), CutIn ougi menampilkan bust baru.
3. Jiraiya → transform: ikon SageJiraiya.
4. Temari: ikon sama seperti sebelumnya (tidak berubah).

### G. DETAIL / UNDO di character select

**Implementasi:** `lua/ui/SelectLayer.lua`. DETAIL di `(width - u(38), u(152))`, UNDO di `(width - u(38), u(122))`. Keduanya bertumpuk di pojok kanan, di atas START (`u(34)`). Sebelumnya DETAIL di pojok kanan atas dan UNDO di `u(78)` (lihat `user_detail_undo_before.jpg`).

**Cek di HP:** DETAIL dan UNDO berdekatan di kanan-bawah (menutupi siluet COM itu boleh). START terlihat utuh dan bisa ditekan. Kedua tombol berfungsi: DETAIL membuka layar detail, UNDO membatalkan pilihan.

### H. Header RANK / FORM di layar DETAIL

**Implementasi:** `lua/ui/SkillLayer.lua`.
- `headerY = cardTop - 17.5` (sebelumnya -14).
- Badge rank `setScale(19 / h)` (sebelumnya 15): tinggi huruf ±14 unit vs ±11 sebelumnya; anchor di titik tengah visual huruf.
- Tombol FORM di `cardTop - 17.5`.
- Dasar angka: di `user_rank_form_before.jpg`, band header berada di antara bingkai emas bawah (y=58) dan garis pemisah (y=150), tengahnya y≈104. Teks lama ada di tengah y≈91, yaitu 13 px ≈ 3,5 unit terlalu tinggi (skala 3,73 px/unit).

**Cek di HP:**
- Huruf rank (C, B, …) lebih besar dan sejajar dengan tulisan "RANK".
- RANK, huruf rank, dan FORM berada di tengah vertikal band header, antara bingkai emas atas dan garis pemisah. Bandingkan dengan `user_rank_form_before.jpg`.
- Naruto: FORM 1 → 2 → 3 → 1, ukuran tombol konsisten.

## 3. Gambar referensi

| File | Isi |
| :--- | :--- |
| `nswos_ingame_layout.jpg` | Referensi NSWOS in-game: posisi tombol, HP bar, minion ninja, gold |
| `user_skill_buttons_before.jpg` | Kondisi sebelum (dari user): tombol skill bertumpuk |
| `user_profile_before.jpg` | Panel profil + slot gear sebelum |
| `user_rank_form_before.jpg` | Header RANK/FORM sebelum |
| `user_detail_undo_before.jpg` | DETAIL dan UNDO berjauhan sebelum |
| `generated_icons_preview.png` | Baris 1 Minato, 2 DanzoAwakened, 3 Temari (S3 baru), 4 ikon resmi pembanding |

## 4. Prosedur tes (urut)

```bash
cd /Users/zero/Projects/NARSEN/wt-nswos/projects/NarutoSenki
./tools/narsen check --all            # 0 error
python3 -m unittest discover -s tools/tests
for f in lua/ui/SelectLayer.lua lua/ui/SkillLayer.lua; do luac -p $f; done
./tools/narsen build --debug
adb devices                           # HP POCO X7 Pro via wireless debugging; IP/port & kode pairing minta ke user
./tools/narsen install --debug -s <serial>
adb -s <serial> logcat -c
# ... jalankan skenario §2 A–H, screenshot: adb -s <serial> exec-out screencap -p > shot.png
adb -s <serial> logcat -d | grep -E "NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV|Get data from file\(Unit/Flog|UI/NSWOS/hpbar"
```

- **PIN layar HP:** minta ke user. **Jangan** menulis PIN ke file atau memori.
- Kalau memakai emulator, matikan setelah selesai: `adb -s <emulator-id> emu kill`.
- Untuk swipe dengan screenshot di tengah gerakan, pakai `adb shell input motionevent DOWN/MOVE/UP`.
- Navigasi:
  - Touch to Start → Free Battle (tap teks) → mode card (tap **dua kali cepat**) → character select.
  - Training ada di halaman mode kedua (panah kanan).

## 5. Format laporan

Per item A–H: **PASS / FAIL / NOT TESTED**, disertai screenshot (path), ringkasan logcat, dan untuk FAIL: penyebab dan file:line. Jangan menyatakan selesai tanpa bukti (AGENTS.md §9 Definition of Done).

## 6. Risiko yang perlu diperhatikan

1. **Layout custom lama di HP** menimpa default (lihat A.1). Kalau user tidak pernah menyimpan layout, default langsung berlaku.
2. **Frame cache global:**
   - Ikon Minato/Temari override hanya berlaku setelah `registerCustomHeroUISprites()` (startup, `LoadLayer`, `HudLayer`).
   - Kalau DETAIL menampilkan ikon lama setelah keluar dari battle, berarti `UI.plist` dimuat ulang dan menang. Perbaikannya: panggil ulang registrasi di Lua sebelum `SkillLayer`.
3. **HP bar:**
   - `registerNswosFrames()` mendeteksi frame NSWOS lewat lebar `hp_bottom1.png` > 200.
   - Kalau `hpBar.plist` dimuat ulang setelah frame cache dibersihkan, registrasi dijalankan lagi otomatis di `HPBar::init`.
   - Unit yang dibuat di antara kedua kejadian itu bisa sempat memakai frame lama. Gejalanya: bar BlackSoul tampil kecil (skala 0.2).
4. **Minion:** NSWOS `Walk` tanpa `setDelay` (lebih cepat dari versi kodok). Cek visual, jangan ubah stat.
