# Naruto Senki (NARSEN) Modding Rules & Knowledge Base

Panduan dan aturan baku ini dibuat untuk menjaga konsistensi visual, stabilitas gameplay, dan mencegah terulangnya bug visual maupun fungsional pada modding **NarutoSenki-Blacksoul**.

---

## 1. Prinsip Utama: Source of Truth (SoT) Naruto
* **Karakter Naruto (dan variasinya seperti NarutoSage)** adalah standar mutlak (*Source of Truth*) untuk proporsi, framing wajah, skala, dan posisi visual di seluruh tipe asset UI.
* Setiap kali membuat atau memodifikasi asset karakter baru, **WAJIB** menyandingkan dan mencocokkannya dengan asset Naruto terkait.

---

## 2. Standar Visual Asset Karakter

### A. Gaya Artwork & Karakteristik Gambar
1. **Wajib 2D Cel-Shaded Anime:** Hanya gunakan artwork 2D bergaya anime cel-shaded dengan garis tegas (linework) dan shading datar/kartun.
   * **DILARANG** menggunakan render 3D / model 3D CGI (seperti model game Storm Series dengan shading halus/gradasi komputer).
2. **Background Bersih (Transparan):**
   * Artwork harus memiliki background 100% transparan.
   * **DILARANG** memilih gambar dengan efek visual berlebihan di belakangnya (seperti pusaran aura tebal, api, petir, background bulan/cakrawala), karena akan merusak keterbacaan CutIn, Record, dan Avatar.
3. **Penuhi Frame Karakter (Anti-Empty Space):**
   * **DILARANG** mengisi space kosong dengan menambahkan bingkai/lingkaran tambahan di dalam avatar.
   * Isi space kosong dengan memperbesar atau memposisikan kepala/rambut karakter agar mengisi penuh frame.
4. **Anti-Flat Cut (Preservasi Elemen Khas & Anggota Tubuh):**
   * **DILARANG** memotong elemen khas karakter (seperti bola Gudōdama Hagoromo atau pose tangan terulur Kaguya) dengan batas crop sempit atau garis potong lurus (*flat cut*).
   * Elemen khas dan tangan/lengan harus dibiarkan utuh ke arah samping. Pemotongan hanya diperbolehkan pada area atas (seperti ujung tanduk Kaguya) jika diperlukan agar tidak menabrak bar profile HUD atas.
5. **Kriteria Pose Wajah Terbuka (Anti-Obscured Face):**
   * Wajah karakter **HARUS** terbuka dan mudah dikenali.
   * **DILARANG** memilih pose di mana tangan, senjata, jubah, atau rambut tebal menutupi mata, hidung, atau mulut karakter (seperti pose Mei Terumi yang menutupi dagu atau rambut menutupi satu mata penuh).
6. **Konsistensi Visual Antar Asset (Costume & Style Uniformity):**
   * Seluruh asset pendukung satu karakter (`_select`, `_half`, `_full`, `_avatar`, `_CutIn`) **WAJIB** konsisten dalam hal kostum, bentuk rambut, dan gaya seni.
   * **DILARANG** mencampur varian kostum yang berbeda (misalnya kartu seleksi bertelanjang dada tetapi half preview mengenakan haori/jubah putih).

### B. Spesifikasi Dimensi & Framing Tiap Asset

