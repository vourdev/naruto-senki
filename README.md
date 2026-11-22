# Naruto Senki by Blacksoul

**Naruto Senki by Blacksoul** adalah modifikasi penuh dari game legendaris *Naruto Senki* (Cocos2d-x 2.2.6 Engine). Project ini mengintegrasikan seluruh aset dari NSVK (Kuroza Menshi), rebranding total, standarisasi bahasa Inggris, mode 100% offline, pembukaan seluruh skill (*Unlock All Skills*), optimalisasi launcher icon modern, dan perbaikan shader OpenGL ES 3.0 untuk Android modern (API 21 - 34+).

---

## Struktur Folder Project

Struktur direktori telah dirapikan agar memudahkan tracking, pengembangan, dan manajemen aset:

```
NARSEN/
├── NarutoSenki-by-Blacksoul.apk     # File APK final siap main (160 MB, Dual-Arch 64-bit & 32-bit)
├── README.md                        # Dokumentasi utama project
│
├── NarutoSenki-Blacksoul/           # Source code utama (Cocos2d-x C++, Lua, & Android Studio)
│   ├── Classes/                     # Logika game C++ (Scene, Layer, Hero, ActionButton, GameMode)
│   ├── cocos2dx/                    # Engine Cocos2d-x 2.2.6 (telah dipatch untuk OpenGL ES 3.0)
│   ├── projects/NarutoSenki/        # Sub-project game
│   │   ├── Resources/               # Aset game aktif (Texture atlas, audio, font, config, maps)
│   │   ├── lua/                     # Script gameplay Lua (GameScene, SelectLayer, basic.lua)
│   │   └── proj.android-studio/     # Project Android Studio & NDK gradle build
│   └── external/                    # Dependensi eksternal (FMT, SQLite3, Lua, libpng, dll.)
│
├── raw_apks/                        # Arsip APK original/referensi
│   ├── NSV2_2.1.6-fix_Android.apk   # APK NSV2 Kuroza Menshi (sumber aset dekripsi QOI/FlatBuffers/TOML)
│   ├── Naruto-Senki.apk             # APK NSVK Kuroza Menshi (sumber multi-chunk encrypted assets)
│   └── NarutoSenki-v1.0.0-beta-android-sdk29.apk # APK base Zakume SDK 29
│
├── raw_assets/                      # Arsip aset mentah & pustaka dekripsi
│   ├── branding/                    # Aset grafis sumber (blacksoul.jpeg, narsen-icon.png)
│   ├── custom_sprites/              # Sprite mod kustom tambahan (misal: YugitoEdo)
│   └── extracted_nsvk_assets/       # Pustaka 915 aset & 991 audio hasil dekripsi NSVK
│
└── docs/                            # Dokumentasi & galeri hasil testing
    └── screenshots/                 # Tangkapan layar live dari pengujian di Android Emulator
        ├── 01_gamemodes.png         # Tampilan 9 Mode Permainan NSV2 (Manga Cards & Golden Frames)
        ├── 02_select_page1.png      # Seleksi Karakter Page 1: Konoha Shinobi (21 Karakter)
        ├── 03_select_page2.png      # Seleksi Karakter Page 2: Sand, Sound, Sannin & Akatsuki (21 Karakter)
        ├── 04_select_page3.png      # Seleksi Karakter Page 3: Awakenings, Forms & War Heroes (21 Karakter)
        ├── 05_select_page4.png      # Seleksi Karakter Page 4: Training Dummies & Custom Slots
        └── 06_in_battle.png         # Pertarungan in-game aktif di peta acak (60 FPS stabil)
```

---

## Ringkasan Fitur & Modifikasi

