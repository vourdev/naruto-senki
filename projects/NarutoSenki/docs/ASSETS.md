# Aset: layout, standar, dan pipeline

Dokumen ini merangkum **di mana aset disimpan**, **standar wajibnya**, dan **tool** yang
menghasilkannya. Aturan lengkap + alasan historis: `AGENTS.md` §2–§4, §11, §12.

## 1. Aset UI hero (NSWOS) — wajib 6 + ikon skill

| Aset | Path | Fungsi | Ukuran acuan |
| :--- | :--- | :--- | :--- |
| Select Diamond | `Resources/UI/NSWOS/hero/sel/<Hero>.png` | kartu grid seleksi | persegi, isi penuh frame |
| Half Portrait | `Resources/UI/NSWOS/hero/half/<Hero>.png` | preview seleksi, detail skill, layar hasil | 1226×886 |
| HUD Head | `Resources/UI/NSWOS/hero/head/<Hero>.png` | avatar status in-battle | 748×206, mata di `(118, 98)` |
| Slain / Inspector | `Resources/UI/NSWOS/hero/slain/<Hero>.png` | banner slain, buff icon fallback | — |
| Result Small | `Resources/UI/NSWOS/result/small/<Hero>.png` | ikon scoreboard | — |
| CutIn | `Resources/OugisNSWOS/<Hero>_CutIn.png` | banner ougi | 467×360 (HD 934×720) |
| Ikon skill ×5 | `Resources/UI/<Hero>_skill1..5.png` | HUD skill & detail | 176×176 + ring resmi |

`./narsen check` memvalidasi keberadaan semua aset di atas untuk hero roster.

## 2. Standar visual (ringkas)

- 2D cel-shaded anime, background transparan bersih, tanpa aura/efek latar tebal.
- Wajah terbuka (tidak tertutup tangan/rambut/senjata), frame terisi (tidak ada ruang kosong).
- Elemen khas & tangan tidak dipotong (`flat cut` dilarang); crop hanya boleh di atas bila perlu.
- Kostum harus sama dengan sprite battle; **nilai art dari isi gambar, bukan nama file**.
- Source of truth proporsi/framing: **Naruto**.

## 3. Ikon skill (SOP ringkas)

1. Audit XML slot `skill01`–`skill05` (+ form) → catat nama jurus, elemen, efek visual.
2. Ambil frame puncak tiap slot dari sheet; susun **kolase referensi** berlabel S1–S5 bersama
   contoh ikon resmi sebagai acuan gaya.
3. Generate sheet 5 tile (atau 3 untuk form) latar putih solid, **tanpa** wajah/badan/ring/teks;
   isi murni efek jurus. Wajib unggah kolase referensi + data detail per slot.
4. Slice + pasang ring resmi:
   ```bash
   python3 tools/make_skill_icons.py <Hero> raw_assets/branding/skill_icons/<Hero>_icons_raw.png --slots 1,2,3,4,5
   ```
5. Verifikasi visual hasil vs frame S1–S5, lalu `./narsen sync` + `./narsen check <Hero> --strict`.

## 4. Generator & kalibrasi UI

| Tool | Fungsi | Catatan |
| :--- | :--- | :--- |
| `tools/build_nswos_ui.py` | membangun potret NSWOS dari sumber | **selalu** pakai `--heroes <Hero>`; build penuh hanya menambah hero baru dan mempertahankan potret lama |
| `tools/make_hero_ui.py` | UI hero standar (non-legacy) | `--legacy` hanya untuk kebutuhan lama |
| `tools/make_skill_icons.py` | slice ikon + ring | lihat §3 |
| `tools/nswos_user_cutin.py` | CutIn dari artwork pengguna | 467×360 / 934×720 |
| `tools/render_name_plate.py` | label nama | dipakai pipeline lama |
| `tools/user_hero_faces.json` | kalibrasi mata avatar HUD | format `[eye_x, eye_y, scale, "heroes"\|"face_refs"]`; sumber & koordinat harus berpasangan |
| `tools/install_susanoo.py` | pasang model Susanoo HD | `<Hero> --color purple\|green [--prefix] [--no-transform]` |
| `tools/realign_frames.py` | perbaiki pivot frame paket | `--anchor torso` / `--anchor hair --body-prefix <p>` |

Setelah mengubah potret: buat **contact sheet** hero tersebut berdampingan dengan Naruto
(garis mata di `(118, 98)`) sebelum commit. `git diff --stat -- Resources/UI/NSWOS/hero` yang
menyentuh hero di luar target = tanda bahaya, batalkan.

## 5. Sprite & atlas unit

- Nama sheet harus cocok pola loader: `{Hero}.plist`, `{Hero}_2..N`, `{Hero}_Skill.plist`,
  `{Hero}_Skill_2..N`, `{Hero}_Skill2` — **tanpa lompatan nomor** (loader berhenti di nomor
  pertama yang hilang).
- Tekstur ≤ 2048×2048, plist format 2, pivot dari `offset` (jangan `sourceColorRect`).
- Semua frame unik global; jangan meminjam sheet hero lain (vendor ke sheet hero sendiri).
- Sheet form/summon butuh cabang preload + unload di `Classes/LoadLayer.cpp` dan entri
  `tools/narsen_lint.py` (`PRELOAD_EXTRAS`).

## 6. Audio

- `Resources/Audio/<Hero>/<Nama>_<jenis>.ogg`; isi wajib **Ogg Vorbis asli** (cek header `OggS`).
- Nama file ASCII `[A-Za-z0-9_]`; referensi XML **case-exact** (Android case-sensitive).
- Daftarkan di `Resources/Audio/list.xml` dengan `src="{Hero}"`; hindari entri duplikat.
- Kompresi: `python3 tools/compress_hero_audio.py`.

## 7. UI NSWOS global

- Frame chrome (pause, menu, result, shop, HUD) berada di `Resources/UI/NSWOS/**` dan
  didaftarkan ulang lewat `Classes/UI/NswosFrames.h` + `NswosTheme.hpp`.
- Jangan menambah fallback ke aset Legacy UI (`Resources/Select`, `Record`, `Result`, `Report`,
  `Ougis`, `UI/{Hero}_avatar.png`, font plate). Jalur tanpa art harus **null-safe**.

## 8. Checklist sebelum commit aset

- [ ] `./narsen check <Hero> --strict` (dan setiap form) 0 error.
- [ ] Contact sheet/verifikasi visual untuk aset yang berubah.
- [ ] `git status` tidak menyentuh hero lain di luar target.
- [ ] `./narsen sync` (build otomatis melakukannya).
- [ ] File cache/kolase sementara dihapus.
