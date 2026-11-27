# Design: Online Battle (multiplayer lokal real-time)

Tanggal: 2026-11-27 · Status: menunggu persetujuan user (sudah melalui builder check) · Project: NarutoSenki-Blacksoul (`projects/NarutoSenki`)

## 1. Intent

User ingin 2–5 HP bermain **satu pertarungan bersama secara real-time** tanpa internet atau server: cukup satu Wi-Fi atau hotspot HP (Bluetooth menyusul).

- Satu HP menjadi **host**, membuat room, dan mendapat **kode room**. HP lain bergabung dengan memasukkan kode itu.
- Setelah semua masuk, host memulai pertarungan.
- Semua yang terlihat harus **sinkron dan terasa alami** di semua HP, termasuk HP host:
  - pergerakan dan aksi karakter pemain, COM, minion, tower;
  - ougi + CutIn, efek skill (Mon/peluru), map, HP, kill, gold, waktu, hasil akhir.
- **Pemilihan karakter juga real-time:** setiap pemain melihat pilihan pemain lain saat itu juga.
- **Fitur ini terpisah total dari mode offline.** Menu baru **Online Battle** ditaruh setelah Free Battle. Bug di Online Battle tidak boleh memengaruhi Free Battle.

## 2. Goals / Non-goals / Anti-goals

**Goals**
- Room 2–5 pemain (host + 1–4 joiner) di LAN yang sama (Wi-Fi atau hotspot salah satu HP).
- Kode room pendek; joiner cukup memasukkan kode, tidak perlu mengetik IP.
- Lobby real-time:
  - daftar pemain + status siap;
  - tiap pemain memilih karakter dan tim (Konoha/Akatsuki);
  - host memilih mode (1v1, 2v2, 3v3, 4v4) dan map;
  - slot kosong diisi COM.
- Pertarungan host-authoritative dengan tampilan halus (interpolasi + respons input lokal).
- Menangani pemain keluar, putus koneksi, atau host keluar dengan rapi (tidak crash).

**Non-goals (versi ini)**
- Internet/online lintas jaringan, matchmaking, akun, leaderboard.
- Bluetooth. Ditambahkan nanti sebagai transport kedua; arsitektur menyiapkannya (lihat §5.1).
- Rejoin ke pertarungan yang sedang berjalan.
- Mode khusus offline: Training, Boss, Clone, Musou, Deathmatch, HardCore.
- Penonton (spectator).

**Anti-goals (gagal walau "jalan")**
- Perubahan yang membuat Free Battle crash, lebih lambat, atau berperilaku beda. Free Battle harus identik dengan sebelum fitur ini.
- Tampilan patah-patah, karakter teleport, efek ganda atau hilang, CutIn yang hanya muncul di satu HP.
- Hasil pertarungan berbeda antar HP (misal menang di host, kalah di joiner).

## 3. Konteks kode saat ini (hasil recon)

- **Engine:** cocos2d-x 2.2.6 + Lua (tolua). **Tidak ada kode jaringan**; modul network cocos tidak ikut di repo.
- **Menu utama:** `lua/ui/GameScene.lua` (Free Battle / Options / Credits / Exit). Character select: `lua/ui/SelectLayer.lua`; masuk lewat `enterSelectLayer(gameMode, enableCustomSelect)`. Battle dimulai di C++ `SelectLayer::onGameStart()` → `getGameModeHandler()->onInitHeros()` → `LoadLayer` → `GameLayer`.
- **Mode:** `enum GameMode` (`Classes/GameMode/IGameModeHandler.hpp`), handler per mode (`Classes/GameMode/Impl/*.hpp`), global `s_GameMode` + `getGameModeHandler()`.
- **Kontrol:**
  - pemain: `HudLayer` (joystick, `attackButtonClick(ABType)`, `gearButtonClick`) memanggil `currentPlayer`;
  - COM: `Hero::doAI()` → `aiHandler` (per class `Core/Shinobi/<Nama>.hpp`);
  - minion: `Flog`; tower; summon/Mon/Projectile lewat `CharacterBase::setMon/setBullet` + class di `Core/Mon`, `Core/Projectile`.
- **Simulasi tidak deterministik:** sekitar 35 pemanggilan random, timer per frame, aksi `CCAction` berbasis waktu. Karena itu **lockstep ditolak** (lihat §4).

