# Design Spec: Kenshin/NSWOS Rebrand, Redesign UI Online & Tooltip, Perbaikan Hero, Spectator & Live Scoreboard

**Tanggal:** 2026-12-06  
**Pendekatan Terpilih:** Pendekatan A (1 Rangkaian 3 Fase Terurut)

---

## 1. Tujuan, Ruang Lingkup & Batasan

### Tujuan
1. Mengganti seluruh penamaan internal & Android dari **BlackSoul** menjadi **Kenshin**, serta mengatur nama aplikasi Android menjadi **NSWOS**.
2. Memperbaiki proporsi UI Pause (terutama mode Training), ukuran & posisi tengah judul map pada Stage Select, desain Tooltip Buff, dan meredesain total layar Online Battle agar bebas dari dominasi frame border emas bertumpuk.
3. Memperbaiki aset, animasi, hitbox, dan audio hero: **Pakura**, **Zetsu**, **Itachi (Edo Tensei Ougi CutIn)**, dan **ShindenSasuke (voice intro)**.
4. Menambahkan dua fitur gameplay UX dalam match: **Spectator Kamera Rekan Tim saat mati** dan **Live Scoreboard Modal saat papan skor tengah-atas di-tap**.

### Non-Goals & Batasan Keras
* **Splash intro `title/studio`** tetap menggunakan gambar lama (`Resources/UI/NSWOS/title/studio.png` dari `blacksoul.jpeg`) — tidak diganti.
* **Folder luar workspace** (`NarutoSenki-Blacksoul/`) tetap dipertahankan agar path skrip & workspace tidak putus.
* **App icon Android (`mipmap-*`)** tidak diubah.
* **Dilarang menghidupkan kembali UI Legacy** (`Select/`, `Record/`, `Result/`, `Report/`, `Ougis/`, `UI.plist`). Semua UI baru/redesign wajib memakai komponen NSWOS.
* **Aturan Aset 2D (AGENTS.md §3.4):** Pencarian render baru **Pakura** dan **Itachi Edo Tensei** wajib menggunakan `search_web` terlebih dahulu (DeviantArt / official 2D game renders); hanya meminta izin user sebelum generate ChatGPT apabila benar-benar tidak tersedia di web.
* **Tidak menyentuh hero lain** di luar `Pakura`, `Zetsu`, `Itachi`, dan `ShindenSasuke`.

---

## 2. Pendekatan yang Dipertimbangkan

| Pendekatan | Ringkasan | Trade-off | Keputusan |
| :--- | :--- | :--- | :--- |
| **A. 1 Rangkaian 3 Fase Terurut** | Kerjakan berurutan Fase 1 (Rebrand & UI) -> Fase 2 (Hero & CutIn) -> Fase 3 (Spectator & Scoreboard), 1x full check & release APK di akhir | Dependensi JNI/package & UI beres lebih dulu sebelum fitur baru; hemat 3x build Gradle release | **Dipilih** |
| **B. 3 Branch / 3 Rilis Terpisah** | Pisahkan tiap kelompok jadi branch, merge, dan APK release sendiri | Bisa uji perangkat per kelompok lebih dini, namun butuh 3x siklus build release (~3x lebih lama) | Ditolak |
| **C. Fitur/UI Dulu, Rename Android Terakhir** | Tunda perubahan `applicationId` & package Java sampai akhir | Menghindari uninstall APK debug berulang, namun menyentuh file Android/JNI dua kali & tetap memicu rebuild penuh | Ditolak |

---

## 3. Arsitektur Perubahan (3 Fase Berurutan)

### Fase 1 — Rebrand Kenshin/NSWOS & Perbaikan/Redesign UI

