# Design Spec: Implementasi 8 Karakter Batch V11 & MWF (Plus Audit Hitbox, Frame, & NSWOS UI)

**Tanggal:** 2026-12-07  
**Pendekatan Terpilih:** Pendekatan 1 (Bertahap: Batch V11 → Batch MWF → Audit Hitbox/Frame/Balance → NSWOS UI & Ikon Skill → Verifikasi & Build)

---

## 1. Tujuan, Keputusan Desain, & Batasan Keras

### Tujuan & Keputusan yang Sudah Disepakati
1. **Batch `Sprite Character V11`** (`/Users/zero/Downloads/1/Sprite Character V11`):
   * **Replace `Shisui`**: mengganti kit V5 sekarang dengan kit V11 (sumber slot `Tsunade.*`, 20 action + Susanoo stance `setBuff=18`).
   * **Replace `Suigetsu`**: mengganti kit stock sekarang dengan kit V11 (20 action + Water Form stance `setBuff=17`).
   * **Tambah `PainBreakArmor`** (*Pain Tendo Break Armor*) sebagai **form transform dari `Pain`**.
   * **Tambah `AssassinObito`** (*Assassin Obito - Red Night Blade*, sumber `Tobi.*`) sebagai **hero roster baru** di Page 5 (`CLASSIC`, baris 3 sebelah `ObitoWar` & `PainRoninSamurai`).
   * **Tambah `Hizashi`** (*Hizashi Hyuga*, sumber `Element/Neji.*`) sebagai **hero roster baru** di Page 4 (`KONOHA III`, mengisi 1 slot kosong terakhir di kolom 8).
2. **Batch `mwf_senki_fixed_extracted`** (`/Users/zero/Projects/NARSEN/raw_assets/mwf_senki_fixed_extracted`):
   * **Tambah `SaradaAdult`** (sumber `_raw_assets/Unit/Ninja/Sarada2`) sebagai **form transform dari `Sarada`**.
   * **Tambah `MitsukiTBV`** (sumber `_raw_assets/Unit/Ninja/Gaara`) sebagai **form transform dari `Mitsuki`**.
   * **Tambah `Delta`** (sumber `_raw_assets/Unit/Ninja/Yamato`) sebagai **hero roster baru** di Page 6 (`EXTRA CHARACTERS`): memperluas section `KARA & SHINJU` dari 5 menjadi 6 kolom untuk menampung `Delta`, dan section `TWO BLUE VORTEX` menempati 2 kolom terakhir (`HimawariTBV`, `_None`).
3. **Trigger Transform Base (Opsi A):**
   * `Pain → PainBreakArmor`, `Sarada → SaradaAdult`, dan `Mitsuki → MitsukiTBV` tetap mengeksekusi animasi & damage **Ougi 2 (`skill05`) base** secara penuh, lalu memicu `<e type="setTransform">` pada bagian akhir `skill05` (pola `NarutoHokage → NarutoBaryon`).
