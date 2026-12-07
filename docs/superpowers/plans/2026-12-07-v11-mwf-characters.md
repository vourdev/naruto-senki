# Implementasi 8 Karakter V11 & MWF Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans (Native method requested by user; execute sequentially with final review) or superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Mengimplementasikan 8 karakter dari batch `Sprite Character V11` (`Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`) dan batch `mwf_senki_fixed_extracted` (`SaradaAdult`, `MitsukiTBV`, `Delta`), lengkap dengan audit hitbox & frame per skill/`nAttack`, UI NSWOS, dan regenerasi 8 set ikon skill.

**Architecture:** Seluruh aset unit di-stage ke folder scratch bersih terlebih dahulu lalu di-import lewat `./narsen import` agar konversi XML, repack MaxRects `<=2048`, transcode Ogg, dan prefix global `CCSpriteFrameCache` konsisten. Setelah Batch V11 (Tugas 1–2) dan Batch MWF (Tugas 3–4) ter-wiring di C++/Lua, Tugas 5 memverifikasi seluruh hitbox, frame, `Mon`/`Projectile`, `balance.py`, dan `AiProfiles.h` sebelum Tugas 6 membangun potret NSWOS UI dan 8 set ikon skill sesuai SOP `AGENTS.md §3.4–3.5`.

**Tech Stack:** Cocos2d-x 2.2 (C++17), Lua (Cocos2d-x tolua++), Python 3 (`narsen` CLI, `narsen_lint.py`, `balance.py`, `ai_profile.py`, `build_nswos_ui.py`, `make_skill_icons.py`), Pillow.

**Spec:** `NarutoSenki-Blacksoul/docs/superpowers/specs/2026-12-07-v11-mwf-characters-design.md`

## Global Constraints

- DILARANG menyalin file XML/plist/png/audio karakter luar langsung ke `Resources/`; wajib lewat `./narsen import` (`AGENTS.md §9`).
- DILARANG membuat aset UI Legacy (`Resources/Select/`, `Record/`, `Result/`, `Report/`, `Ougis/`, `*_font.png`). Nama/kanji cukup di `lua/class/HeroDisplayConfig.lua` (`§2.B`, `§4`).
- `Pain`, `Sarada`, dan `Mitsuki` base tetap mengeksekusi Ougi 2 bawaannya lalu memicu `<e type="setTransform">40</e>` pada akhir `skill05` (Opsi A).
- `Shisui` (`setBuff=18`, 15 dtk) dan `MitsukiTBV` (`setBuff=17`, 12 dtk) menggunakan Mode Transformasi Ougi Penuh dari slot posisi 17/18/19 (`skillSPC1..3Array`), dengan Super Armor, `+5000 DEF`, serta skill/Ougi terkunci.
- `Delta` mempertahankan `<e type="setCommand">setDead</e>` pada akhir `skill05` dengan guard AI khusus di `Delta.hpp` agar COM tidak asal bunuh diri.
- `Hizashi` mengaktifkan Super Armor (`_isArmored = true` + label `DEF+`) lewat `hsBuff` di `Classes/CharacterBase.cpp` seperti `HeroEnum::Neji`.
- `Shisui` dan `Suigetsu` mempertahankan potret NSWOS yang sudah ada dan hanya me-regenerate `Resources/UI/<Hero>_skill1..5.png`.
- Untuk 6 unit/form baru, `search_web` wajib dilakukan sebelum meminta izin user apabila potret perlu digenerate via ChatGPT (`§3.4`), dan dilarang memakai `MWF/NewHalf/*` langsung karena tertempel stat bar & badge `S`.
- `build_nswos_ui.py` wajib dipanggil dengan `--heroes <daftar>` eksplisit agar potret hero lain di luar target tidak tersentuh (`§12 #34`).

## Review Focus