| Fitur / Komponen | Keterangan |
| :--- | :--- |
| **Nama Aplikasi** | **Naruto Senki by Blacksoul** |
| **Package Name** | `com.blacksoul.narutosenki` |
| **Konektivitas** | **100% Fully Offline** (Izin `android.permission.INTERNET` & menu Network dihapus) |
| **Mode Permainan** | **9 Game Modes Terbuka Penuh** (1v1, 3v3 Classic, 4v4 Team Battle, HardCore 4v4, Boss 3v1, Clone 3v3, 2v2 Tower Survival, Random Deathmatch, dan Training Dummy Mode) |
| **Bahasa Game** | **100% Bahasa Inggris Standar** (`locales: en` di `strings.xml` & `GameModeLayer`) |
| **Peta Pertarungan** | **23 Maps Variatif (Full Random Pick)**: Otomatis memilih secara acak dari 23 arena (Konoha, Sound Hideout, Akatsuki Hideout, Valley of the End, Rain Village, Snow, Desert, dll.) tanpa UI manual map selector |
| **Roster Karakter** | **66 Karakter (4 Halaman Penuh)** di menu seleksi dengan kartu HD dari NSVK & NSV2 |
| **Sistem Skill** | **Unlock All Skills** (Ougis 1 dan Ougis 2 langsung aktif sejak Level 1) |
| **Launcher Icon** | Ikon adaptive modern dengan safe-zone padding & legacy icon (`narsen-icon.png`) |
| **Splash Intro** | Logo Blacksoul (`blacksoul.jpeg`) menggantikan splash lama `zakume.png` |
| **Dekripsi Sprite NSVK** | Pemecahan algoritma multi-chunk continuous XOR keystream tanpa header pada chunk lanjutan (268 PNG tervalidasi 100% CRC32) |
| **Shader Fix** | Patch OpenGL ES 3.0 pada `CCGLProgram.cpp` agar render grafis tidak hitam di HP/emulator modern |
| **Arsitektur CPU** | **64-bit (`arm64-v8a`)** & **32-bit (`armeabi-v7a`)** |
| **Android Target** | Target SDK 31 (Android 12), Minimum SDK 21 (Android 5.0 Lollipop) |

---

### 9 Game Modes (Diadaptasi dari NSV2 Kuroza Menshi):
1. **1 VS 1 Classic**: Duel satu lawan satu tanpa bantuan shinobi lain.
2. **3 VS 3 Classic**: Mode perang ninja klasik Konoha 3 lawan 3 dengan 3 tower pelindung.
3. **4 VS 4 Team Battle**: Pertempuran berskala besar 4 ninja kawan menghadapi 4 ninja lawan.
4. **HardCore 4 VS 4**: Mode pertarungan sengit dengan AI musuh lebih agresif dan tangguh.
5. **Boss 3 VS 1**: 3 Shinobi bersatu melawan 1 Boss super (HP 300% dan 50.000 Chakra).
6. **Clone 3 VS 3**: Pertarungan cermin (seluruh kawan setim menggunakan ninja yang sama).
7. **2 VS 2 Tower Survival**: Pertempuran taktis 2 lawan 2 dengan sistem tower pertahanan.
8. **Random Deathmatch**: Pertempuran ninja acak berkecepatan tinggi tanpa tower.
9. **Training Dummy Mode**: Arena latihan bebas dengan sasaran boneka kayu (Dummy). Player langsung dibekali Level 6 (Max Skill), 9.999 koin, dan 50.000 Chakra tanpa gangguan serangan tower atau flogs. Dummy langsung berdiri di depan player dan dapat hidup kembali seketika (fast respawn).

---

## Cara Build & Menjalankan

### 1. Build APK dari Source Code
Gunakan OpenJDK 11:
```bash
export JAVA_HOME="/opt/homebrew/Cellar/openjdk@11/11.0.33.1/libexec/openjdk.jdk/Contents/Home"
cd /Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki/proj.android-studio
./gradlew assembleDebug
```
Output APK akan otomatis ter-generate di:
`app/build/outputs/apk/debug/narutosenki-debug.apk`

### 2. Menginstal ke HP / Emulator
```bash
adb install -r /Users/zero/Projects/NARSEN/NarutoSenki-by-Blacksoul.apk
```

### 3. Menjalankan Game via ADB
```bash
adb shell am start -n com.blacksoul.narutosenki/com.blacksoul.narutosenki.NarutoSenki
```
