# Online Battle — Tahap 1 (Fondasi: menu, transport, kode room, lobby) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Menu baru "Online Battle" setelah Free Battle. Pemain bisa membuat room (mendapat kode 4 karakter) atau bergabung dengan kode lewat Wi-Fi atau hotspot yang sama, lalu melihat lobby real-time: daftar pemain, mode dan map pilihan host, putus dan keluar. Tahap ini belum masuk character select dan belum ada battle.

**Architecture:**
- Inti jaringan ditulis dalam C++17 murni di `Classes/Online/` tanpa include cocos2d, supaya bisa dites di Mac dengan clang:
  - socket UDP;
  - format pesan;
  - channel reliable;
  - kode room;
  - discovery;
  - state lobby;
  - sesi host dan client.
- Lapisan glue (`OnlineService` + binding Lua) menempelkan inti itu ke scheduler cocos dan Lua.
- UI ada di `lua/online/`.
- Kode offline hanya disentuh di `StartMenu` (item menu baru) dan `AppDelegate` (registrasi binding). Lint `online-hook` menjaga batas ini.

**Tech Stack:** C++17 (POSIX sockets), cocos2d-x 2.2.6 + Lua 5.1/tolua (Lua C API langsung untuk binding), Android NDK (`Android.mk`), Java/JNI (MulticastLock), Python unittest (`tools/tests`).

**Spec:** `docs/superpowers/specs/2026-11-27-local-multiplayer-design.md` (§5.1–5.4, §5.7 untuk lobby, §6–7).

## Global Constraints

- Android saja untuk versi ini. Inti jaringan C++ tidak boleh `#include "cocos2d.h"` (wajib bisa dikompilasi di Mac: `clang++ -std=c++17`).
- Isolasi:
  - semua kode online ada di `Classes/Online/**` dan `lua/online/**`;
  - file offline yang boleh menyebut `online::`/`OnlineService`/`require 'online...` **hanya** `Classes/StartMenu.cpp`, `Classes/AppDelegate.cpp`, `lua/ui/init.lua`;
  - Free Battle tidak berubah perilakunya.
- Kode room: 4 karakter dari `23456789ABCDEFGHJKLMNPQRSTUVWXYZ`.
- Port:
  - beacon/discovery UDP **47800**;
  - port game host UDP **47801**;
  - client memakai port ephemeral (bind 0).
