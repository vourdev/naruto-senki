# Naruto Senki: Blacksoul - Implementasi Maps & Karakter Sprites (NSVK & NSV2)

Dokumen ini mencatat seluruh implementasi teknis integrasi sistem peta, perbaikan dekripsi aset grafis, dan ekspansi karakter dari **Naruto Senki VK (NSVK)** serta **Naruto Senki V2 (NSV2)** ke dalam **NarutoSenki-Blacksoul**.

---

## 1. Mekanisme Maps (Random Map Pool)

Sesuai preferensi gameplay asli Naruto Senki, **mekanisme pemilihan peta manual (`Map Selector UI`) telah dihapus** dari layar pemilihan karakter (`SelectLayer.lua`), sehingga bilah atas tetap bersih dan orisinal.

Meskipun selektor manual dihilangkan, **seluruh peta baru tetap masuk ke dalam pool acak (random pick)**:
- **Pool Peta**: Mendukung rotasi acak hingga **23 Maps** (Map 1 s/d Map 23).
- **Mekanisme Engine C++**: Pada `GameLayer::initTileMap()`, saat `handler->mapId == 0`, mesin game secara otomatis menjalankan:
  ```cpp
  int randomMap = (rand() % mapCount) + 1; // mapCount = 23
  ```
  Ini memastikan setiap pertandingan baru memilih arena bertarung yang bervariasi tanpa intervensi manual.
- **Pencegahan Crash Multi-Map**:
  - **Tower Sprite Sheet Clamping**: `int towerId = ((mapId - 1) % 5) + 1` mencegah crash `addSprites` pada tower ketika `mapId > 5`.
  - **BGLayer Fallback**: Jika background custom suatu map tidak ditemukan, engine secara otomatis jatuh ke `map_bg1.png` tanpa force close.

---

## 2. Resolusi Root Cause & Rekonstruksi Asset Atlases (NSVK)

Sebelumnya, sprite karakter dari NSVK dan NSV2 tidak muncul di menu pemilihan karena tekstur atlas mengalami kerusakan saat ekstraksi. Investigasi reverse-engineering mengungkap akar masalah:

### Akar Masalah (Root Cause):
1. Format file terenkripsi NSVK (`.kzc`) menggunakan manifest `KZSP1` (Kurozamenshi Split Pack).
2. File berukuran besar (multi-chunk) seperti `Select.png` (11 chunks), `Record.png` (17 chunks), `UI.png` (7 chunks), dan `Ougis2.png` (10 chunks) hanya menyematkan header 4-byte (`ZHKP`/`ZHKI`) pada **Chunk 0**.
3. Chunk 1 hingga Chunk N disimpan tanpa header 4-byte dan didekripsi menggunakan **continuous XOR keystream**:
   $$\text{keystream\_offset} = (\text{global\_byte\_offset} + k) \pmod{16}$$
4. Skrip ekstraksi terdahulu memperlakukan Chunk 1..N sebagai plaintext mentah karena ketiadaan header `ZHKP`, sehingga menyisipkan byte terenkripsi ke dalam aliran PNG IDAT. Hal ini menyebabkan `CCImage::_initWithPngData()` gagal dan `CCSpriteFrameCache: Couldn't load texture` muncul pada logcat.

### Solusi & Hasil:
- Skrip dekripsi diperbaiki dengan continuous XOR stream across chunk boundaries.
- **268 file PNG NSVK berhasil didekripsi dengan 100% integritas kriptografi** (validasi CRC32 pada setiap chunk IDAT hingga `IEND`).
- Tekstur atlas utama diperbarui:
  - `Select.png` (3.7 MB, 1390×2535 px, 915 IDAT chunks) & `Select.plist` (478 frames).
  - `UI.png` (2.3 MB, 1684×885 px, 582 IDAT chunks) & `UI.plist` (890 frames).
  - `Record.png` (5.9 MB, 2092×2980 px).
  - `Ougis2.png` (4.0 MB, 2435×1419 px).
  - `Report.png` (486 KB, 698×508 px).

---

## 3. Roster Karakter Lengkap (4 Halaman / 66 Karakter)

Roster karakter kini diekspansi menjadi **4 halaman** dengan total **66 slot karakter** yang dapat diakses melalui navigasi tombol `1`, `2`, `3`, dan `4` di bawah grid seleksi:

### Halaman 1: Konoha Shinobi (21 Karakter)
1. Naruto
2. Sakura
3. Sai
4. Kakashi
5. Guy
6. Asuma
7. Yamato
8. Shikamaru
9. Ino
10. Choji
11. Kiba
12. Hinata
13. Shino
14. Neji
15. Tenten
16. Lee
17. Hiruzen (Hokage 3)
18. Tobirama (Hokage 2)
19. Minato (Hokage 4)
20. Jiraiya
21. Tsunade (Hokage 5)