1. **`setAttackBox` asing (`bl_hit`) & spam hit pada XML MWF (`Sarada2`, `Gaara`, `Yamato`)**: Tipe hit tak dikenal di `CharacterBase.cpp` atau puluhan `setAttackBox` bertumpuk di `nAttack`/`skill05` harus dinormalkan agar damage & reaksi hit sesuai engine. *(Dipin ke Tugas 5 Step 1–2.)*
2. **Kebocoran state `Shisui` (`setBuff=18`) & `MitsukiTBV` (`setBuff=17`) saat mati, `setTransform`, atau `resumeAction`**: Lupa me-reset `_defense`, `_isArmored`, `_isOnlySkillLocked`, `unlockOugisButtons()`, atau kebocoran stance base `Sarada` ke `SaradaAdult` / `Mitsuki` ke `MitsukiTBV` memicu kebal permanen atau UI terkunci. *(Dipin ke Tugas 2 Step 3 & Tugas 4 Step 3.)*
3. **Sinkronisasi rantai transform (`setTransform 40`) di 5 titik**: Jika XML `skill05`, `CharacterRegistry.h`, `LoadLayer.cpp`, `PRELOAD_EXTRAS`, dan `SkillLayer.lua` tidak sinkron, unit menghilang atau gagal transform di battle. *(Dipin ke Tugas 2 Step 4 & Tugas 4 Step 4.)*
4. **COM `Delta` bunuh diri pada kondisi HP penuh (`setDead`)**: Tanpa override `aiEngageHero()`, `GenericShinobi` akan menembak `OUGIS2` kapan pun cooldown siap. *(Dipin ke Tugas 4 Step 3.)*
5. **Crop 1 px out-of-bounds `Gaara_Skill.png` (`332` vs `333`) & multi-plist `PainBreakArmor` / audio non-Ogg**: Tanpa perbaikan staging, frame `SageMitsukiAura` terpotong atau audio gagal dimuat di Android. *(Dipin ke Tugas 1 Step 1–2 & Tugas 3 Step 1–2.)*

---

### Task 1: Stage & Import Batch V11 (`Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`) + Base `Pain` Transform XML

