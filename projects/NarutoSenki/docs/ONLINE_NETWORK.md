# Online Battle — Wi-Fi, Hotspot QR, dan UDP

Dokumen ini menjelaskan cara dua (atau lebih) HP bertemu di satu jaringan untuk **Wi-Fi Battle**,
termasuk mode yang disediakan game, izin Android yang dibutuhkan, dan cara membaca log jaringan.

Aturan umum: protokol battle tetap **UDP host-authoritative** (`Classes/Online/**`). Dokumen ini
tidak mengubah protokol, hanya cara HP masuk ke jaringan yang sama.

## Tiga jalur koneksi

| Jalur | Siapa yang menyiapkan jaringan | Kapan dipakai |
| :--- | :--- | :--- |
| **LAN router 5 GHz** | Router/AP rumah | Semua HP tersambung ke SSID yang sama. Paling stabil. |
| **LocalOnlyHotspot + QR** | HP host (dari dalam game) | Tidak ada router; host menyalakan hotspot 5 GHz (fallback 2,4 GHz) dan joiner memindai QR. |
| **IP manual** | Apa pun | Discovery gagal tetapi IP host diketahui (row "Host IP" di panel JOIN). |

Discovery (`Classes/Online/Session/Discovery.cpp`) menyapu broadcast, subnet /24, dan DHCP gateway
(`NarutoSenki.getWifiGateway()`), jadi hotspot Android 11+ yang tidak memakai `x.x.x.1` tetap
ditemukan. Selama sesi berjalan proses di-bind ke network Wi-Fi (`NarutoSenki.bindWifiNetwork`,
`bindProcessToNetwork`) supaya UDP tidak keluar lewat data seluler saat hotspot tanpa internet.

## Mode A — LAN router 5 GHz

Tidak ada API khusus: host dan joiner cukup memilih SSID yang sama.

- Panel CREATE ROOM menampilkan **SSID + pita** dari `online.networkInfo()`.
- Jika terdeteksi 2,4 GHz, label berubah menjadi peringatan (warna emas):
  `Wi-Fi: <ssid> (2.4 GHz - use 5 GHz for less lag)`. Game tetap boleh lanjut.
- Alur: host menekan **HOST** → kode 4 huruf muncul di RoomLayer → joiner mengetik kode → **SEARCH**.
- 5 GHz mengurangi rebutan airtime; lag yang tersisa ditangani protokol (lihat `[NARSEN_NET]`).

## Mode B — LocalOnlyHotspot + QR

Host menyalakan hotspot lokal dari panel CREATE ROOM:

1. Tekan **HOTSPOT + QR**.
2. Android meminta izin **lokasi** (wajib untuk `startLocalOnlyHotspot` pada Android 8–12) dan
   Location Services harus aktif. Setelah izin diberikan, hotspot langsung dinyalakan otomatis
   (satu kali tekan tombol); jika Location Services mati, game menampilkan pesan.
3. Android membuat SSID/password sendiri (API publik `LocalOnlyHotspot` belum mengizinkan
   aplikasi memilih SSID, password, maupun membaca band pada `compileSdk 31` —
   `SoftApConfiguration.getBand()` tidak ada di SDK publik). Kartu QR menampilkan
   **Band: auto**; untuk 5 GHz yang pasti, pakai Mode A (router).
4. Saat state `ready`, muncul kartu **HOTSPOT READY**: QR, SSID, password, pita, dan tombol
   **HOST ROOM** / **STOP**.
5. Joiner memindai QR dengan aplikasi **kamera bawaan** (payload `WIFI:T:WPA;S:...;P:...;H:false;;`),
   memilih **Stay connected** saat Android mengingatkan "no internet", lalu mengetik kode 4 huruf
   yang muncul setelah host menekan **HOST ROOM**.

QR dibuat di HP host oleh encoder bawaan (`Classes/Utils/QrCode.cpp`, byte mode, ECC M) dan
dirender ke PNG di writable path (`Classes/Utils/QrCodePng.cpp`); game **tidak** meminta izin
kamera.