4. **Mekanik Khusus yang Ditetapkan:**
   * **Delta (`skill05`):** **Pertahankan `setCommand: setDead`** pada akhir `skill05` (`Delta.hpp` memakai guard AI khusus ala `Guy.hpp`/`Danzo.hpp` agar COM tidak asal bunuh diri saat HP penuh atau di luar momen kill-trade/darurat).
   * **Shisui (Susanoo `setBuff=18`, 15 dtk) & Mitsuki TBV (Sage Mode `setBuff=17`, 12 dtk):** Gunakan **Mode Transformasi Ougi Penuh** (membaca slot posisi 17/18/19 `skillSPC1..3Array` untuk `Idle`/`Walk`/`nAttack`, ditambah `_isArmored = true`, bonus `+5000 DEF`, serta mengunci tombol skill 1–4 & Ougi via `_isOnlySkillLocked = true` dan `lockOugisButtons()` selama durasi aktif).
   * **Hizashi (`skill01` `hsBuff`):** Aktifkan **Super Armor (`_isArmored = true` + label HUD `DEF+`)** di [CharacterBase.cpp](file:///Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul/projects/NarutoSenki/Classes/CharacterBase.cpp#L2720-L2731) untuk `HeroEnum::Hizashi` menyamai `HeroEnum::Neji`.
5. **Cakupan Aset Visual UI & Ikon Skill:**
   * `Shisui` dan `Suigetsu`: **pertahankan seluruh potret NSWOS lama** (`sel`, `half`, `head`, `slain`, `small`, `CutIn`) karena kostumnya sudah sesuai dengan sprite V11; **regenerate hanya 5 ikon skill (`*_skill1..5.png`)** mengikuti jurus V11 yang baru.
   * 6 hero/form baru (`PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`): buat penuh **6 aset potret NSWOS UI + 5 ikon skill** mengikuti aturan proyek (`§2`, `§3.4`, `§3.5`).
6. **Audit Hitbox & Frame Wajib:** Verifikasi setiap hitbox dan setiap frame di seluruh action (termasuk `nAttack`, `skill01..05`, stance `skill10..12`, serta `Mon`/`Projectile` turunannya) untuk kedelapan karakter.

### Non-Goals & Batasan Keras (`AGENTS.md`)
* **Dilarang menyalin aset mentah langsung ke `Resources/`**: seluruh unit wajib masuk lewat `./narsen import` menggunakan paket scratch ter-stage (`--replace` hanya untuk `Shisui` dan `Suigetsu`).
* **Dilarang menghidupkan kembali UI Legacy** (`Resources/Select/`, `Record/`, `Result/`, `Report/`, `Ougis/`, `*_font.png`). Nama karakter didaftarkan lewat `lua/class/HeroDisplayConfig.lua`.
* **Dilarang memakai `mwf_senki_fixed_extracted/_raw_assets/NewHalf/*`** (`Sarada2_half`, `Gaara_half`, `Yamato_half`) secara langsung sebagai potret NSWOS karena gambar tersebut memiliki bar stat & badge huruf `S` tertanam.
* **Aturan Web Search First (`§3.4`)**: Untuk 6 karakter baru (`PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`), pencarian artwork 2D anime transparan wajib lewat `search_web` terlebih dahulu; jika tidak ditemukan render yang cocok dan bersih, **wajib meminta konfirmasi user** sebelum generate potret di ChatGPT.
* **Strict Scope**: Dilarang mengubah/merender ulang karakter lain di `Resources/UI/NSWOS/hero` (`build_nswos_ui.py --heroes ...` wajib memakai daftar target eksplisit).

---

## 2. Pendekatan yang Dipertimbangkan

| Pendekatan | Ringkasan | Trade-off | Keputusan |
| :--- | :--- | :--- | :--- |
| **1. Bertahap: V11 → MWF → Audit Hitbox/Frame → UI & Ikon Skill → Verifikasi** | Selesaikan import, wiring C++/Lua, audit hitbox/frame, dan balance untuk Batch V11 terlebih dahulu, disusul Batch MWF; setelah XML & frame puncak in-game stabil, baru proses potret NSWOS & generate 8 set ikon skill | Kesalahan antar-paket terisolasi per gelombang; frame puncak jurus dari hasil import siap dipakai kolase SOP `§3.5`; 1x release build final di akhir | **Dipilih** |
| **2. UI & Ikon Skill Dikerjakan Duluan** | Buat semua potret dan ikon skill sebelum import XML | Tidak ada frame puncak in-game hasil import untuk kolase SOP `§3.5` dan berisiko tidak sinkron dengan hasil mapping slot akhir | Ditolak |
| **3. Import 8 Unit + UI dalam Satu Langkah Besar** | Jalankan seluruh import & UI tanpa checkpoint antar batch | Menggabungkan bug multi-plist `Pain`, stance `Shisui`/`MitsukiTBV`, fix PNG 1 px `Gaara_Skill`, dan 6 unit UI dalam satu debug cycle menyulitkan isolasi error | Ditolak |

---

## 3. Arsitektur & Rincian Per Fase

### Peta Identitas Karakter & Penempatan

| Sumber | Hero ID | Tipe | Transform / Slot Roster (`basic.lua`) | Class C++ |
| :--- | :--- | :--- | :--- | :--- |
| V11 `Shisui/` (`Tsunade.*`) | `Shisui` | Replace roster | Tetap Page 3 col 7 (`LEGENDS`) | `Shisui` (Mode Transformasi Ougi Penuh `setBuff=18` dari `skillSPC1..3Array`, `+5000 DEF`, Super Armor, kunci skill) |
| V11 `Suigetsu/` | `Suigetsu` | Replace roster | Tetap Page 2 col 6 (`TEAM TAKA`) | `Suigetsu` (pertahankan `changeAction` `setBuff=17`, sesuaikan damage stance bila perlu) |
| V11 `Pain Tendo Break Armor/` | `PainBreakArmor` | Transform form | Transform dari `Pain` (akhir `Pain::skill05`) | `Pain` (`GenericShinobi`) |
| V11 `Assassin Obito (Red Night Blade)/` (`Tobi.*`) | `AssassinObito` | New roster | Page 5 row 3 col 3 (`CLASSIC`, sebelah `PainRoninSamurai`) | `AssassinObito` (`GenericShinobi`) |
| V11 `Hizashi Hyuga/` (`Element/Neji.*`) | `Hizashi` | New roster | Page 4 row 3 col 8 (`KONOHA III`, slot kosong terakhir) | `Hizashi` (`GenericShinobi`) |
| MWF `_raw_assets/.../Sarada2/` | `SaradaAdult` | Transform form | Transform dari `Sarada` (akhir `Sarada::skill05`) | `Sarada` (jaga agar stance `skill10` hanya aktif untuk base `Sarada`) |
| MWF `_raw_assets/.../Gaara/` | `MitsukiTBV` | Transform form | Transform dari `Mitsuki` (akhir `Mitsuki::skill05`) | `Mitsuki` (Mode Transformasi Ougi Penuh Sage `setBuff=17` khusus `MitsukiTBV`, `skillSPC1..3Array`) |
| MWF `_raw_assets/.../Yamato/` | `Delta` | New roster | Page 6 row 3 col 6 (`KARA & SHINJU` 6 kolom, `TWO BLUE VORTEX` 2 kolom) | `Delta` (suicide Ougi 2 `setDead` dengan guard AI khusus `aiEngageHero` ala `Guy`/`Danzo`) |

---

### Fase 1 — Batch V11 (`Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`)

1. **Staging & Import Paket V11:**
   * Gunakan folder scratch per unit agar `./narsen import` hanya membaca aset milik unit target, mengonversi audio non-Ogg (seperti `.mp3`/`.wav`/`.m4a` di `Shisui/Audio/` atau spasi nama file `Masuk Air.ogg` di `Suigetsu`), dan menormalkan XML ke `<unit>`.
   * **`Shisui` (`--replace`)**: stage `Tsunade.plist/.png/.xml`, `Tsunade_Skill.plist/.png`, `Mons/{CaiDi,Jibaku,Tuji}.xml`, `Bullet/{Left,Mid,Right,Primitip}.xml`, `Audio/`. Pastikan seluruh `Mon` memiliki `<p type="behaviour">` eksplisit (`Effect` / behaviour valid sesuai engine; bebas `mon-default-ai`).
   * **`Suigetsu` (`--replace`)**: stage `Suigetsu/Suigetsu.*`, `Suigetsu_Skill.*`, `Mon/{Suigetsu_Water,Suigetsu_Water2}.xml`, `Bullet/Suigetsu_Spark.xml`, `Audio/`. Pastikan `Mon` punya `<p type="behaviour">` yang tepat.
   * **`PainBreakArmor`**: paket sumber menyimpan frame pada 3 sheet (`Pain/Pain.plist`, `Nagato/Nagato.plist`, `Skills/Pain_Skill.plist`). Gabungkan ketiga pasang `.plist/.png` + `Pain/Pain.xml` + `Audio/PainbSsr` (plus fallback audio Intro/Ougis dari `Pain` bila paket tidak membawa `Pain_ougis.ogg`) ke paket scratch lalu import dengan `--max-actions PainBreakArmor:13` (karena `skill06..10` kosong) dan sanitasi HP `999999999`. Tambahkan `<e type="setTransform">0</e>` (atau nilai durasi standar transform di engine, verifikasi konvensi pada `NarutoHokage.xml`) di akhir `Pain.xml` `skill05`.
   * **`AssassinObito`**: stage `Tobi.plist/.png/.xml` + `Audio/` dan import dengan `--max-actions AssassinObito:13` untuk membuang `skill10` yang merujuk 6 frame hilang (`Tobi_Skill10_01..06.png`).
   * **`Hizashi`**: stage `Element/Neji.*`, `Element/Skills/Neji_Skill.*`, `Element/Monster/Hasan.xml`, `Element/Bullet/{Byakugan,Flash}.xml`, dan `Audio/`. Pertahankan `skill01` `hsBuff` dan perluas pengecekan `HeroEnum::Neji` menjadi `HeroEnum::Neji || HeroEnum::Hizashi` di `CharacterBase.cpp` (tooltip `DEF+`, aktifkan `_isArmored = true`, serta path reset buff). Pastikan `Hasan`, `Byakugan`, dan `Flash` di-rename/prefix ke namespace `Hizashi` dan memiliki `behaviour` yang valid (`Mon`).
2. **Perubahan Kode C++ & Lua (Batch V11):**
   * **`Classes/Core/Shinobi/Shisui.hpp`**: implementasikan Mode Transformasi Ougi Penuh Susanoo (`_skillChangeBuffValue == 18`, 15 dtk) memakai `skillSPC1..3Array` (aksi posisi 17/18/19 dari V11). Selama aktif: `_defense += 5000`, `_isArmored = true`, `_isOnlySkillLocked = true`, `lockOugisButtons()`, `setBuffEffect("tBuff")`, nilai serangan & range terikat ke `skill12` XML (`getSpcAttackValue3()`/`_spcAttackRangeX3`/`_spcAttackRangeY3`), serta cleanup aman pada `setActionResume()`, `resumeAction()`, `setID()`, dan `dead()`. Note: jangan menurunkan `SusanooShinobi` mentah-mentah karena `SusanooShinobi` memetakan indeks `skillSPC4/3/2` sedangkan paket V11 memakai `skillSPC1/2/3`.
   * **`Classes/Core/Shinobi/Suigetsu.hpp`**: verifikasi `changeAction()` (`_isArmored = true`, `skillSPC1..3Array`) terhadap kit V11 (`skill10..12`); sesuaikan `setNAttackValue` bila angka lama `1960` melanggar kurva balance atau membuat `skill12` (`attackValue=0` di sumber) tidak sinkron.
   * **`Classes/CharacterBase.cpp`**: perluas kondisi `hsBuff` (`Neji` → `Neji || Hizashi`) untuk Super Armor (`_isArmored`) dan teks buff `DEF+`.
   * **`Classes/Enums/HeroEnum.h`, `Classes/Core/Shinobi/{AssassinObito,Hizashi}.hpp`, `Classes/Core/Provider.hpp`, `Classes/Data/UnitDefines.h`**: daftarkan `PainBreakArmor`, `AssassinObito`, `Hizashi` (`kHeroList` hanya untuk hero selectable roster: `AssassinObito`, `Hizashi`; `PainBreakArmor` bukan hero select).
   * **`Classes/Data/CharacterRegistry.h`**: tambahkan mapping `getTransformTarget("Pain") -> "PainBreakArmor"` & `getBaseCharacter("PainBreakArmor") -> "Pain"`; tambahkan `CUSTOM_HEROES` sesuai konvensi.
   * **`Classes/LoadLayer.cpp` & `tools/narsen_lint.py` (`PRELOAD_EXTRAS`)**: tambahkan cabang preload & unload sheet `PainBreakArmor` saat hero match adalah `Pain`.
   * **`lua/class/basic.lua`, `lua/class/HeroDisplayConfig.lua`, `lua/utils/utils.lua`, `lua/ui/SkillLayer.lua`, `lua/ui/SelectButton.lua`**: pasang slot `Hizashi` & `AssassinObito`, tambah transform `['Pain'] = 'PainBreakArmor'` di `SkillLayer.lua`, daftarkan kanji/name di `HeroDisplayConfig.lua`, serta cek alias intro audio bila perlu.

---

### Fase 2 — Batch MWF (`SaradaAdult`, `MitsukiTBV`, `Delta`)

1. **Staging dari `_raw_assets/` (Wajib agar Pivot/Offset Utuh):**
   * **`SaradaAdult`**: ambil `_raw_assets/Unit/Ninja/Sarada2/*` (atlas + XML), `Mon/{Raiton01,Raiton02,Raiton03,Raiton04,SaradaScr,SandBall}.xml`, dan seluruh file audio yang direferensikan oleh `Sarada2.xml` serta `Mon` terkait (dari `Audio/Sarada2`, `Audio/SaradaTBV*`, `Audio/AdultBoruto`, `Audio/Ougis`). Import dengan `--max-actions SaradaAdult:13` (karena `skill10..12` di `Sarada2.xml` memiliki 0 frame). Tambahkan `<e type="setTransform">` di akhir `Sarada.xml` `skill05`.
   * **`MitsukiTBV`**: ambil `_raw_assets/Unit/Ninja/Gaara/*` (atlas + XML), `Mon/{SandWave,BugTomado}.xml`, `Projectile/SageMitsukiAura.xml`, dan seluruh audio yang direferensikan (`Audio/CharGaaraAdult`, `Audio/Ouga`/`Ougis`, `Audio/Effect` terkait — cek apakah ada audio yang tidak eksis di `_raw_assets` agar tidak fail `audio-missing`). **Perbaikan atlas wajib sebelum import:** di scratch copy, lebarkan `Gaara_Skill.png` dari `332x281` ke `333x281` (padding transparan 1 px di tepi kanan) atau sesuaikan `textureRect` 2 frame ujung `Gaara_Aura_03`/`Gaara_Aura_06` agar tidak out-of-bounds. Import penuh 20 action (mendukung `skill05` `setBuff=17` + 3 `skill10` stance Sage Mode). Tambahkan `<e type="setTransform">` di akhir `Mitsuki.xml` `skill05`.
   * **`Delta`**: ambil `_raw_assets/Unit/Ninja/Yamato/*`, seluruh `Mon`/`Projectile` bila ada, dan `Audio/Delta/*` + `Audio/Effect/*` yang direferensikan `Yamato.xml`. Import 13 action dan pertahankan `<e type="setCommand">setDead</e>` di akhir `skill05`.
2. **Perubahan Kode C++ & Lua (Batch MWF):**
   * **`Classes/Core/Shinobi/Sarada.hpp`**: jaga agar Sharingan stance (`_skillChangeBuffValue == 17`) dan `skillSPC1Array` **hanya aktif ketika `_heroName == HeroEnum::Sarada`** (reset stance di `setID` saat transform ke `SaradaAdult` agar `SaradaAdult` memakai `nAttack` miliknya sendiri tanpa crash atau salah animasi).
   * **`Classes/Core/Shinobi/Mitsuki.hpp`**: implementasikan **Mode Transformasi Ougi Penuh Sage Mode** (`_skillChangeBuffValue == 17` khusus saat `_heroName == HeroEnum::MitsukiTBV`, 12 dtk) menggunakan `skillSPC1..3Array` dari tiga `skill10` (`Idle`/`Walk`/`aAttack` + `SageMitsukiAura`), lengkap dengan `_isArmored = true`, bonus `+5000 DEF`, `_isOnlySkillLocked = true`, `lockOugisButtons()`, dan cleanup aman pada `setActionResume()` / `resumeAction()` / `setID()` / `dead()`; pastikan tidak memengaruhi base `Mitsuki`.
   * **`Classes/Core/Shinobi/Delta.hpp`, `HeroEnum.h`, `Provider.hpp`, `UnitDefines.h`, `CharacterRegistry.h`**: daftarkan `SaradaAdult`, `MitsukiTBV`, dan `Delta`, serta mapping transform `Sarada ↔ SaradaAdult` dan `Mitsuki ↔ MitsukiTBV`. Pada `Delta.hpp`, override `aiEngageHero()` agar COM hanya memakai `OUGIS2` (`setDead`) pada kondisi kill-trade/HP rendah kritis (pola `Guy.hpp`/`Danzo.hpp`), bukan setiap cooldown siap.
   * **`Classes/LoadLayer.cpp` & `PRELOAD_EXTRAS`**: tambah cabang preload & unload sheet `SaradaAdult` (saat hero `Sarada`) dan `MitsukiTBV` (saat hero `Mitsuki`).
   * **`lua/class/basic.lua`, `HeroDisplayConfig.lua`, `utils.lua`, `SkillLayer.lua`**: masukkan `Delta` ke Page 6 (`KARA & SHINJU` lebar 6 kolom, `TWO BLUE VORTEX` col 6 lebar 2), tambah transform `Sarada -> SaradaAdult` & `Mitsuki -> MitsukiTBV` di `SkillLayer.lua`, dan daftarkan metadata nama/kanji.

---

### Fase 3 — Audit Lengkap Hitbox, Frame, Mon/Projectile Behaviour, AI, & Balance (Seluruh 8 Karakter)

Untuk memenuhi syarat verifikasi ketat pada setiap skill **termasuk `nAttack`** bagi kedelapan unit (`Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`):

1. **Verifikasi Frame & Pivot:**
   * Periksa urutan frame pada `Idle`, `Walk`, `Hurt`, `AirHurt`, `KnockDown`, `Float`, `Dead`, `nAttack`, `skill01..05`, dan `skill10..12` (tidak ada frame nyasar/tertukar, siklus kaki `Walk` lolos `walk-speed` 0.10 s/frame, `Dead` selesai rapi).
   * Verifikasi `attackRangeY` di `Idle` sesuai tinggi sprite agar HP bar tidak menimpa kepala/badan (`stat-sanity`).
   * Verifikasi `pivot-drift = 0` dan `setDelay` masuk akal (tidak ada efek/karakter tertahan terlalu lama atau pose `KnockDown` tetap berdiri).
   * Render contact sheet atau periksa frame kunci (`Idle`, `nAttack` hit frame, `skill01..05` impact frame) secara visual untuk memastikan tidak ada animasi putus/terpotong.
2. **Verifikasi Hitbox (`nAttack` + `skill01..05` + `skill10..12` + `Mon`/`Projectile`):**
   * Audit seluruh `<e type="setAttackBox">` dan `<e type="setMon">`/`<e type="setBullet">`:
     * Pastikan nilai `setAttackBox` dikenali engine `CharacterBase.cpp` (waspadai tipe asing seperti **`bl_hit`** pada `Sarada2`, `Gaara`, dan `Yamato` — bila tidak ada cabang efek/hit handler di `CharacterBase.cpp`, map ke hit type standar yang setara di engine atau tambahkan penanganannya; konfirmasi perilaku pada `CharacterBase::setDamage`).
     * Audit pola spam `setAttackBox` berlebihan (seperti `Sarada2` yang memiliki 27 box di `nAttack` dan 50 `s_hit` di `skill05`) agar total hit & damage per cast wajar sesuai animasi serangan nyata (1–N pukulan visual, bukan 1 box tiap tick).
     * Audit `attackType` (`nAttack`/`aAttack`/`cAttack`/`oAttack`/`abAttack`/`acAttack`/`fAttack`/`cBuff`/`hsBuff`) serta `attackRangeX` / `attackRangeY` pada karakter maupun entity `Mon`/`Projectile` agar jangkauan hitbox sejalan dengan jangkauan visual sprite (termasuk memeriksa tidak ada hitbox global `>= 1000` atau `attackValue = 0` tak disengaja pada serangan damage).
     * Verifikasi kelas `Mon`/`Projectile` (`MonProvider.hpp`, `BulletProvider.hpp`, `behaviour`) bebas `mon-default-ai` dan `mon-no-end` (efek sekali jalan wajib `Effect` + `setDetonation`).
3. **Balance & AI Profile:**
   * Daftarkan unit/form baru (`PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`) dan perbarui status form (`Pain`, `Sarada`, `Mitsuki` pindah ke `two_form_base`) di `tools/balance.py` `HEROES` (`one_form` / `two_form_base` / `two_form_final`). Untuk `Shisui` dan `MitsukiTBV` (yang Ougi 2-nya mode transformasi `cBuff`), pastikan `tools/balance.py` menghitung DPS wujud buff (`skill12`) sebagai nilai Ougi 2 (`BUFF_TRANSFORM_ATTACK` atau konfigurasi sejenis), dan untuk `Delta` pertimbangkan sifat suicide Ougi 2 (`setDead`) saat membandingkan batas kurva `one_form`.
   * Jalankan `python3 tools/balance.py --fit <Hero>` per target dan review hasil akhir (`python3 tools/balance.py`), termasuk mengecek `Suigetsu::changeAction` damage stance & `nAttack`.
   * Regenerasi `Classes/Data/AiProfiles.h` lewat `python3 tools/ai_profile.py` (memastikan `test_ai_profile.py` lulus dan COM memakai skill jarak/combo/stance dengan benar).

---

### Fase 4 — Aset Visual UI NSWOS & Regenerasi Ikon Skill (`§2`, `§3.4`, `§3.5`)

1. **Pencarian Artwork 2D Anime (`search_web` First):**
   * Cari render 2D anime cel-shaded transparan berkualitas tinggi (DeviantArt / *Naruto Online* / *Naruto Mobile* / *Ultimate Ninja*) yang **kostumnya cocok dengan sprite battle** untuk 6 unit/form baru:
     1. **Pain Tendo Break Armor** (jubah Akatsuki robek/rusak sesuai sprite battle V11)
     2. **Assassin Obito (Red Night Blade)** (topeng merah/kostum Ungu-Hitam bersenjata pedang sesuai sprite V11)
     3. **Hizashi Hyuga** (rambut panjang ikat kepala/tanda kutukan Hyuga + jubah putih-gelap sesuai sprite V11)
     4. **Sarada Adult** (jaket merah-hitam bahu terbuka + kacamata merah sesuai sprite `Sarada2`)
     5. **Mitsuki TBV** (atasan hitam-garis biru muda + gaya rambut lebih panjang sesuai sprite `Gaara`)
     6. **Delta** (rambut pirang bergelombang + gaun teal/hijau biru Kara sesuai sprite `Yamato`)
   * Bila untuk karakter tertentu tidak ditemukan render 2D bersih di web, **berhenti untuk meminta izin user** sebelum generate potret via ChatGPT (`AGENTS.md` §3.4) dengan upload referensi sprite/artwork.
2. **Build & Kalibrasi Potret NSWOS (`PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`):**
   * Simpan artwork bersih ke `raw_assets/branding/heroes/<Hero>.png`.
   * Build potret lewat `python3 tools/build_nswos_ui.py --heroes PainBreakArmor,AssassinObito,Hizashi,SaradaAdult,MitsukiTBV,Delta` (`sel`, `half`, `head`, `slain`, `small`) — buat `Resources/Gears/` sementara hanya bila diperlukan skrip (`§12 #27`) lalu hapus lagi.
   * Kalibrasi mata `tools/user_hero_faces.json` `[ex, ey, s, "heroes"]` dan generate `Resources/OugisNSWOS/<Hero>_CutIn.png` via `tools/nswos_user_cutin.py`.
   * Verifikasi contact sheet seluruh `hero/sel`, `hero/half`, `hero/head` (target mata `(118, 98)` SoT Naruto), `hero/slain`, `result/small`, dan `CutIn` bersanding dengan `Naruto` SoT.
   * **Pertahankan seluruh potret NSWOS milik `Shisui` dan `Suigetsu` tanpa diubah.**
3. **Pembuatan 8 Set Ikon Skill (`Resources/UI/<Hero>_skill1..5.png`, `176x176`) sesuai SOP `§3.5`:**
   * Target: `Shisui`, `Suigetsu`, `PainBreakArmor`, `AssassinObito`, `Hizashi`, `SaradaAdult`, `MitsukiTBV`, `Delta`.
   * Untuk setiap hero:
     1. Ekstrak frame puncak `skill01..05` hasil import Fase 1–2.
     2. Susun kolase referensi berlabel `S1..S5` + contoh Style UI Skill resmi game (`*_skill*.png`).
     3. Generate sheet 5 ubin horizontal (`2172x724`, latar putih `#FFFFFF`, 2D cel-shaded anime murni VFX jurus/senjata, **tanpa** wajah/badan/ring/teks) melalui ChatGPT `Project > Narsen` dengan deskripsi detail jurus spesifik per slot.
     4. Potong & pasang ring resmi NSWOS menggunakan `python3 tools/make_skill_icons.py <Hero> <raw_sheet> --slots 1,2,3,4,5`, lalu inspeksi visual tiap file output.

---

### Fase 5 — Verifikasi Akhir & Build APK

1. Jalankan `./narsen sync`.
2. Jalankan `./narsen check <Hero> --strict` untuk semua unit terdampak (`Shisui`, `Suigetsu`, `Pain`, `PainBreakArmor`, `AssassinObito`, `Hizashi`, `Sarada`, `SaradaAdult`, `Mitsuki`, `MitsukiTBV`, `Delta`) — wajib `0 error(s), 0 warning(s)`.
3. Jalankan `./narsen check --all` — wajib `0 error(s), 0 warning(s)` (tidak menambah entri baru ke `tools/lint_allowlist.toml`).
4. Validasi sintaks Lua (`luac -p` seluruh `.lua` yang disentuh).
5. Jalankan unit test tooling (`python3 -m unittest discover -s NarutoSenki-Blacksoul/projects/NarutoSenki/tools/tests`) serta C++ tests (`tools/tests/online`) dan `python3 tools/balance.py`.
6. Build APK (`./narsen build --debug` dan/atau `./narsen build --release` bila merge ke `main`, laporkan ukuran & SHA-256) serta lakukan smoke test gameplay bila diminta/diperlukan.

---

## 4. Yang Diserahkan ke Implementer (Builder)
* Lokasi/struktur folder scratch sementara sebelum pembersihan akhir (`raw_assets/scratch_*` atau di luar repo).
* Nilai pasti `cd`, pembagian multi-hit damage `attackValue` saat merapikan `setAttackBox` duplikat, dan `--fit` di `tools/balance.py` (selama mematuhi kurva ±25% & batas cooldown `§13`).
* Koordinat pasti `[ex, ey, s, "heroes"]` di `tools/user_hero_faces.json` setelah kalibrasi visual contact sheet terhadap SoT Naruto.
* Penyesuaian minor nama file audio agar ASCII & case-exact sesuai `Audio/list.xml`.
