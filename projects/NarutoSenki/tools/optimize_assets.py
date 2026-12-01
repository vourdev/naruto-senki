#!/usr/bin/env python3
"""
Shrink Resources/ without visible/audible quality loss.

  PNG  -> pngquant palette (+alpha). A file is only replaced when
          * pngquant reaches --quality (it refuses otherwise),
          * an alpha-weighted PSNR check against the original passes (protects glow/gradient effects),
          * the result is at least MIN_SAVING smaller.
  OGG  -> re-encoded with libvorbis (oggenc -q OGG_QUALITY) only when the source bitrate is above
          OGG_MAX_KBPS (battle music ships at ~265 kbps) and the result is smaller.
  WAV  -> converted to OGG (oggenc -q WAV_QUALITY); every "<path>.wav" reference in Resources text
          files (unit XML, Audio/list.xml, ...) is rewritten to ".ogg". C++/Lua never name .wav files.

Originals are recoverable from git. Writes a report to tools/optimize_assets_report.tsv.

Usage:  tools/optimize_assets.py [--dry-run] [--only png|ogg|wav] [--jobs N]
Needs:  pngquant, oggenc (brew install pngquant vorbis-tools), ffmpeg/ffprobe, Pillow, numpy.
"""
import argparse
import io
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "Resources"
REPORT = Path(__file__).resolve().parent / "optimize_assets_report.tsv"

PNG_QUALITY = "80-100"     # pngquant min-max for the first attempt
PNG_QUALITY_RETRY = "0-100"  # second attempt for many-colour sheets; the PSNR guard below decides
PNG_MIN_PSNR = 38.0        # dB, alpha-weighted RGB + alpha; below this the change could be visible
MIN_SAVING = 0.10          # replace only if >= 10% smaller
OGG_MAX_KBPS = 160         # re-encode OGGs above this bitrate
MUSIC_MAX_KBPS = 135       # background music (Audio/Music) is re-encoded from this bitrate up
OGG_QUALITY = "4"          # libvorbis q4 ~ 128 kbps stereo
WAV_QUALITY = "5"          # libvorbis q5 ~ 160 kbps, transparent for SFX/voice
TEXT_EXTS = {".xml", ".toml", ".lua", ".plist", ".json", ".txt"}


def run(cmd, **kw):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, **kw)


def psnr_rgba(a: np.ndarray, b: np.ndarray) -> float:
    """PSNR over premultiplied RGB + alpha, so invisible (alpha=0) pixels do not count."""
    a = a.astype(np.float32)
    b = b.astype(np.float32)
    pa = np.concatenate([a[..., :3] * (a[..., 3:4] / 255.0), a[..., 3:4]], axis=-1)
    pb = np.concatenate([b[..., :3] * (b[..., 3:4] / 255.0), b[..., 3:4]], axis=-1)
    mse = float(np.mean((pa - pb) ** 2))
    return 99.0 if mse == 0 else 10.0 * np.log10(255.0 ** 2 / mse)


def optimize_png(path: Path, dry: bool):
    size0 = path.stat().st_size
    with tempfile.TemporaryDirectory() as td:
        out = Path(td) / "q.png"
        for quality in (PNG_QUALITY, PNG_QUALITY_RETRY):
            r = run(["pngquant", "--quality", quality, "--speed", "1", "--strip",
                     "--skip-if-larger", "--output", str(out), "--", str(path)])
            if r.returncode == 0 and out.exists():
                break
        if r.returncode != 0 or not out.exists():
            return ("png", path, size0, size0, "keep:pngquant-refused")
        size1 = out.stat().st_size
        if size1 > size0 * (1 - MIN_SAVING):
            return ("png", path, size0, size0, "keep:small-gain")
        try:
            a = np.asarray(Image.open(path).convert("RGBA"))
            b = np.asarray(Image.open(out).convert("RGBA"))
        except Exception as e:  # unreadable/odd file: leave it alone
            return ("png", path, size0, size0, f"keep:read-error {e}")
        if a.shape != b.shape:
            return ("png", path, size0, size0, "keep:shape-mismatch")
        p = psnr_rgba(a, b)
        if p < PNG_MIN_PSNR:
            return ("png", path, size0, size0, f"keep:psnr={p:.1f}")
        if not dry:
            shutil.copyfile(out, path)
        return ("png", path, size0, size1, f"ok:psnr={p:.1f}")


def optimize_png_lossless(path: Path, dry: bool):
    """Losslessly recompress PNG with zlib level 9 only if decoded pixels stay 100% identical."""
    size0 = path.stat().st_size
    try:
        with Image.open(path) as im:
            raw_bytes = im.tobytes()
            mode, size = im.mode, im.size
            buf = io.BytesIO()
            im.save(buf, format="PNG", optimize=True, compress_level=9)
        size1 = buf.tell()
        if size1 >= size0 - 512:
            return ("png", path, size0, size0, "keep:small-gain")
        buf.seek(0)
        with Image.open(buf) as check:
            if check.mode != mode or check.size != size or check.tobytes() != raw_bytes:
                return ("png", path, size0, size0, "keep:pixel-mismatch")
        if not dry:
            path.write_bytes(buf.getvalue())
        return ("png", path, size0, size1, "ok:lossless")
    except Exception as e:
        return ("png", path, size0, size0, f"keep:read-error {e}")


def ogg_kbps(path: Path) -> int:
    r = run(["ffprobe", "-v", "error", "-show_entries", "format=bit_rate", "-of", "csv=p=0", str(path)])
    try:
        return int(r.stdout.decode().strip()) // 1000
    except ValueError:
        return 0