Hotspot dihentikan otomatis saat sesi online berakhir (`OnlineService::leave`) atau saat lobby
ditinggalkan tanpa masuk room.

## Izin Android

`AndroidManifest.xml`:

- `ACCESS_FINE_LOCATION` — runtime, dipakai `LocalOnlyHotspot` (targetSdk 31) dan untuk membaca
  SSID.
- `CHANGE_WIFI_STATE` — menyalakan hotspot.
- `ACCESS_WIFI_STATE`, `ACCESS_NETWORK_STATE`, `CHANGE_WIFI_MULTICAST_STATE`, `INTERNET`,
  `WAKE_LOCK` — sudah ada untuk UDP/discovery.

Tidak ada `CAMERA` dan tidak ada `NEARBY_WIFI_DEVICES`: `targetSdk` masih 31, sehingga Android 13
memakai jalur izin lokasi lama. Jika `targetSdk` dinaikkan ke 33+, tambahkan
`NEARBY_WIFI_DEVICES` (dengan `usesPermissionFlags="neverForLocation"`) dan sesuaikan
`WifiHostBridge.requestPermissions()`.

## Berkas terkait

| Berkas | Peran |
| :--- | :--- |
| `proj.android-studio/app/src/com/kenshin/narutosenki/WifiHostBridge.java` | LocalOnlyHotspot, band, permission, info jaringan |
| `Classes/Online/Platform/WifiHostBridge.cpp` | Jembatan JNI + fallback non-Android |
| `Classes/Utils/QrCode.{h,cpp}`, `QrCodePng.cpp` | Encoder QR + render PNG |
| `Classes/Online/OnlineBindings.cpp` | `online.startHotspot/stopHotspot/hotspotInfo/networkInfo/hotspotQr/...` |
| `lua/online/OnlineWifiLayer.lua` | Panel mode, label pita, kartu QR |

## Log dan diagnosis

`[NARSEN_NET]` ditulis setiap 2 detik selama sesi (`stats client ...` / `stats host ...`): RTT,
jitter, interval snapshot, byte — host juga mem-ping joiner, jadi kedua sisi punya angka RTT.
Di logcat:

```bash
adb logcat | grep -E "NARSEN_NET|NARSEN_ERR|NARSEN_WARN"
```

| Gejala | Penyebab / tindakan |
| :--- | :--- |
| Tombol hotspot meminta izin terus | Izin lokasi ditolak permanen → Settings → App → Permissions → Location → Allow. |
| `Hotspot unavailable: location` | Location Services (GPS) mati; Android mewajibkannya untuk hotspot. |
| `Hotspot: hotspot_3` (atau kode lain) | ROM/OEM menolak LocalOnlyHotspot (mis. kebijakan MIUI). Pakai Mode A atau IP manual. Band hotspot tidak bisa dipilih atau dibaca lewat API publik; kartu QR menampilkan `Band: auto`. |
| QR tidak muncul | `hotspotQr()` mengembalikan path kosong → cek `NARSEN_NET qr write failed`; SSID/password tetap ditampilkan. |
| Joiner tidak menemukan room setelah scan | Pastikan memilih **Stay connected**; tunggu ~2 s; jika tetap gagal, pakai IP host (tampil di kartu QR? tidak — minta host membaca `online.localIp()` dari log) atau Mode A. |
| Pita tertulis 2,4 GHz | Pindah ke SSID 5 GHz di router (Mode A). Hotspot lokal tidak bisa memilih band, jadi kartunya selalu `auto`. |

## Batasan

- LocalOnlyHotspot hanya Android; iOS tidak menyediakan API setara.
- Hotspot tanpa internet memicu dialog sistem; pengguna harus memilih tetap terhubung.
- Jika ponsel joiner memakai opsi "Switch to mobile data" dengan hotspot tanpa internet, sesi
  tetap di-bind ke Wi-Fi oleh game; tanpa binding itu discovery dan IP manual sama-sama gagal.
- 5 GHz tidak selalu tersedia (perangkat/ROM); fallback 2,4 GHz otomatis.
- QR standar hanya menyambungkan Wi-Fi; kode room tetap diketik (tanpa kamera di game).