**Files:**
- Scratch staging: `/Users/zero/Projects/NARSEN/raw_assets/_scratch_v11/` (temporary, dihapus di Tugas 7)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Shisui/*` (`--replace`)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Suigetsu/*` (`--replace`)
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/PainBreakArmor/*`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/AssassinObito/*`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Hizashi/*`
- Create/Update: `Resources/Unit/Mon/*`, `Resources/Unit/Projectile/*`, `Resources/Audio/*`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Pain/Pain.xml` (akhir `skill05`)

**Interfaces:**
- Produces: 5 unit folder + XML berformat `<unit>` di `Resources/Unit/Ninja/{Shisui,Suigetsu,PainBreakArmor,AssassinObito,Hizashi}/`, Mon/Projectile ter-namespace (`<Hero>...`), serta `Pain.xml` dengan `<e type="setTransform">40</e>` di akhir `skill05`.

- [ ] **Step 1: Verifikasi `--dry-run` & audit isi `Mon`/`Bullet`/`Audio` Batch V11**

Audit seluruh XML `Mon` & `Bullet` di `/Users/zero/Downloads/1/Sprite Character V11/{Shisui,Suigetsu,Pain Tendo Break Armor,Hizashi Hyuga}` serta periksa apakah `Pain Tendo Break Armor` punya audio Intro/Ougis atau meminjam dari `Pain`. Siapkan folder scratch `raw_assets/_scratch_v11/{shisui,suigetsu,pain_armor,assassin_obito,hizashi}` yang rapi (untuk `pain_armor`, satukan ketiga `.plist/.png` `Pain/Pain`, `Nagato/Nagato`, dan `Skills/Pain_Skill` agar terbaca satu paket). Pastikan semua `Mon` punya `<p type="behaviour">Effect</p>` atau behaviour valid.

- [ ] **Step 2: Jalankan `./narsen import` untuk masing-masing 5 unit V11**

```bash
./narsen import raw_assets/_scratch_v11/shisui --unit "Tsunade.xml=Shisui" --replace
./narsen import raw_assets/_scratch_v11/suigetsu --unit "Suigetsu/Suigetsu.xml=Suigetsu" --replace
./narsen import raw_assets/_scratch_v11/pain_armor --unit "Pain/Pain.xml=PainBreakArmor" --max-actions PainBreakArmor:13
./narsen import raw_assets/_scratch_v11/assassin_obito --unit "Tobi.xml=AssassinObito" --max-actions AssassinObito:13
./narsen import raw_assets/_scratch_v11/hizashi --unit "Element/Neji/Neji.xml=Hizashi"
```
Verifikasi setiap perintah sukses tanpa rollback (abaikan sementara warning registrasi C++/Lua yang akan dibereskan di Tugas 2). Cek `Resources/Audio/` & `Audio/list.xml` bebas duplikat/spasi/non-ASCII dan semua `.ogg` ber-header `OggS`.

- [ ] **Step 3: Tambahkan `<e type="setTransform">40</e>` pada akhir `skill05` di `Pain.xml`**

Baca 30 baris terakhir `skill05` di `Resources/Unit/Ninja/Pain/Pain.xml`, pertahankan semua event Ougi 2 & damage yang ada, dan tambahkan `<e type="setTransform">40</e>` sebelum frame terakhir berakhir mengikuti konvensi `NarutoHokage.xml`.

- [ ] **Step 4: Verifikasi cepat import Batch V11**

Jalankan:
```bash
python3 - <<'PY'
import xml.etree.ElementTree as ET
for h in ["Shisui", "Suigetsu", "PainBreakArmor", "AssassinObito", "Hizashi", "Pain"]:
    p = f"NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/{h}/{h}.xml"
    acts = ET.parse(p).getroot().findall("action")
    print(h, "actions=", len(acts), "last_skill05_events=", [e.attrib.get("type") for e in acts[12].find("frame").findall("e")])
PY
```
Expected: `Shisui` = 20, `Suigetsu` = 20, `PainBreakArmor` = 13, `AssassinObito` = 13, `Hizashi` = 13, dan `Pain` memiliki `setTransform` di `skill05`.

---

### Task 2: C++ Stance/Armor/Registration & Lua Wiring Batch V11

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Enums/HeroEnum.h`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/AssassinObito.hpp`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Hizashi.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Shisui.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Suigetsu.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Provider.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Data/UnitDefines.h`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Data/CharacterRegistry.h`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/CharacterBase.cpp:2720, 2924, 3183`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/LoadLayer.cpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/narsen_lint.py` (`PRELOAD_EXTRAS`)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/basic.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/HeroDisplayConfig.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/utils/utils.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SkillLayer.lua`

**Interfaces:**
- Produces: `HeroEnum::{PainBreakArmor, AssassinObito, Hizashi}`, `Shisui` Ougi 2 Susanoo full transform (`_skillChangeBuffValue == 18`), `Hizashi` `hsBuff` Super Armor, transform `Pain -> PainBreakArmor`.

- [ ] **Step 1: Daftarkan enum, provider, `UnitDefines.h`, `CharacterRegistry.h`, & `LoadLayer` untuk Batch V11**

Tambahkan `PainBreakArmor`, `AssassinObito`, `Hizashi` ke `HeroEnum.h` dan `CharacterRegistry::getCustomHeroes`. Daftarkan `AssassinObito` dan `Hizashi` di `kHeroList` (`UnitDefines.h`) serta `Provider.hpp`. Tambahkan mapping transform `Pain <-> PainBreakArmor` di `CharacterRegistry::getTransformTarget` / `getBaseCharacter`, dan tambahkan `loadFormOnSelectOrDefer(HeroEnum::PainBreakArmor)` (plus path unload & mirror `("deferred", "PainBreakArmor")` di `narsen_lint.py` `PRELOAD_EXTRAS`).

- [ ] **Step 2: Aktifkan `hsBuff` Super Armor untuk `Hizashi` di `CharacterBase.cpp`**

Pada `CharacterBase.cpp` baris 2720 (`describeActiveBuff`), 2924 (`setBuff`), dan 3183 (`disableBuff`), perluas kondisi `getName() == HeroEnum::Neji` menjadi `(getName() == HeroEnum::Neji || getName() == HeroEnum::Hizashi)`.

- [ ] **Step 3: Implementasikan Susanoo Mode Penuh di `Shisui.hpp`, verifikasi `Suigetsu.hpp`, & buat `AssassinObito.hpp`/`Hizashi.hpp`**

1. **`Shisui.hpp`**: Implementasikan `setID()`, `dead()`, `attack(ABType)`, `changeAction()`, `setActionResume()`, dan `resumeAction(float)` untuk `_skillChangeBuffValue == 18`:
   - `changeAction()`: guard `_skillChangeBuffValue == 18 && !_inSusanoo`; set `_inSusanoo = true`, `skillSPC1Array` -> `Idle` (5 fps), `skillSPC2Array` -> `Walk` (10 fps), `skillSPC3Array` -> `nAttack` (10 fps); `_defense += 5000`, `_isArmored = true`, `_isOnlySkillLocked = true`, `lockOugisButtons()`, `setBuffEffect("tBuff")`, simpan & ganti `nAttack` ke `_spcAttackValue3` / `_spcAttackRangeX3` / `_spcAttackRangeY3` (tambahkan cleanup penuh di `cleanupSusanooState()` pada `setActionResume()`, `resumeAction()`, `setID()`, `dead()`).
2. **`Suigetsu.hpp`**: Audit interaksi `changeAction()` (`setBuff=17`) dengan `skill10..12` hasil import V11; ganti angka hardcoded `1960` apabila perlu memakai `getSpcAttackValue3()` atau sesuaikan dengan `balance.py`.
3. **`AssassinObito.hpp` & `Hizashi.hpp`**: Turunan `GenericShinobi`.

- [ ] **Step 4: Wiring Lua (`basic.lua`, `HeroDisplayConfig.lua`, `utils.lua`, `SkillLayer.lua`)**

1. `basic.lua`: tempatkan `'Hizashi'` di Page 4 row 3 col 8 (`KONOHA III`), `'AssassinObito'` di Page 5 row 3 col 3 (`CLASSIC` sebelah `'PainRoninSamurai'`).
2. `SkillLayer.lua`: tambahkan `['Pain'] = 'PainBreakArmor'` ke `transformList`.
3. `HeroDisplayConfig.lua`: tambahkan `PainBreakArmor = 'Pain'` di `BaseAlias` serta entri kanji & nama untuk `PainBreakArmor`, `AssassinObito`, `Hizashi`.
4. `utils.lua`: daftarkan `Hizashi`, `AssassinObito`, `PainBreakArmor` pada tabel sprite/UI yang sesuai dengan `CUSTOM_HEROES`.

- [ ] **Step 5: Validasi C++/Lua & lint struktur Batch V11**

Run:
```bash
luac -p NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/basic.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/HeroDisplayConfig.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/utils/utils.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SkillLayer.lua
python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_preload.py -v
```
Expected: `luac -p` exit `0` dan `test_preload.py` PASS (tidak ada mismatch `LoadLayer.cpp` vs `PRELOAD_EXTRAS`).

---

### Task 3: Stage & Import Batch MWF (`SaradaAdult`, `MitsukiTBV`, `Delta`) + Base Transform XML

**Files:**
- Scratch staging: `/Users/zero/Projects/NARSEN/raw_assets/_scratch_mwf/` (temporary)
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/SaradaAdult/*`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/MitsukiTBV/*`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Delta/*`
- Create: `Resources/Unit/Mon/*`, `Resources/Unit/Projectile/*`, `Resources/Audio/*`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Sarada/Sarada.xml` (akhir `skill05`)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Resources/Unit/Ninja/Mitsuki/Mitsuki.xml` (akhir `skill05`)

**Interfaces:**
- Produces: Unit `SaradaAdult`, `MitsukiTBV` (20 action + `SageMitsukiAura`), `Delta` (13 action + `setDead` di `skill05`), serta `Sarada.xml` & `Mitsuki.xml` dengan `<e type="setTransform">40</e>` di akhir `skill05`.

- [ ] **Step 1: Stage paket MWF dari `_raw_assets/` & perbaiki `Gaara_Skill.png` 1 px**

1. **`sarada_adult`**: salin `_raw_assets/Unit/Ninja/Sarada2/*`, `_raw_assets/Unit/Mon/{Raiton01..04,SaradaScr,SandBall}.xml`, dan seluruh file audio yang direferensikan oleh ketujuh XML tersebut (`Audio/Sarada2`, `Audio/SaradaTBV*`, `Audio/AdultBoruto`, `Audio/Ougis`). Pastikan tiap `Mon` punya `<p type="behaviour">` eksplisit.
2. **`mitsuki_tbv`**: salin `_raw_assets/Unit/Ninja/Gaara/*`, `_raw_assets/Unit/Mon/{SandWave,BugTomado}.xml`, `_raw_assets/Unit/Projectile/SageMitsukiAura.xml`, dan audio yang direferensikan. **Wajib:** di salinan scratch, ubah ukuran kanvas `Gaara_Skill.png` dari `332x281` menjadi `333x281` (`RGBA` padding transparan 1 px di sisi kanan, dan perbarui `metadata.size` di `Gaara_Skill.plist` bila perlu) agar `Gaara_Aura_03` dan `Gaara_Aura_06` valid 100%.
3. **`delta`**: salin `_raw_assets/Unit/Ninja/Yamato/*` beserta seluruh file audio dari `_raw_assets/Audio/Delta/*` dan `Audio/Effect/*` yang direferensikan `Yamato.xml`.

- [ ] **Step 2: Jalankan `./narsen import` untuk Batch MWF**

```bash
./narsen import raw_assets/_scratch_mwf/sarada_adult --unit "Unit/Ninja/Sarada2/Sarada2.xml=SaradaAdult" --max-actions SaradaAdult:13
./narsen import raw_assets/_scratch_mwf/mitsuki_tbv --unit "Unit/Ninja/Gaara/Gaara.xml=MitsukiTBV"
./narsen import raw_assets/_scratch_mwf/delta --unit "Unit/Ninja/Yamato/Yamato.xml=Delta"
```
Verifikasi `MitsukiTBV` memiliki 20 action (`skill10`, `skill11`, `skill12` posisional untuk Sage Mode), `Delta` tetap menyimpan `<e type="setCommand">setDead</e>` di `skill05`, dan seluruh audio ter-transcode ke Ogg valid tanpa case collision.

- [ ] **Step 3: Tambahkan `<e type="setTransform">40</e>` pada akhir `skill05` di `Sarada.xml` dan `Mitsuki.xml`**

Baca 30 baris terakhir `skill05` di `Sarada.xml` dan `Mitsuki.xml`; pertahankan serangan/Mon Ougi 2 base, lalu tambahkan `<e type="setTransform">40</e>` sebelum penutup `</frame>` `skill05`.

---

### Task 4: C++ & Lua Wiring Batch MWF (`SaradaAdult`, `MitsukiTBV`, `Delta`)

**Files:**
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Enums/HeroEnum.h`
- Create: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Delta.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Sarada.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Shinobi/Mitsuki.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Core/Provider.hpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Data/UnitDefines.h`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Data/CharacterRegistry.h`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/LoadLayer.cpp`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/narsen_lint.py` (`PRELOAD_EXTRAS`)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/basic.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/HeroDisplayConfig.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/utils/utils.lua`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SkillLayer.lua`

**Interfaces:**
- Produces: `HeroEnum::{SaradaAdult, MitsukiTBV, Delta}`, transform `Sarada <-> SaradaAdult` & `Mitsuki <-> MitsukiTBV`, Sage Mode penuh `MitsukiTBV`, dan `Delta` suicide AI gate.

- [ ] **Step 1: Daftarkan enum, `Provider.hpp`, `UnitDefines.h`, `CharacterRegistry.h`, & `LoadLayer` untuk Batch MWF**

Tambahkan `SaradaAdult`, `MitsukiTBV`, `Delta` ke `HeroEnum.h` dan `CharacterRegistry::getCustomHeroes`; `Delta` ke `kHeroList` & `Provider.hpp`; mapping transform `Sarada <-> SaradaAdult` dan `Mitsuki <-> MitsukiTBV` di `CharacterRegistry` + `LoadLayer::loadFormOnSelectOrDefer` (dan unload) + `PRELOAD_EXTRAS`.

- [ ] **Step 2: Isolasi Sharingan Stance `Sarada.hpp` agar aman saat transform ke `SaradaAdult`**

Pada `Sarada.hpp`, batasi cabang Sharingan `cBuff == 17` di `attack()`, `changeAction()`, `setID()` hanya ketika `getName() == HeroEnum::Sarada` (panggil `unschedule(resumeAction)` dan reset `_skillChangeBuffValue = 0` di `setID()` saat masuk `SaradaAdult`).

- [ ] **Step 3: Implementasikan Sage Mode Penuh di `Mitsuki.hpp` & Suicide AI Gate di `Delta.hpp`**

1. **`Mitsuki.hpp`**: Ketika `getName() == HeroEnum::MitsukiTBV` dan `_skillChangeBuffValue == 17` (12 dtk):
   - `changeAction()` (guard `_inSageMode` agar tidak double-add DEF): `skillSPC1..3Array` -> `Idle`/`Walk`/`nAttack`, `_defense += 5000`, `_isArmored = true`, `_isOnlySkillLocked = true`, `lockOugisButtons()`, `setBuffEffect("tBuff")`, set serangan & range ke `_spcAttackValue3` / `_spcAttackRangeX3` / `_spcAttackRangeY3`; bersihkan penuh di `cleanupSageState()` pada `setActionResume()`, `resumeAction()`, `setID()`, dan `dead()`. Base `Mitsuki` tidak ikut terpengaruh.
2. **`Delta.hpp`**: Turunan `GenericShinobi` dengan override `aiEngageHero()`:
   - COM hanya mengeksekusi `attack(OUGIS2)` (`setDead`) bila target hero berada dalam jarak serangan (`<= 140px`) dan `(getHPPercent() <= 35 || (_mainTarget->getDEF() < 5000 && _mainTarget->getHPPercent() <= 55 && _isCanOugis2))`; di luar syarat itu, blokir auto-cast `OUGIS2` dan jalankan logika `GenericShinobi` / skill biasa agar COM tidak bunuh diri di HP penuh.

- [ ] **Step 4: Wiring Lua Batch MWF (`basic.lua`, `HeroDisplayConfig.lua`, `utils.lua`, `SkillLayer.lua`)**

1. `basic.lua`: pada Page 6 row 3, atur `'KashinKoji', 'Code', 'Deepa', 'Jura', 'OugaYatsume', 'Delta', 'HimawariTBV', _None` lalu perbarui `ns.RosterPages[6].sections` menjadi `{ row = 2, col = 0, cols = 6, label = 'KARA & SHINJU' }` dan `{ row = 2, col = 6, cols = 2, label = 'TWO BLUE VORTEX' }`.
2. `SkillLayer.lua`: tambahkan `['Sarada'] = 'SaradaAdult'` dan `['Mitsuki'] = 'MitsukiTBV'` di `transformList`.
3. `HeroDisplayConfig.lua` & `utils.lua`: tambahkan `BaseAlias`, entri kanji/nama `SaradaAdult`, `MitsukiTBV`, `Delta`, dan sinkronkan daftar custom hero.

- [ ] **Step 5: Verifikasi sintaks Lua & `test_preload.py`**

Run:
```bash
luac -p NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/basic.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/class/HeroDisplayConfig.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/utils/utils.lua NarutoSenki-Blacksoul/projects/NarutoSenki/lua/ui/SkillLayer.lua
python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_preload.py -v
```
Expected: exit `0` dan PASS.

---

### Task 5: Audit Lengkap Hitbox, Frame, Mon/Projectile Behaviour, Balance, & AI Profile (All 8 Heroes)

**Files:**
- Modify (sesuai temuan audit): XML di `Resources/Unit/Ninja/{Shisui,Suigetsu,PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta}/*.xml` dan `Resources/Unit/Mon/*` / `Projectile/*`
- Modify (jika `bl_hit` ditangani di engine atau dipetakan di XML): `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/CharacterBase.cpp` (hanya bila diperlukan)
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py` (`HEROES`, `BUFF_TRANSFORM_ATTACK`, penyesuaian `Sarada`/`Mitsuki`/`Pain` ke `two_form_base`)
- Regenerate: `NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/Data/AiProfiles.h` (via `python3 tools/ai_profile.py`)

**Interfaces:**
- Produces: XML hitbox & frame terverifikasi pada 8 karakter + `Mon`/`Projectile`, `balance.py` lolos semua kurva, `AiProfiles.h` ter-sinkron.

- [ ] **Step 1: Audit seluruh `setAttackBox`, tipe hit (`bl_hit`), spam box, dan `attackRangeX/Y` pada 8 unit + closure `Mon`/`Projectile`**

Jalankan inspeksi Python menyeluruh untuk memeriksa setiap action (`Idle`, `Walk`, `Hurt`, `AirHurt`, `KnockDown`, `Float`, `Dead`, `nAttack`, `skill01..05`, `skill10..12`) pada kedelapan karakter:
1. Periksa setiap nilai `setAttackBox` vs daftar yang ditangani di `CharacterBase.cpp` (konversi `bl_hit` pada `SaradaAdult`, `MitsukiTBV`, `Delta` ke hit type engine yang tepat, mis. `b_hit`/`c_hit`/`o_hit` sesuai animasinya).
2. Rapikan spam `setAttackBox` yang tidak wajar (seperti `SaradaAdult` `nAttack` 27 box / `skill05` 50 `s_hit`) sehingga tiap pukulan/serangan visual punya jumlah `setAttackBox` yang presisi tanpa multihit liar.
3. Periksa `attackRangeX` & `attackRangeY` pada karakter dan `Mon`/`Projectile` (tidak ada hitbox global `>= 1000`, `Idle` `attackRangeY` cukup di atas kepala, durasi `setBuff` `<= cd`, `Mon` punya `<p type="behaviour">` valid & diakhiri `setDetonation`).

- [ ] **Step 2: Inspeksi visual contact sheet frame (`nAttack`, `skill01..05`, `skill10..12`, `Hurt`..`Dead`) & cek `pivot-drift`/`walk-speed`**

Render contact sheet sementara di `scratch/` untuk frame kunci (`Idle`, `Walk`, `Hurt`, `KnockDown`, `Dead`, hit frame `nAttack` & `skill01..05` / `skill12`) tiap 8 karakter lalu verifikasi lewat `read_file` bahwa tidak ada badan terpotong, frame hilang, lompatan posisi, atau pose `KnockDown` berdiri. Pastikan frame puncak `skill01..05` disimpan rapi untuk dipakai kolase ikon skill di Tugas 6.

- [ ] **Step 3: Daftarkan kurva di `tools/balance.py`, jalankan `--fit`, & regenerasi `AiProfiles.h`**

1. Perbarui `HEROES` di `tools/balance.py`: `Pain`/`Sarada`/`Mitsuki` -> `two_form_base`, `PainBreakArmor`/`SaradaAdult`/`MitsukiTBV` -> `two_form_final`, `AssassinObito`/`Hizashi`/`Delta` -> `one_form`. Tambahkan `Shisui` dan `MitsukiTBV` ke `BUFF_TRANSFORM_ATTACK` (`skill12`).
2. Jalankan `python3 tools/balance.py --fit <Hero>` per hero baru/diubah lalu cek tabel `python3 tools/balance.py` (pastikan cooldown bulat dalam rentang aturan §13, HP base `<= 6500`, dan damage dalam `+-25%`).
3. Regenerasi AI profile:
   ```bash
   python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/ai_profile.py
   ```

- [ ] **Step 4: Jalankan `./narsen check <Hero> --strict` (mode kode/aset) & unit test `balance` / `ai_profile`**

```bash
python3 -m unittest NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_balance.py NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests/test_ai_profile.py -v
```
Expected: `test_balance.py` & `test_ai_profile.py` PASS.

---

### Task 6: NSWOS UI Art (`search_web` First + Kalibrasi) & 8 Set Ikon Skill (`SOP §3.4–3.5`)

**Files:**
- Create: `raw_assets/branding/heroes/{PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta}.png`
- Create: `raw_assets/branding/skill_icons/{Shisui,Suigetsu,PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta}_icons_raw.png`
- Modify: `NarutoSenki-Blacksoul/projects/NarutoSenki/tools/user_hero_faces.json`
- Create: `Resources/UI/NSWOS/hero/{sel,half,head,slain}/{PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta}.png`, `Resources/UI/NSWOS/result/small/*.png`, `Resources/OugisNSWOS/*_CutIn.png`
- Create/Update: `Resources/UI/{Shisui,Suigetsu,PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta}_skill1..5.png`

**Interfaces:**
- Consumes: Frame puncak `skill01..05` dari Tugas 5 Step 2.
- Produces: 6 set potret NSWOS UI terkalibrasi + 8 set ikon skill `176x176` lolos `check --strict`.

- [ ] **Step 1: Cari render 2D anime transparan lewat `search_web` untuk 6 karakter baru (`§3.4`)**

Cari artwork 2D anime cel-shaded transparan (DeviantArt / *Naruto Online* / *Naruto Mobile*) yang kostum & pose wajahnya sesuai sprite battle dan standar `§2.A` untuk: `PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`.
**Gate wajib:** Bila satu atau lebih karakter tidak ditemukan artwork 2D bersihnya via `search_web`, laporkan hasil pencarian ke user dan **minta izin user terlebih dahulu sebelum generate via ChatGPT** (`§3.4`).

- [ ] **Step 2: Generate/proses 6 set potret NSWOS, kalibrasi `user_hero_faces.json`, & buat CutIn**

1. Simpan artwork bersih ke `raw_assets/branding/heroes/<Hero>.png`.
2. Buat `Resources/Gears/` sementara jika skrip membutuhkan (`§12 #27`), lalu jalankan:
   ```bash
   python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/build_nswos_ui.py --heroes PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta
   ```
   (Hapus `Resources/Gears/` kosong setelahnya dan pastikan `git diff --stat -- Resources/UI/NSWOS/hero` tidak menyentuh hero lain, termasuk `Shisui` dan `Suigetsu`.)
3. Kalibrasi entri `[ex, ey, s, "heroes"]` pada `tools/user_hero_faces.json`, render ulang `head`, buat `Resources/OugisNSWOS/<Hero>_CutIn.png` via `tools/nswos_user_cutin.py`, dan verifikasi contact sheet (`sel`, `half`, `head` mata di `(118, 98)`, `slain`, `small`, `CutIn`) bersanding dengan `Naruto` SoT via `read_file`.

- [ ] **Step 3: Susun kolase & generate 8 set ikon skill mengikuti SOP `§3.5`**

Untuk masing-masing dari 8 target (`Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`):
1. Susun kolase referensi berlabel `S1..S5` (Style UI Skill resmi + frame puncak `skill01..05`).
2. Generate sheet 5 ubin (`2172x724`, `#FFFFFF`, 2D cel-shaded murni VFX/senjata tanpa karakter/ring/teks) via ChatGPT `Project > Narsen` (`ego-browser`), simpan ke `raw_assets/branding/skill_icons/<Hero>_icons_raw.png`.
3. Slice & pasang ring resmi NSWOS lewat `make_skill_icons.py <Hero> <raw> --slots 1,2,3,4,5`.
4. Inspeksi visual seluruh `Resources/UI/<Hero>_skill1..5.png` via `read_file` dan hapus file kolase sementara.

---

### Task 7: Final Full Verification, Cleanup, & APK Build

**Files:**
- Delete: `/Users/zero/Projects/NARSEN/raw_assets/_scratch_v11/`, `/Users/zero/Projects/NARSEN/raw_assets/_scratch_mwf/`, serta file preview/kolase sementara di `scratch/`

- [ ] **Step 1: Bersihkan folder scratch sementara & jalankan `./narsen sync`**

Hapus folder scratch staging sementara dan pastikan `Resources/Gears/` tidak tertinggal. Jalankan `./narsen sync`.

- [ ] **Step 2: Jalankan lint ketat per hero & `--all`**

```bash
for h in Shisui Suigetsu Pain PainBreakArmor AssassinObito Hizashi Sarada SaradaAdult Mitsuki MitsukiTBV Delta; do
  ./narsen check "$h" --strict
done
./narsen check --all
```
Expected: setiap hero `0 error(s), 0 warning(s)` dan `./narsen check --all` `0 error(s), 0 warning(s)` tanpa allowlist baru.

- [ ] **Step 3: Validasi seluruh Lua, Python tests, C++ online tests, & balance**

```bash
find NarutoSenki-Blacksoul/projects/NarutoSenki/lua -name "*.lua" -exec luac -p {} +
python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests -v
python3 NarutoSenki-Blacksoul/projects/NarutoSenki/tools/balance.py
```
(Juga kompilasi & jalankan C++ unit tests di `tools/tests/online` bila menyentuh kode bersama atau verifikasi akhir.) Expected: semua test PASS.

- [ ] **Step 4: Build APK (`--debug` / `--release`) & laporkan hasil terverifikasi**

Jalankan `./narsen build --release` (wajib saat menyiapkan merge/update `main`) hingga menghasilkan `narutosenki-release.apk`, lalu catat ukuran file dan checksum SHA-256 (`shasum -a 256`) sebelum melangkah ke review/emulator test bila diminta user.