def encode_vorbis(src: Path, dst: Path, quality: str) -> bool:
    """Decode anything ffmpeg reads to WAV, then encode with real libvorbis (oggenc)."""
    with tempfile.TemporaryDirectory() as td:
        wav = Path(td) / "a.wav"
        r = run(["ffmpeg", "-v", "error", "-y", "-i", str(src), "-c:a", "pcm_s16le", str(wav)])
        if r.returncode != 0:
            return False
        r = run(["oggenc", "-Q", "-q", quality, "-o", str(dst), str(wav)])
        return r.returncode == 0 and dst.exists()


def optimize_ogg(path: Path, dry: bool):
    size0 = path.stat().st_size
    kbps = ogg_kbps(path)
    limit = MUSIC_MAX_KBPS if "Audio/Music/" in str(path).replace(os.sep, "/") else OGG_MAX_KBPS
    if kbps <= limit:
        return ("ogg", path, size0, size0, f"keep:{kbps}kbps")
    with tempfile.TemporaryDirectory() as td:
        out = Path(td) / "o.ogg"
        if not encode_vorbis(path, out, OGG_QUALITY):
            return ("ogg", path, size0, size0, "keep:encode-failed")
        size1 = out.stat().st_size
        if size1 > size0 * (1 - MIN_SAVING):
            return ("ogg", path, size0, size0, "keep:small-gain")
        if not dry:
            shutil.copyfile(out, path)
        return ("ogg", path, size0, size1, f"ok:{kbps}kbps->q{OGG_QUALITY}")


def optimize_wav(path: Path, dry: bool):
    size0 = path.stat().st_size
    dst = path.with_suffix(".ogg")
    if dst.exists():
        return ("wav", path, size0, size0, "keep:ogg-name-taken")
    with tempfile.TemporaryDirectory() as td:
        out = Path(td) / "w.ogg"
        if not encode_vorbis(path, out, WAV_QUALITY):
            return ("wav", path, size0, size0, "keep:encode-failed")
        size1 = out.stat().st_size
        if not dry:
            shutil.copyfile(out, dst)
            path.unlink()
        return ("wav", path, size0, size1, "ok:wav->ogg")


def rewrite_wav_refs(converted, dry: bool) -> int:
    """Replace 'Audio/x/y.wav' with '.ogg' in Resources text files, for converted files only."""
    if not converted:
        return 0
    names = {str(p.relative_to(RES)).replace(os.sep, "/") for p in converted}
    # references may use either slash style
    pattern = re.compile("|".join(re.escape(n[:-4]) + r"\.wav" for n in sorted(names, key=len, reverse=True)))
    slash_pattern = re.compile("|".join(re.escape(n[:-4].replace("/", "\\")) + r"\.wav"
                                        for n in sorted(names, key=len, reverse=True)))
    changed = 0
    for f in RES.rglob("*"):
        if f.suffix.lower() not in TEXT_EXTS or not f.is_file():
            continue
        text = f.read_text(encoding="utf-8", errors="surrogateescape")
        new = pattern.sub(lambda m: m.group(0)[:-4] + ".ogg", text)
        new = slash_pattern.sub(lambda m: m.group(0)[:-4] + ".ogg", new)
        if new != text:
            changed += 1
            if not dry:
                f.write_text(new, encoding="utf-8", errors="surrogateescape")
    return changed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--lossless", action="store_true",
                    help="Losslessly recompress PNGs (zlib 9, pixel-identical) without lossy pngquant/ogg.")
    ap.add_argument("--only", choices=["png", "ogg", "wav"])
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    args = ap.parse_args()

    if args.lossless:
        png_fn = optimize_png_lossless
        jobs = [(png_fn, p) for p in RES.rglob("*.png")]
    else:
        for tool in ("pngquant", "oggenc", "ffmpeg", "ffprobe"):
            if not shutil.which(tool):
                sys.exit(f"missing tool: {tool} (brew install pngquant vorbis-tools ffmpeg)")
        jobs = []
        if args.only in (None, "png"):
            jobs += [(optimize_png, p) for p in RES.rglob("*.png")]
        if args.only in (None, "ogg"):
            jobs += [(optimize_ogg, p) for p in RES.rglob("*.ogg")]
        wavs = list(RES.rglob("*.wav")) if args.only in (None, "wav") else []
        jobs += [(optimize_wav, p) for p in wavs]

    with ThreadPoolExecutor(args.jobs) as ex:
        results = list(ex.map(lambda j: j[0](j[1], args.dry_run), jobs))

    converted = [r[1] for r in results if r[0] == "wav" and r[4].startswith("ok")]
    refs = rewrite_wav_refs(converted, args.dry_run)

    with REPORT.open("w") as fh:
        fh.write("kind\tpath\tbefore\tafter\tresult\n")
        for kind, path, s0, s1, res in sorted(results, key=lambda r: r[2] - r[3], reverse=True):
            fh.write(f"{kind}\t{path.relative_to(RES)}\t{s0}\t{s1}\t{res}\n")

    for kind in ("png", "ogg", "wav"):
        rs = [r for r in results if r[0] == kind]
        if not rs:
            continue
        b = sum(r[2] for r in rs)
        a = sum(r[3] for r in rs)
        ok = sum(1 for r in rs if r[4].startswith("ok"))
        print(f"{kind}: {ok}/{len(rs)} optimized  {b/1e6:.1f}MB -> {a/1e6:.1f}MB")
    print(f"wav references rewritten in {refs} file(s)")
    print(f"{'DRY RUN, nothing written. ' if args.dry_run else ''}report: {REPORT}")


if __name__ == "__main__":
    main()