## 4. Approaches

| | Cara | Trade-off | Status |
| :--- | :--- | :--- | :--- |
| **A** | **Host-authoritative + socket UDP C++ sendiri** (Wi-Fi/hotspot); transport dibuat abstrak | Latensi terendah (5–30 ms LAN), jalan di Android/iOS/desktop, tanpa dependency. Bluetooth belum tercakup (menyusul sebagai transport kedua). | **Dipilih user** |
| B | Host-authoritative + Google Nearby Connections | Wi-Fi/BT otomatis, tetapi hanya Android + Play Services, latensi tak terkendali; jatuh ke BT = lag untuk 5 pemain | Ditolak |
| C | Lockstep deterministik (kirim input saja) | Data kecil, tetapi game tidak deterministik; perlu menulis ulang inti game, desync berisiko tinggi | Ditolak |

## 5. Design

### 5.1 Isolasi: "ekosistem online" terpisah (keputusan user)

Semua kode online ada di folder sendiri. Kode offline hanya mendapat **titik hook kecil** yang mati total di mode offline.

| Lapisan | Lokasi | Catatan |
| :--- | :--- | :--- |
| Transport | `Classes/Online/Net/` (`ITransport`, `UdpTransport`) | Socket POSIX non-blocking (Android/iOS/macOS/Linux; Winsock untuk desktop Windows). Bluetooth nanti = `BtTransport` (JNI) dengan interface sama. |
| Protokol | `Classes/Online/Proto/` | Encode/decode pesan biner + versi protokol. |
| Sesi/room | `Classes/Online/Session/` (`HostSession`, `ClientSession`, `Lobby`) | State lobby, heartbeat, putus/keluar. |
| Sinkronisasi battle | `Classes/Online/Sync/` (`NetWorld`, `SnapshotWriter`, `SnapshotApplier`, `NetIdRegistry`, `RemoteController`, `Interpolator`) | |
| Mode | `Classes/GameMode/Impl/Online.hpp` + nilai baru `GameMode::Online` | Handler sendiri: `onInitHeros` dari data lobby, bukan dari SelectLayer offline. |
| UI Lua | `lua/online/` (`OnlineMenu.lua`, `RoomLayer.lua`, `OnlineSelectLayer.lua`) | Layar sendiri. **Tidak** memodifikasi `SelectLayer.lua`; boleh memakai helper visual bersama (`nswos.lua`, `NswosSelect` grid) secara read-only. |
| Binding Lua↔C++ | `Classes/Online/OnlineBindings.cpp` | Fungsi Lua `online.*` (host, join, setPick, setReady, start, poll event). |

**Aturan hook di kode bersama** (`CharacterBase`, `Hero`, `HudLayer`, `GameLayer`, `Flog`, `Tower`, `setMon/setBullet`):
- Setiap hook berbentuk `if (auto *net = online::active()) { ... }`. Di mode offline `online::active()` **selalu `nullptr`**: pointer global yang hanya diisi oleh `GameMode::Online`.
- Hook **tidak mengubah alur offline**: tidak ada parameter baru wajib dan tidak ada perubahan urutan eksekusi offline.
- Daftar hook dikumpulkan di satu tempat (`Classes/Online/Hooks.h`) supaya mudah diaudit. Lint baru `online-hook` menolak pemakaian `online::` di luar daftar file yang diizinkan.
- **Fail-safe:** error jaringan atau protokol di Online Battle menutup sesi dan kembali ke menu Online Battle dengan pesan. Tidak pernah ada assert/abort. Log memakai `Diagnostics` dengan tag `NARSEN_NET`.
- **Test regresi offline:** sebelum merge, Free Battle (1v1, 3v3, 4v4, Training) dimainkan dengan hasil identik. Unit test memastikan `online::active()==nullptr` di semua handler mode offline.

### 5.2 Penemuan room & kode room

- **Kode room:** 4 karakter dari alfabet tanpa huruf ambigu (`23456789ABCDEFGHJKLMNPQRSTUVWXYZ`), dibangkitkan acak oleh host.
- **Discovery:**
  - Host mengirim **UDP broadcast** beacon ke port tetap (misal 47800) setiap 1 detik: `{magic, protoVersion, roomCode, hostName, playerCount, max=5, gamePort}`.
  - Joiner memasukkan kode, mendengarkan beacon maksimal 5 detik, lalu menyambung ke host yang kodenya cocok.