- Beacon host setiap **1 s**; joiner mencari maksimal **5 s**.
- Heartbeat **4 Hz**; peer tanpa paket **5 s** = putus.
- Paket ≤ **1200 byte**.
- Magic `NSOB`, `kProtocolVersion = 1`.
- Pemain: maksimal **5** (host + 4), minimal 2 untuk START (START sendiri baru di Tahap 2).
- Mode online: `OneVsOne` (hanya bila tepat 2 pemain), `Classic` (3v3), `FourVsFour` (4v4); 3–5 pemain → 3v3 atau 4v4.
- Error jaringan atau protokol: tidak pernah assert/abort. Sesi ditutup, UI kembali ke menu Online Battle dengan pesan. Log memakai `CCLog("[NARSEN_NET] ...")` (lolos build release).
- Lua: API cocos2d-x 2.2 saja (AGENTS §12 #9), `luac -p` untuk setiap file Lua. Closure memakai forward declaration `local x` (AGENTS §5).
- Nama pemain default `"Player N"`, bisa diedit, disimpan di `UserDefault` key `online_player_name`, maksimal 12 karakter ASCII.

## Review Focus

1. **Hotspot memblokir broadcast:** joiner di hotspot host tetap harus menemukan room, lewat unicast ke gateway dan subnet-directed broadcast. Bila semua gagal setelah 5 s, tampil pesan "Room tidak ditemukan" plus tombol "Masukkan IP". Dites di Task 4 (`discovery_targets_include_gateway_and_subnet_broadcast`).
2. **Room penuh atau versi beda:** pemain ke-6 dan client dengan `protoVersion` lain ditolak dengan alasan jelas, tidak menggantung. Dites di Task 5 (`join_rejected_when_full`, `join_rejected_on_version_mismatch`).
3. **Paket hilang atau dobel:** lobby harus tetap konsisten di 20% loss; pesan reliable tidak boleh diproses dua kali. Dites di Task 3 (`reliable_delivers_once_under_loss`).
4. **Aplikasi masuk background atau Wi-Fi terputus di tengah lobby:** client dianggap putus setelah 5 s dan hilang dari daftar; HP yang putus kembali ke menu dengan pesan, bukan freeze. Dites di Task 5 (`peer_timeout_removes_player`, `client_reports_host_lost`).
5. **Input kode tidak valid** (huruf kecil, spasi, huruf ambigu `0/O/1/I`): dinormalisasi menjadi huruf besar tanpa spasi, karakter di luar alfabet ditolak sebelum mencari. Dites di Task 2 (`normalize_code_*`).

---

## File Structure

| File | Tanggung jawab |
| :--- | :--- |
| `Classes/Online/Core/Log.h/.cpp` | `online::log(fmt, ...)` dengan sink yang bisa diganti (default `stderr`; glue → `CCLog [NARSEN_NET]`) |
| `Classes/Online/Proto/Wire.h/.cpp` | `ByteWriter`/`ByteReader` (LE, varint, string ≤ 255), header paket |
| `Classes/Online/Proto/Messages.h/.cpp` | struct pesan Tahap 1 + `encode`/`decode` |
| `Classes/Online/Net/UdpSocket.h/.cpp` | wrapper socket UDP non-blocking POSIX (bind, sendTo, recvFrom, broadcast, list interface IPv4) |
| `Classes/Online/Net/ReliableChannel.h/.cpp` | seq/ack/resend per peer, dedupe |
| `Classes/Online/Session/RoomCode.h/.cpp` | generate/normalize/validasi kode |
| `Classes/Online/Session/Discovery.h/.cpp` | beacon host + pencarian joiner + daftar target fallback |
| `Classes/Online/Session/Lobby.h/.cpp` | state lobby + aturan (slot, mode, map) — murni, tanpa jaringan |
| `Classes/Online/Session/HostSession.h/.cpp` | host: terima join, broadcast state, timeout peer |
| `Classes/Online/Session/ClientSession.h/.cpp` | client: join, terima state, deteksi host hilang |
| `Classes/Online/OnlineService.h/.cpp` | singleton glue cocos: tick tiap frame, antrean event untuk Lua, MulticastLock JNI |
| `Classes/Online/OnlineBindings.h/.cpp` | tabel Lua `online.*` |
| `tools/tests/online/test_main.cpp` + `tools/tests/test_online_core.py` | test C++ inti (dikompilasi dan dijalankan dari unittest Python) |
| `lua/online/OnlineMenu.lua`, `lua/online/JoinLayer.lua`, `lua/online/RoomLayer.lua` | UI |
| Modify: `Classes/StartMenu.h/.cpp`, `Classes/AppDelegate.cpp`, `lua/ui/init.lua`, `proj.android-studio/app/jni/Android.mk`, `AndroidManifest.xml`, `NarutoSenki.java`, `tools/build_nswos_ui.py`, `tools/narsen_lint.py` | |

---

### Task 1: Log + Wire (ByteWriter/ByteReader) + test harness C++

**Files:**
- Create: `Classes/Online/Core/Log.h`, `Classes/Online/Core/Log.cpp`, `Classes/Online/Proto/Wire.h`, `Classes/Online/Proto/Wire.cpp`
- Create: `tools/tests/online/test_main.cpp`, `tools/tests/online/TestKit.h`, `tools/tests/test_online_core.py`

**Interfaces:**
- Produces:
  - `namespace online { using LogSink = void(*)(const char *line); void setLogSink(LogSink); void log(const char *fmt, ...); }`
  - `class ByteWriter { void u8(uint8_t); void u16(uint16_t); void u32(uint32_t); void varint(uint32_t); void f32q(float v, float step); void str(const std::string&); const std::vector<uint8_t>& data() const; }`
  - `class ByteReader { ByteReader(const uint8_t*, size_t); bool u8(uint8_t&); bool u16(uint16_t&); bool u32(uint32_t&); bool varint(uint32_t&); bool f32q(float&, float step); bool str(std::string&); bool ok() const; }`. Setiap read mengembalikan `false` dan men-set `ok()==false` saat data kurang; tidak pernah membaca di luar buffer.
  - `TestKit.h`: makro `TEST(name)` (registrasi otomatis) + `CHECK(cond)` / `CHECK_EQ(a,b)`; `main` menjalankan semua test dan exit 1 bila ada yang gagal, mencetak `PASS <name>`/`FAIL <name>: <file>:<line>`.
  - `test_online_core.py`: compile `tools/tests/online/*.cpp` + semua `Classes/Online/{Core,Proto,Net,Session}/*.cpp` dengan `clang++ -std=c++17 -Wall -Werror -I Classes`, lalu jalankan. Test di-skip (unittest `skipUnless`) bila `clang++` tidak ada.

- [ ] **Step 1: Tulis test yang gagal di `tools/tests/online/test_main.cpp`**

```cpp
TEST(wire_roundtrip_all_types) {
  ByteWriter w; w.u8(7); w.u16(65000); w.u32(4000000000u); w.varint(300); w.f32q(123.375f, 0.125f); w.str("Player 1");
  ByteReader r(w.data().data(), w.data().size());
  uint8_t a; uint16_t b; uint32_t c, d; float e; std::string s;
  CHECK(r.u8(a) && r.u16(b) && r.u32(c) && r.varint(d) && r.f32q(e, 0.125f) && r.str(s));
  CHECK_EQ(a, 7); CHECK_EQ(b, 65000); CHECK_EQ(c, 4000000000u); CHECK_EQ(d, 300u); CHECK_EQ(e, 123.375f); CHECK_EQ(s, std::string("Player 1"));
}
TEST(wire_truncated_read_fails_safely) {
  ByteWriter w; w.u32(1); ByteReader r(w.data().data(), 2); uint32_t v; CHECK(!r.u32(v)); CHECK(!r.ok());
}
TEST(wire_string_length_capped_255) {
  ByteWriter w; w.str(std::string(300, 'x')); ByteReader r(w.data().data(), w.data().size()); std::string s; CHECK(r.str(s)); CHECK_EQ(s.size(), 255u);
}
```

- [ ] **Step 2: Run, pastikan gagal**
  Run: `cd projects/NarutoSenki && python3 -m unittest tools.tests.test_online_core -v` (dari `tools/..`, sama dengan pola test lain).
  Expected: FAIL (compile error: `ByteWriter` belum ada).

- [ ] **Step 3: Implement `Log`, `ByteWriter`, `ByteReader`, `TestKit.h`, `test_online_core.py`** sesuai Interfaces. `f32q` menyimpan `int32 round(v/step)` sebagai varint zig-zag.

- [ ] **Step 4: Run test, pastikan lulus**
  Run: `python3 -m unittest discover -s tools/tests`. Expected: semua OK, termasuk `test_online_core` (cetak `PASS wire_*`).

- [ ] **Step 5: Commit**
  `git add Classes/Online tools/tests && git commit -m "feat(online): wire format + C++ test harness"`

---

### Task 2: RoomCode + Messages

**Files:**
- Create: `Classes/Online/Session/RoomCode.h/.cpp`, `Classes/Online/Proto/Messages.h/.cpp`
- Test: `tools/tests/online/test_main.cpp` (tambah test)

**Interfaces:**
- Consumes: `ByteWriter`/`ByteReader` (Task 1).
- Produces:
  - `namespace online::room { std::string generate(uint32_t seed); bool normalize(const std::string& in, std::string& out); }`. `normalize` meng-uppercase, membuang spasi dan `-`, memetakan `0→`(tolak) dan `O/I/1/L`→(tolak), lalu mengembalikan `false` bila panjang ≠ 4 atau ada karakter di luar alfabet.
  - Header paket: `struct PacketHeader { uint32_t magic='NSOB'; uint8_t version=kProtocolVersion; uint8_t type; uint16_t seq; uint16_t ack; uint32_t ackBits; uint8_t channel; /*0 unreliable,1 reliable*/ }`
  - `enum class MsgType : uint8_t { Beacon=1, JoinRequest, JoinAccept, JoinReject, LobbyState, Leave, Heartbeat, HostSetMode };`
  - Struct:
    - `Beacon{std::string code, hostName; uint8_t players, maxPlayers; uint16_t gamePort;}`
    - `JoinRequest{std::string code, name; uint8_t protoVersion;}`
    - `JoinAccept{uint8_t playerId;}`
    - `JoinReject{uint8_t reason; /*1 full,2 version,3 bad code,4 started*/}`
    - `LobbyState{uint32_t rev; uint8_t mode; uint8_t mapId; std::vector<LobbySlot> slots;}` dengan `LobbySlot{uint8_t playerId; std::string name; bool isHost; bool connected;}`
    - `HostSetMode{uint8_t mode, mapId;}`
    - `Leave{}`, `Heartbeat{}`
  - `bool encode(const T&, ByteWriter&)`, `bool decode(ByteReader&, T&)` per struct; `bool readHeader(ByteReader&, PacketHeader&)` menolak magic salah.

- [ ] **Step 1: Tulis test yang gagal**

```cpp
TEST(room_code_uses_alphabet_and_len4) { for (uint32_t s=0;s<200;++s){ auto c=online::room::generate(s); CHECK_EQ(c.size(),4u); for(char ch:c) CHECK(std::string("23456789ABCDEFGHJKLMNPQRSTUVWXYZ").find(ch)!=std::string::npos);} }
TEST(normalize_code_uppercases_and_strips) { std::string o; CHECK(online::room::normalize(" k7-qx ", o)); CHECK_EQ(o, std::string("K7QX")); }
TEST(normalize_code_rejects_ambiguous_and_length) { std::string o; CHECK(!online::room::normalize("K0QX", o)); CHECK(!online::room::normalize("KIQX", o)); CHECK(!online::room::normalize("K7Q", o)); }
TEST(messages_lobby_state_roundtrip) { /* 3 slot, mode Classic, map 7 -> encode/decode, field sama */ }
TEST(header_rejects_wrong_magic) { /* magic 'XXXX' -> readHeader false */ }
```

- [ ] **Step 2: Run** `python3 -m unittest tools.tests.test_online_core -v`. Expected: FAIL (undefined).
- [ ] **Step 3: Implement** `RoomCode` (LCG dari seed, karakter = `alphabet[x % 32]`) dan `Messages` sesuai Interfaces.
- [ ] **Step 4: Run** test → semua PASS.
- [ ] **Step 5: Commit** `feat(online): room code + stage-1 messages`

---

### Task 3: UdpSocket + ReliableChannel

**Files:**
- Create: `Classes/Online/Net/UdpSocket.h/.cpp`, `Classes/Online/Net/ReliableChannel.h/.cpp`
- Test: `tools/tests/online/test_main.cpp`

**Interfaces:**
- Consumes: `PacketHeader`, `ByteWriter/Reader`.
- Produces:
  - `struct NetAddr { uint32_t ip; uint16_t port; bool operator==; std::string str() const; }` (host byte order)
  - `class UdpSocket { bool open(uint16_t port /*0=ephemeral*/, bool broadcast); void close(); bool sendTo(const NetAddr&, const uint8_t*, size_t); int recvFrom(NetAddr&, uint8_t* buf, size_t cap); /* -1 none */ uint16_t localPort() const; static std::vector<IfaceInfo> interfaces(); }`
  - `struct IfaceInfo { uint32_t ip, netmask; }` (IPv4 non-loopback, lewat `getifaddrs`)
  - `class ReliableChannel`:
    - `void queueReliable(MsgType, std::vector<uint8_t> payload);`
    - `void buildOutgoing(double nowSec, std::vector<std::vector<uint8_t>>& packets);` menyusun ulang yang belum di-ack setelah **0.1 s**; maksimal **50** kali kirim, setelah itu `failed()=true`;
    - `bool onReceive(const PacketHeader&, ByteReader& body, std::vector<std::pair<MsgType,std::vector<uint8_t>>>& deliver);` dedupe seq reliable, update ack/ackBits;
    - `bool failed() const;`
  - Pesan unreliable dikirim langsung lewat `wrapUnreliable(MsgType, payload)` yang tetap membawa ack terbaru.

- [ ] **Step 1: Tulis test yang gagal**

```cpp
TEST(udp_loopback_send_recv) { UdpSocket a,b; CHECK(a.open(0,false)&&b.open(0,false)); NetAddr to{0x7f000001,b.localPort()}; uint8_t m[3]={1,2,3}; CHECK(a.sendTo(to,m,3)); /* poll up to 200ms */ NetAddr from; uint8_t buf[16]; int n=-1; for(int i=0;i<40&&n<0;++i){ n=b.recvFrom(from,buf,16); if(n<0) sleepMs(5);} CHECK_EQ(n,3); }
TEST(reliable_delivers_once_under_loss) {
  // two ReliableChannel endpoints wired via an in-memory link that drops 20% (fixed seed) and duplicates 10%
  // queue 100 reliable messages A->B; step simulated time 10 ms up to 5 s; expect B delivered exactly 100, in order, no duplicates
}
TEST(reliable_marks_failed_after_50_tries) { /* link drops 100% -> after 50 resend rounds failed()==true */ }
```

- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** `UdpSocket` (POSIX `socket/bind/fcntl O_NONBLOCK/SO_BROADCAST/sendto/recvfrom/getifaddrs`; `SIGPIPE` tidak relevan untuk UDP) dan `ReliableChannel` (ring 32 seq: ack + ackBits bitfield, urutan pengiriman dijaga lewat seq, simpan out-of-order sampai urutannya lengkap).
- [ ] **Step 4: Run** → PASS (test loopback jalan di Mac).
- [ ] **Step 5: Commit** `feat(online): UDP socket + reliable channel`

---

### Task 4: Discovery (beacon + pencarian + fallback hotspot)

**Files:**
- Create: `Classes/Online/Session/Discovery.h/.cpp`
- Test: `tools/tests/online/test_main.cpp`

**Interfaces:**
- Consumes: `UdpSocket`, `IfaceInfo`, `Beacon`, `encode/decode`.
- Produces:
  - `class BeaconSender { bool start(const Beacon&); void update(double now); /* kirim tiap 1.0 s ke semua target */ void setBeacon(const Beacon&); void stop(); }`
  - `class RoomFinder`:
    - `bool start(const std::string& code);` mendengarkan di port 47800;
    - `void update(double now);` setiap 0.5 s mengirim `Beacon` kosong (probe) ke target unicast, supaya host di hotspot membalas langsung;
    - `enum State{Searching, Found, NotFound} state() const; NetAddr hostAddr() const;` hostAddr = sumber beacon + `gamePort`;
    - `NotFound` setelah **5.0 s**.
  - `std::vector<NetAddr> discoveryTargets(const std::vector<IfaceInfo>&, uint16_t port);` berisi `255.255.255.255`, subnet-directed broadcast tiap interface (`ip | ~mask`), dan gateway tebakan `(ip & mask) | 1` (gateway hotspot Android umumnya `.1`).
  - Host membalas probe dengan beacon unicast ke pengirim.

- [ ] **Step 1: Tulis test yang gagal**

```cpp
TEST(discovery_targets_include_gateway_and_subnet_broadcast) {
  auto t = discoveryTargets({{ipv4(192,168,43,57), ipv4(255,255,255,0)}}, 47800);
  CHECK(has(t, ipv4(255,255,255,255))); CHECK(has(t, ipv4(192,168,43,255))); CHECK(has(t, ipv4(192,168,43,1)));
}
TEST(finder_finds_host_on_loopback) { /* BeaconSender code "K7QX" pakai target 127.0.0.1; RoomFinder("K7QX") -> Found dalam 2 s, hostAddr.port==47801 */ }
TEST(finder_ignores_other_codes_and_times_out) { /* beacon "AAAA", cari "K7QX" -> NotFound setelah 5 s simulasi */ }
```

`BeaconSender`/`RoomFinder` menerima opsi test `overrideTargets` dan `discoveryPort` agar test tidak bentrok dengan port nyata.

- [ ] **Step 2: Run** → FAIL. **Step 3: Implement.** **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `feat(online): room discovery with hotspot fallbacks`

---

### Task 5: Lobby + HostSession + ClientSession

**Files:**
- Create: `Classes/Online/Session/Lobby.h/.cpp`, `HostSession.h/.cpp`, `ClientSession.h/.cpp`
- Test: `tools/tests/online/test_main.cpp`

**Interfaces:**
- Consumes: semua di atas.
- Produces:
  - `class Lobby` (murni):
    - `uint8_t addPlayer(const std::string& name, bool isHost);` mengembalikan id 0..4, atau 255 bila penuh;
    - `void removePlayer(uint8_t id);`
    - `bool setMode(uint8_t mode, uint8_t mapId);` mode = nilai `GameMode` (`OneVsOne=0, Classic=1, FourVsFour=2`), ditolak bila tidak cocok dengan jumlah pemain;
    - `void onPlayerCountChanged();` mode otomatis turun/naik ke yang valid: 2 pemain → tetap; 3+ pemain dengan mode `OneVsOne` → `Classic`;
    - `LobbyState snapshot() const;` `rev` naik setiap perubahan.
  - `class HostSession`:
    - `bool start(const std::string& hostName, uint32_t seed);` membuat kode, buka port 47801, beacon;
    - `void update(double now);`
    - `std::string code() const; const Lobby& lobby() const; void setMode(uint8_t mode, uint8_t map); void stop();`
    - Event keluar (poll): `HostEvent{PlayerJoined, PlayerLeft, PlayerTimedOut, LobbyChanged}`.
  - `class ClientSession`:
    - `bool join(const std::string& code, const std::string& name);` (via `RoomFinder`) dan `bool joinAddr(const NetAddr&, const std::string& code, const std::string& name);`
    - `void update(double now); void leave();`
    - `const LobbyState& lobby() const; uint8_t myId() const;`
    - Event: `ClientEvent{Searching, NotFound, Joined, Rejected(reason), LobbyChanged, HostLost}`.
  - Timeout: host menghapus client tanpa paket **5 s**; client melapor `HostLost` setelah **5 s** tanpa paket atau saat `ReliableChannel::failed()`. Heartbeat **4 Hz** dua arah.

- [ ] **Step 1: Tulis test yang gagal** (host dan client nyata di loopback `127.0.0.1`, port override)

```cpp
TEST(lobby_mode_rules) { Lobby l; l.addPlayer("H",true); l.addPlayer("A",false); CHECK(l.setMode(0,1)); l.addPlayer("B",false); CHECK_EQ(l.snapshot().mode, 1); CHECK(!l.setMode(0,1)); }
TEST(join_flow_shows_both_players) { /* host start; client join(code) -> Joined; kedua sisi LobbyState 2 slot dengan nama benar dalam 2 s */ }
TEST(join_rejected_when_full) { /* 5 client sudah join; client ke-6 -> Rejected(1) */ }
TEST(join_rejected_on_version_mismatch) { /* JoinRequest protoVersion=99 -> Rejected(2) */ }
TEST(host_mode_change_reaches_clients) { /* host.setMode(2,5) -> client lobby().mode==2, mapId==5 */ }
TEST(peer_timeout_removes_player) { /* client berhenti update; setelah 5 s simulasi host PlayerTimedOut, slot hilang */ }
TEST(client_reports_host_lost) { /* host.stop() tanpa Leave; client HostLost setelah 5 s */ }
TEST(leave_is_immediate) { /* client.leave() -> host PlayerLeft < 0.5 s */ }
```

Waktu simulasi: `update(now)` dipanggil dengan jam palsu; socket tetap nyata di loopback.

- [ ] **Step 2: Run** → FAIL. **Step 3: Implement.** **Step 4: Run** → semua PASS.
- [ ] **Step 5: Commit** `feat(online): lobby, host and client sessions`

---

### Task 6: OnlineService + binding Lua + Android (build, izin, MulticastLock)

**Files:**
- Create: `Classes/Online/OnlineService.h/.cpp`, `Classes/Online/OnlineBindings.h/.cpp`
- Modify:
  - `Classes/AppDelegate.cpp`: satu baris `online::registerLuaBindings(pStack->getLuaState());` setelah Lua stack siap;
  - `proj.android-studio/app/jni/Android.mk`: tambah semua `Classes/Online/**/*.cpp`;
  - `AndroidManifest.xml`: `INTERNET`, `ACCESS_WIFI_STATE`, `ACCESS_NETWORK_STATE`, `CHANGE_WIFI_MULTICAST_STATE`;
  - `proj.android-studio/app/src/com/blacksoul/narutosenki/NarutoSenki.java`: `public static void setMulticastLock(boolean on)` (`WifiManager.MulticastLock`, tag `narsen_online`).

**Interfaces:**
- Consumes: `HostSession`, `ClientSession`, `online::setLogSink`.
- Produces:
  - `class OnlineService` (singleton):
    - `static OnlineService* get();`
    - `bool host(name); bool join(code, name); bool joinIp(ip, code, name); void leave(); void setMode(mode, map);`
    - `bool isHost() const; std::string code() const;`
    - di-tick lewat `Director::getScheduler()->scheduleUpdateForTarget(this, 0, false)` hanya selama sesi aktif;
    - mengambil MulticastLock via JNI saat host/join dan melepasnya saat `leave`;
    - sink log → `CCLog("[NARSEN_NET] %s")`.
  - Fungsi Lua (tabel global `online`):
    - `online.host(name)->bool`, `online.join(code,name)->bool|false,reason`, `online.joinIp(ip,code,name)->bool`, `online.leave()`, `online.setMode(mode,map)`;
    - `online.poll()->{ {type='joined'|'rejected'|'notFound'|'hostLost'|'lobby'|'playerJoined'|'playerLeft', reason=?, lobby={rev,mode,map,code,myId,isHost,slots={{id,name,isHost,connected}}}} }`;
    - `online.playerName()/online.setPlayerName(s)` (UserDefault `online_player_name`, maksimal 12 karakter ASCII, default `"Player " .. (1..9 acak)`).
  - `online.join` mengembalikan `false,'badCode'` bila `room::normalize` gagal.

- [ ] **Step 1:** Tulis implementasi + binding (tidak ada unit test C++ untuk glue cocos; diverifikasi di Step 3–4).
- [ ] **Step 2: Build** `./tools/narsen build --debug`. Expected: `Build successful`, tidak ada error di `Classes/Online`.
- [ ] **Step 3: Smoke di 1 HP**
  - Pasang APK, jalankan aplikasi, buka menu utama.
  - Logcat memuat satu baris `[NARSEN_NET] lua bindings registered` (dicetak `registerLuaBindings`). Tidak ada baris `[NARSEN_NET]` lain dan tidak ada `FATAL|SIGSEGV`.
  - Host/join sungguhan dites di Task 8 lewat UI.
- [ ] **Step 4: Regresi offline**
  - `./tools/narsen check --all` → 0 error; `python3 -m unittest discover -s tools/tests` → OK.
  - Free Battle 3v3 sampai battle jalan → logcat tanpa `[NARSEN_NET]` selain baris registrasi binding (service tidak aktif di offline).
- [ ] **Step 5: Commit** `feat(online): service, Lua bindings, Android permissions + multicast lock`

---

### Task 7: Lint `online-hook` (isolasi)

**Files:**
- Modify: `tools/narsen_lint.py` (check global baru), `tools/tests/test_narsen_lint.py` (atau file test lint yang ada)

**Interfaces:**
- Produces:
  - Check `online-hook` (error). Pola: file di luar `Classes/Online/**` dan `lua/online/**` yang memuat `online::`, `OnlineService`, `#include "Online/`, `require 'online` / `require "online`, atau `online.` (Lua, di awal ekspresi).
  - Allowlist: `ONLINE_HOOK_FILES = {"Classes/StartMenu.cpp", "Classes/AppDelegate.cpp", "lua/ui/init.lua"}`. Tahap berikutnya menambah file lewat plan-nya sendiri, dengan alasan tertulis.

- [ ] **Step 1: Test gagal:** `test_online_hook_rejects_unlisted_file` (fixture: file `Classes/GameLayer.cpp` sementara berisi `online::active()` → error `online-hook`) dan `test_online_hook_allows_listed_files`.
- [ ] **Step 2: Run** `python3 -m unittest tools.tests.test_narsen_lint -v` → FAIL.
- [ ] **Step 3: Implement** check di `lint_global`.
- [ ] **Step 4: Run** test + `./tools/narsen check --all` → 0 error.
- [ ] **Step 5: Commit** `feat(lint): online-hook isolation check`

---

### Task 8: Menu "Online Battle" + UI Lua (Online menu, Join, Room)

**Files:**
- Create:
  - `lua/online/OnlineMenu.lua`, `lua/online/JoinLayer.lua`, `lua/online/RoomLayer.lua`;
  - art `Resources/UI/NSWOS/menu/menu05.png` via `tools/build_nswos_ui.py` dari `raw_assets/branding/menu_online.png`.
- Modify:
  - `Classes/StartMenu.h`: enum `Item {FreeBattle, OnlineBattle, Options, Credits, Exit, ItemCount}`;
  - `Classes/StartMenu.cpp`: entri `{"menu/menu05", "Battle with friends nearby.", SELECT_SOUND}` di indeks 1; `case OnlineBattle:` memanggil `lua_call_func("enterOnlineMenu")`;
  - `Classes/Constants/UiFlowKeys.hpp`: `kEnterOnlineMenu = "enterOnlineMenu"`;
  - `lua/ui/init.lua`: `require 'online.OnlineMenu'`;
  - `tools/build_nswos_ui.py`: key `menu/menu05` dengan skala sama dengan `menu/menu01` (0.655).

**Interfaces:**
- Consumes: `online.*` (Task 6), helper `nswos.*`, `NswosSelect.textButton`.
- Produces: global Lua `enterOnlineMenu()`, yang mengganti scene ke OnlineMenu dengan `director.replaceSceneWithBrush`.

**Perilaku UI**

```
OnlineMenu:  [nama pemain: Player 3 (ubah)]   [BUAT ROOM]   [GABUNG ROOM]   (back -> StartMenu)
JoinLayer:   kode [K][7][Q][X] (keyboard sistem lewat CCEditBox / ui.newEditBox)  [CARI]
             status: "Mencari room K7QX..." | "Room tidak ditemukan" + [MASUKKAN IP] | "Ditolak: room penuh / versi berbeda"
RoomLayer:   judul "ROOM  K7QX" (besar, mudah dibacakan)   daftar 5 slot: nama + (HOST) + titik koneksi
             host: pilih MODE (1v1 / 3v3 / 4v4, yang tidak valid abu-abu) + MAP (pakai daftar map Map select)
             joiner: mode & map tampil read-only;  [KELUAR];  (START baru di Tahap 2: tombol tampil nonaktif "Segera")
```

- `RoomLayer` memanggil `online.poll()` tiap frame (`scheduleUpdateWithPriorityLua`) dan merender ulang hanya saat `lobby.rev` berubah.
- Event `hostLost` / `rejected` / `notFound`: tampilkan pesan (`nswos` confirm dialog), lalu kembali ke OnlineMenu.
- Tombol back/keluar memanggil `online.leave()` sebelum pindah scene.

**Art menu05**
- Generate lewat ChatGPT (ego-browser): teks "Online Battle" dengan gaya persis `Resources/UI/NSWOS/menu/menu01.png` (lampirkan sebagai referensi: brush putih-perak, outline gelap, background transparan atau polos untuk dibersihkan).
- Simpan raw ke `raw_assets/branding/menu_online.png`.
- Sebelum dipasang, buat contact sheet berdampingan dengan menu01 dan nilai kecocokan gaya (AGENTS §12 #8).

- [ ] **Step 1:** Art menu05 + manifest `build_nswos_ui.py` → `python3 tools/build_nswos_ui.py` sukses, `Resources/UI/NSWOS/menu/menu05.png` ada.
- [ ] **Step 2:** Implement StartMenu + 3 layar Lua. `luac -p lua/online/*.lua lua/ui/init.lua` → OK.
- [ ] **Step 3: Build + 1 HP**
  - Menu utama: Free Battle → **Online Battle** → Options → Credits → Exit (geser dengan panah).
  - Online Battle → Buat Room → kode tampil, slot 1 = nama sendiri (HOST).
  - Ganti mode/map tanpa error. Keluar kembali ke menu.
  - Gabung kode asal → "Room tidak ditemukan" setelah ±5 s + tombol Masukkan IP.
  - Logcat tanpa `LUA ERROR|FATAL|SIGSEGV`. Screenshot setiap layar.
- [ ] **Step 4: Regresi** Free Battle masih masuk mode select dan battle seperti sebelumnya; `narsen check --all` 0 error; unittest OK.
- [ ] **Step 5: Commit** `feat(online): Online Battle menu, join and room screens`

---

### Task 9: Checklist tes multi-HP untuk user + handoff

**Files:**
- Create: `docs/plans/2026-11-27-online-stage1-device-test.md`

Isi checklist (user menjalankan langsung dengan 2–5 HP):

1. **Wi-Fi sama:** host membuat room, joiner memasukkan kode, joiner masuk ≤ 5 s, nama keduanya tampil di semua HP.
2. **Hotspot:** HP host menyalakan hotspot, joiner terhubung ke hotspot itu, lalu ulangi langkah 1. Bila gagal, uji "Masukkan IP" (IP host tampil di RoomLayer host).
3. **Mode/map:** host mengganti mode/map; joiner melihat perubahan ≤ 1 s. Dengan 3 pemain, 1v1 tidak bisa dipilih.
4. **Pemain ke-6** ditolak "room penuh" (bila ada 6 perangkat).
5. **Joiner keluar** (tombol keluar), dan **joiner mematikan Wi-Fi**: hilang dari daftar ≤ 5 s.
6. **Host keluar** atau aplikasi host ditutup paksa: joiner kembali ke menu dengan "Host keluar" ≤ 5 s.
7. **Regresi:** Free Battle 1v1 dan 3v3 dimainkan sampai selesai, tanpa perbedaan.
8. **Bukti yang dikirim:** screenshot per langkah + `adb logcat | grep -E "NARSEN_NET|NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV"`.

- [ ] **Step 1:** Tulis dokumen.
- [ ] **Step 2:** Jalankan `./tools/narsen check --all`, unittest, `./tools/narsen build --debug`; lampirkan output ke handoff.
- [ ] **Step 3: Commit** `docs(online): stage-1 device test checklist`

---

## Tahap berikutnya (plan terpisah, ditulis setelah Tahap 1 lolos tes user)

- **Tahap 2:** select real-time (kursor 1P–5P, pick hero + tim, siap, START, loading serentak, `GameMode::Online` + handler komposisi Classic/FourVsFour/OneVsOne).
- **Tahap 3:** battle inti (RemoteController di host, puppet + snapshot 20 Hz + input 30 Hz, interpolasi/prediksi walk, HP/kill/game over, ougi pause global).
- **Tahap 4:** minion, tower, Mon/Projectile, transform, summon, gear/gold, rekor.
- **Tahap 5:** polish, putus di tengah battle (COM mengambil alih), uji 5 HP.
