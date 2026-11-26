# NSWOS Reskin — Implementation Plan Lanjutan (handoff untuk agent Gemini)

Tanggal: 2026-11-26. Ditulis oleh agent sebelumnya (Claude) setelah Fase 0–6 selesai dan diverifikasi di HP.
Wajib dibaca dulu: `/Users/zero/Projects/NARSEN/AGENTS.md` (rules project), `docs/plans/2026-11-26-nswos-reskin.md` (status + keputusan),
analisis awal: https://claude.ai/artifact/A4wjXCbs43nWjehfZdbUc8 (private, milik user).

---

## 0. Konteks singkat

Reskin seluruh UI game (cocos2d-x 2.2.6 C++ + Lua 5.1/tolua) ke gaya **NSWOS** (mod Naruto Senki lain).
Keputusan user (jangan diubah tanpa tanya):
1. Logo **火影战记** (art user: `raw_assets/branding/logo_title.png`).
2. Teks judul NSWOS "Naruto Senki War of Shinobi" tetap dipakai.
3. Main menu ikut NSWOS: Free Battle / Options / Credits / Exit.
4. **Replikasi NSWOS persis.** Layar yang tidak ada di NSWOS dirancang dari art NSWOS.
5. Densitas aset 2× koordinat desain. 6. Semua motion NSWOS diadopsi.
7. Character select: grid NSWOS **tanpa label grup** (Kage, Legends, dll. dihapus).
8. Mode select & stage select mengikuti **screenshot referensi user** (lihat §3).
9. Jika butuh aset (dialog, frame, ikon, art hero) → **minta user**; user generate lewat ChatGPT.

## 1. Lokasi kerja

| Item | Nilai |
| :--- | :--- |
| Repo | `vourdev/naruto-senki` |
| Worktree | `/Users/zero/Projects/NARSEN/wt-nswos` (branch `feat/nswos-ui-phase1`) |
| Commit terakhir | `031d47f` (di atas `main` @ `ae0b20f`) — **belum di-push** |
| Checkout utama | `/Users/zero/Projects/NARSEN/NarutoSenki-Blacksoul` — dipakai agent lain, **jangan** checkout/stash/reset di sana |
| Project | `projects/NarutoSenki` (Classes/, lua/, Resources/, tools/) |

`main` sudah bergerak (agent lain). Sebelum PR: `git fetch` lalu rebase/merge `origin/main`, selesaikan konflik (paling sering: `HudLayer.cpp`, `ActionButton.cpp`, `GameLayer.cpp`, `SelectLayer.lua`).

## 2. Arsitektur reskin (sudah ada — gunakan, jangan duplikasi)

| Komponen | File | Fungsi |
| :--- | :--- | :--- |
| Pipeline aset | `tools/build_nswos_ui.py` | Satu manifest → `Resources/UI/NSWOS/<grup>/<key>.png` (2×, ≤2048). Generate `lua/ui/NswosAssets.lua` + `Classes/UI/NswosAssets.h` (rasio stored/raw) + `Classes/UI/NswosFrames.h`. **Jalankan ulang setiap ubah aset**: `python3 tools/build_nswos_ui.py` (dari `projects/NarutoSenki`). |
| Art per hero | `tools/nswos_heroes.py` | Diamond select, preview, kepala HUD. Hero tanpa art NSWOS: wajah dicari dari `_half` BlackSoul (template avatar) + `FACE_OVERRIDES` manual. Art user: `raw_assets/branding/heroes/<Hero>.png`. Peta nama: `tools/nswos_hero_map.json`. |
| Override frame lama | `tools/nswos_overrides.py` | Frame BlackSoul (pause, dialog, gear shop, result, rank card `skill_bg1..6`) diganti art NSWOS **dengan nama & ukuran sama**; runtime `nswos::overrideFrames()` (C++) / `nswos.overrideFrames()` (Lua). Loose file (Training buttons, Options, auto/option btn) ditimpa in-place. |
| Helper C++ | `Classes/UI/NswosTheme.hpp` | `nswos::u()` (unit NSWOS 640×352 → 570×320, K=320/352), `scale(key, nswosScale)`, `sprite`, `cover`, `addFogs`, `imageItem`, `textItem`, `backButton`, `overrideFrames`. |
| Helper Lua | `lua/ui/nswos.lua`, `lua/ui/NswosSelect.lua` | Padanan Lua + layout character select. `director.replaceSceneWithBrush` (transisi kuas). |
| Sumber layout NSWOS | `raw_assets/nswos_ninja_legends_extracted/_raw_assets/lua/ui/*.lua` | Kode Lua UI NSWOS asli (posisi/skala/timing). 1.0.2 hanya aset. |

Aturan aset: **jangan** pakai art Ninja Legends berdasarkan nama file (16+ salah label). Art NSWOS `ImmortalSasuke` = kostum Taka → **dilarang** (AGENTS §11).

