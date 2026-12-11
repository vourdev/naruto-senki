# Local Skill Visuals Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Backdrop ougi Mon hanya tampil di layar pemiliknya. Jejak air Tobirama Ronin muncul di kaki. Sasuke Rinnegan S1 membalik warna dunia game dan menjadikan target siluet, hanya di layar pemakainya.

**Architecture:**
- Satu helper di `CharacterBase` menentukan apakah sebuah unit milik pemain lokal (`currentPlayer` di perangkat ini).
- `ScreenBackdrop` memakai helper itu untuk menyembunyikan dirinya.
- Mon baru `AmenotejikaraEye` (behaviour untuk `SasukeRinneganRinneEye`) memakai helper yang sama untuk memasang efek inversi sepanjang umurnya.
- Bullet baru `GroundTrail` memperbaiki posisi spawn jejak air.

**Tech Stack:** C++ cocos2d-x 2.2 (header-only class `Classes/Core/...`), XML unit data, Python unittest static checks (`tools/tests`), `./narsen` lint/build.

**Spec:** `docs/superpowers/specs/2026-12-11-local-skill-visuals-design.md`

## Global Constraints
- Gameplay (hitbox, damage, durasi skill, sinkron online) tidak berubah. Yang berubah hanya visibilitas dan render.
- HUD (`HudLayer`) tidak pernah ikut terbalik.
- Hero/frame di luar PainRoninSamurai-backdrop-set, TobiramaRoninSamurai, dan SasukeRinnegan tidak disentuh. **DILARANG** mengubah `offset` frame (AGENTS §12 #17).
- Mon behaviour baru wajib terdaftar di `MonProvider::createByKey`; bullet baru di `BulletProvider::create`. `CharacterBase::setMon`/`setBullet` tidak boleh mendapat cabang nama baru (AGENTS §14.5).
- Efek Sasuke dimulai saat Mon `SasukeRinneganRinneEye` muncul dan berakhir saat Mon itu hilang (`setDetonation`/`onExit`). Tidak ada timer baru.
- Tanpa emulator (AGENTS §8.6). Commit/push hanya bila user meminta.
- Verifikasi akhir:
  - `./narsen check --all` 0 error;
  - `./narsen check TobiramaRoninSamurai --strict`, `SasukeRinnegan --strict`, dan `PainRoninSamurai --strict` 0 error;
  - `python3 -m unittest discover -s tools/tests` OK;
  - `./narsen sync`;
  - `./narsen build --release` sukses, dengan ukuran dan SHA-256 dilaporkan.

## Review Focus
1. **Target swap mati/dealloc saat mata masih tampil.** Tidak boleh crash (dangling pointer), dan tidak boleh ada siluet tertinggal. → test `test_eye_retains_and_restores_target` (Task 3).
2. **Caster mati, transform, atau keluar match saat efek aktif.** Overlay harus hilang bersama Mon (`onExit`), dan target harus dipulihkan. → test yang sama (restore di `onExit`, bukan di akhir animasi).
3. **Backdrop milik summon/clone/Mon-dari-Mon** (KawakiAdultPreDaikokuten → Daikokuten, PainTuji2 → PainShoryu, clone hero). Pemilik dihitung dari hero pengendali, bukan dari Mon perantara. → test `test_controlling_hero_walks_clone_and_summon` (Task 1).
4. **Backdrop tersembunyi tidak boleh memindah menara** (`s_active`), karena menara di layar lawan bisa tertinggal di belakang map. → test `test_hidden_backdrop_does_not_move_towers` (Task 1).
5. **CutIn/pause saat inversi aktif.** Overlay adalah node GameLayer, jadi ikut di-pause dan tidak ditambah ke HUD. → assert dalam `test_overlay_is_game_layer_child_not_hud` (Task 3).

---

### Task 1: Pemilik lokal + backdrop hanya untuk pemilik

**Files:**
- Modify: `Classes/CharacterBase.h` (dekat `getPersistentOwner`, ±line 593)
- Modify: `Classes/CharacterBase.cpp` (setelah `getPersistentOwner`, ±line 3592)
- Modify: `Classes/Core/Mon/ScreenBackdrop.hpp` (`onSpawn`)
- Test: `tools/tests/test_local_skill_visuals.py` (baru)

**Interfaces:**
- Produces:
  - `CharacterBase *CharacterBase::getControllingHero()` mengembalikan hero pengendali. Langkahnya: mulai dari `getPersistentOwner()`; selama unit itu `isClone()`/`isSummon()`/`isKugutsu()` dan punya `getMaster()` yang berbeda, naik ke master (maks 8 langkah).
  - `bool CharacterBase::isOwnedByLocalPlayer()` bernilai `getControllingHero() == getGameLayer()->currentPlayer` (false bila `currentPlayer` null).

- [ ] **Step 1: Write failing tests** di `tools/tests/test_local_skill_visuals.py` (pola static-source seperti `test_select_userdata_and_audio_levels.py`):
  - `test_controlling_hero_walks_clone_and_summon`: `CharacterBase.h` berisi `CharacterBase *getControllingHero();` dan `bool isOwnedByLocalPlayer();`. Body di `.cpp` memanggil `getPersistentOwner()` dan mengecek `isClone()` serta `isSummon()`.
  - `test_backdrop_hidden_for_other_players`: `ScreenBackdrop.hpp` `onSpawn` memanggil `isOwnedByLocalPlayer()` dan `setVisible(false)`.
  - `test_hidden_backdrop_does_not_move_towers`: di `ScreenBackdrop.hpp`, `s_active++` hanya tercapai di cabang lokal. Assert regex: `setTowersBehind(true)` muncul setelah `isOwnedByLocalPlayer` dalam `onSpawn`, dan `_counted = true` tidak ada di cabang `setVisible(false)`.
- [ ] **Step 2: Run** `python3 -m unittest tools.tests.test_local_skill_visuals -v` (dari project dir; atau `discover -p test_local_skill_visuals.py`). Expected: 3 FAIL.
- [ ] **Step 3: Implement** kedua helper. Di `ScreenBackdrop::onSpawn`, tentukan `bool local = caster->isOwnedByLocalPlayer();`.
  - Bila `!local`: `setVisible(false)`, jangan menaikkan `s_active` atau memindah menara, tetapi tetap `addMonEntry`, `follow`, `attack(NAttack)`, `addChild`, dan `schedule`. Hitbox `MifuneGrass_3` dan detonasi tetap jalan.
  - `ScreenOverlay` mewarisi perilaku ini otomatis.
- [ ] **Step 4: Run** test yang sama. Expected: PASS. Lalu jalankan `./narsen check PainRoninSamurai --strict` dan `./narsen check Mifune --strict`, expected 0 errors.

### Task 2: Jejak air Tobirama Ronin di kaki

**Files:**
- Create: `Classes/Core/Projectile/GroundTrail.hpp`
- Modify: `Classes/Core/Projectile/BulletProvider.hpp` (include + `if (name == "TobiramaRoninSamuraishui") return GroundTrail::create();`)
- Test: `tools/tests/test_local_skill_visuals.py`

**Interfaces:**
- Produces: `class GroundTrail : public Bullet`, dengan `CREATE_FUNC(GroundTrail)` dan `void onSpawn(CharacterBase *caster) override`.

- [ ] **Step 1: Write failing test** `test_tobirama_trail_spawns_at_feet`:
  - `BulletProvider.hpp` berisi `"TobiramaRoninSamuraishui") return GroundTrail::create()`.
  - `GroundTrail.hpp` `onSpawn` memakai `caster->_originY` (fallback `getPositionY()`) untuk y dan `caster->getPositionX()` untuk x.
  - `GroundTrail.hpp` **tidak** memanggil `setMove(` dan tidak memakai `getContentSize().height / 2`.
- [ ] **Step 2: Run.** Expected: FAIL (file belum ada).
- [ ] **Step 3: Implement** `onSpawn`:
  - `setPosition(Vec2(caster->getPositionX(), caster->_originY ? caster->_originY : caster->getPositionY()))`;
  - lalu `getGameLayer()->reorderChild(this, -(int)getPositionY() - 1)`, sehingga digambar di belakang badan;
  - lalu `attack(NAttack)`. `setMove -10` dan `setDetonation 0` milik XML tetap mengakhiri bullet.
- [ ] **Step 4: Run** test → PASS. `./narsen check TobiramaRoninSamurai --strict` → 0 errors. Render cek: `python3 tools/frame_truepos.py TobiramaRoninSamurai --actions skill11 --out <scratch>/tobi.png` untuk memastikan kaki Run di y=0. Jejak sekarang muncul di y=0.

### Task 3: Inversi warna Amenotejikara (lokal)

**Files:**
- Create: `Classes/Core/Mon/AmenotejikaraEye.hpp`
- Modify: `Classes/Core/Mon/MonProvider.hpp` (include + `if (key == "AmenotejikaraEye") return AmenotejikaraEye::create();`)
- Modify: `Resources/Unit/Mon/SasukeRinneganRinneEye.xml` (`<p type="behaviour">Effect</p>` → `AmenotejikaraEye`)
- Test: `tools/tests/test_local_skill_visuals.py`

**Interfaces:**
- Consumes: `CharacterBase::isOwnedByLocalPlayer()` (Task 1); `caster->_mainTarget` (diset oleh `setSwap`, yang berjalan sebelum `setMon` di skill01).
- Produces: `class AmenotejikaraEye : public CustomSpawnMonster`, dengan `onSpawn(CharacterBase *caster) override`, `onExit() override`, dan `follow(float)`.

**Perilaku `onSpawn`:** sama dengan jalur `Effect`, yaitu `caster->addMonEntry(this)`, `attack(NAttack)`, `getGameLayer()->addChild(this, -getPositionY())`. Bila `caster->isOwnedByLocalPlayer()`:
- **Overlay inversi:** `CCLayerColor` putih (255,255,255,255) dengan `setBlendFunc({GL_ONE_MINUS_DST_COLOR, GL_ZERO})`, ditambahkan ke GameLayer pada z `kInvertOrder = 100`. Ukuran dan posisi menutupi area pandang (pola `ScreenBackdrop::follow`: `convertToNodeSpace` sudut layar), dan di-update tiap frame lewat `schedule(follow)`.
- **Target:** `_target = caster->_mainTarget` bila hidup dan bukan tower.
  - `retain()`;
  - simpan z-order dan shader lama;
  - `reorderChild(target, kInvertOrder + 1)`;
  - pasang shader siluet: `CCGLProgram` dari vertex `ccPositionTextureColor_vert` dan frag di bawah, dengan atribut `kCCAttributeNamePosition/Color/TexCoord`, lalu `link()` dan `updateUniforms()`. Program dibuat baru tiap efek (aman terhadap GL context loss di Android).
- **Frag siluet:** `float g = dot(c.rgb, vec3(0.299,0.587,0.114)); float v = clamp((g-0.5)*4.0+0.5, 0.0, 1.0); gl_FragColor = vec4(vec3(v), c.a) * v_fragmentColor.a;`

**Perilaku `onExit`** (selalu, termasuk mati/dealloc/keluar match):
- hapus overlay;
- bila `_target`: pulihkan shader lama;
- bila `_target->getParent()`: `reorderChild(_target, savedZ)`;
- `release()` dan null-kan;
- lalu `CustomSpawnMonster::onExit()`.

- [ ] **Step 1: Write failing tests:**
  - `test_rinne_eye_uses_amenotejikara_behaviour`: XML behaviour = `AmenotejikaraEye`; `MonProvider.hpp` berisi `AmenotejikaraEye::create()`.
  - `test_inversion_only_for_local_player`: `AmenotejikaraEye.hpp` memanggil `isOwnedByLocalPlayer()` sebelum `GL_ONE_MINUS_DST_COLOR`.
  - `test_eye_retains_and_restores_target`: file berisi `retain()`, `setShaderProgram(` minimal 2× (pasang + pulihkan), `release()`, dan pemulihan berada di dalam `onExit`.
  - `test_overlay_is_game_layer_child_not_hud`: overlay ditambahkan via `getGameLayer()->addChild`, dan file tidak menyebut `_hudLayer`/`HudLayer`.
- [ ] **Step 2: Run.** Expected: FAIL.
- [ ] **Step 3: Implement** sesuai blok perilaku di atas.
- [ ] **Step 4: Run** test → PASS. `./narsen check SasukeRinnegan --strict` → 0 errors (tidak ada `mon-default-ai`).

### Task 4: Dokumentasi, verifikasi penuh, build release

**Files:**
- Modify: `/Users/zero/Projects/NARSEN/AGENTS.md`:
  - §11, tambah baris **"Efek layar lokal"**: `ScreenBackdrop`/`ScreenOverlay` hanya terlihat oleh pemilik (`isOwnedByLocalPlayer`); background yang menyatu dengan serangan/frame tetap global; `AmenotejikaraEye`; `GroundTrail`.
  - §12, tambah #39: backdrop baru wajib memakai behaviour `ScreenBackdrop`/`ScreenOverlay` agar otomatis lokal; efek layar khusus pemakai dipasang dari Mon yang mengecek `isOwnedByLocalPlayer()` dan dipulihkan di `onExit`.

- [ ] **Step 1:** `luac -p` tidak diperlukan (tidak ada Lua yang berubah). Jalankan `python3 -m unittest discover -s tools/tests`. Expected: OK.
- [ ] **Step 2:** `./narsen check --all`. Expected: 0 errors.
- [ ] **Step 3:** `./narsen sync`, lalu `./narsen build --release`. Expected: `narutosenki-release.apk`. Catat ukuran dan `shasum -a 256`. Verifikasi isi APK: `unzip -p <apk> assets/Unit/Mon/SasukeRinneganRinneEye.xml | grep AmenotejikaraEye`.
- [ ] **Step 4:** Laporkan ke user, sertakan path APK dan checklist E2E dari spec (bagian Verifikasi). Commit hanya bila user meminta.
