# Kenshin/NSWOS Rebrand, Redesign UI Online & Tooltip, Perbaikan Hero, Spectator & Live Scoreboard — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mengimplementasikan ke-11 item desain: rename `BlackSoul` → `Kenshin` (`app_name = NSWOS`, `title/studio` tetap), merampingkan `PauseLayer`, menengahkan judul `NswosStageSelect`, redesign `HudLayer` buff tooltip & seluruh layar Online (`OnlineMenu` disamakan dgn `GameModeLayer`), memperbaiki `Pakura`/`Zetsu`/`Itachi` Edo CutIn/`ShindenSasuke` intro voice, serta menambah Spectator kamera rekan tim & Live Scoreboard non-pause.

**Architecture:** Dikerjakan dalam 1 branch fitur secara 3 fase berurutan sesuai Pendekatan A: Fase 1 (Rebrand Android/JNI/kode & Redesign UI NSWOS), Fase 2 (Audit/perbaikan hero & pencarian render 2D baru `Pakura` & `Itachi` Edo Tensei), Fase 3 (Fitur gameplay `Spectator` & `Live Scoreboard` in-match, lalu full validation + merge `main` + build release APK).

**Tech Stack:** Cocos2d-x C++ (NDK/Gradle), Lua (Quick-Cocos2d-x), Python (`PIL`/`import_lib`/`narsen_lint`/`build_nswos_ui`), `search_web`.

**Spec:** `NarutoSenki-Blacksoul/docs/superpowers/specs/2026-12-06-kenshin-ui-hero-features-design.md`

## Global Constraints
- Splash `Resources/UI/NSWOS/title/studio.png` tetap memakai logo lama (tidak diubah).
- Folder luar repo `NarutoSenki-Blacksoul/` tidak di-rename; app launcher icon `proj.android-studio/app/res/mipmap-*` tidak diubah.
- Dilarang menambah/menghidupkan kembali UI Legacy (`Select/`, `Record/`, `Result/`, `Report/`, `Ougis/`, `UI.plist`).
- Pencarian render baru `Pakura` & `Itachi Edo Tensei` wajib lewat `search_web` (DeviantArt / official 2D); konfirmasi user wajib sebelum generate ChatGPT jika aset tidak ada di situs art.
- Tidak mengubah hero lain di luar `Pakura`, `Zetsu`, `Itachi`, dan `ShindenSasuke`.
- Setiap selesai edit `.lua`, jalankan `luac -p`; setiap ubah `Resources/`/`lua/`, jalankan `./narsen sync`; wajib `0 errors` pada `./narsen check --all` & `--strict`.

## Review Focus
- Spectator (`#9`) saat hero memakai stealth (`_isVisable == false` namun hidup) tidak boleh membajak kamera; trigger hanya `State::DEAD || rebornLabelTime > 0`, dan di `1v1`/semua rekan mati kamera bertahan di titik kematian dengan pill tersembunyi.
- Live Scoreboard (`#10`) saat dibuka di tengah match Offline/Online tidak boleh mem-pause battle atau meninggalkan timer menggantung saat scene keluar/game over.
- Rename Android/JNI `com.kenshin.narutosenki` (`#5`) wajib sinkron 1:1 antara `build.gradle`, `AndroidManifest.xml`, Java package path, `OnlineService.cpp`, `narsen.py`, dan `quick_training.sh` agar tidak terjadi `ClassNotFoundException`.
- Penghapusan baris `"Options"` di `PauseLayer` (`#1`) tetap menjaga baris `Music : ON/OFF | Voice : ON/OFF` proporsional di dalam panel baik untuk 5 baris (offline/Training) maupun 4 baris (online).
- Perbaikan `Zetsu` (`#6`) & `Pakura` (`#2`) tidak boleh memecah hitbox/damage curve (`balance.py`) atau memicu sky-floating entity / pivot jump pada animasi `Walk` & skill.

---