1. **Rename `blacksoul` → `kenshin` & App Name `NSWOS` (#5)**
   * `projects/NarutoSenki/proj.android-studio/app/build.gradle`: `applicationId "com.kenshin.narutosenki"`.
   * `projects/NarutoSenki/proj.android-studio/app/AndroidManifest.xml`: `package="com.kenshin.narutosenki"`.
   * Pindahkan Java source `app/src/com/blacksoul/narutosenki/NarutoSenki.java` → `app/src/com/kenshin/narutosenki/NarutoSenki.java` (`package com.kenshin.narutosenki;`) dan hapus folder `com/blacksoul/` lama.
   * `Classes/Online/OnlineService.cpp`: perbarui JNI class path `com/blacksoul/narutosenki/NarutoSenki` → `com/kenshin/narutosenki/NarutoSenki` (`setMulticastLock`, `getWifiGateway`). Cek & perbarui seluruh referensi `com/blacksoul` atau `com.blacksoul` di C++/Lua/tooling/README.
   * `proj.android-studio/app/res/values/strings.xml` & `values-en/strings.xml`: ubah `app_name` dari `火影战记` menjadi `NSWOS`.
   * Ganti seluruh penyebutan `"BlackSoul"` / `"Blacksoul"` menjadi `"Kenshin"` pada komentar, string non-path, dan `README.md` (biarkan path folder repo `NarutoSenki-Blacksoul` tetap, dan biarkan `title/studio` tetap memakai splash lama).

2. **Proporsi Dialog Pause Mode Training & Normal (#1)**
   * Di `Classes/PauseLayer.cpp`, hapus baris `"Options"` dari dialog Pause (karena toggle `Music` & `Voice` sudah langsung ada di dialog Pause, dan `COM AI : ON/OFF` mode Training tetap di tombol HUD kanan atas dengan `hasAiRow = false`).
   * Dengan hilangnya `"Options"`, dialog Pause menjadi 5 baris offline (`Resume`, `Return to Character Selection`, `Return to Main Menu`, `Custom HUD`, `Music : ON/OFF | Voice : ON/OFF`) dan 4 baris online. Sesuaikan `panelW`, `panelH`, `itemScale`, serta jarak vertikal `pitch` agar ringkas dan proporsional persis seperti referensi NSWOS (`image 1`).

3. **Maps Selection Title Size & Centering (#3)**
   * Di `lua/ui/NswosStageSelect.lua`, `selectedLabel` saat ini memakai font `Fonts/nswos_reggae.fnt` namun skalanya dihitung memakai `nswos.textScale('Fonts/nswos_serif.fnt', 9.5)` (ketidakcocokan `lineHeight` 50 vs 72 membuat ukuran tampil lebih besar dan tidak presisi).
   * Perbaiki perhitungan skala memakai `nswos.textScale('Fonts/nswos_reggae.fnt', ...)` dengan ukuran sedikit lebih kecil (sekitar `8.0–8.5` unit desain), tambahkan clamp terhadap lebar bersih dalam `nameBar` agar judul panjang tetap muat, dan atur anchor `(0.5, 0.5)` serta offset vertikal sehingga tepat di tengah bingkai `map/name_bg`.

4. **Redesign Buff Tooltip (`HudLayer`, #7)**
   * Hapus `CCDrawNode` kotak hitam ber-border emas di `HudLayer::onBuffSlotTapped` (`Classes/HudLayer.cpp`).
   * Ganti dengan container panel gelap slate/metalik asli NSWOS (`nswos::panelSized(cardW, cardH)` dari `options/panel`) dengan sedikit opacity bersih (`~235`), panah/indikator kecil bersih warna putih-perak atau aksen cyan/hangat lembut tanpa border emas mencolok, judul buff + badge durasi (`{n}s` / `ACTIVE`) di baris atas dan deskripsi efek di baris bawah.

5. **Redesign Online Battle Entry & Sub-Screens (#8)**
   * **Entry `OnlineMenu.lua`:** Samakan komposisinya dengan `GameModeLayer.cpp`: latar `mode/bg` + fog NSWOS, hanya menampilkan tombol `menu/back_btn` kiri atas dan kartu ilustrasi besar `online/card_wifi` & `online/card_classic` terpusat simetris di tengah layar, tanpa plakat header `ONLINE BATTLE`, tanpa `record/tip_bg` di bawah kartu, dan tanpa footer tip bar. Saat `card_classic` ("Coming Soon") ditekan, tampilkan pesan toast mengambang singkat bergaya `options/panel` yang otomatis memudar.
   * **Sub-screen Online (`OnlineUi.lua`, `OnlineWifiLayer.lua`, `RoomLayer.lua`, `JoinLayer.lua`, `OnlineSelectLayer.lua`):**
     * Hapus tumpukan panel ber-border emas (`record/stat_bg`, `record/card_bg`, `record/info_box`, `record/tip_bg`, dan bezel emas `CCLayerColor(nswos.COLORS.rim)`).
     * Terapkan desain NSWOS modern campuran:
       1. Header bersih (`mode/bg` + overlay gelap lembut + judul polos & garis pemisah horizontal `select/line`, tanpa plakat emas).
       2. Panel utama terstruktur memakai `options/panel` / `training/panel_bg` (bingkai gelap metalik NSWOS dengan aksen sudut perak halus), dengan isi baris-baris di dalamnya tampil minimalis gelap transparan + pemisah `select/line` tipis — bukan kotak per item.
       3. Kartu pilihan (`Create Room` / `Join Room`), input `YOUR NINJA NAME` & `ROOM CODE`, preview Stage (`RoomLayer`), dan slot lineup (`OnlineSelectLayer`) dirapikan grid & spacing-nya memakai permukaan gelap matte tanpa border emas, teks utama `kColorText` (putih hangat) + aksen warna tim/slot secukupnya, serta tombol `buttons/primary` / `secondary` / `tertiary` dengan hierarki CTA yang jelas.

---

### Fase 2 — Perbaikan Hero (`Pakura`, `Zetsu`, `Itachi`, `ShindenSasuke`)

1. **Pakura (#2)**
   * Audit `/Users/zero/Downloads/Pakura/Element/` & sheet `Resources/Unit/Ninja/Pakura/` beserta `Pakura.xml` / `Pakura.hpp`.
   * Naikkan `attackRangeY` di `Idle` `Pakura.xml` (`70` → `>= 96`) agar HP bar berada jelas di atas kepala frame `Idle` (`89px`).
   * Normalkan padding/offset seluruh frame `Pakura_Walk_01..06` (termasuk `Walk_05..06` yang saat ini `56px/55px` vs `72px`) sehingga tinggi & pijakan kaki konsisten tanpa lompat vertikal saat berjalan.
   * Selaraskan animasi seluruh skill (`skill01..05` & stance `skill10..12`) dan entity `Mon`/`Projectile`-nya agar tiap jurus memutar frame yang sesuai.
   * Cari render 2D anime transparan baru untuk `Pakura` lewat `search_web` -> regenerate `hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, dan `OugisNSWOS/Pakura_CutIn.png` selaras SoT Naruto (`./narsen check Pakura --strict`).

2. **Itachi Edo Tensei Ougi CutIn (#4)**
   * Cari render 2D anime transparan **Itachi Edo Tensei** lewat `search_web` -> bangun ulang `OugisNSWOS/Itachi_CutIn.png` melalui `tools/nswos_user_cutin.py` dengan skala & posisi wajah/tubuh memenuhi kanvas `467x360` setara standar Naruto SoT (tidak kecil maupun melorot ke bawah).

3. **Zetsu (#6)**
   * Pertahankan fungsi slot saat ini (**S1** Clone Tendang, **S2** Summon 3 Spora `Zetsu1/2/3`, **S3** Masuk Tanah `cBuff 17` Mayu/Kagerou bergerak di dalam tanah dan keluar menyerang seperti skill `Suigetsu`, **S4** Flytrap/WhiteZetsu Ambush, **S5** Ougi `Narikitari`).
   * Audit `Zetsu.plist`, `Zetsu_Skill.plist`, `Zetsu.xml`, serta `Classes/Core/Shinobi/Zetsu.hpp` (bandingkan mekanik keluar-masuk mode tanah dengan `Suigetsu.hpp`):
     * Perbaiki urutan `nAttack` (hapus `Zetsu_NAttack_05` nyasar di frame pertama).
     * Bersihkan frame nyasar `Zetsu_Skill01_02` pada `skill02` (Summon spora `Zetsu_Skill03_01..04`) dan perulangan `11x` frame diam `Zetsu_Skill01_02` pada `skill05` (`Narikitari` Ougi), ganti dengan animasi keluar/pose Ougi yang tepat.
     * Periksa konsistensi `skill03` -> `skill10/11/12` (gerak dalam tanah + serangan keluar dari tanah seperti Suigetsu) dan rapikan offset plist agar tiap skill berjalan mulus, seimbang (`balance.py`), dan lulus `./narsen check Zetsu --strict`.

4. **ShindenSasuke Voice Intro (#11)**
   * Tambahkan `ShindenSasuke = 'Sasuke'` ke `INTRO_FOLDER_ALIAS` di `lua/ui/SelectButton.lua` (dan pastikan `OnlineSelectLayer.lua` bila memutar suara intro juga mengacu aturan yang sama).
   * Hapus `Resources/Audio/Intro/ShindenSasuke.ogg` dan folder `Resources/Audio/Intro/ShindenSasuke/` agar yang diputar murni suara intro Sasuke asli (`Audio/Intro/Sasuke/`). *(Audio jurus & battle `Audio/ShindenSasuke/` tetap dipertahankan sesuai permintaan batch sebelumnya.)*

---

### Fase 3 — Fitur In-Battle Baru & Rilis Final

1. **Spectator Kamera Teman Setim Saat Mati (#9)**
   * **State di `GameLayer` & `BattleRuntimeSystem`:** Tambah `_spectateChar` (`Hero *`, direset saat match selesai/respawn).
   * **Trigger Spectator:** Aktif HANYA saat `currentPlayer` mati (`getState() == State::DEAD || rebornLabelTime > 0`) dan bukan mode Training di mana kamera X terkunci ke tengah arena — **dilarang** memicu dari `!_isVisable` karena flag tersebut dipakai untuk efek stealth (`Gear00` / `stBuff`).
   * Saat mati, jika masih ada rekan setim hidup (selain pemain & non-dead):
     * Pilih otomatis rekan setim hidup pertama (`_spectateChar`), arahkan kamera `updateViewPoint` ke posisi `_spectateChar` + `_cameraPanOffset` (override `ougisChar` tetap berlaku selama cut-in Ougi), dan tampilkan pill NSWOS ringkas (`options/panel` tipis) di bagian bawah-tengah: `"Spectating: <Nama Hero> | Tap to Switch"` untuk menggilir target dengan klik/tap (`UiSfx::Click`).
     * Jika tidak ada rekan setim hidup (mode `1v1` atau semua rekan mati bersamaan), kamera tetap di posisi kematian pemain dengan manual drag-pan tetap berfungsi, dan pill `"Spectating: ..."` disembunyikan.
     * Begitu `currentPlayer` respawn (`reborn`), `_spectateChar` dikosongkan dan badge disembunyikan sehingga kamera langsung kembali ke pemain.

2. **Modal Live Scoreboard dari Tap Papan Skor (#10)**
   * Di `HudLayer.cpp`, ubah area papan skor tengah-atas (`killBg`, `KonoLabel`, `_vsLabel`, `AkaLabel`) menjadi tombol interaktif (touch area yang cukup nyaman disentuh tanpa mengganggu area tombol Pause/Minimap/Gear).
   * Saat ditekan, buka layer/dialog modal non-pause di `HudLayer` (zOrder di bawah dialog Pause, dimmer gelap tipis + panel `options/panel` berukuran lapang, tap area luar / tombol Close untuk menutup).
   * Isi modal menampilkan 2 sisi berdampingan (**Konoha** kiri vs **Akatsuki** kanan, menyamai struktur `GameOver.cpp`), untuk setiap Hero dalam `_CharacterArray` (`c->isHero()`, bukan guardian/summon):
     * Ikon kecil (`UI/NSWOS/result/small/{Hero}.png` atau fallback `hero/sel`), Nama/tag `(YOU)` pada pemain, jumlah **Kill** (`result/kill_icon`), **Frog/Creep Kill** (`result/frog_icon` — mengambil data kill non-hero/flog yang tercatat pada hero/match; bila field per-hero belum terpisah dari total kill, catat atau bedakan secara jelas di builder dari `Hero::getFlogKillNum()` / field serupa di `CharacterBase`), **Death** (`result/dead_icon`), serta deretan ikon **Item/Gear** aktif (`gear_00..14`).
   * Selama modal terbuka, jadwalkan pembaruan nilai tiap ~0.5 detik agar angka K/D/Frog/Gear tetap hidup tanpa memberatkan frame rate, dan tidak mem-pause simulasi offline maupun paket Online.

---

## 4. Verifikasi Akhir & Deliverables
* `luac -p` seluruh `.lua` yang dimodifikasi.
* `python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/build_nswos_ui.py` & `./narsen sync`.
* `./narsen check <Hero> --strict` untuk `Pakura`, `Zetsu`, `Itachi`, `ShindenSasuke`, diikuti `./narsen check --all` (`0 error(s), 0 warning(s)`).
* `python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py` & `python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -v`.
* Verifikasi visual `Pakura` (idle/walk/skill), `Itachi_CutIn`, `Zetsu`, dan screenshot UI lewat tools/lint/preview.
* Commit ke branch fitur, push, merge ke `main`, push `main`, jalankan `./narsen build --release`, dan laporkan path/ukuran/SHA-256 `narutosenki-release.apk`.

---

## 5. Poin Diserahkan ke Implementer / Builder
* Detail eksak koordinat X/Y tombol & ukuran font pixel per widget pada sub-screen Online (`OnlineWifiLayer`, `RoomLayer`, `JoinLayer`, `OnlineSelectLayer`) serta modal Live Scoreboard agar pas di rasio 16:9 maupun layar lebar.
* Mengecek nama getter exact untuk jumlah kill frog per hero (`_flogNum` / `getKills()` vs `CharacterBase` fields) saat mengimplementasikan Live Scoreboard & `GameOver.cpp`.
* Mengecek daftar seluruh kemunculan kata `blacksoul` / `BlackSoul` yang perlu dipertahankan pada URL/remote/path folder induk vs identifier aplikasi/komentar.
