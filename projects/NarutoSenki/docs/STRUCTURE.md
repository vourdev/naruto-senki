# Struktur project

Dokumen ini menjelaskan **setiap area** di `projects/NarutoSenki/`, aturan penamaan, dan
tempat yang benar untuk file baru. Tujuannya: manusia maupun agent tidak perlu menebak.

## 1. Gambaran besar

```
NarutoSenki-Blacksoul/            repo git (engine cocos2d-x 2.2 + project mod)
├── projects/NarutoSenki/         ← SEMUA pekerjaan mod ada di sini
│   ├── Classes/                  kode C++ gameplay, UI, online, sistem
│   ├── Resources/                data & aset runtime yang di-load engine
│   ├── lua/                      layar/menu (Lua via tolua)
│   ├── tools/                    CLI + linter + generator + test
│   ├── proj.android-studio/      build Android (APK)
│   ├── proj.ios|mac|win32|linux/ project platform lain
│   └── docs/                     dokumen ini
├── docs/plans/                   rencana kerja & bukti (di luar repo project, di NARSEN/)
└── AGENTS.md                     aturan wajib (di NARSEN/, single source of truth)
```

Catatan: `AGENTS.md` dan `docs/plans/` berada di folder induk `NARSEN/`, **bukan** di dalam repo
`NarutoSenki-Blacksoul`, jadi perubahan di sana tidak ikut ter-commit bersama kode.

## 2. `Classes/` — kode C++

`Classes/` root berisi layer/aktor inti yang sudah ada sejak engine asli. **Jangan menambah file
baru di root**; gunakan subfolder sesuai tabel di bawah.

| Path | Isi | Contoh |
| :--- | :--- | :--- |
| `Classes/*.cpp/.h` | layer & aktor inti: game loop, scene, HUD, load, menu, koneksi | `GameLayer`, `GameScene`, `CharacterBase`, `HudLayer`, `LoadLayer`, `GameOver` |
| `Classes/Core/Shinobi/` | **satu class per hero/form** (turunan `GenericShinobi` atau `Hero`) | `Hashirama.hpp`, `MetalLee.hpp`, `GenericShinobi.hpp` |
| `Classes/Core/Kuchiyose/` | summon yang berjalan & menyerang (unit clone) | `PainSummon.hpp`, `SumireKakeiNue.hpp` |
| `Classes/Core/Mon/` | perilaku `Mon` (efek/backdrop/summon scripted) | `ScreenBackdrop.hpp` |
| `Classes/Core/Projectile/`, `Tower/`, `Guardian/`, `Warrior/` | perilaku entity lain | — |
| `Classes/Core/Hero.hpp`, `Provider.hpp`, `Core/Utils/` | base hero, pabrik class (`Provider`), helper | — |
| `Classes/Data/` | data & konfigurasi statis: registry, daftar unit, AI, font, versi | `CharacterRegistry.h`, `UnitDefines.h`, `AiProfiles.h` (generated) |
| `Classes/Enums/` | konstanta nama (hero, skill, audio, hit, tower, …) | `HeroEnum.h`, `HitType.h` |
| `Classes/UI/` | layar/potongan UI C++ (template, options, inspector, battle) | `NswosOptions.hpp`, `OugisCutInTemplate.cpp`, `UI/Battle/` |
| `Classes/Online/` | multiplayer: `Core`, `Net`, `Proto`, `Session`, `Battle` | `Proto/Messages.h` |
| `Classes/Systems/` | sistem runtime (spawn, command, session, battle runtime) | `SpawnSystem.hpp` |
| `Classes/GameMode/` | mode permainan + implementasinya | `GameMode/Impl/` |
| `Classes/Utils/` | helper umum, `Debug/`, `Macros/` | `Cocos2dxHelper.hpp` |
| `Classes/MyUtils/`, `Classes/Constants/` | utilitas engine lama & key UI flow | `CCScrewLayer`, `UiFlowKeys.hpp` |

**Menambah file `.cpp` baru** harus didaftarkan manual di daftar source tiap platform:
`proj.android-studio/app/jni/Android.mk` (daftar eksplisit, bukan wildcard) dan project
platform lain bila dipakai. File `.hpp` cukup di-include.

## 3. `Resources/` — data & aset runtime

Layout ini **diatur loader engine** (`LoadLayer::perloadCharIMG`, `CharacterBase` XML reader,
`Audio/list.xml`). Jangan memindahkan atau mengganti nama file tanpa memperbarui referensinya —
banyak referensi memakai nama file sebagai kunci.

