#!/usr/bin/env python3
"""PNG -> .pvr.ccz (PVR v3, RGBA8888, premultiplied alpha, zlib CCZ container).

Used by `narsen sync` to ship every Resources PNG as <name>.pvr.ccz in the Android assets. The
engine resolves "<name>.png" requests to the .pvr.ccz (CCFileUtils::fullPathForFilename) and
loads it through CCTexturePVR, so code, plists and Lua keep referring to ".png".

Pixels are premultiplied exactly like CCImage does for PNGs (CC_RGB_PREMULTIPLY_ALPHA,
c * (a + 1) >> 8) and the PVR v3 premultiplied flag is set, so blending matches the PNG path.

Usage: python3 tools/pvr_ccz.py <in.png> <out.pvr.ccz>
"""

from __future__ import annotations

import struct
import sys
import zlib
from pathlib import Path

import numpy as np
from PIL import Image

PVR3_VERSION = 0x03525650                     # "PVR\x03"
PVR3_FLAG_PREMULTIPLIED = 1 << 1
PVR3_FORMAT_RGBA8888 = 0x0808080861626772     # 'r','g','b','a' 8/8/8/8 (CCTexturePVR.cpp)
CCZ_COMPRESSION_ZLIB = 0
CCZ_VERSION = 2


def premultiply(rgba: np.ndarray) -> np.ndarray:
    a = rgba[..., 3:4].astype(np.uint32)
    rgb = (rgba[..., :3].astype(np.uint32) * (a + 1)) >> 8
    return np.concatenate([rgb.astype(np.uint8), rgba[..., 3:4]], axis=2)


def pvr3_bytes(img: Image.Image) -> bytes:
    rgba = np.asarray(img.convert("RGBA"), dtype=np.uint8)
    h, w = rgba.shape[:2]
    header = struct.pack(
        "<IIQIIIIIIIII",
        PVR3_VERSION, PVR3_FLAG_PREMULTIPLIED, PVR3_FORMAT_RGBA8888,
        0,          # colour space: linear RGB
        0,          # channel type: unsigned byte normalised
        h, w,
        1, 1, 1, 1,  # depth, surfaces, faces, mipmaps
        0,          # metadata length
    )
    return header + np.ascontiguousarray(premultiply(rgba)).tobytes()


def ccz_wrap(data: bytes, level: int = 6) -> bytes:
    # CCZHeader is big-endian: sig, compression_type, version, reserved, uncompressed len
    return b"CCZ!" + struct.pack(">HHII", CCZ_COMPRESSION_ZLIB, CCZ_VERSION, 0, len(data)) + zlib.compress(data, level)


def convert(src: Path, dst: Path, level: int = 6) -> int:
    with Image.open(src) as im:
        payload = ccz_wrap(pvr3_bytes(im), level)
    dst.parent.mkdir(parents=True, exist_ok=True)
    tmp = dst.with_name(dst.name + ".tmp")
    tmp.write_bytes(payload)
    tmp.replace(dst)
    return len(payload)


def _convert_job(job: tuple[str, str]) -> tuple[str, int | str]:
    src, dst = job
    try:
        return src, convert(Path(src), Path(dst))
    except Exception as exc:  # reported by the caller; one bad file must not stop the sync
        return src, f"ERR {exc}"


def convert_many(jobs: list[tuple[Path, Path]], workers: int | None = None) -> list[tuple[str, int | str]]:
    if not jobs:
        return []
    import multiprocessing as mp
    with mp.Pool(workers) as pool:
        return pool.map(_convert_job, [(str(s), str(d)) for s, d in jobs], chunksize=4)


def decode(path: Path) -> Image.Image:
    """Read back a file written by convert() (un-premultiplied RGBA) — for tests/tools."""
    raw = path.read_bytes()
    assert raw[:4] == b"CCZ!", "not a CCZ file"
    data = zlib.decompress(raw[16:])
    ver, flags, fmt, _cs, _ct, h, w = struct.unpack_from("<IIQIIII", data, 0)
    assert ver == PVR3_VERSION and fmt == PVR3_FORMAT_RGBA8888
    meta = struct.unpack_from("<I", data, 48)[0]
    px = np.frombuffer(data, dtype=np.uint8, offset=52 + meta, count=w * h * 4).reshape(h, w, 4)
    return Image.fromarray(px.copy(), "RGBA")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(2)
    n = convert(Path(sys.argv[1]), Path(sys.argv[2]))
    print(f"[PVR_CCZ] {sys.argv[2]} ({n} bytes)")
