#!/usr/bin/env python3
"""
NARSEN Universal Sprite & Asset Extractor
Mengekstrak dan memotong (slicing) sprite dari APK Naruto Senki / Cocos2d-x.
Mendukung dekripsi paket NSKP (AES-256-CTR), pembacaan atlas TexturePacker (.plist + .png),
serta pemotongan frame presisi dengan penanganan rotasi dan offset transparan.
"""

import os
import sys
import re
import shutil
import struct
import zlib
import zipfile
import argparse
import plistlib
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    print("[ERROR] Library 'Pillow' belum terpasang. Jalankan: pip install pillow", file=sys.stderr)
    sys.exit(1)

try:
    from Crypto.Cipher import AES
    from Crypto.Util import Counter
    HAS_CRYPTO = True
except ImportError:
    HAS_CRYPTO = False

# AES-256 Key untuk paket game_*.nskp dari engine ZxAkito / Naruto Senki
NSKP_AES_KEY = bytes.fromhex("56fba0d3c4aa57c25efb792d3c609373d2f335e82ed7cc867765e3bfcf04d6c2")


def _nums(s):
    return [int(round(float(x))) for x in re.findall(r"-?\d+(?:\.\d+)?", str(s))]


def parse_rect_str(s: str):
    """Parse {{x, y}, {w, h}}."""
    m = _nums(s)
    return tuple(m[:4]) if len(m) >= 4 else (0, 0, 0, 0)


def parse_point_str(s: str):
    """Parse {x, y}."""
    m = _nums(s)
    return tuple(m[:2]) if len(m) >= 2 else (0, 0)


def load_plist_robust(plist_path: Path):
    """plistlib gagal jika ada whitespace/BOM atau control bytes ilegal XML 1.0 (kasus Pain, Nagato, Jiraiya, dll.)."""
    raw = plist_path.read_bytes()
    try:
        return plistlib.loads(raw)
    except Exception:
        cleaned = re.sub(rb"[\x00-\x08\x0b\x0c\x0e-\x1f]", b"", raw.lstrip(b"\xef\xbb\xbf \t\r\n"))
        return plistlib.loads(cleaned)