| Path | Isi | Aturan penting |
| :--- | :--- | :--- |
| `Resources/Unit/Ninja/<Hero>/<Hero>.xml` + `.plist`/`.png` | unit hero: 13+ action posisional, sprite sheet | nama file = nama hero; sheet `{Hero}.plist`, `{Hero}_2..N`, `{Hero}_Skill*` **tanpa lompatan nomor** |
| `Resources/Unit/Mon/`, `Projectile/`, `Kuchiyose/`, `Kugutsu/`, `Guardian/`, `Tower/`, `Flog/` | entity pendukung | XML Mon/Projectile tepat 8 action; nama harus unik global |
| `Resources/UI/<Hero>_skill1..5.png` | ikon skill bulat ber-ring (176×176) | wajib 5 file per hero roster |
| `Resources/UI/NSWOS/hero/{sel,half,head,slain}/<Hero>.png` | diamond, potret, avatar HUD, banner slain | 6 aset NSWOS wajib (lihat [ASSETS.md](ASSETS.md)) |
| `Resources/UI/NSWOS/result/small/<Hero>.png` | ikon scoreboard hasil | — |
| `Resources/OugisNSWOS/<Hero>_CutIn.png` | banner CutIn ougi (467×360 → 934×720) | — |
| `Resources/UI/NSWOS/{frames,hud,menu,select,online,options,shop,title,training,...}/` | chrome UI NSWOS | frame didaftarkan ulang lewat `NswosFrames.h` |
| `Resources/Audio/<Hero>/*.ogg` + `Resources/Audio/list.xml` | voice/SFX | isi harus Ogg asli, nama ASCII, referensi **case-exact** |
| `Resources/Maps/`, `Effects/`, `Fonts/`, `GameMode/`, `Config/strings.xml` | map, efek, font, aset mode, string | — |

## 4. `lua/` — layar & menu

| Path | Isi |
| :--- | :--- |
| `lua/class/basic.lua` | slot karakter di layar seleksi (urutan & halaman) |
| `lua/class/HeroDisplayConfig.lua` | nama tampilan (`kanji` + `name`) |
| `lua/ui/` | layar: `StartMenu`, `NswosSelect`, `SkillLayer`, `NswosStageSelect`, … |
| `lua/core/`, `lua/utils/` | helper inti & utilitas (save, event, hook, math) |
| `lua/online/` | alur lobby/room online |
| `lua/framework/cocos2dx/` | binding tolua; **jangan diedit** |

API yang tersedia hanya yang ada di `scripting/lua/cocos2dx_support/LuaCocos2d.cpp`
(engine 2.2). Setiap perubahan `.lua` wajib `luac -p`.

## 5. `tools/` — otomasi

| Path | Isi |
| :--- | :--- |
| `tools/narsen` + `narsen.py` | CLI utama: `sync`, `check`, `build`, `install`, `test`, `import`, `clean`, … |
| `tools/narsen_lint.py` | mesin integritas (dipakai `narsen check`) + `lint_allowlist.toml` |
| `tools/import_lib.py` | mesin `narsen import` (transaksi, rename namespace, audio, atlas) |
| `tools/ai_profile.py`, `ai_coverage.py`, `balance.py` | data AI, ringkasan smoke test AI, kurva damage/cooldown |
| `tools/build_nswos_ui.py`, `make_skill_icons.py`, `nswos_*.py`, `make_*.py` | generator aset UI |
| `tools/*.json` | sumber kalibrasi wajah/diamond (`user_hero_faces.json`, dll.) |
| `tools/legacy/` | script lama yang tidak dipakai alur baru |
| `tools/tests/` | unit test tooling (wajib lulus) |

Indeks lengkap: [TOOLS.md](TOOLS.md).

## 6. Aturan penamaan

| Objek | Pola | Contoh |
| :--- | :--- | :--- |
| Hero / unit | PascalCase, tanpa simbol (`Sakon&Ukon` → `SakonUkon`) | `PainRoninSamurai` |
| Class C++ | `Classes/Core/Shinobi/<Nama>.hpp`, nama class = nama unit | `class MetalLee : public GenericShinobi` |
| Frame / Mon / Projectile | prefix `{Hero}_` agar tidak bentrok di cache global | `MetalLee_Idle_01`, `MetalLeeBgFr` |
| Audio | `{Hero}/<Nama>_<jenis>.ogg`, ASCII, case-exact | `Resources/Audio/Temari/Temari_Hurt.ogg` |
| Ikon skill | `Resources/UI/{Hero}_skill{1..5}.png` | `Ino_skill3.png` |

## 7. "File baru ini harus ditaruh di mana?"

| Jenis perubahan | Lokasi |
| :--- | :--- |
| class hero/form baru | `Classes/Core/Shinobi/<Nama>.hpp` |
| summon yang berjalan | `Resources/Unit/Kuchiyose/<Nama>/` + `Classes/Core/Kuchiyose/` |
| perilaku Mon efek/layar | `Classes/Core/Mon/` (turunan yang ada) |
| konstanta nama baru | `Classes/Enums/HeroEnum.h` (dan enum terkait) |
| data/tabel statis | `Classes/Data/` |
| layar/menu baru | `lua/ui/` (+ daftar di `init.lua`) |
| komponen UI C++ | `Classes/UI/` |
| protokol/jaringan | `Classes/Online/<layer>/` |
| tool/otomasi | `tools/` + test di `tools/tests/` |
| dokumentasi | `docs/` |
| rencana kerja / bukti | `NARSEN/docs/plans/` (di luar repo project) |

## 8. Batasan yang tidak boleh dilanggar

1. `Resources/` mengikuti loader: jangan pindahkan file atau mengubah nama tanpa update referensi.
2. Satu class per hero; form transform memakai class base-nya (`SageHashirama` → `Hashirama`).
3. Frame/Mon/Projectile/audio harus self-contained milik hero (tanpa meminjam sheet hero lain).
4. Semua perubahan `Resources/` atau `lua/` diakhiri `./narsen sync` (dilakukan otomatis oleh build).
5. `check --all` 0 error dan unit test lulus sebelum commit; release build wajib saat merge ke `main`.
