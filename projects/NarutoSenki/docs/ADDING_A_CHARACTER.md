# Menambah karakter baru

Panduan end-to-end. Aturan detail dan alasan historisnya ada di `AGENTS.md` §9 dan §12; dokumen
ini adalah urutan kerja konkret. Untuk mengganti kit hero yang **sudah ada**, pakai alur yang
sama dengan `--replace` lihat bagian 8.

> Semua perintah dijalankan dari `NarutoSenki-Blacksoul/projects/NarutoSenki`.
> Kerjakan di branch/worktree, jangan langsung di `main`.

## 0. Sebelum mulai

- Baca [STRUCTURE.md](STRUCTURE.md) (tempat file) dan `AGENTS.md` §9 (aturan import).
- Siapkan paket sumber (XML + plist/png + audio) di luar `Resources/`.
- Pastikan paket memakai slot hero lain? **Tidak masalah** — importer men-rename ke namespace hero
  baru, tapi hero pemilik slot tidak boleh ikut berubah.

## 1. Import paket (transaksi, bukan copy manual)

```bash
# 1a. Lihat rencana tanpa menulis apa pun
./tools/narsen import "<paket>" --unit "Element/Ino/Ino.xml=<HeroBaru>" --dry-run

# 1b. Import sebenarnya
./tools/narsen import "<paket>" --unit "Element/Ino/Ino.xml=<HeroBaru>"
```

Yang dilakukan importer otomatis (dan tidak boleh dikerjakan manual):

- konversi XML legacy → format engine (13+ action posisional, Mon/Projectile 8 action);
- rename frame/Mon/Projectile/audio ke prefix `{HeroBaru}`;
- vendor frame yang hanya ada di sheet hero lain;
- trim + repack atlas MaxRects ≤ 2048, decode `.pvr.ccz`, transcode audio ke Ogg asli;
- sanitasi stat (buang `setCounter`/`addHP` cheat, `cd 0` → 10, damage ≥ 100000);
- rollback total bila `narsen check` pada hasil import gagal.

Opsi yang sering dipakai:

| Flag | Kapan |
| :--- | :--- |
| `--replace` | mengganti kit hero yang sudah ada (paket menimpa slot) |
| `--max-actions <Hero>:13` | paket punya action ekstra tanpa frame |
| `--slot-map "<Hero>:skill01=@HeroLama:skill01,…"` | mengambil/menggeser action dari unit lain |
| `--graft-from <Hero>=<dir>` | graft dari salinan unit bersih (mis. hasil `git archive`) |
| `--append-event <Hero>:skill05:setTransform=40` | menambah event yang hilang saat re-import |
| `--prefer-sheet <Hero>=Skills` | paket punya frame bernama sama di beberapa sheet |
| `--unit-folder <Hero>=Kuchiyose` | unit summon, bukan Ninja |
| `--base <Hero>` | form transform memakai class base |

**Form transform:** ulangi `--unit` untuk setiap form (yang pertama = base), mis.
`--unit "A.xml=HeroBaru" --unit "B.xml=HeroBaruForm"`.

Simpan perintah import lengkap untuk commit message (wajib, agar bisa diulang).

## 2. Class C++ hero

Buat `Classes/Core/Shinobi/<HeroBaru>.hpp`:

```cpp
#pragma once
#include "Core/Shinobi/GenericShinobi.hpp"

class HeroBaru : public GenericShinobi
{
public:
    CREATE_FUNC(HeroBaru)
};
```

- Butuh mekanik khusus (stance, summon, transform, AI khusus)? Override `changeAction()` /
  `aiEngageHero()` seperti `MetalLee.hpp`, `SumireKakei.hpp`, `Hashirama.hpp`.
- Form transform memakai class base-nya (tidak membuat class baru).
- Daftarkan di `Classes/Core/Provider.hpp` — **tanpa ini COM memakai `DefaultAI` dan diam**.

Bila menambah file `.cpp` baru: daftarkan di `proj.android-studio/app/jni/Android.mk`
(daftar eksplisit) dan project platform lain bila dipakai.

## 3. Registrasi (semua wajib, lint memeriksa)