def _floats(s):
    return [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", str(s))]


def normalize_frame(data: dict):
    """Normalisasi format TexturePacker 0/1/2/3 -> (x,y,w,h, rotated, src_w,src_h, place_x,place_y).

    place_x/place_y = top-left of the trimmed rect inside sourceSize, computed EXACTLY like the
    engine (CCSpriteFrameCache + CCSprite::setDisplayFrame): only `offset` counts. Mod packs ship
    untrimmed frames whose `sourceColorRect` is {{0,0},{w,h}} while the real pivot lives in
    `offset`; preferring sourceColorRect dropped that pivot and made skills draw 20-130 px too
    high (SasukeRinnegan/ShindenSasuke "jump to the top of the screen"). Placement is a float:
    half pixels are real (odd source/trim sizes) and must survive a repack.
    """
    if "textureRect" in data:  # format 3
        x, y, w, h = parse_rect_str(data["textureRect"])
        rotated = bool(data.get("textureRotated", False))
        sw, sh = parse_point_str(data.get("spriteSourceSize", f"{{{w},{h}}}"))
        ox, oy = (_floats(data.get("spriteOffset", "{0,0}")) + [0, 0])[:2]
    elif "frame" in data:  # format 1/2
        x, y, w, h = parse_rect_str(data["frame"])
        rotated = bool(data.get("rotated", False))
        sw, sh = parse_point_str(data.get("sourceSize", f"{{{w},{h}}}"))
        if "offset" in data:
            ox, oy = (_floats(data["offset"]) + [0, 0])[:2]
        elif "sourceColorRect" in data:
            # no offset key: derive it from sourceColorRect (top-left, y down)
            cx, cy, _, _ = _floats(data["sourceColorRect"])[:4]
            ox, oy = cx - (sw - w) / 2, (sh - h) / 2 - cy
        else:
            ox = oy = 0.0
    elif "x" in data:  # format 0
        x, y = int(data["x"]), int(data["y"])
        w, h = int(data["width"]), int(data["height"])
        rotated = False
        sw, sh = int(data.get("originalWidth", w)), int(data.get("originalHeight", h))
        ox, oy = float(data.get("offsetX", 0)), float(data.get("offsetY", 0))
    else:
        return None
    if sw <= 0 or sh <= 0:
        sw, sh = w, h
    px, py = (sw - w) / 2 + ox, (sh - h) / 2 - oy
    return x, y, w, h, rotated, sw, sh, px, py


# ZipUtils::ccSetPvrEncryptionKey() parts recovered from:
# 1. v1.27 client (recovered from libnaruto_senki.so v1.27)
# 2. Ninja Storm Connections (recovered from libcocos2dcpp.so)
CCZP_KEY_PARTS = (0xA7C0529D, 0xB499B9AF, 0x3F64A4AB, 0xADDD3A42)
KNOWN_CCZP_KEYS = (
    (0xA7C0529D, 0xB499B9AF, 0x3F64A4AB, 0xADDD3A42),  # v1.27
    (0x52F367EB, 0x7D853ABB, 0x325F0B6C, 0xAA208A5E),  # Ninja Storm Connections
)
_CCZP_STREAMS = {}


def _cczp_keystream(key_parts=CCZP_KEY_PARTS):
    """Expand the 4 key parts into cocos2d's 1024-word XXTEA keystream (ZipUtils::ccDecodeEncodedPvr)."""
    if key_parts not in _CCZP_STREAMS:
        M = 0xFFFFFFFF
        k, key = key_parts, [0] * 1024
        s, z = 0, key[1023]
        for _ in range(6):
            s = (s + 0x9E3779B9) & M
            e = (s >> 2) & 3
            for p in range(1024):
                y = key[(p + 1) % 1024]
                mx = ((((z >> 5) ^ (y << 2) & M) + ((y >> 3) ^ (z << 4) & M)) & M) ^ (((s ^ y) + (k[(p & 3) ^ e] ^ z)) & M)
                key[p] = (key[p] + mx) & M
                z = key[p]
        _CCZP_STREAMS[key_parts] = key
    return _CCZP_STREAMS[key_parts]


def decrypt_cczp(raw: bytes, key_parts=CCZP_KEY_PARTS) -> bytes:
    """CCZp -> CCZ! (first 512 words fully XORed, then every 64th word)."""
    key = _cczp_keystream(key_parts)
    n = (len(raw) - 12) // 4
    words = list(struct.unpack_from(f"<{n}I", raw, 12))
    b, i = 0, 0
    while i < n and i < 512:
        words[i] ^= key[b]; b = (b + 1) % 1024; i += 1
    while i < n:
        words[i] ^= key[b]; b = (b + 1) % 1024; i += 64
    return b"CCZ!" + raw[4:12] + struct.pack(f"<{n}I", *words) + raw[12 + n * 4:]


def decode_pvr_ccz(path: Path):
    """Decode .pvr.ccz (CCZ!/CCZp + zlib + PVR v2/v3) ke PIL RGBA. Return None jika tidak didukung."""
    import numpy as np
    raw = path.read_bytes()
    if raw[:4] == b"CCZp":
        decomp = None
        for kp in KNOWN_CCZP_KEYS:
            try:
                dec = decrypt_cczp(raw, kp)
                decomp = zlib.decompress(dec[16:])
                break
            except Exception:
                continue
        if decomp is None:
            return None
        raw = decomp
    elif raw[:4] == b"CCZ!":
        raw = zlib.decompress(raw[16:])
    elif raw[:2] == b"\x1f\x8b":
        raw = zlib.decompress(raw, 15 + 32)

    if raw[:4] == b"PVR\x03":
        pf = struct.unpack_from("<Q", raw, 8)[0]
        h, w = struct.unpack_from("<II", raw, 24)
        meta = struct.unpack_from("<I", raw, 48)[0]
        data = raw[52 + meta:]
        # pf channel-order encoding: 'rgba' + bits 8888 / 4444 / 565
        fmt = {0x0808080861626772: "RGBA8888", 0x0404040461626772: "RGBA4444",
               0x0005060500626772: "RGB565", 0x0808080861726762: "BGRA8888"}.get(pf)
    else:
        hlen, h, w, mips, flags = struct.unpack_from("<IIIII", raw, 0)
        data = raw[hlen:]
        fmt = {0x10: "RGBA4444", 0x12: "RGBA8888", 0x13: "RGB565", 0x1A: "BGRA8888",
               0x15: "RGB888", 0x1B: "A8", 0x17: "AI88"}.get(flags & 0xFF)
    if fmt is None:
        return None

    n = w * h
    if fmt == "RGBA8888":
        arr = np.frombuffer(data[: n * 4], np.uint8).reshape(h, w, 4).copy()
    elif fmt == "BGRA8888":
        arr = np.frombuffer(data[: n * 4], np.uint8).reshape(h, w, 4)[:, :, [2, 1, 0, 3]].copy()
    elif fmt == "RGBA4444":
        v = np.frombuffer(data[: n * 2], "<u2").reshape(h, w)
        arr = np.stack([(v >> 12) & 15, (v >> 8) & 15, (v >> 4) & 15, v & 15], -1).astype(np.uint8) * 17
    elif fmt == "RGB565":
        v = np.frombuffer(data[: n * 2], "<u2").reshape(h, w)
        r = ((v >> 11) & 31) * 255 // 31
        g = ((v >> 5) & 63) * 255 // 63
        b = (v & 31) * 255 // 31
        arr = np.stack([r, g, b, np.full_like(r, 255)], -1).astype(np.uint8)
    elif fmt == "RGB888":
        rgb = np.frombuffer(data[: n * 3], np.uint8).reshape(h, w, 3)
        arr = np.concatenate([rgb, np.full((h, w, 1), 255, np.uint8)], -1)
    elif fmt == "A8":
        a = np.frombuffer(data[:n], np.uint8).reshape(h, w, 1)
        arr = np.concatenate([np.full((h, w, 3), 255, np.uint8), a], -1)
    else:  # AI88
        v = np.frombuffer(data[: n * 2], np.uint8).reshape(h, w, 2)
        arr = np.concatenate([v[:, :, :1].repeat(3, -1), v[:, :, 1:]], -1)

    # Deteksi premultiplied alpha (RGB tidak pernah > A) lalu un-premultiply
    a = arr[:, :, 3].astype(np.uint16)
    if (arr[:, :, :3].max(-1) <= arr[:, :, 3]).all() and (a < 255).any() and (a > 0).any():
        nz = a > 0
        for c in range(3):
            ch = arr[:, :, c].astype(np.uint16)
            ch[nz] = np.minimum(255, ch[nz] * 255 // a[nz])
            arr[:, :, c] = ch.astype(np.uint8)
    return Image.fromarray(arr, "RGBA")


def slice_plist_atlas(plist_path: Path, image_path: Path, output_dir: Path, stats: dict = None) -> int:
    """Memotong seluruh frame dari pasangan .plist dan .png TexturePacker Cocos2d-x."""
    stats = stats if stats is not None else {}
    try:
        pl = load_plist_robust(plist_path)
    except Exception as e:
        print(f"[-] Gagal membaca plist {plist_path.name}: {e}")
        stats.setdefault("bad_plist", []).append(str(plist_path))
        return 0

    frames = pl.get("frames", {})
    if not frames:
        print(f"[-] Tidak ada frame ditemukan di {plist_path.name}")
        return 0

    if image_path is None or not image_path.is_file():
        print(f"[-] Gambar atlas tidak ditemukan untuk: {plist_path}")
        stats.setdefault("missing_png", []).append(str(plist_path))
        return 0

    try:
        is_png = image_path.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n"
        if not is_png and image_path.suffix.lower() in (".ccz", ".pvr"):
            atlas = decode_pvr_ccz(image_path)
            if atlas is None:
                raise ValueError("format PVR tidak didukung / terenkripsi")
        else:
            atlas = Image.open(image_path).convert("RGBA")
    except Exception as e:
        print(f"[-] Gagal membuka gambar atlas {image_path.name}: {e}")
        stats.setdefault("bad_png", []).append(str(image_path))
        return 0

    output_dir.mkdir(parents=True, exist_ok=True)
    count = 0
    for frame_name, data in frames.items():
        clean_name = Path(frame_name).name
        if not clean_name.lower().endswith(".png"):
            clean_name += ".png"
        nf = normalize_frame(data)
        if nf is None:
            stats.setdefault("unknown_frame_format", []).append(f"{plist_path.name}:{frame_name}")
            continue
        x, y, w, h, rotated, sw, sh, px, py = nf
        out_file = output_dir / clean_name

        if w <= 0 or h <= 0:
            # Frame kosong (dummy logic frame) -> simpan canvas transparan 1x1 / sourceSize
            Image.new("RGBA", (max(sw, 1), max(sh, 1)), (0, 0, 0, 0)).save(out_file, "PNG")
            stats["empty_frames"] = stats.get("empty_frames", 0) + 1
            count += 1
            continue

        cw, ch = (h, w) if rotated else (w, h)
        if x + cw > atlas.width or y + ch > atlas.height:
            stats.setdefault("out_of_bounds", []).append(f"{plist_path.name}:{frame_name}")
        cropped = atlas.crop((x, y, x + cw, y + ch))
        if rotated:
            # TexturePacker memutar 90 derajat CW di atlas -> putar balik CCW
            cropped = cropped.transpose(Image.Transpose.ROTATE_90)

        if (sw, sh) != cropped.size or px or py:
            canvas = Image.new("RGBA", (sw, sh), (0, 0, 0, 0))
            canvas.paste(cropped, (int(round(px)), int(round(py))))
            cropped = canvas
        cropped.save(out_file, "PNG")
        count += 1

    stats["frames_total"] = stats.get("frames_total", 0) + len(frames)
    stats["frames_written"] = stats.get("frames_written", 0) + count
    return count


def unpack_nskp_package(raw_data: bytes, output_dir: Path, target_prefix: str = "") -> int:
    """Mendekripsi paket NSKP (NSK1) menggunakan AES-256-CTR dan Deflate."""
    if not HAS_CRYPTO:
        print("[-] Library 'pycryptodome' belum terpasang untuk dekripsi NSKP.", file=sys.stderr)
        return 0

    magic = raw_data[:4]
    if magic != b"NSK1":
        return 0

    version, num_entries, header_val = struct.unpack_from("<III", raw_data, 4)
    data_start = header_val

    pos = 16
    extracted_count = 0

    for _ in range(num_entries):
        name_len = struct.unpack_from("<H", raw_data, pos)[0]
        pos += 2
        entry_name = raw_data[pos : pos + name_len].decode("utf-8", "ignore")
        pos += name_len
        offset, comp_size, uncomp_size = struct.unpack_from("<III", raw_data, pos)
        pos += 12
        iv = raw_data[pos : pos + 16]
        pos += 16

        # Filter prefix jika ditentukan
        if target_prefix and not entry_name.lower().startswith(target_prefix.lower()):
            continue

        enc_data = raw_data[data_start + offset : data_start + offset + comp_size]

        # AES-256-CTR
        iv_int = int.from_bytes(iv, "big")
        ctr = Counter.new(128, initial_value=iv_int)
        cipher = AES.new(NSKP_AES_KEY, AES.MODE_CTR, counter=ctr)
        dec_data = cipher.decrypt(enc_data)

        # Decompress ZLIB/Deflate
        if comp_size == uncomp_size:
            payload = dec_data
        else:
            try:
                payload = zlib.decompress(dec_data, 15 + 32)
            except Exception:
                payload = dec_data

        out_file = output_dir / entry_name
        out_file.parent.mkdir(parents=True, exist_ok=True)
        with open(out_file, "wb") as f_out:
            f_out.write(payload)
        extracted_count += 1

    return extracted_count


def _xor_bytes(data: bytes, key: int) -> bytes:
    """Fast single-byte XOR decode using numpy."""
    import numpy as np
    return (np.frombuffer(data, dtype=np.uint8) ^ key).tobytes()


def _write_apk_asset(rel: str, raw: bytes, dest_root: Path):
    """Tulis aset APK ke disk sambil mendekripsi file terenkripsi (.dsp/.dsr/.ds) jika terdeteksi."""
    rl = rel.lower()
    if rl.endswith(".dsp"):
        out_rel = rel[:-4] + ".plist"
        if raw[:4] != b"<?xm":
            raw = _xor_bytes(raw, 0xAA)
    elif rl.endswith(".dsr"):
        out_rel = rel[:-4] + ".pvr.ccz"
        if raw[:3] != b"CCZ":
            raw = _xor_bytes(raw, 0xAA)
    elif rl.endswith(".ds"):
        out_rel = rel[:-3] + ".xml"
        if b"<?xml" not in raw[:32]:
            raw = _xor_bytes(raw, 0x2A)
        if raw.startswith(b"><?xml"):
            raw = raw[1:]
    else:
        out_rel = rel

    target_p = dest_root / out_rel
    target_p.parent.mkdir(parents=True, exist_ok=True)
    target_p.write_bytes(raw)


def extract_from_apk(apk_path: Path, output_dir: Path, ninja_filter: str = None) -> None:
    """Ekstraksi langsung dari file APK (mendukung paket NSKP dan obfuscation .dsp/.dsr/.ds)."""
    print(f"[*] Membuka APK: {apk_path}")
    if not apk_path.is_file():
        print(f"[ERROR] File APK tidak ditemukan: {apk_path}")
        return

    temp_assets_dir = output_dir / "_raw_assets"
    temp_assets_dir.mkdir(parents=True, exist_ok=True)

    with zipfile.ZipFile(apk_path, "r") as z:
        namelist = z.namelist()
        nskp_files = [n for n in namelist if n.startswith("assets/game_") and n.endswith(".nskp")]

        if nskp_files:
            print(f"[*] Ditemukan {len(nskp_files)} paket terenkripsi NSKP di dalam APK.")
            for nskp_name in nskp_files:
                raw_bytes = z.read(nskp_name)
                count = unpack_nskp_package(raw_bytes, temp_assets_dir)
                print(f"    - Terbuka {nskp_name}: {count} file didekripsi.")
        else:
            print("[*] Mengekstrak folder assets langsung dari APK...")
            ds_count = 0
            for name in namelist:
                if name.startswith("assets/") and not name.endswith("/"):
                    rel = name[len("assets/") :]
                    if rel.lower().endswith((".dsp", ".dsr", ".ds")):
                        ds_count += 1
                    _write_apk_asset(rel, z.read(name), temp_assets_dir)
            if ds_count:
                print(f"    - Mendekripsi {ds_count} file NSWOS (.dsp/.dsr/.ds) -> (.plist/.pvr.ccz/.xml).")

    # Proses slicing sprite dari temp_assets_dir
    process_asset_directory(temp_assets_dir, output_dir, ninja_filter=ninja_filter)


def resolve_atlas_image(pl: Path, assets_dir: Path):
    """Cari gambar atlas sesuai metadata plist terlebih dahulu, lalu fallback nama sama."""
    candidates = []
    try:
        md = load_plist_robust(pl).get("metadata", {})
        for k in ("realTextureFileName", "textureFileName"):
            if md.get(k):
                nm = Path(md[k]).name
                candidates.append(nm)
                if nm.lower().endswith(".dsr"):
                    candidates.append(nm[:-4] + ".pvr.ccz")
    except Exception:
        pass
    for ext in (".png", ".pvr.ccz", ".pvr"):
        name = pl.stem + ext
        if name not in candidates:
            candidates.append(name)

    for n in candidates:
        for base in (pl.parent, assets_dir):
            cand = base / n
            if cand.is_file():
                if cand.suffix.lower() == ".png":
                    return cand, "png"
                return cand, "pvr"  # CCZ!/CCZp both handled by decode_pvr_ccz
    return None, "file gambar atlas tidak ada"


def audit_xml_references(assets_dir: Path, sliced_names: set, ninja_filter: str = None):
    """Cek setiap <f> / <frameName> di XML karakter tersedia di hasil slicing."""
    import html
    report = {}
    for xml_f in assets_dir.rglob("*.xml"):
        if ninja_filter and ninja_filter.lower() not in str(xml_f).lower():
            continue
        try:
            text = xml_f.read_text(encoding="utf-8", errors="ignore")
        except Exception:
            continue
        refs = set(html.unescape(n.strip()) for n in re.findall(r"<(?:f|frameName)>\s*([^<]+?)\s*</(?:f|frameName)>", text))
        if not refs:
            continue
        missing = sorted(r for r in refs if Path(r).stem not in sliced_names)
        report[str(xml_f.relative_to(assets_dir))] = {"refs": len(refs), "missing": missing}
    return report


def process_asset_directory(assets_dir: Path, output_dir: Path, ninja_filter: str = None) -> dict:
    """Memindai seluruh .plist di dalam direktori aset, memotong sprite, lalu audit kelengkapan."""
    print(f"[*] Memindai atlas sprite di: {assets_dir}")
    all_plists = sorted(assets_dir.rglob("*.plist"))
    if ninja_filter:
        all_plists = [p for p in all_plists if ninja_filter.lower() in str(p).lower()]
    print(f"[*] Ditemukan {len(all_plists)} file .plist.")

    stats = {}
    skipped = {}
    sliced_names = set()
    used_textures = set()
    for pl in all_plists:
        png_path, reason = resolve_atlas_image(pl, assets_dir)
        if png_path is None:
            skipped[str(pl.relative_to(assets_dir))] = reason
            print(f"[!] Lewati {pl.name}: {reason}")
            continue
        used_textures.add(png_path.resolve())
        rel_path = pl.relative_to(assets_dir)
        slice_dest = output_dir / "Sliced_Sprites" / rel_path.parent / pl.stem
        try:
            n = slice_plist_atlas(pl, png_path, slice_dest, stats)
        except Exception as e:
            skipped[str(rel_path)] = f"error: {e}"
            print(f"[-] Error {pl.name}: {e}")
            continue
        if n > 0:
            sliced_names.update(p.stem for p in slice_dest.glob("*.png"))
            for xml_f in pl.parent.glob("*.xml"):
                shutil.copyfile(xml_f, slice_dest / xml_f.name)

    # Konversi standalone .pvr.ccz (termasuk CCZ! tanpa ekstensi) & salin loose .png non-atlas
    standalone_converted = 0
    loose_copied = 0
    for fpath in sorted(assets_dir.rglob("*")):
        if not fpath.is_file():
            continue
        if ninja_filter and ninja_filter.lower() not in str(fpath).lower():
            continue
        if fpath.resolve() in used_textures:
            continue

        rel_p = fpath.relative_to(assets_dir)
        fl = fpath.name.lower()
        if fl.endswith(".png") or fpath.read_bytes()[:8] == b"\x89PNG\r\n\x1a\n":
            out_rel = rel_p if fl.endswith(".png") else rel_p.with_suffix(".png")
            out_png = output_dir / "Standalone_PNG" / out_rel
            out_png.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(fpath, out_png)
            loose_copied += 1
        elif fl.endswith((".ccz", ".pvr")) or (not fpath.suffix and fpath.read_bytes()[:3] == b"CCZ"):
            try:
                im = decode_pvr_ccz(fpath)
                if im is not None:
                    if fl.endswith(".pvr.ccz"):
                        stem_name = fpath.name[:-8]
                    elif fl.endswith((".ccz", ".pvr")):
                        stem_name = fpath.stem
                    else:
                        stem_name = fpath.name
                    out_png = output_dir / "Standalone_PNG" / rel_p.parent / (stem_name + ".png")
                    out_png.parent.mkdir(parents=True, exist_ok=True)
                    im.save(out_png, "PNG")
                    standalone_converted += 1
            except Exception:
                pass

    # Loose PNG (frame yang tidak dipack ke atlas) juga dihitung sebagai tersedia
    sliced_names.update(p.stem for p in assets_dir.rglob("*.png"))
    xml_report = audit_xml_references(assets_dir, sliced_names, ninja_filter)
    xml_missing = {k: v["missing"] for k, v in xml_report.items() if v["missing"]}

    summary = {
        "plist_total": len(all_plists),
        "plist_sliced": len(all_plists) - len(skipped),
        "plist_skipped": skipped,
        "frames_total": stats.get("frames_total", 0),
        "frames_written": stats.get("frames_written", 0),
        "empty_frames": stats.get("empty_frames", 0),
        "standalone_pvr_converted": standalone_converted,
        "loose_png_copied": loose_copied,
        "out_of_bounds": stats.get("out_of_bounds", []),
        "bad_plist": stats.get("bad_plist", []),
        "xml_checked": len(xml_report),
        "xml_with_missing_frames": xml_missing,
    }
    output_dir.mkdir(parents=True, exist_ok=True)
    import json
    (output_dir / "extract_report.json").write_text(json.dumps(summary, indent=2, ensure_ascii=False))

    print("\n========== LAPORAN KELENGKAPAN ==========")
    print(f"Plist          : {summary['plist_sliced']}/{summary['plist_total']} berhasil dipotong")
    print(f"Frame          : {summary['frames_written']}/{summary['frames_total']} ditulis (kosong/dummy: {summary['empty_frames']})")
    print(f"UI/PVR satuan  : {standalone_converted} .pvr.ccz dikonversi ke PNG, {loose_copied} loose PNG disalin")
    print(f"Out-of-bounds  : {len(summary['out_of_bounds'])}")
    print(f"XML dicek      : {summary['xml_checked']}, XML dengan frame hilang: {len(xml_missing)}")
    for k, v in list(xml_missing.items())[:15]:
        print(f"   - {k}: {len(v)} hilang, contoh {v[:3]}")
    if skipped:
        print(f"Plist dilewati : {len(skipped)}")
        for k, v in list(skipped.items())[:15]:
            print(f"   - {k}: {v}")
    print(f"Laporan lengkap: {output_dir / 'extract_report.json'}")
    return summary


def main():
    parser = argparse.ArgumentParser(description="NARSEN Universal Sprite & Asset Extractor")
    parser.add_argument("input", help="Path ke file .apk, folder assets, atau file .plist tunggal")
    parser.add_argument("-o", "--output", default="extracted_sprites", help="Direktori output")
    parser.add_argument("-n", "--ninja", default=None, help="Filter nama karakter (misal: Obito, Guy, Naruto)")
    args = parser.parse_args()

    input_path = Path(args.input).resolve()
    output_path = Path(args.output).resolve()

    if not input_path.exists():
        print(f"[ERROR] Path tidak ditemukan: {input_path}", file=sys.stderr)
        sys.exit(1)

    if input_path.is_file():
        if input_path.suffix.lower() == ".apk":
            extract_from_apk(input_path, output_path, ninja_filter=args.ninja)
        elif input_path.suffix.lower() == ".plist":
            png_path, reason = resolve_atlas_image(input_path, input_path.parent)
            if png_path is None:
                print(f"[ERROR] {reason}", file=sys.stderr)
                sys.exit(1)
            count = slice_plist_atlas(input_path, png_path, output_path)
            print(f"[+] Sliced {count} frame dari {input_path.name} ke {output_path}")
        else:
            print(f"[ERROR] File harus berupa .apk atau .plist: {input_path}", file=sys.stderr)
            sys.exit(1)
    elif input_path.is_dir():
        process_asset_directory(input_path, output_path, ninja_filter=args.ninja)


if __name__ == "__main__":
    main()