| Asset | Ukuran | Path | Standar Framing & Pemotongan |
| :--- | :--- | :--- | :--- |
| **Avatar UI (HUD)** | `100x88` | `Resources/UI/{Hero}_avatar.png` | Posisi mata pada `y ≈ 34`, mulut `y ≈ 52`, pusat wajah `x ≈ 53.5`. Rambut/tanduk harus berada di area atas kanvas (`y=[0, 15]`), dahi dan mata **TIDAK BOLEH** terpotong. Potong busur bawah dengan radius mask resmi (`dist > 33.5` untuk `yy >= 54`). |
| **CutIn Banner** | `200x200` | `Resources/Ougis/{Hero}_CutIn.png` | **Close-up wajah/bust dinamis** (tinggi kepala ~85–100px) dengan ekspresi intens. Dilarang memotong tangan atau bola Gudōdama secara kasar; dilarang mengecilkan seluruh badan (*full-body*) ke dalam kotak 200x200. |
| **Record Full** | `232x205` | `Resources/Record/{Hero}_full.png` | Pose bust dinamis. Karena tabel hasil battle (*Defeat/Victory*) menutupi sisi kiri layar, karakter harus diposisikan di sisi kanan/tengah-kanan agar kepala dan dada terlihat jelas, dengan soft alpha fade di tepi. |
| **Select Card** | `35x65` | `Resources/Select/{Hero}_select.png` | **Wajah penuh terpusat:**<br>• Pusat horizontal wajah `x ≈ 17.5` (rentang `[16.5, 18.5]`).<br>• Level mata vertikal `y ≈ 26–29` (~40–43% dari atas kanvas, identik dengan Naruto SoT).<br>• Lebar wajah mengisi ~65%–75% interior kartu.<br>• Kedua mata, pelindung dahi/poni, hidung, mulut, dan dagu **WAJIB** terlihat jelas.<br>• **DILARANG** memotong separuh wajah (*half-face cut*).<br>• **DILARANG** mendistorsi/menarik aspek rasio (*stretching*).<br>• Bingkai emas dan bentuk miring resmi dari template `None_select.png`. |
| **Half Portrait** | `Tinggi ~180-260, Lebar Dinamis (min 120)` | `Resources/Select/{Hero}_half.png` | Potret tubuh bagian atas/dada di layar seleksi (`SelectLayer.lua`, anchor `0,0` di `28,12`). Lebar dinamis adaptif agar elemen samping (bola Gudōdama, tangan, senjata) tidak terpotong flat. |
| **Small Icon** | `32x26` | `Resources/Result/{Hero}_small.png` | Close-up wajah (mata & hidung dominan) dengan 1px solid black border di tepi kanvas. |
| **RP Icon** | `34x34` | `Resources/Report/{Hero}_rp.png` | Icon lingkaran close-up wajah dengan 1px gold ring. |

---

## 3. Hierarki & Prioritas Pemilihan Sumber Asset

Untuk mencegah penggunaan asset mod pack pihak ketiga yang berkualitas rendah atau tidak proporsional:
1. **Prioritas 1 (Sumber Mutlak Resmi):** Selalu prioritaskan asset resmi bawaan Naruto Senki (tersedia di `raw_assets/v1.27_beta4_sliced/` atau `raw_assets/extracted_v1.27_beta4/`). Asset ini adalah standar baku yang paling optimal dan sesuai dengan estetika game.
2. **Prioritas 2 (Official Anime 2D Renders):** Gunakan official artwork 2D anime dari game resmi Naruto (*Naruto Online*, *Naruto Mobile*, atau *Ultimate Ninja* anime 2D cutouts) yang memiliki linework tajam, warna saturated, dan cel shading bersih.
3. **Penyaringan Mod Pack 3rd Party:** DILARANG langsung mengimpor custom asset mod pack (seperti pack 5 Kage) tanpa terlebih dahulu menguji keselarasan visualnya dengan Naruto, Onoki, Fuu, dan Kimimaro.

---

## 4. Standar Label Nama Karakter (`Resources/Select/{Hero}_font.png`)

Format label nama pada layar pemilihan karakter **WAJIB** mengikuti standar resmi dua baris (seperti `漩涡鸣人 / UZUMAKI NARUTO` atau `千手柱間 / SENJU HASHIRAMA`):

1. **Baris Atas (Kanji / Katakana):**
   * Menggunakan font kaligrafi resmi game: `fztc.ttf` (tersedia di `raw_assets/extracted_nsvk_assets/Fonts/fztc.ttf`).
   * Warna isi: Gradasi tan/oranye (`#DE9B67` ke `#E2BA83`).
   * Outline: Stroke hitam halus ~1.8px (supersampled 2x/3x antialiased) dengan outer glow putih lembut (radius 1.2px, alpha ~75).
2. **Baris Bawah (Romaji / English):**
   * Menggunakan font brush resmi: `njnaruto.ttf` (tersedia di `raw_assets/extracted_v1.27_beta4/assets/Fonts/njnaruto.ttf`).
   * Warna isi: Putih bersih (`#FFFFFF`).
   * Outline: Stroke hitam halus ~1.4px (supersampled 2x/3x antialiased).
3. **Rasio Border Halus (Anti-Thick Border):**
   * **DILARANG** menggunakan stroke hitam tebal 3px solid tanpa antialiasing yang membuat border hitam mendominasi huruf.
   * Rasio piksel hitam terhadap total piksel teks harus dijaga pada kisaran **24%–28%** (identik dengan standar resmi Naruto yang berukuran 25.9%).
4. **Lebar Kanvas Dinamis:** Gunakan lebar adaptif `cw = max(140, tw + 24)` dengan tinggi `58px` agar nama panjang tidak terpotong di tepi.

---

## 5. Aturan Pemrograman Lua & Cocos2d-x UI Flow