### Task 1: Rename `blacksoul` → `kenshin` & `app_name = NSWOS` (#5)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/build.gradle:16-22`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/AndroidManifest.xml:1-24`
- Move & Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/src/com/blacksoul/narutosenki/NarutoSenki.java` → `.../src/com/kenshin/narutosenki/NarutoSenki.java`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/res/values/strings.xml`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/res/values-en/strings.xml`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Online/OnlineService.cpp:35-65`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/narsen.py:190-200`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/quick_training.sh:20-30`
- Modify: `NarutoSenki-Blacksoul/README.md`, `Classes/**/*.h*`, `Classes/**/*.cpp`, `lua/**/*.lua`, `tools/**/*.py` (penyebutan teks/komentar `BlackSoul` → `Kenshin`, pertahankan URL/remote/path folder induk)

**Interfaces:**
- Produces: Java class `com/kenshin/narutosenki/NarutoSenki` (`setMulticastLock(Z)V`, `getWifiGateway()I`), Android package ID `com.kenshin.narutosenki`, launcher title `NSWOS`.

- [ ] **Step 1: Buat feature branch dari `main` dan inventarisasi semua referensi `blacksoul`/`BlackSoul`**

Run: `git -C NarutoSenki-Blacksoul checkout -b feat/kenshin-ui-hero-features main && grep -rni "blacksoul" NarutoSenki-Blacksoul/projects/NarutoSenki/Classes NarutoSenki-Blacksoul/projects/NarutoSenki/lua NarutoSenki-Blacksoul/projects/NarutoSenki/tools NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio NarutoSenki-Blacksoul/README.md`
Expected: Daftar lengkap file yang mengandung `blacksoul` / `BlackSoul`.

- [ ] **Step 2: Ubah Android `applicationId`, `AndroidManifest`, Java package directory, `strings.xml`, JNI `OnlineService.cpp`, `narsen.py`, dan `quick_training.sh`**
  - Pindahkan `NarutoSenki.java` ke `app/src/com/kenshin/narutosenki/NarutoSenki.java`, ubah `package com.kenshin.narutosenki;`, hapus direktori kosong `app/src/com/blacksoul/`.
  - Ubah `applicationId "com.kenshin.narutosenki"` di `build.gradle` dan `package="com.kenshin.narutosenki"` di `AndroidManifest.xml`.
  - Ubah `<string name="app_name">NSWOS</string>` di `res/values/strings.xml` dan `res/values-en/strings.xml`.
  - Perbarui JNI lookup di `OnlineService.cpp` menjadi `"com/kenshin/narutosenki/NarutoSenki"`, dan perbarui `pkg` di `narsen.py` & `quick_training.sh` ke `"com.kenshin.narutosenki"`.

- [ ] **Step 3: Ganti teks/komentar/README `"BlackSoul"` → `"Kenshin"` tanpa mengubah path folder `NarutoSenki-Blacksoul/` atau `title/studio.png`**
  - Update komentar & docstring di `Classes/`, `lua/`, `tools/`, `README.md`.

- [ ] **Step 4: Verifikasi zero leftover identifier `com.blacksoul` & `app_name`, lalu jalankan `luac -p`**

Run: `grep -rni "blacksoul" NarutoSenki-Blacksoul/projects/NarutoSenki/Classes NarutoSenki-Blacksoul/projects/NarutoSenki/lua NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/src NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/build.gradle NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/AndroidManifest.xml`
Expected: `0` match pada kode & manifest/Java/JNI.

- [ ] **Step 5: Commit Task 1**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "chore(brand): rename BlackSoul identifiers/package to Kenshin and app name to NSWOS"
```

---

### Task 2: UI Fixes — Pause Dialog Compact (`#1`), Map Title Scale/Center (`#3`), & Buff Tooltip NSWOS (`#7`)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/PauseLayer.h:35-65`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/PauseLayer.cpp:80-150`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/NswosStageSelect.lua:90-112`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/HudLayer.cpp:1343-1395`