### Halaman 2: Sand, Sound, Sannin & Akatsuki (21 Karakter)
1. Gaara
2. Kankuro
3. Temari
4. Chiyo
5. Orochimaru
6. Fuu
7. Kimimaro
8. Sasuke
9. Karin
10. Suigetsu
11. Jugo
12. Itachi
13. Kisame
14. Deidara
15. Sasori
16. Hidan
17. Kakuzu
18. Konan
19. Pain
20. Tobi
21. Nagato

### Halaman 3: Awakenings, Forms & War Heroes (21 Karakter - NSVK & NSV2)
1. NarutoSage (Sennin Mode)
2. NarutoRikudo (Six Paths Sage Mode)
3. NarutoHarem (Oiroke no Jutsu)
4. SasukeImmortal (Eternal Mangekyo)
5. MinatoHokage (Edo Hokage Minato)
6. JiraiyaSage (Sennin Jiraiya)
7. HinataWar (Great Ninja War Hinata)
8. Choji2 (Butterfly Choji - Konversi NSV2)
9. Jugo2 (Curse Mark Jugo)
10. Kimimaro2 (Curse Mark 2 Kimimaro)
11. Tayuya (Sound Four)
12. Jirobo (Sound Four)
13. Shizune (Konoha Medic)
14. Rin (Nohara Rin - Konversi NSV2)
15. DevaPath (Tendo Pain - Konversi NSV2)
16. AnimalPath (Chikushodo Pain)
17. AsuraPath (Shurado Pain)
18. NarakaPath (Jigokudo Pain)
19. MadaraMusou (Rikudo Madara - Konversi NSV2)
20. Zetsu (White/Black Zetsu)
21. Zetsu1 (White Zetsu Clone)

### Halaman 4: Training Dummies & Spesial
1. Dummy (Training Dummy)
2. Dummy1 (Training Dummy 1)
3. Dummy2 (Training Dummy 2)
4. Dan slot ekspansi masa depan.

---

## 4. Konversi Karakter Eksklusif NSV2

Karakter eksklusif dari file format custom NSV2 (`.nsi`, `.nst`, `.ns`) berhasil dikonversi ke format standar Cocos2d-x 2.2.6:
- **Dekoder Gambar**: `.nsi` (QOI dengan magic `nsif`) didecode menjadi 32-bit RGBA `.png`.
- **Dekoder Sprite Sheet**: `.nst` (FlatBuffers 24-byte record per frame dengan 32-bit FNV1a hash) direkonstruksi menjadi Apple/Cocos2d-x `.plist`.
- **Dekoder Logic & Animasi**: File TOML `.ns` didekompresi dari GZIP dan di-remap menjadi format XML standar engine (`Unit/Ninja/{Hero}/{Hero}.xml`).
- Karakter yang telah aktif di engine:
  - `DevaPath` (Tendo Pain - 34 frame sprite sheet & XML)
  - `Rin` (Nohara Rin - 72 frame sprite sheet & XML)
  - `MadaraMusou` (Madara Rikudou - 19 frame sprite sheet & XML)
  - `Choji2` (Butterfly Choji - 92 frame sprite sheet & XML)

---

## 5. C++ Engine & Routing

1. **`Classes/Data/UnitDefines.h`**:
   - `kHeroList` diperluas dengan 22 identifier hero baru untuk memastikan random pick tim bot AI mengenali karakter baru.
2. **`Classes/Core/Provider.hpp`**:
   - Menambahkan routing factory hero baru (`Yamato`, `Sasori`, `Temari`, `Fuu`, `Tayuya`, `Jirobo`, `Shizune`, `Rin`, `MadaraMusou`, `Choji2`, `DevaPath`, `Nagato`, `Zetsu`, dll.).
   - Fallback routing cerdas: karakter varian yang berbagi basis unit (misal `Nagato` dan `DevaPath`) memanggil class `Pain()`, sedangkan `Choji2` memanggil class `Choji()`.
3. **`Classes/LoadLayer.cpp`**:
   - Menambahkan pembersihan sprite sheet jutsu (`unloadCharIMG`) saat match berakhir untuk mencegah memory leak antar pertandingan.

---

## 6. Verifikasi Live pada Emulator Android

Pengujian dilakukan secara langsung pada emulator Android (`Pixel_Spoof`):
1. **Title Screen**: Rendering logo, tombol `PUSH START`, dan musik latar berjalan normal.
2. **Game Mode Screen**: 9 game mode dari NSV2 (1v1, 3v3, 4v4, Story, Boss, Clone, Training, Tower Survival, Random Death Match) tampil sempurna.
3. **Select Layer (Halaman 1–4)**:
   - Bilah atas bersih tanpa Map Selector UI.
   - Grid karakter menampilkan kartu portrait beresolusi tinggi di setiap halaman.
   - Tombol pagination `1`, `2`, `3`, `4` berfungsi responsif berpindah halaman.
4. **Pertandingan (In-Game Battle)**:
   - Karakter berhasil memasuki arena pertarungan dengan Map acak.
   - Sprite ninja, idle/walk/run animations, joystick, attack button, skills, ougi, dan mini-map berjalan lancar pada 60 FPS tanpa error maupun crash.