- **Fallback hotspot:** beberapa HP hotspot memblokir broadcast. Joiner mencoba juga **subnet-directed broadcast** dan unicast scan ke gateway (IP gateway = host bila host adalah hotspot).
- **Fallback manual:** tombol "Masukkan IP" di layar join.
- **Android:** `WifiManager.MulticastLock` diambil selama mencari/beacon (JNI kecil di `NarutoSenki.java`). Izin `INTERNET`, `ACCESS_WIFI_STATE`, `CHANGE_WIFI_MULTICAST_STATE`. iOS 14+: izin Local Network (`NSLocalNetworkUsageDescription` + `NSBonjourServices`).

### 5.3 Transport & keandalan

- Satu socket UDP per HP. Host = server bintang (semua joiner ↔ host; joiner tidak saling bicara).
- Lapisan reliabilitas ringan di atas UDP:
  - channel **unreliable**: snapshot, input;
  - channel **reliable-ordered** dengan ack + resend: lobby, event battle (spawn, skill, kill, game over), chat sistem.
- Heartbeat 4 Hz. Timeout 5 detik = putus.
- Batas paket ≤ 1200 byte. Snapshot dipecah atau dikompres delta bila melebihi.

### 5.4 Lobby real-time (Room + Select)

**Alur layar**

```
Menu Utama: Free Battle | Online Battle | Options | Credits | Exit
Online Battle: [Buat Room]  [Gabung Room]
  Buat Room -> Room "K7QX": daftar pemain, host pilih Mode + Map -> semua masuk Select
  Gabung    -> input kode 4 huruf -> masuk Room host
Select online: grid NSWOS yang sama; tiap pemain punya kursor berwarna + label nama (1P..5P);
               pilih karakter + tim; tombol SIAP; host: START aktif saat semua siap
```

**State lobby milik host (authoritative)**
- slot pemain: `{playerId, nama, team, hero, ready, connected}`;
- mode, map, dan slot COM (jumlah per tim mengikuti mode).

**Alur pesan**
- Setiap perubahan (kursor, pick, tim, siap) dikirim joiner ke host. Host memvalidasi, lalu broadcast state ke semua HP (reliable, plus kursor unreliable 10 Hz).

**Aturan**
- Hero boleh sama antar pemain (offline juga mengizinkan).
- Tim penuh → pindah tim ditolak.
- Mode dibatasi jumlah pemain (5 pemain → minimal 3v3).
- Slot kosong = COM. Host memilih hero COM, atau acak.

**START dan loading**
- Host broadcast `StartBattle{seed, mode, map, roster}`.
- Semua HP masuk `LoadLayer` dengan roster yang sama, lalu mengirim `LoadDone`.
- Battle dimulai serentak setelah semua siap. Pemain yang timeout loading 30 detik dikeluarkan dan slotnya jadi COM.

### 5.5 Sinkronisasi battle

**Host**
- Menjalankan `GameLayer` penuh seperti offline.
- Pemain jarak jauh adalah `Hero` dengan `RemoteController`: `aiHandler` membaca antrean input dari jaringan dan memanggil API yang sama dengan HUD (walk dir, attack ABType, gear).

**Joiner**
- Menjalankan `GameLayer` dalam **mode puppet**:
  - semua unit dibuat dari event spawn host, dengan `netId` sama;
  - AI, damage, spawn otomatis (minion, tower, guardian), timer game, gold, dan kill **dimatikan**;
  - semua itu diterapkan dari pesan host.

**Input joiner → host**
- 30 Hz unreliable: `{seq, joystickDir, buttonsPressed bitmask, gear}`, ditambah 3 input terakhir untuk menutup paket hilang.
- Tombol skill ditangani "edge" dengan seq, sehingga tidak dobel.

**Snapshot host → joiner**
- 20 Hz.
- Per unit yang berubah: `{netId, x, y, flipX, actionState, actionFrameIdx, hp, maxHp(saat berubah), ckr, ckr2, flags(invincible, visible, buff)}`.
- Delta terhadap ack terakhir. Unit tidak berubah = tidak dikirim.