- [ ] **Step 1: Rapikan `PauseLayer` (`#1`)**
  - Hapus tombol `"Options"` (serta dead options handler bila tidak dipanggil tempat lain) sehingga daftar menu Pause adalah 5 baris offline (`Resume`, `Return to Character Selection`, `Return to Main Menu`, `Custom HUD`, `Music : ON/OFF | Voice : ON/OFF`) dan 4 baris online.
  - Pertahankan `hasAiRow = false` (`COM AI` tetap di tombol HUD Training), padatkan skala item (`itemScale = nswos::textScale(kPauseFont, nswos::type::Body * 1.12f)`), `pitch = rowCount >= 5 ? 21.0f : 23.0f`, `panelW = hasSelectRow ? 268.0f : 234.0f`, `panelH = rowCount * pitch + 22.0f`, dan sesuaikan `kAudioColOffset = 52.0f` supaya pas seperti referensi gambar 1.

- [ ] **Step 2: Perbaiki ukuran & center judul map `NswosStageSelect.lua` (`#3`)**
  - Ubah `selectedLabel` agar memakai `nswos.textScale('Fonts/nswos_reggae.fnt', 8.2) * k` (bukan metrik `nswos_serif.fnt`), set `anchorPoint(0.5, 0.5)`, tambahkan fungsi helper lokal `updateSelectedLabel()` yang men-clamp `scaleX` / `scale` bila lebar teks melebihi lebar bersih `nameBar` (`340 * k`), dan pusatkan secara optikal tepat di tengah vertikal-horizontal `nameBar:getPositionY()`.

- [ ] **Step 3: Redesign Tooltip Active Buff `HudLayer::onBuffSlotTapped` (`#7`)**
  - Hapus `CCDrawNode` kotak hitam ber-border emas di `HudLayer.cpp:1357-1371`.
  - Ganti dengan container `nswos::panelSized(cardW, cardH)` (`options/panel`, opacity `238`) berukuran `212 x 46`, beri divider tipis `LayerColor(ccc4(185, 190, 200, 75), cardW - 18, 1)` di bawah header, tampilkan judul `tagStr` warna `nswos::kColorText` + waktu warna `nswos::kColorCyan` (menggantikan emas), dan deskripsi efek pakai `nswos::kFont` / `Fonts::Default` dengan alignment rapi.

- [ ] **Step 4: Validasi `luac -p` & cek build/syntax**

Run: `luac -p NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/NswosStageSelect.lua`
Expected: Exit code `0`.

- [ ] **Step 5: Commit Task 2**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "fix(ui): compact Pause dialog, center map title font, and redesign buff tooltip with NSWOS panel"
```

---

### Task 3: Redesign Online Battle Entry (`GameModeLayer` parity) & Non-Gold Sub-Screens (`#8`)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/OnlineUi.lua:1-227`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/OnlineMenu.lua:1-113`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/OnlineWifiLayer.lua:1-87`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/JoinLayer.lua:1-119`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/RoomLayer.lua:1-210`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/OnlineSelectLayer.lua:1-160`

**Interfaces:**
- Produces: `OnlineUi.chrome(layer, title, onBack, opts)` tanpa plakat emas (`record/stat_bg`), `OnlineUi.darkPanel(w, h)` (`options/panel` atau `training/panel_bg`), `OnlineUi.divider(w)` (`select/line` atau subtle `CCLayerColor`), serta `OnlineMenu` bergaya `GameModeLayer`.

