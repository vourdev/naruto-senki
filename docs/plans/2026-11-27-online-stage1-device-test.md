# Online Battle Tahap 1: checklist tes di HP

Tahap 1 mencakup: menu **Online Battle**, membuat room dengan kode, bergabung lewat Wi-Fi atau hotspot yang sama, dan lobby real-time. Pemilihan karakter dan battle belum ada; tombol START sengaja nonaktif.

- Branch: `feat/online-battle-stage1` (worktree `/Users/zero/Projects/NARSEN/wt-online`)
- APK: `projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/debug/narutosenki-debug.apk`

## Persiapan

1. Pasang APK yang sama di semua HP (2–5 HP).
2. Semua HP di **Wi-Fi yang sama**, atau semua tersambung ke **hotspot salah satu HP**.
3. Log per HP: `adb -s <serial> logcat -c`, lalu setelah tes `adb -s <serial> logcat -d | grep -E "NARSEN_NET|NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV"`.

## Langkah

| # | Langkah | Hasil yang benar |
| :--- | :--- | :--- |
| 1 | Menu utama, geser panah | Urutan: Free Battle → **Online Battle** → Options → Credits → Exit. Teks bawah: "Battle with friends nearby." |
| 2 | Online Battle → ubah nama → keluar → masuk lagi | Nama tersimpan (maks. 12 karakter) |
| 3 | HP A: CREATE ROOM | Judul `ROOM XXXX` (4 karakter), slot 1P = nama A + `HOST` + `(YOU)`, baris "Share this code - IP x.x.x.x" |
| 4 | HP B: JOIN ROOM → ketik kode → SEARCH | ≤ 5 detik masuk room. Di A dan B tampil 2 pemain dengan nama benar |
| 5 | Ulangi langkah 4 dengan **hotspot HP A** | Sama dengan langkah 4. Bila "Room not found": isi IP host (lihat baris IP di HP A) → ENTER IP → masuk |
| 6 | A mengganti MODE (1v1/3v3/4v4) dan STAGE (`<` `>`) | B melihat perubahan ≤ 1 detik. Tombol mode dan stage di B nonaktif |
| 7 | Tambah pemain ke-3 (HP C) | 1 VS 1 otomatis berpindah ke 3 VS 3 dan tombol 1 VS 1 nonaktif |
| 8 | Kode salah (mis. `ABCD`) | "Room not found…" + kolom IP muncul. Kode berisi 0/O/1/I/L ditolak langsung |
| 9 | Pemain ke-6 (bila ada 6 HP) | "Room is full (5 players)." |
| 10 | B menekan LEAVE | B hilang dari daftar di A ≤ 1 detik |
| 11 | B mematikan Wi-Fi / menutup paksa aplikasi | B hilang dari daftar di A ≤ 5 detik |
| 12 | A menekan LEAVE | B kembali ke menu Online Battle dengan pesan "Connection to the room was lost." ≤ 1 detik |
| 13 | Aplikasi A ditutup paksa | B kembali ke menu dengan pesan yang sama ≤ 5 detik |
| 14 | Hotspot: HP host **data seluler mati**, joiner **data seluler nyala** | Joiner tetap menemukan room (lewat gateway DHCP / sweep subnet). IP yang tampil di host adalah IP hotspot (192.168.x.x / 10.x.x.x), bukan IP operator |
| 15 | Regresi: Free Battle 1v1 dan 3v3 sampai selesai | Sama seperti sebelumnya. Log `NARSEN_NET` hanya berisi "lua bindings registered" |

## Bukti yang dikirim

Kirim per langkah: screenshot dan potongan logcat dari setiap HP. Untuk langkah yang gagal, sebutkan juga jaringan yang dipakai (Wi-Fi rumah atau hotspot) dan merek HP.
