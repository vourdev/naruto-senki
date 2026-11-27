# Batch hero baru — checklist tes di HP

Branch `feat/new-heroes-batch` (worktree `/Users/zero/Projects/NARSEN/wt-online`).
APK debug: `projects/NarutoSenki/proj.android-studio/app/build/outputs/apk/debug/narutosenki-debug.apk`.
Ringkasan art: `/Users/zero/Projects/NARSEN/raw_assets/branding/refs/new_heroes_batch.png`.

| # | Hero | Langkah | Hasil yang benar |
| :--- | :--- | :--- | :--- |
| 1 | Roster | Character select halaman 2 dan 5 | Halaman 2: slot Obito = ObitoZetsu (tidak ada ObitoUnmask/Tobi). Halaman 5: NarutoHokage di sebelah ShindenSasuke. Label nama 2 baris (kanji + romaji) |
| 2 | ObitoZetsu | Training: skill 1–5, ougi 1/2 | Semua animasi tampil, ikon skill hanya efek. Ougi 2 menembakkan peluru Gedo, efek `ObitoZetsuJibaku` muncul **bukan** efek milik Pain. Suara tiap skill terdengar |
| 3 | Deidara | Skill 1–5 | Bom tanah liat (skill 1) muncul lalu meledak dan hilang; tidak ada burung tanah liat / centipede lama |
| 4 | Itachi | Skill 3 (clone gagak), skill 4 (Amaterasu), ougi 2 | Clone dan api muncul di target, menyerang, lalu hilang (tidak tertinggal berjalan) |
| 5 | SasukeRinnegan | ImmortalSasuke → ougi 2 transform → skill 2 | Skill 2 = Chidori Amaterasu (petir hitam + mata Rinne-sharingan, dash); ikon skill 2 baru. Skill 1 (Amenotejikara), 3–5 tetap seperti sebelumnya |
| 6 | NarutoHokage | Skill 1 (clone), 3 (Rasenshuriken), ougi 2 | Clone menyerang; Rasenshuriken terbang ke target; ougi 2: serangan Hokage, Kurama menjulurkan tangan, lalu Naruto berubah ke Baryon (HUD, avatar, ikon ikut berganti) |
| 7 | NarutoBaryon | Setelah transform: skill 1–5, mati dan respawn | Semua skill tampil; ougi 2 Kurama **tidak** menambah HP; setelah respawn tetap Baryon |
| 8 | COM | 3v3 dengan COM memakai hero-hero di atas | COM memakai skill (`adb logcat | grep NARSEN_AI`) |
| 9 | Regresi | Free Battle 3v3 dengan Naruto, Sakura, Pain, YugitoEdo, Motoi | Normal (Mon lama Deidara/Itachi yang dipakai unit lain masih ada) |

Log per HP: `adb -s <serial> logcat -d | grep -E "NARSEN_ERR|LUA ERROR|FATAL|SIGSEGV"` → kosong.