- [ ] **Step 1: Redesign `OnlineUi.lua` helper komponen bebas border emas**
  - Tambah helper `OnlineUi.darkPanel(w, h)` (menggunakan `options/panel` / `training/panel_bg`) dan `OnlineUi.divider(w)` (menggunakan `select/line` tipis atau subtle slate divider).
  - Ubah `OnlineUi.chrome`: gunakan latar `mode/bg` (atau `select/bg` pada `OnlineSelectLayer`), fog NSWOS, header teks bersih warna `nswos.COLORS.text` dengan garis pemisah `select/line` di bawahnya — hapus `record/stat_bg` plaque & teks serba emas.
  - Ubah `OnlineUi.addEditBox` & `OnlineUi.makeCard`: hapus warna/pill emas berlebih (`badge` "COMING SOON" & `caption` memakai `buttons/tertiary` / warna krem bersih; input field pakai permukaan gelap matte tanpa rim emas menyolok — pakai `training/panel_bg` / `options/panel` atau dark `CCScale9Sprite` rapi).

- [ ] **Step 2: Ubah `OnlineMenu.lua` menyerupai Mode Select Offline (`GameModeLayer.cpp`)**
  - Gunakan latar `mode/bg` + fog + hanya `menu/back_btn` di pojok kiri atas + 2 kartu ilustrasi besar (`online/card_wifi` & `online/card_classic`) terpusat simetris di tengah layar (`cardH0 = 194`, `OnlineUi.addCardGlow` pada card aktif).
  - Hapus subtitle bar `record/tip_bg`, caption pill di bawah kartu, dan footer bar. Ketika `card_classic` ditekan, munculkan toast mengambang singkat bergaya `options/panel` di tengah-bawah yang memudar otomatis.

- [ ] **Step 3: Redesign layout sub-screen `OnlineWifiLayer`, `JoinLayer`, `RoomLayer`, & `OnlineSelectLayer`**
  - `OnlineWifiLayer.lua`: hilangkan `record/stat_bg` dan `record/tip_bg`; tempatkan input Nama Ninja dalam header panel `options/panel` ringkas di atas kartu `Create Room` & `Join Room` dengan spacing seimbang & subtitle teks bersih tanpa kotak-kotak mini.
  - `JoinLayer.lua`: ganti `record/info_box` & `record/tip_bg` dengan 1 panel fokus `options/panel` gelap proporsional (`w=340, h=196`), pemisah `select/line`, kotak input kode/IP matte, tombol utama `primary` (`SEARCH`) dan sekunder `secondary` (`CONNECT`).
  - `RoomLayer.lua`: kolom kiri roster `1P..8P` di dalam 1 panel `options/panel` / `training/panel_bg` bersih dengan baris gelap transparan + pemisah tipis (bukan 8x `record/stat_bg` terpisah); kolom kanan pengaturan `MODE` & `STAGE` di dalam `options/panel` tanpa `record/card_bg`, `record/tip_bg`, maupun `stageBezel` emas; tombol `START` & `CHOOSE STAGE` terhierarki rapi.
  - `OnlineSelectLayer.lua`: hapus `record/tip_bg` & 10x `record/stat_bg` slot lineup; ganti slot lineup dengan daftar minimalis baris gelap lembut + pemisah `select/line` tipis dan indikator aktif berwarna cyan/putih terang.

- [ ] **Step 4: Validasi sintaks seluruh `lua/online/*.lua`**

Run: `for f in NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/*.lua; do luac -p "$f" || exit 1; done`
Expected: Exit code `0` untuk semua 6 file.

- [ ] **Step 5: Commit Task 3**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "refactor(online-ui): match offline mode entry and replace gold-bordered panels with clean NSWOS slate layout"
```

---

### Task 4: Perbaikan Hero Pakura (`Idle`, `Walk`, `Skill`, & Render Preview 2D Baru) (#2)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Pakura/Pakura.xml`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Pakura/Pakura.plist` (+ `_2/_3` bila ada frame dinormalisasi)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Pakura.hpp` (jika butuh penyesuaian timing/AI/trap)
- Modify: `raw_assets/branding/heroes/Pakura.png`, `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/user_hero_faces.json`, `tools/nswos_heroes.py` / `build_nswos_ui.py` / `nswos_user_cutin.py` -> output `UI/NSWOS/hero/{sel,half,head,slain}/Pakura.png`, `result/small/Pakura.png`, `OugisNSWOS/Pakura_CutIn.png`

