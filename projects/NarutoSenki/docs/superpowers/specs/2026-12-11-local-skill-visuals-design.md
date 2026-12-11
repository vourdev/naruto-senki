# Design: efek layar lokal (backdrop ougi, inversi Sasuke Rinnegan) + jejak air Tobirama Ronin

Tanggal: 2026-12-11 · Status: disetujui user

## Intent
Efek visual yang menutupi layar sebaiknya hanya tampil di layar pemain yang memakainya. Pemain lain tetap melihat CutIn ougi dan animasi skill, tetapi tidak kehilangan pandangan ke map. Ini berlaku untuk offline (COM musuh atau teman) dan online (tiap HP). Selain itu ada perbaikan posisi jejak air Tobirama Ronin.

## 1. Background ougi hanya di layar pemakai
- **Cakupan:** 27 Mon ber-behaviour `ScreenBackdrop`/`ScreenOverlay` (`Classes/Core/Mon/ScreenBackdrop.hpp`), mis. PainRoninSamurai ×9, PainTendo Rinnegan/Rain, PainNingendoOugiBg, KawakiAdult ×2, HimawariTBVTsukuyomiBg, NagatoKidHasan, OugaYatsume ×2, MetalLeeBgFr, MifuneGrass_1/2/3, MinatoHokageJibakuEX, ObitoZetsuJibaku, ShisuiTuji, ShindenSasukeBlank, KabutoSageModeBg, PainShoryu.
- **Tidak termasuk (keputusan user):**
  - background yang menyatu dengan serangan (Mon ber-hitbox seperti `MenmaFireRain`, `MenmaUnmaskedSakuraBom`, `PainPaperRain`, `PainFakeKisame`, `JuraKaiten`, `IzunaFireRain`, `KabutoDragonBigLight`);
  - background yang tergambar di frame hero (Itachi S5, Deidara S5, MadaraUchiha S5, TobiExtermination S4, MinatoEdoKcm S5, dll.);
  - efek layar penuh non-backdrop (`HizashiHasan`, `HizashiFlash`, `OnokiRain`, `FugakuShoryu`);
  - backdrop kecil (Tobirama Ronin S5).

  Semua ini tetap tampil di semua pemain.
- **Pendekatan (dipilih: A):** di `ScreenBackdrop::onSpawn` cari hero pemilik (rantai master/persistent owner, termasuk summon/clone). Bila pemiliknya ≠ `getGameLayer()->currentPlayer`:
  - `setVisible(false)`;
  - menara tidak digeser (`s_active` tidak dihitung);
  - Mon tetap hidup, sehingga hitbox (mis. `MifuneGrass_3`), timing, dan `setDetonation` tidak berubah.

  Online: tiap HP menjalankan Mon untuk hero puppet, dan tiap HP mengecek pemain lokalnya sendiri.
  - *Alternatif ditolak:* B (flag `localOnly` per XML) rawan terlewat saat import hero baru; tidak spawn Mon merusak hitbox dan sinkron online.
- **CutIn:** tidak diubah, tetap tampil di semua perangkat.

## 2. Tobirama Ronin S1: jejak air saat buff
- **Penyebab:** `skill11` (walk saat buff 17) memanggil `setBullet TobiramaRoninSamuraishui`. Peluru memakai `Bullet::onSpawn` default: muncul x±32 dan y + setengah tinggi kanvas badan, lalu meluncur 192 px ke depan. Akibatnya jejak air melayang di pinggang dan lari menjauh.
- **Pendekatan (dipilih: A):** class peluru khusus (`Core/Projectile/<Nama>.hpp`, `BulletProvider.hpp`, behaviour di XML) yang muncul di kaki (y = y tanah caster, x = posisi caster). Peluru tidak meluncur; ia memutar 4 frame `Skill6_*` (termasuk `setMove -10` bawaan paket) lalu hilang. Hitbox/damage bullet tetap.
  - *Ditolak:* mengubah offset frame (AGENTS §12 #17).

## 3. Sasuke Rinnegan S1 (Amenotejikara): inversi warna lokal
- **Tampilan (gambar contoh user):**
  - seluruh dunia game (map, unit, efek) dibalik warnanya;
  - target tukar posisi tampil sebagai siluet hitam-putih kontras tinggi;
  - HUD tetap normal.
- **Hanya untuk pemakai:** efek dibuat hanya bila caster = `currentPlayer` di HP tersebut. COM, pemain lain, dan HP lain tidak terkena.
- **Pendekatan (dipilih: A):**
  - lapisan putih selebar area pandang (ikut kamera, seperti `ScreenOverlay`) di atas map dan unit, dengan blend `GL_ONE_MINUS_DST_COLOR`, sehingga semua yang ada di bawahnya terbalik warnanya;
  - target dinaikkan z-order-nya ke atas lapisan dan diberi shader siluet (grayscale + threshold kontras);
  - setelah efek selesai, z-order dan shader target dipulihkan.
  - *Ditolak:* B (shader per tile/unit, berat dan rawan tertinggal); C (render seluruh layer ke tekstur, berat, bentrok dengan render texture pause).
- **Durasi (keputusan user: "tetap seperti sebelumnya"):** mengikuti umur Mon `SasukeRinneganRinneEye` yang sudah ada. Efek mulai saat mata muncul dan berakhir saat Mon itu `setDetonation`. Tidak ada timer baru. (Dikonfirmasi user 2026-12-11.)
- **Pemulihan wajib:** target mati atau keluar, caster mati, transform, keluar match, pause/CutIn. Dalam semua kondisi ini target tidak boleh tertinggal sebagai siluet.

## Anti-goals
- Gameplay (hitbox, damage, durasi skill, sinkron online) tidak berubah.
- HUD tidak ikut terbalik.
- Hero dan frame lain tidak disentuh.

## Verifikasi
- `./narsen check --all` 0 error;
- `--strict` untuk TobiramaRoninSamurai, SasukeRinnegan, PainRoninSamurai;
- unit test tooling;
- build release, dengan ukuran dan SHA-256 dilaporkan.
- E2E di HP user (tanpa emulator):
  - offline: lawan COM PainRoninSamurai ougi (layar saya tanpa backdrop, CutIn tampil); saya pakai PainRoninSamurai (backdrop penuh);
  - Tobirama Ronin S1 lalu berjalan (jejak di kaki);
  - Sasuke Rinnegan S1 (map terbalik, target siluet, pulih normal);
  - online 2 HP untuk item 1 dan 3.

## Revisi setelah E2E user (2026-12-11)
- Tobirama Ronin: jejak air dihapus; walk stance memakai `setMove 5` per frame seperti Walk biasa (dulu tanpa setMove → lebih lambat). `GroundTrail` + Projectile `TobiramaRoninSamuraishui` dihapus.
- Sasuke Rinnegan: inversi dipersingkat — berakhir 0.65 s setelah mata muncul (mata ±0.9 s) atau saat mata hilang, mana yang lebih dulu.
- Character select: swipe list tidak memainkan suara (panah/tab tetap).