**Event reliable host → joiner**
- Spawn/despawn unit (hero, flog, tower, Mon, Projectile, clone/summon) beserta tipe dan pemilik.
- Skill cast (unit, ABType, arah).
- Ougi + CutIn, transform (`setID`).
- Kill/death/respawn, level up, gear beli/pakai, gold/score, map event, game over + hasil.

**Tampilan halus di joiner**
- Unit lain digambar ~100 ms di belakang (interpolasi antar 2 snapshot). Animasi diputar lokal sesuai `actionState`.
- **Karakter milik pemain sendiri:**
  - langsung bergerak lokal saat joystick ditekan (client-side prediction hanya untuk walk);
  - dikoreksi halus (lerp ≤ 150 ms) bila menyimpang dari host > 8 unit; teleport bila > 64 unit.
- Skill pemain sendiri: animasi skill dimulai saat event cast dari host tiba (round-trip LAN ±20–40 ms). Tidak ada prediksi damage.

**Efek, audio, CutIn**
- Diputar lokal di setiap HP saat event cast/ougi diterima.
- Mon/Projectile visual di joiner bergerak lokal dengan logika gerak yang sama, tetapi **tanpa hitbox**. Posisi dikoreksi oleh snapshot bila unit itu disinkronkan, dan dihapus oleh event despawn host.

**Ougi: jeda global (keputusan user)**
- Seperti offline, setiap ougi (siapa pun yang mengeluarkannya, termasuk COM) **membekukan pertarungan di semua HP** selama CutIn.
- Host mengirim event reliable `OugiPause{unitNetId, ougiSlot, hostTick}`:
  - host menjalankan `GameLayer::setOugis`/`HudLayer::setOugis` seperti biasa;
  - joiner yang menerima event langsung menjeda puppet, interpolasi, dan prediksi, lalu memutar CutIn yang sama.
- `OugiResume` dikirim host saat jeda selesai. Joiner melanjutkan dari snapshot berikutnya.
- Input joiner selama jeda diabaikan host, sama seperti input pemain offline saat ougi.
- Bila ougi dicast oleh joiner, tombol hanya mengirim input. Animasi + CutIn di HP joiner muncul saat event host tiba (±20–40 ms), dan host tetap satu-satunya penentu waktu jeda.
- Flag `_isOugis2Game` dan pemakai jeda lain di AI COM tetap hanya berjalan di host.

**Random**
- Host saja yang menentukan hasil (damage, crit, drop).
- Joiner tidak memanggil random untuk gameplay. Random kosmetik boleh lokal.

### 5.6 HUD & kontrol di joiner

- HUD yang sama dengan offline.
- `currentPlayer` = hero milik joiner (puppet + prediksi walk).
- Tombol tidak memanggil aksi langsung; tombol mengirim input ke host. Cooldown, chakra, gold, dan gear ditampilkan dari state host.
- Shop gear: permintaan beli dikirim ke host, host memvalidasi gold, lalu event `GearBought`.
- Pause:
  - di Online Battle **tidak menghentikan game**;
  - hanya overlay menu: lanjut, Options, keluar room;
  - host memilih keluar = pertarungan berakhir untuk semua (dengan dialog konfirmasi).

### 5.7 Putus / keluar

| Kejadian | Hasil |
| :--- | :--- |
| Joiner putus | Hero-nya diambil alih AI COM (class yang sama). Pemain lain melihat notifikasi. |
| Host putus | Semua joiner kembali ke menu Online Battle dengan pesan "Host keluar". Tidak ada host migration. |
| Paket hilang beruntun | Unit bertahan di posisi interpolasi terakhir maksimal 500 ms, lalu ikon sinyal lemah. |
| Versi protokol beda | Join ditolak dengan pesan "Versi game berbeda". |

### 5.8 Kinerja (target)

| Aspek | Target |
| :--- | :--- |
| Latensi input→aksi terlihat (Wi-Fi LAN) | ≤ 60 ms |
| Bandwidth host → per joiner | ≤ 40 KB/s |
| Frame rate | Tetap 60 fps di HP mid-range dengan 5 pemain |

Simulasi host tidak berubah: host hanya menambah serialisasi snapshot.

## 6. Keputusan user (sudah diputuskan)