- [ ] **Step 1: Cari render 2D anime transparan baru Pakura via `search_web` & audit frame `Downloads/Pakura`**
  - Cari render 2D cel-shaded anime Pakura (DeviantArt / Naruto Online / Naruto Mobile; konfirmasi user hanya jika benar-benar tidak tersedia di web).
  - Buat contact sheet untuk membandingkan `Pakura_Idle_*`, `Pakura_Walk_*`, `Pakura_Skill*`, dan `/Users/zero/Downloads/Pakura/Element/Skills/Hiruzen_Skill.plist` (`Hiruzen_Skill.png`) sehingga ketahuan frame skill/orbs/effect mana yang tertukar atau rusak.

- [ ] **Step 2: Perbaiki `Pakura.xml`, `Pakura.plist`, & `Pakura.hpp`**
  - Naikkan `attackRangeY` di `Idle` `Pakura.xml` (`70` → `96` atau lebih sesuai tinggi kepala `Idle` `89px` + margin HP bar).
  - Normalkan ukuran/offset vertikal-horizontal `Pakura_Walk_01..06` (samakan pijakan kaki & tinggi kanvas `Walk_05..06` terhadap `Walk_01..04`) agar animasi jalan konsisten.
  - Perbaiki pemetaan & urutan frame setiap skill (`skill01..05` & stance `skill10..12`) memakai aset resmi/bawaan `/Users/zero/Downloads/Pakura`, pastikan hitbox (`setAttackBox`) dan `attackType` akurat tanpa entitas melayang.

- [ ] **Step 3: Rebuild asset UI Pakura dari render baru & verifikasi visual + lint**
  - Update `raw_assets/branding/heroes/Pakura.png` & `user_hero_faces.json` `[ex, ey, s, "heroes"]`, rebuild UI Pakura, inspeksi contact sheet bersanding dengan SoT Naruto.
  - Run: `./narsen sync && ./narsen check Pakura --strict && python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py --hero Pakura`
  - Expected: `0 error(s), 0 warning(s)` dan balance curve sesuai.

- [ ] **Step 4: Commit Task 4**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "fix(Pakura): fix HP bar height, Walk consistency, skill animations, and update 2D UI portrait"
```

---

### Task 5: Itachi Edo Tensei CutIn (`#4`), Zetsu Skills/Frames (`#6`), & ShindenSasuke Intro Voice (`#11`)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/OugisNSWOS/Itachi_CutIn.png`, `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/nswos_user_cutin.py` (serta sumber di `raw_assets/branding/cutins/Itachi_CutIn.png` atau `heroes/`)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Zetsu/Zetsu.xml`, `Zetsu.plist`, `Zetsu_Skill.plist`, `Classes/Core/Shinobi/Zetsu.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SelectButton.lua:90-100`, `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/online/OnlineSelectLayer.lua` (jika memutar intro)
- Delete: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Audio/Intro/ShindenSasuke.ogg`, `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Audio/Intro/ShindenSasuke/`

- [ ] **Step 1: Cari render 2D Itachi Edo Tensei via `search_web` & rebuild `Itachi_CutIn.png` (`#4`)**
  - Pastikan background transparan bersih 2D cel-shaded anime Edo Tensei Itachi (konfirmasi user dulu jika benar-benar tidak tersedia), proses via `nswos_user_cutin.py` agar memenuhi tinggi/proporsi kanvas `467x360` setara Naruto SoT, inspeksi visual berdampingan dengan `Naruto_CutIn.png`.