| File | Yang ditambahkan |
| :--- | :--- |
| `Classes/Enums/HeroEnum.h` | konstanta nama hero |
| `Classes/Data/UnitDefines.h` (`kHeroList`) | pool random COM & DB record (hanya hero yang bisa dipilih) |
| `Classes/Core/Provider.hpp` | class C++ hero |
| `Classes/Data/CharacterRegistry.h` | `getCustomHeroes` (UI), `getTransformTarget`/`getBaseCharacter` (form) |
| `Classes/LoadLayer.cpp` | preload sheet form transform/summon (+ unload) dan `narsen_lint.PRELOAD_EXTRAS` |
| `lua/class/basic.lua` | slot di layar seleksi |
| `lua/utils/utils.lua` | sprite UI Lua (sinkron dengan `getCustomHeroes`) |
| `lua/ui/SkillLayer.lua` | mapping form transform di layar skill |

Bila sheet baru perlu di-preload, tambahkan juga cabang di `LoadLayer.cpp` **dan** entri di
`tools/narsen_lint.py` (`PRELOAD_EXTRAS`) — test memaksa keduanya sinkron.

## 4. Aset UI & ikon skill

Ikuti [ASSETS.md](ASSETS.md). Ringkasnya, hero roster wajib punya:

- 6 aset NSWOS: `hero/sel`, `hero/half`, `hero/head`, `hero/slain`, `result/small`, `OugisNSWOS/<Hero>_CutIn.png`;
- 5 ikon skill `Resources/UI/<Hero>_skill1..5.png` (176×176, isi murni efek jurus);
- entri `lua/class/HeroDisplayConfig.lua` (`kanji` + `name`) — tidak ada font plate legacy.

## 5. Balance

```bash
python3 tools/balance.py --fit <HeroBaru>   # setel damage ke kurva
python3 tools/balance.py                   # lihat tabel & cooldown
```

- Daftarkan hero di `tools/balance.py` `HEROES` dengan tipe form yang benar
  (`one_form`, `two_form_base/final`, `three_form_mid/final`). Jangan menambah ke `NOT_ON_CURVE`.
- Cooldown: S1 8–20 s, S2 10–25 s, S3 15–40 s, ougi `cd 1`. HP hero select ≤ 6500.
- `test_balance.py` gagal bila hero roster tidak terdaftar atau keluar kurva.

## 6. AI COM/AUTO

`AiProfiles.h` digenerate otomatis dari XML (bukan diedit manual):

```bash
python3 tools/ai_profile.py          # regenerate
python3 tools/ai_profile.py --check  # deteksi basi (juga dipanggil `narsen check`)
```

`GenericShinobi` sudah memakai profil ini (reach, flag Utility/Stun/Summon/…, kill window ougi).
Hanya bila hero butuh perilaku khusus, override `aiEngageHero()`. Detail: [AI_COM.md](AI_COM.md).

## 7. Verifikasi (Definition of Done)

```bash
./tools/narsen check <HeroBaru> --strict     # 0 error (ulangi untuk setiap form)
luac -p lua/**/*.lua                         # file Lua yang diubah
python3 -m unittest discover -s tools/tests
./tools/narsen build --debug
```

Lalu smoke test di perangkat (AGENTS §9): pilih hero → spawn → nAttack, skill 1–5, ougi 1/2,
transform (jika ada), mati & respawn; logcat bersih dari `NARSEN_ERR`/`FATAL`/`SIGSEGV`.

Lampirkan bukti output `narsen check` + ringkasan logcat di PR. Tanpa bukti, jangan menyatakan selesai.

## 8. Mengganti kit hero lama (`--replace`)

```bash
./tools/narsen import "<paket>" --unit "Element/Hiruzen/Hiruzen.xml=Pakura" --replace \
    --max-actions Pakura:13 --slot-map "Pakura:skill01=@Pakura:skill01,…"
```

- Hero pemilik slot sumber **tidak boleh** ikut berubah; periksa `git status` — file `M` milik hero
  lain adalah tanda bahaya.
- Bila ada aset/unit lama yang menjadi yatim (Mon/Projectile/audio tidak dipakai lagi), hapus
  eksplisit beserta entri `Audio/list.xml`, lalu `grep` nama lamanya di `Classes/` dan `lua/`.

## 9. Gejala → penyebab (ringkas)

| Gejala | Cek |
| :--- | :--- |
| force close saat load | `plist-missing`, `action-count`, `xml-parse`, `xml-attr` |
| skill tanpa visual / blink | `frame-missing`, `frame-collision`, `frame-foreign`, `plist-format` |
| karakter tidak ter-render | `frame-missing (Idle)`, `texture-size`, `sheet-unloaded` |
| suara hilang hanya di HP | `sound-missing`, `sound-case`, `sound-format` |
| COM diam | tidak ada di `Provider.hpp`, atau `mon-default-ai` |

Tabel lengkap: `AGENTS.md` §10.
