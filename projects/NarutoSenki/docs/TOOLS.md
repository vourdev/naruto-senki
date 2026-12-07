# Referensi tool

Semua perintah dijalankan dari `NarutoSenki-Blacksoul/projects/NarutoSenki` dengan Python 3
dan `adb` di PATH (untuk perangkat). Tool tidak membutuhkan dependensi jaringan.

## 1. CLI utama — `./tools/narsen`

| Perintah | Fungsi |
| :--- | :--- |
| `narsen sync` | salin `Resources/` + `lua/` ke `proj.android-studio/app/assets/` |
| `narsen check --all` / `narsen check <Hero> --strict` | integritas: XML, frame, plist, Mon/Projectile, audio, registrasi, UI, stance, AI profile basi |
| `narsen build --debug` / `--release` | gate `check` + sync + Gradle; release wajib saat merge ke `main` |
| `narsen install --debug -s <serial>` | pasang APK ke perangkat |
| `narsen test -s <serial>` | jalankan game + pantau log |
| `narsen import "<paket>" --unit …` | import karakter transaksional (lihat [ADDING_A_CHARACTER.md](ADDING_A_CHARACTER.md)) |
| `narsen make-hero-ui` | generator UI hero standar |
| `narsen clean` | bersihkan output build & file sementara |
| `narsen optimize-assets` | kompres PNG/OGG dengan guard kualitas |
| `narsen pack-sprites` / `narsen extract-sprites` | shard/repack atlas; ekstrak sprite dari APK/plist |

Opsi `check`: `--all`, `--strict`, `--json`, `--no-allowlist`, `--errors-only`.

## 2. Kualitas & data

| Tool | Fungsi |
| :--- | :--- |
| `narsen_lint.py` | mesin linter; allowlist legacy di `lint_allowlist.toml` (alasan tertulis wajib) |
| `balance.py` | kurva damage/cooldown; `--fit <Hero>` menyetel otomatis |
| `ai_profile.py` | generate `Classes/Data/AiProfiles.h`; `--check` deteksi basi |
| `ai_coverage.py` | ringkas logcat `NARSEN_AI` per hero; exit 1 pada `NARSEN_ERR`/crash |
| `skill_icon_audit.py` | audit ikon skill vs animasi `skill01..05` |
| `find_bg_holes.py` | deteksi lubang background putih yang lolos flood-fill |
| `tests/` | unit test tooling: `python3 -m unittest discover -s tools/tests` |

## 3. Import & ekstraksi

| Tool | Fungsi |
| :--- | :--- |
| `import_lib.py` | mesin di balik `narsen import` (transaksi, rename, audio, atlas) |
| `unpack_nskp.py` | ekstrak paket NSKP (NSK1 / ZxAkito engine pack) |
| `extract_sprites.py` | ekstrak & slice sprite dari APK/plist |

## 4. Generator aset UI

| Tool | Fungsi |
| :--- | :--- |
| `build_nswos_ui.py` | bangun aset UI NSWOS; **pakai `--heroes <Hero>`** untuk mengubah hero tertentu |
| `make_hero_ui.py` | UI hero standar (non-legacy) |
| `make_skill_icons.py` | slice sheet 5 tile → `UI/<Hero>_skill1..5.png` (176×176 + ring) |
| `make_select_diamond.py` | diamond seleksi 176×176 dengan framing Naruto SoT |
| `make_mode_cards.py` | kartu mode Training/Boss |
| `make_ougi_fx.py` | overlay kesiapan ougi pada tombol skill bulat |
| `render_effect_icons.py` | ikon efek murni tanpa wajah/badan |
| `render_name_plate.py` | label nama (pipeline lama) |
| `nswos_user_cutin.py` | CutIn ougi dari artwork pengguna (467×360 / 934×720) |
| `nswos_gear_ui.py` | art gear UI resmi (tombol, slot, ikon item) |
| `build_nswos_hpbar.py` | HP bar overhead (hero, tower, summon, minion) |
| `build_nswos_ultimate.py` | normalisasi & pack aset Ultimate CutIn + aura skill |
| `normalize_ui_dimensions.py` | normalisasi dimensi PNG UI tanpa distorsi |
| `generate_hero_ui.py`, `generate_select_cards.py` | generator UI/ kartu seleksi gaya lama |
| `import_nswos_flogs.py`, `import_nswos_maps.py`, `import_nswos_towers.py` | impor minion/map/tower dari port 1.0.2 |

## 5. Sprite & audio

| Tool | Fungsi |
| :--- | :--- |
| `repack_hero_sheets.py` | repack sheet `{H}.plist`, `{H}_2..N` dengan setting packer aktif |
| `realign_frames.py` | perbaiki pivot horizontal frame body (`--anchor torso`/`hair`) |
| `repair_cut_frames.py` | perbaiki frame yang terpotong rata di tepi paket sumber |
| `install_susanoo.py` | pasang set Susanoo HD ke sheet hero (`--color purple\|green`) |
| `compress_hero_audio.py` | re-encode audio hero ke Ogg Vorbis |
| `optimize_assets.py` | perkecil `Resources/` tanpa penurunan kualitas terlihat |

## 6. Data & konfigurasi tool

| File | Isi |
| :--- | :--- |
| `user_hero_faces.json` | kalibrasi mata avatar HUD `[ex, ey, s, source]` |
| `select_diamond_faces.json` | framing diamond seleksi |
| `nswos_hero_map.json` | pemetaan hero → nama aset port 1.0.2 |
| `nswos_heroes.py`, `nswos_overrides.py` | definisi art per hero / frame UI yang dialamatkan per nama |
| `lint_allowlist.toml` | pengecualian legacy (hanya dengan alasan) |
| `legacy/` | script lama, bukan alur baru |
| `quick_training.sh` | skrip bantu latihan cepat |

Menambah tool baru: taruh di `tools/`, beri docstring + `--help`, dan tambahkan test di
`tools/tests/` bila logikanya bisa diuji tanpa perangkat.