- [ ] **Step 2: Audit & perbaiki `Zetsu.xml`, `Zetsu.plist`, & `Zetsu.hpp` (`#6`)**
  - Cek perilaku S3 masuk tanah + menyerang keluar ala `Suigetsu.hpp` (`cBuff 17` -> `skill10` idle tanah, `skill11` jalan tanah, `skill12` serang keluar tanah + `setActionResume`, armor/lock skill saat di dalam tanah agar tidak kacau).
  - Hapus frame nyasar `Zetsu_NAttack_05` dari awal `nAttack`; hapus frame nyasar `Zetsu_Skill01_02` dari `skill02` (Summon `Zetsu1/2/3`); perbaiki `skill05` (`Narikitari`) agar tidak diam 11x `Zetsu_Skill01_02` tetapi memakai animasi sinkron pemanggilan & `setOugis`; rapikan `skill04` & samakan offset plist sehingga karakter tidak bergeser ke samping/bawah saat transisi skill.
  - Run: `./narsen sync && ./narsen check Zetsu --strict && python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py --hero Zetsu`
  - Expected: `0 error(s), 0 warning(s)`.

- [ ] **Step 3: Alihkan voice intro `ShindenSasuke` ke `Sasuke` (`#11`)**
  - Tambah `ShindenSasuke = 'Sasuke'` pada `INTRO_FOLDER_ALIAS` di `SelectButton.lua`, verifikasi tidak ada fallback path lain di `OnlineSelectLayer.lua`, dan hapus `Resources/Audio/Intro/ShindenSasuke.ogg` + `Resources/Audio/Intro/ShindenSasuke/` (beserta entri Intro di `Audio/list.xml` bila terdaftar).
  - Run: `luac -p NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SelectButton.lua && ./narsen check ShindenSasuke --strict`
  - Expected: Exit code `0`, `0 error(s), 0 warning(s)`.

- [ ] **Step 4: Commit Task 5**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "fix(Itachi,Zetsu,ShindenSasuke): update Edo Itachi CutIn, fix Zetsu skill/Suigetsu-style burrow & animations, use Sasuke intro voice"
```

---

### Task 6: Fitur In-Match — Spectator Kamera Rekan Tim (`#9`) & Modal Live Scoreboard (`#10`)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/GameLayer.h:60-130`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/GameLayer.cpp:135-175,910-980,2890-3050`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Hero.hpp` (atau `CharacterBase::dead` / `reborn` hooks)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/HudLayer.h:90-185`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/HudLayer.cpp:405-435,960-1040`

**Interfaces:**
- Produces on `GameLayer`:
  - `Hero *_spectateTarget = nullptr;`
  - `Hero *resolveSpectateTarget();` (validates alive hero teammate when `currentPlayer` is dead, clears when respawned/Training)
  - `void cycleSpectateTarget();`
- Produces on `HudLayer`:
  - `void updateSpectatorBanner();` + `void onSpectatorSwitch(Ref *sender);`
  - `void onScoreboardTapped(Ref *sender);` + `void openScoreboardModal();` + `void closeScoreboardModal();` + `void refreshScoreboardModal(float dt);`

- [ ] **Step 1: Implementasikan Spectator Kamera pada `GameLayer` & `HudLayer` (`#9`)**
  - Di `GameLayer` (`updateViewPoint`), cek apakah `currentPlayer` mati (`currentPlayer->getState() == State::DEAD || currentPlayer->rebornLabelTime > 0`) dan `s_GameMode != GameMode::Training` (DILARANG cek `!_isVisable`):
    - Jika true -> panggil `resolveSpectateTarget()` (jika `_spectateTarget` null / `getState() == State::DEAD` / bukan rekan hero hidup, pilih hero hidup pertama tim sama selain `currentPlayer`). Jika ketemu, arahkan kamera ke `_spectateTarget->getPosition() + _cameraPanOffset`; jika nullptr (`1v1` / semua tim mati), pakai posisi kematian `currentPlayer->getPosition() + _cameraPanOffset`.
    - Jika pemain sudah hidup kembali -> reset `_spectateTarget = nullptr`.
  - Di `HudLayer`: buat pill interaktif NSWOS (`options/panel` tipis di bawah-tengah, zOrder `450`) bertuliskan `"Spectating: <Nama> | Tap to Switch"` yang tampil hanya saat `_spectateTarget != nullptr && !ougisLayer`; tap pill memanggil `getGameLayer()->cycleSpectateTarget()` + `nswos::playUiSfx(UiSfx::Click)` + update label.