1. Pendekatan **A**: host-authoritative + UDP sendiri; Bluetooth menyusul.
2. 2–5 pemain (host + 1–4).
3. Semua mekanisme sinkron dan alami, termasuk host.
4. Pemilihan karakter real-time.
5. Tim dan mode sesuai rekomendasi: pemain memilih tim, host memilih mode + map, slot kosong COM.
7. **Ougi menjeda pertarungan untuk semua pemain** (sama seperti offline).
8. **Tes multi-HP dilakukan user langsung** di perangkatnya. Agent mengetes yang bisa dengan 1 HP + build:
   - room/beacon dari satu sisi;
   - loopback di satu HP;
   - unit test protokol.
   Lalu agent menyiapkan checklist tes multi-HP untuk user.
6. **Menu baru "Online Battle"** setelah Free Battle; ekosistem kode terpisah dari offline.

## 7. Diserahkan ke builder (keputusan saya, boleh dikoreksi)

- Nilai port, alfabet kode, frekuensi (input 30 Hz, snapshot 20 Hz), threshold koreksi.
- Format biner pesan (little-endian, varint, quantize posisi 1/8 unit).
- Gaya visual layar Room/Join: ikut tema NSWOS (`nswos.lua`, panel/tombol yang sudah ada). Butuh art baru → tanya user.
- Nama pemain default "Player N", bisa diedit di layar Online Battle dan disimpan lokal.
- Urutan implementasi bertahap (lihat §8). Tiap tahap bisa dites di HP.
- **Mode online = 1v1, 3v3, 4v4** (tidak ada 2v2: game tidak punya mode 2v2 standar, yang ada hanya Deathmatch, dan itu mode khusus offline).
  - Aturan tiap mode sama persis dengan handler offline-nya: `OneVsOne` (termasuk boost level dan gold-nya), `Classic`, `FourVsFour` (map dan spawn-nya).
  - Handler `Online` memanggil logika yang sama lewat komposisi, bukan menyalin kode.
  - Batas pilihan mode: 1v1 hanya untuk 2 pemain; 3–5 pemain → 3v3 atau 4v4.
- **Platform versi ini: Android saja.**
  - iOS butuh entitlement multicast dari Apple; Windows butuh jalur Winsock.
  - Keduanya ditunda.
  - Target desktop (`proj.mac`/`proj.linux`) hanya dipakai untuk test unit protokol, jika masih bisa di-build.
- **Rekor lokal:** setiap HP menyimpan hasil (win count, best time, gold reward) untuk hero miliknya sendiri, berdasarkan hasil dari host, persis seperti offline.
  - Pemain yang keluar di tengah (diganti COM) tidak mendapat rekor.
  - `GameOver.cpp` mendapat cabang online yang mengambil hasil dari pesan host.

## 8. Tahapan (gambaran, detail di plan)

1. **Fondasi terisolasi:** menu Online Battle, `GameMode::Online`, transport UDP, discovery + kode room, lobby (daftar pemain, chat sistem). Free Battle tidak tersentuh.
2. **Select real-time:** kursor/pick/tim/siap, START, loading serentak.
3. **Battle tahap 1:** hero pemain (host + joiner) bergerak dan menyerang sinkron; HP/kill/game over.
4. **Battle tahap 2:** minion, tower, Mon/Projectile, ougi + CutIn, transform, summon/clone, gear, gold.
5. **Polish:** interpolasi/prediksi, putus/keluar, sinyal lemah, test 5 HP, test regresi offline.
6. (Nanti) Transport Bluetooth.

## 9. Verifikasi

- **Unit test:** encode/decode protokol, reliabilitas (packet loss simulasi 10–20%), lobby rules, NetIdRegistry. `tools/tests` (Python) untuk lint `online-hook`; test C++ protokol via target desktop.
- **Device:**
  - **dilakukan user langsung** dengan 2+ HP fisik di Wi-Fi yang sama, lalu di hotspot salah satu HP. Emulator tidak bisa ikut LAN karena NAT di Mac;
  - agent menyiapkan APK debug + checklist tes per tahap, dan mengecek hal yang bisa dilakukan dengan 1 HP (loopback host↔client di satu device, unit test);
  - skenario: join via kode, select real-time, battle 3v3 penuh (skill, ougi, minion, tower, mati/respawn), joiner keluar di tengah, host keluar;
  - logcat bebas `NARSEN_ERR|FATAL|SIGSEGV`.
- **Regresi:** Free Battle 1v1/3v3/4v4/Training identik dengan sebelum fitur.
