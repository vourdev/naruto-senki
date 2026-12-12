# Dokumentasi NarutoSenki (NSWOS)

Tempat ini adalah pintu masuk untuk **manusia dan agent** yang akan mengembangkan project.
Aturan yang mengikat (gaya kode, larangan aset, Definition of Done) tetap ada di
`AGENTS.md` (root `NARSEN/`, di luar repo ini) — dokumen di sini menjelaskan **di mana segala sesuatu berada**
dan **bagaimana mengerjakan tugas umum** tanpa harus membaca seluruh repo lebih dulu.

## Mulai dari sini

| Kalau kamu ingin… | Baca |
| :--- | :--- |
| tahu folder mana berisi apa, dan file baru harus ditaruh di mana | [STRUCTURE.md](STRUCTURE.md) |
| menambah karakter baru (end-to-end) | [ADDING_A_CHARACTER.md](ADDING_A_CHARACTER.md) |
| mengubah / menambah aset UI, ikon skill, CutIn, audio | [ASSETS.md](ASSETS.md) |
| memahami atau menyetel AI COM / AUTO | [AI_COM.md](AI_COM.md) |
| tahu tool apa yang dipakai untuk apa | [TOOLS.md](TOOLS.md) |
| build, cek, test, pasang ke HP, rilis | [BUILD_AND_TEST.md](BUILD_AND_TEST.md) |
| menyambungkan Wi-Fi Battle (router 5 GHz, hotspot + QR, UDP) | [ONLINE_NETWORK.md](ONLINE_NETWORK.md) |

## Orientasi 5 menit

- **Engine:** cocos2d-x **2.2** (C++), UI/menu memakai Lua lewat tolua. Jangan memakai API cocos2d-x 3.
- **Roster:** **144 slot** di **6 halaman** (`lua/class/basic.lua`, 24 per halaman, tanpa slot kosong)
  ditambah skin & form transform; `check --all` memvalidasi **172 unit**.
- **Gameplay C++:** `Classes/` — layer/aktor utama di root, unit dan perilaku di `Classes/Core/`.
- **Data karakter:** `Resources/Unit/<Jenis>/<Hero>/<Hero>.xml` (hero = `Ninja/`), sprite di `*.plist` + `*.png`.
- **Tampilan:** `Resources/UI/NSWOS/**` (portret, diamond, ikon, frame) dan `lua/ui/**` (layar).
- **Aturan & kurva:** `tools/narsen_lint.py` (integritas) dan `tools/balance.py` (damage/cooldown).
- **AI:** `tools/ai_profile.py` → `Classes/Data/AiProfiles.h` → `Classes/Core/Shinobi/GenericShinobi.hpp`.

## Tiga perintah yang paling sering dipakai

Semua dijalankan dari folder project (`NarutoSenki-Blacksoul/projects/NarutoSenki`):

```bash
./tools/narsen check --all          # integritas 172 unit: XML, frame, audio, registrasi, UI
python3 -m unittest discover -s tools/tests
./tools/narsen build --debug        # atau --release (wajib saat merge ke main)
```

Kontraknya: **`check --all` 0 error, unit test 0 gagal, build sukses**. Detail di
[BUILD_AND_TEST.md](BUILD_AND_TEST.md).

## Peta cepat folder

```
projects/NarutoSenki/
├── Classes/        kode C++ (game, unit, UI, online, sistem)
├── Resources/      data runtime: XML unit, sprite, audio, UI, map
├── lua/            layar & menu (Lua 5.1 / tolua, API cocos2d-x 2.2)
├── tools/          CLI narsen, linter, generator aset, importer, test
├── proj.android-studio/  project Android (APK)
├── proj.{ios,mac,win32,linux}/  project platform lain
└── docs/           dokumen ini
```

Penjelasan setiap subfolder, aturan penamaan, dan batasan loader ada di
[STRUCTURE.md](STRUCTURE.md).