- [ ] **Step 2: Implementasikan Modal Live Scoreboard pada `HudLayer` (`#10`)**
  - Jadikan area papan skor tengah-atas (`killBg`, `KonoLabel`, `_vsLabel`, `AkaLabel`) di `HudLayer::initHeroInterface()` dapat diketuk lewat `MenuItem` transparan tepat di area `killBg` (zOrder di atas `killBg`, tidak mengganggu Pause/Minimap).
  - Implementasikan `openScoreboardModal()` / `closeScoreboardModal()` tanpa mem-pause `GameLayer` maupun memblokir paket Online:
    - Dimmer tipis + modal panel `nswos::panelSized(modalW, modalH)` (`options/panel`, zOrder `4900`, di bawah Pause & dialog Quit) + tombol tutup / tap luar modal.
    - Tabel 2 kolom atau atas-bawah (**KONOHA** vs **AKATSUKI**, menyamai data `GameOver.cpp`): tiap hero `isHero()` di `getGameLayer()->_CharacterArray` menampilkan `UI/NSWOS/result/small/{Hero}.png`, nama display (`HeroDisplayConfig` atau nama unit) + penanda `(YOU)`, angka **Kill** (`result/kill_icon`), **Frog Kill** (`hero->_flogNum`, `result/frog_icon`), **Death** (`hero->_deadNum`, `result/dead_icon`), dan hingga 3–6 **Item/Gear** aktif (`gear_{:02d}.png`).
    - Jadwalkan `schedule(schedule_selector(HudLayer::refreshScoreboardModal), 0.5f)` saat terbuka dan `unschedule` saat ditutup / `onExit()`.

- [ ] **Step 3: Verifikasi kompilasi dan online hook boundary**

Run: `python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_narsen_lint.py -v`
Expected: `test_repo_has_no_online_hook_violations` & `test_repo_has_no_errors` PASS.

- [ ] **Step 4: Commit Task 6**

```bash
git -C NarutoSenki-Blacksoul add -A && git -C NarutoSenki-Blacksoul commit -m "feat(hud,camera): add dead-state teammate spectator camera and tap-to-open live scoreboard modal"
```

---

### Task 7: Final Verification, Merge to `main`, & Build Release APK

- [ ] **Step 1: Rebuild NSWOS asset manifest, sync, dan jalankan seluruh pemeriksaan**

Run:
```bash
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/build_nswos_ui.py
./narsen sync
for h in Pakura Zetsu Itachi ShindenSasuke; do ./narsen check "$h" --strict || exit 1; done
./narsen check --all
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py
python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -v
```
Expected: `0 error(s), 0 warning(s)` pada semua `--strict` dan `0 error(s)` pada `--all`, semua unit test lulus (`OK`).

- [ ] **Step 2: Commit perubahan final manifest (bila ada), push feature branch, merge ke `main`, dan push `main`**

```bash
git -C NarutoSenki-Blacksoul push -u origin feat/kenshin-ui-hero-features
git -C NarutoSenki-Blacksoul checkout main
git -C NarutoSenki-Blacksoul merge --no-ff feat/kenshin-ui-hero-features -m "Merge feat/kenshin-ui-hero-features into main"
git -C NarutoSenki-Blacksoul push origin main
```

- [ ] **Step 3: Build Release APK & hitung SHA-256**

Run:
```bash
./narsen build --release
APK=NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk
ls -lh "$APK" && stat -f "%z bytes" "$APK" && shasum -a 256 "$APK"
```
Expected: `assembleRelease` exit code `0`, output path, byte size, and SHA-256 checksum printed cleanly.
