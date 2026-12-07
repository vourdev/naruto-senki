# tools/

Otomasi project: CLI, linter, importer, generator aset, dan test.
Referensi lengkap per tool: [`../docs/TOOLS.md`](../docs/TOOLS.md).

## Konvensi

- Entry point utama: `narsen` → `narsen.py` (argparse; setiap subcommand punya `--help`).
- Setiap script berdiri sendiri, dijalankan dari folder project (`projects/NarutoSenki`).
- Jangan menambah logika gameplay di sini; tool hanya membaca/menulis aset, data, atau laporan.
- Tool baru wajib: docstring singkat, `--help` yang jelas, dan test di `tests/` bila logikanya
  bisa diuji tanpa perangkat.
- `legacy/` berisi script lama yang tidak dipakai alur baru; jangan dipakai untuk pekerjaan baru.
- Data kalibrasi (`user_hero_faces.json`, `select_diamond_faces.json`, `nswos_hero_map.json`)
  adalah sumber untuk generator — ubah lewat tool, bukan menambal PNG hasil.
