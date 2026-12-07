# Build, cek, dan test

## 1. Prasyarat

- macOS/Linux dengan **JDK 11** dan Android SDK; `proj.android-studio/local.properties` berisi
  `sdk.dir` (tidak di-commit).
- Python 3 (tool memakai standard library; Pillow hanya untuk generator aset).
- `adb` di PATH untuk build/install/test perangkat.
- `luac` (Lua 5.1) untuk memeriksa sintaks Lua.

## 2. Gate wajib (urutan yang disarankan)

```bash
cd NarutoSenki-Blacksoul/projects/NarutoSenki

./tools/narsen check --all                 # 0 error / 0 warning (allowlist 8 entri beralasan)
python3 -m unittest discover -s tools/tests
./tools/narsen build --debug               # atau --release untuk merge ke main
```

`narsen check` meniru loader engine: plist yang benar-benar di-load, urutan action XML, frame,
Mon/Projectile, audio case-sensitive, ukuran tekstur, registrasi C++/Lua, dimensi UI, stance,
summon, dan **kesegaran `Classes/Data/AiProfiles.h`**.

Untuk satu hero: `./tools/narsen check <Hero> --strict` (warning dihitung error).
Untuk mesin/CI: `--json`. Untuk melihat warning: tanpa `--errors-only`.

## 3. Build

| Perintah | Hasil |
| :--- | :--- |
| `./tools/narsen build --debug` | `proj.android-studio/app/build/outputs/apk/debug/narutosenki-debug.apk` (ada log `NARSEN_AI`) |
| `./tools/narsen build --release` | `.../apk/release/narutosenki-release.apk`; log debug di-strip |

Build otomatis menjalankan `check` (errors only) dan `sync`. `--skip-check` hanya untuk keadaan
darurat yang dijelaskan di commit message.

**Aturan rilis (AGENTS §8.3):** setiap merge/update `main` wajib `build --release` sukses, lalu
laporkan ukuran + SHA-256 APK.

## 4. Perangkat

```bash
adb devices -l
./tools/narsen install --debug -s <serial>
./tools/narsen test -s <serial>
adb -s <serial> logcat | grep -E "NARSEN_ERR|NARSEN_WARN|FATAL|SIGSEGV"
```

Smoke test karakter (AGENTS §9): pilih hero → spawn → nAttack, skill 1–5, ougi 1/2, transform,
mati & respawn. Untuk AI COM/AUTO pakai `tools/ai_coverage.py` (lihat [AI_COM.md](AI_COM.md)).

Catatan perangkat HyperOS/MIUI: `adb install` bisa ditolak
(`INSTALL_FAILED_USER_RESTRICTED`). Aktifkan *Developer options → Install via USB*, atau pasang
APK manual dari Files. APK debug dan release memakai kunci berbeda — memasang debug di atas
release memerlukan uninstall (data bisa dipertahankan dengan `pm uninstall -k <package>`).

## 5. Rilis & distribusi

- Package: `com.kenshin.narutosenki`; nama aplikasi dari
  `proj.android-studio/app/res/values/strings.xml`.
- Jangan commit APK/keystore/`local.properties` (sudah di `.gitignore`).
- Setelah rilis, catat SHA-256 di laporan/PR.

## 6. Troubleshooting cepat

| Gejala | Cek |
| :--- | :--- |
| build gagal di C++ | file `.cpp` baru belum didaftarkan di `proj.android-studio/app/jni/Android.mk` |
| `check` gagal `ai-profile-stale` | `python3 tools/ai_profile.py` |
| force close saat load aset | `plist-missing`, `action-count`, `xml-parse`, `texture-size` |
| skill tak terlihat | `frame-missing`, `frame-foreign`, `sheet-unloaded` |
| suara hilang hanya di HP | `sound-case`, `sound-format` (isi file bukan Ogg) |
| COM diam | class tidak terdaftar di `Provider.hpp`, `mon-default-ai` |
| Lua error saat klik | API cocos2d-x 3 dipakai (engine 2.2) — `luac -p` + lint `lua-api` |

Daftar gejala → penyebab lengkap: `AGENTS.md` §10.