## 3. Status layar (semua sudah dicek di HP POCO X7 Pro 2712×1220)

Selesai: title (+splash ZAKUME user), loading awal, main menu, Options, Credits, mode select (4 kartu/halaman + panah, referensi user),
character select (grid diamond 7×3, 1P/COM, preview + cincin emas, team bar, cap tapak), Record/skill (kartu rank NSWOS),
stage select (referensi user: preview, name bar katak, grid 10×4, bambu, tap 2× = cap tapak & mulai; tanpa tombol back → tombol back HP),
loading battle (tips zoom), HUD battle (panel api, HP/EXP bar, kepala hero = tombol gear, skor+timer tengah atas, minimap, attack, joystick, ring skill),
pause (+Options), dialog konfirmasi, gear shop, popup Training, result, immersive mode (navigation bar tidak menutup HUD).

## 4. Pekerjaan tersisa (urut prioritas)

### T1 — Art seluruh badan 43 hero (BLOCKED: menunggu aset user)
- Daftar: `raw_assets/branding/HEROES_NEEDED.txt`. Simpan dari user ke `raw_assets/branding/heroes/<NamaHero>.png` (nama persis; `Sakon&Ukon.png`).
- Spec yang diminta ke user: 2D cel-shaded gaya Naruto Online, seluruh badan, wajah jelas, kostum = sprite battle, PNG transparan, tanpa efek/teks, tinggi ≥800 px.
- Pipeline sudah otomatis memakai file itu sebagai preview (dinormalisasi ke framing NSWOS HeroHalf 1226×886, figur 795 px).
- **Tambahan yang belum dikerjakan:** pakai art user yang sama untuk diamond select & kepala HUD (lebih konsisten daripada crop `_half`): di `nswos_heroes.py`, jika `USER_HEROES/<hero>.png` ada → cari wajah (template avatar) di art itu, lalu `framed_face()` / `head_canvas()` dari art tersebut.
- Verifikasi visual tiap hero: contact sheet berdampingan dengan Naruto (AGENTS §12 #8). Jangan percaya hasil otomatis tanpa dilihat.

### T2 — Polish preview hero tanpa art (sementara T1 belum ada)
- `SelectLayer:showPreview` (`lua/ui/NswosSelect.lua`): bust BlackSoul ditempel apa adanya. Tambahkan fade bawah (gradient hitam) + posisi/scale konsisten agar menyatu dengan background NSWOS. Cek di HP (Asuma, Kisame, Jiraiya, Kushimaru).

### T3 — Bug/UX kecil yang ditemukan
1. Panah halaman mode select (`Classes/UI/GameModeLayer.cpp`, `arrowL/arrowR`, skala 0.07) area sentuh terlalu kecil di HP; tap sedikit meleset kena kartu 4. Perbesar hit area (mis. item dengan `setContentSize` lebih besar atau skala 0.09) tanpa mengubah tampilan berlebihan.
2. Layar Record (`lua/ui/SkillLayer.lua`, pushed scene): tombol back HP tidak menutup layar. `registerScriptKeypadHandler` di-override framework (`lua/framework/cocos2dx/LayerEx.lua`) ke API cocos2d-x 3 → error. Solusi: tangani di C++ (scene/layer C++ dengan `keyBackClicked` yang memanggil fungsi global Lua, pola `UiFlowKeys`) atau simpan fungsi tolua asli sebelum framework menimpanya.
3. HUD editor di Pause (`PauseLayer.cpp` sekitar `onCustomHud`, referensi `status_bar_bg.png`, `minimap_bg.png`, `JoyStickBg.png`): masih memakai sprite/ukuran panel lama sebagai referensi posisi → sesuaikan dengan panel NSWOS (`hud/panel`, minimap `hud/minimap`, `nswos_JoyStickBg.png`). Key UserDefault `hud_*` **harus tetap kompatibel**.

### T4 — Verifikasi yang belum dilakukan di HP
- Mode 1v1, 2v2, 4v4 (team bar 1 / 1 / 3 slot), Clone, Boss, Musou: alur pilih hero → stage → battle.
- Battle 3v3 penuh: kill banner, kill report, minimap ikon (posisi di frame baru), skor biru/merah, ougi cut-in, item, gear, AUTO.
- Transform (FinalNaruto, NarutoRikudou, SasukeRinnegan, ObitoRikudou, DanzoAwakened, MinatoHokage) → kepala HUD & ikon skill ikut berubah.
- Guy (`Guy.hpp` `setGearAvatar("MG_avatar.png")` → fallback avatar karena tidak ada kepala NSWOS "MG"; pastikan tidak rusak).
- Victory (bukan hanya Defeat) di result screen; best time/coin tersimpan (SQLite tidak boleh berubah perilaku).
- Respawn, pause → main menu → main lagi (tekstur NSWOS ter-load ulang dengan benar).

### T5 — Dokumentasi & lint
- Update `AGENTS.md` (di `/Users/zero/Projects/NARSEN/`, di luar git): §2.B tabel aset UI sekarang mencakup diamond NSWOS (`Resources/UI/NSWOS/hero/sel/<Hero>.png`), preview (`hero/half`), kepala HUD (`hero/head`), sumber art user, dan cara menjalankan `build_nswos_ui.py`. Tambah ke §9 Definition of Done: hero baru wajib punya art NSWOS/art user + jalankan pipeline.
- `tools/narsen_lint.py`: tambahkan cek (warning) hero roster tanpa `Resources/UI/NSWOS/hero/sel/<Hero>.png` dan `hero/head/<Hero>.png`; tes unit di `tools/tests`.
- Tambah tes unit untuk `nswos_overrides.frame_sizes()` (ukuran override = ukuran frame asli) agar layout lama tidak bergeser.

### T6 — Integrasi
1. `git fetch origin` → rebase/merge `origin/main` ke `feat/nswos-ui-phase1` di worktree; selesaikan konflik dengan mempertahankan kedua sisi.
2. `python3 tools/build_nswos_ui.py` → `./tools/narsen check --all` (0 error) → `python3 -m unittest discover -s tools/tests` → `luac -p` semua Lua yang diubah → `./tools/narsen build --debug`.
3. Tes ulang alur utama di HP.
4. **Push & PR hanya setelah user setuju** (commit message dengan attribution sesuai instruksi sesi).

## 5. Cara build & tes di HP

```bash
cd /Users/zero/Projects/NARSEN/wt-nswos/projects/NarutoSenki
python3 tools/build_nswos_ui.py          # setelah ubah aset/manifest
./tools/narsen build --debug             # gagal jika check --all ada error
adb mdns services                        # port wireless debugging berubah-ubah
adb connect 192.168.10.47:<port>
./tools/narsen install --debug -s 192.168.10.47:<port>
adb -s <serial> logcat | grep -E "LUA ERROR|NARSEN_ERR|FATAL|SIGSEGV"
```
- Tes **di HP user** (POCO X7 Pro, wireless debugging) kecuali user bilang emulator. Jika emulator dipakai, matikan setelah selesai (`adb -s emulator-5554 emu kill`).
- HP terkunci: wake → swipe up → PIN dari user di chat. **Jangan simpan PIN** ke file/memori; minta ulang ke user bila perlu.
- Area game di HP mulai x≈130 px (pita kamera kiri); tap pakai koordinat fisik 2712×1220. Navigasi: title tap (1420,1034) → menu "Free Battle" (566,778) → mode (kartu kedua tap = masuk) → select → START (2450,1110) → stage tap 2× → battle. Pause = tap minimap (2580,70); Training popup = tap kepala hero / OPTION (2560,592).
- Ambil screenshot (`adb exec-out screencap -p`) dan **lihat sendiri** setiap layar sebelum menyatakan selesai.

## 6. Aturan teknis penting (dari pengalaman sesi ini)

- Engine cocos2d-x **2.2**: tidak ada `Vec2::ZERO`, `EaseSineOut` (pakai `CCEaseSineOut`), `CallFunc` menerima lambda; `LayerColor` untuk fade (bukan `Layer`). Lua: hanya API di `scripting/lua/cocos2dx_support/LuaCocos2d.cpp`; `table.toCCArray` hanya untuk string; `registerScriptKeypadHandler` rusak (lihat T3.2).
- Lua: variabel yang dipakai di closure wajib dideklarasikan lebih dulu (`local actionMenu` dsb., AGENTS §5); file Lua yang memakai `u()` harus punya `local u = nswos.u`.
- Frame cache global: semua frame baru berprefix `nswos_`; override hanya untuk nama yang terdaftar di `NswosFrames.h`.
- Jangan ubah ukuran/posisi tombol HUD (layout custom pemain `hud_*` harus tetap valid) dan jangan ubah nama field `HudLayer` (dipakai 29 file C++).
- Jangan sentuh `LoadLayer::perloadCharIMG`, timer loading, state machine pick di `SelectLayer`, penulisan SQLite di `GameOver`.
- Tekstur ≤2048. Total `Resources/UI/NSWOS` saat ini ±18 MB; jaga agar tidak membengkak (densitas 2×, fog/brush 0.5–1×).

## 7. Definition of Done (seluruh reskin)
- [ ] T1 selesai untuk semua hero yang art-nya diberikan user; sisanya dilaporkan ke user.
- [ ] T2–T3 selesai, T4 semua alur dicek di HP dengan screenshot, logcat bersih.
- [ ] T5 dokumentasi + lint + tes.
- [ ] `narsen check --all` 0 error, unit test OK, `luac -p` OK, build debug sukses.
- [ ] User mengonfirmasi tampilan di HP sudah sesuai; baru push + PR (atas persetujuan user).
