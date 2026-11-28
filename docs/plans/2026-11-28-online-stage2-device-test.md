# Online Battle Tahap 2: Checklist Tes Multi-Device (2–10 HP, 1v1–5v5)

Tahap 2 menambahkan **Character Select real-time (30 detik, pilihan COM oleh Host)**, **Load Barrier**, **Authoritative Host Battle Sync (1v1–5v5, maks. 10 pemain)**, dan **Scoreboard 5v5 (`list_5.png`)** beserta perbaikan bug reliabilitas `B10–B19`.

- Branch: `feat/online-battle`
- Release APK: `projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/release/narutosenki-release.apk`
- Debug APK (dengan log `NARSEN_NET`): `projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/debug/narutosenki-debug.apk`

## Persiapan

1. Pasang APK versi yang sama pada 2–10 HP di **Wi-Fi yang sama** atau **hotspot salah satu HP**.
2. Aktifkan log per HP sebelum pengujian:
   `adb -s <serial> logcat -c`
3. Setelah tes:
   `adb -s <serial> logcat -d | grep -E "NARSEN_NET|NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV"`

## Matriks Pengujian Multi-Device

| # | Skenario | Langkah | Hasil yang Diharapkan |
| :--- | :--- | :--- | :--- |
| 1 | Lobby 10 Slot & Mode `1v1–5v5` | HP A klik `CREATE ROOM`, lihat mode selector (`1v1`, `2v2`, `3v3`, `4v4`, `5v5`) & grid 2x5 (1P–10P) | Sendirian: tombol `START` nonaktif ("Need 2+ players"). HP B join -> `START` aktif |
| 2 | Penyesuaian Mode Otomatis (`B11`, kapasitas 10) | HP A pilih `2v2`, lalu 5 HP masuk lobby (total 5) | Mode otomatis naik ke `3v3`; mode lebih kecil (`1v1`/`2v2`) nonaktif. Joiner ke-11 ditolak `"Room is full (10 players)."` |
| 3 | Late Join Ditolak (`B11`) | HP A menekan `START`; HP C mencoba join kode yang sama | HP C langsung ditolak dengan `"Match already started."` |
| 4 | Rejoin Tanpa Duplikat (`B15`) | 2 HP memakai nama default (`Player XX`), B force-close lalu join lagi sebelum timeout | Identitas `clientId` menggantikan slot lama; tidak muncul 2 baris pemain yang sama |
| 5 | Select Screen & Pilihan COM oleh Host | Mode `3v3` dengan 2 HP (A+B): A pilih hero untuk diri sendiri lalu tap slot COM (`COM` konoha/akatsuki) | B melihat highlight slot & perubahan hero real-time; tombol `START COM -> READY` mengisi COM yang belum dipilih, timer `30s` berjalan sinkron |
| 6 | Load Barrier (`Waiting for players...`) | A & B READY -> masuk loading map & preloading hero | Perangkat yang selesai duluan menampilkan `"Waiting for players..."` sampai semua peer mengirim `ClientLoaded` (atau timeout 20 detik), lalu countdown `"START!"` berjalan serentak |
| 7 | Sinkronisasi Gameplay (`1v1`, `2v2`, `3v3`, `4v4`, `5v5`) | Uji gerakan, Normal Attack (termasuk hold FinalNaruto), Skill 1–3, Ougi 1–2, Transform, Ramen, Beli/Jual/Pakai Gear | HP bar, cooldown, koin, level, transformasi, creep/flog, dan tower hancur tersinkron pada semua klien tanpa double-damage atau desync |
| 8 | Sinkronisasi Guardian (`Enemy` & `Team`) | Di HP A Options: matikan Team Guardian, nyalakan Enemy Guardian. HP B punya setelan kebalikan. Center Tower turun <= 80% | Kedua HP mengikuti setelan **Host** (preload & spawn Han/Roshi hanya di sisi yang dipilih Host) |
| 9 | Disconnect Mid-Battle (`PlayerToCom` & `HostLost`) | (a) HP B dimatikan Wi-Fi saat battle; (b) pada tes lain HP A force-close saat battle | (a) Hero B otomatis berubah menjadi COM di HP A & B lain; (b) klien menampilkan `"Host disconnected"` lalu kembali bersih ke menu Online |
| 10 | Match End Scoreboard 5v5 (`GameOver` & Return) | Menangkan match `5v5` (termasuk match singkat < 65 detik di tes QA) | Layar `Victory`/`Defeat` menampilkan 5 baris Konoha vs 5 baris Akatsuki (`list_5.png`) tanpa force-close anti-cheat; menekan BACK kembali ke menu Online |
