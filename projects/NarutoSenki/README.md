# NarutoSenki (NSWOS)

Mod Naruto Senki di atas engine **cocos2d-x 2.2** (C++ + Lua via tolua). Package Android
`com.kenshin.narutosenki`, nama aplikasi dari
`proj.android-studio/app/res/values/strings.xml`.

## Mulai cepat

```bash
cd projects/NarutoSenki                     # folder ini
./tools/narsen check --all                  # validasi seluruh aset & registrasi
python3 -m unittest discover -s tools/tests
./tools/narsen build --debug                # APK debug (log NARSEN_AI aktif)
```

Kontrak: **`check --all` 0 error, unit test 0 gagal, build sukses**. Saat merge ke `main`
wajib `./tools/narsen build --release` dan laporkan ukuran + SHA-256.

## Struktur singkat

| Folder | Isi |
| :--- | :--- |
| `Classes/` | kode C++: layer inti di root, unit di `Core/`, UI di `UI/`, data di `Data/` |
| `Resources/` | data runtime: XML unit, sprite, audio, UI NSWOS, map |
| `lua/` | layar & menu (API cocos2d-x 2.2) |
| `tools/` | CLI `narsen`, linter, importer, generator aset, test |
| `docs/` | dokumentasi struktur & panduan kerja |
| `proj.*/` | project platform (Android, iOS, macOS, Win32, Linux) |

## Dokumentasi

- [docs/README.md](docs/README.md) — indeks dokumentasi.
- [docs/STRUCTURE.md](docs/STRUCTURE.md) — peta folder dan tempat menaruh file baru.
- [docs/ADDING_A_CHARACTER.md](docs/ADDING_A_CHARACTER.md) — langkah menambah karakter.
- [docs/ASSETS.md](docs/ASSETS.md) — standar & pipeline aset.
- [docs/AI_COM.md](docs/AI_COM.md) — AI COM/AUTO.
- [docs/TOOLS.md](docs/TOOLS.md) — referensi tool.
- [docs/BUILD_AND_TEST.md](docs/BUILD_AND_TEST.md) — build, cek, test, perangkat.

Aturan mengikat (gaya kode, larangan aset, Definition of Done) ada di `AGENTS.md` di root
`NARSEN/` — baca sebelum mengubah apa pun.