Untuk mencegah runtime crash atau game macet saat interaksi menu dan start game:

1. **Aturan Deklarasi Scope Lua (*Forward Declaration* pada Closure):**
   * Di Lua, jika closure fungsi (seperti listener pada `ui.newImageMenuItem`) merujuk ke variabel penampung menu (`actionMenu`), variabel tersebut **WAJIB** dideklarasikan lokal terlebih dahulu di atas tombol (`local actionMenu`).
   * **DILARANG** menulis `local actionMenu = ui.newMenu(...)` di baris bawah setelah listener yang mengaksesnya, karena Lua akan memperlakukannya sebagai global `nil` yang memicu fatal runtime crash saat tombol ditekan.
2. **Defensive Guard pada Callback UI:**
   * Selalu gunakan defensive check pada manipulasi menu di dalam closure:
     ```lua
     if actionMenu then actionMenu:setEnabled(false) end
     ```
3. **Pembersihan Modal Layer Sebelum Transisi Scene:**
   * Sebelum memanggil transisi battle `self:onGameStart()`, semua modal dialog atau child layer (seperti `self._mapSelectLayer`) **HARUS** dibersihkan dan di-nullify:
     ```lua
     if self._mapSelectLayer then
         self._mapSelectLayer:removeFromParentAndCleanup(true)
         self._mapSelectLayer = nil
     end
     ```
4. **Validasi Sintaks Lua Wajib Pre-Commit:**
   * Setiap kali mengedit file `.lua`, selalu jalankan verifikasi sintaks:
     ```bash
     luac -p <path-to-lua-file>
     ```

---

## 6. Aturan Skill XML & Monster/Bullet Entity

Untuk menghindari bug animasi atau objek melayang:
1. **Posisi Spawn Objek (`setMon` / `setBullet`):**
   * Entity monster/peluru mewarisi koordinat posisi caster `(X, Y)` saat fungsi dipanggil.
   * Jika karakter sedang melompat/berteleportasi ke udara (`setTransport`), **JANGAN** memanggil spawn efek tanah/terrain saat di udara, karena tanah akan muncul melayang di langit.
2. **Waktu Hidup Efek (`setDelay`):**
   * Jangan gunakan delay frame yang terlalu lama (misal 240 frame / 8 detik) untuk efek visual sederhana, agar efek tidak tertinggal di layar setelah karakter selesai melancarkan jurus.
3. **Verifikasi Keperluan Efek:**
   * Jika objek hanya visual tanpa hitbox/damage (`attackValue=0`) dan berpotensi memicu glitch posisi, evaluasi apakah lebih baik dihilangkan atau diganti dengan animasi sprite langsung pada karakter.

---

## 7. Batasan Scope & Proteksi Khusus Asset
* **Strict Scope:** Jangan menyentuh atau memodifikasi visual karakter yang tidak disebutkan oleh user (misalnya karakter original game, atau karakter tambahan yang sudah disetujui seperti Utakata, Mifune, Indra, dll.).
* **Proteksi Khusus Asset Terkunci (Locked Assets):**
  * `Resources/Select/Anko_half.png` (preview detail karakter Anko dengan ular) adalah **asset terkunci yang DILARANG diubah**. Seluruh asset pendukung Anko lainnya mengacu pada artwork tersebut dan mematuhi spesifikasi dimensi resmi tabel Bagian 2.B (CutIn 200x200, Full 232x205, Font h=58).
* Selalu pastikan perubahan terbatas pada target yang diminta.

---

## 8. Prosedur Verifikasi, Sinkronisasi, Build, dan Emulator

1. **Verifikasi Integritas & Dimensi Asset (Wajib Pre-Flight):**
   * Sebelum melakukan sync atau build, **WAJIB** menjalankan integrity check pada hero yang dimodifikasi:
     ```bash
     ./tools/narsen check <HeroName>
     ```
   * Pastikan 0 errors dan seluruh dimensi asset (Avatar, CutIn, Record, Card, Half, Small, RP, Font) sesuai standar.

2. **Sinkronisasi Asset:**
   * Setiap kali mengubah atau menambah file di `Resources/`, jalankan:
     ```bash
     ./tools/narsen sync
     ```

3. **Build APK:**
   * Build project menggunakan:
     ```bash
     ./tools/narsen build
     ```

4. **Kebijakan Emulator (Wajib Dipatuhi):**
   * Android emulator **HARUS** dimatikan setelah sesi testing selesai:
     ```bash
     adb -s <emulator-id> emu kill
     ```
   * Jangan biarkan proses emulator berjalan di background jika tidak sedang dipakai.
