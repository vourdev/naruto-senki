#!/usr/bin/env python3
"""Ougi CutIn (Resources/OugisNSWOS/<Hero>_CutIn.png, 467x360) from user art.

Uses raw_assets/branding/heroes/<Hero>.png and its eye point / scale in tools/user_hero_faces.json
(same data nswos_heroes.py uses). The face is placed where the official CutIns put it and
clipped by the official CutIn silhouette (diagonal left edge, open top).

Usage: python3 tools/nswos_user_cutin.py <Hero> [<Hero> ...]
"""

from __future__ import annotations

import json
import math
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
OUT = PROJECT_ROOT / "Resources" / "OugisNSWOS"


def _find_workspace(start: Path) -> Path:
    for p in (start, *start.parents):
        if (p / "raw_assets").is_dir():
            return p
    return start


USER_HEROES = _find_workspace(PROJECT_ROOT.parent.parent.parent) / "raw_assets" / "branding" / "heroes"
SIZE = (934, 720)
EYES = (536.0, 256.0)   # eye centre in the official CutIns (2x HD)
SCALE = 3.24             # CutIn px per avatar px (2x HD)


def xbr_upscale_rgba(im: Image.Image, factor: int = 2, cas_strength: float = 0.25) -> Image.Image:
    """Upscale 2D cel-shaded RGBA art by `factor` (2 or 3) using ffmpeg xBR + CAS without alpha halo."""
    if factor <= 1 or shutil.which("ffmpeg") is None:
        return im
    im = im.convert("RGBA")
    w, h = im.size
    arr = np.array(im)
    rgb = arr[:, :, :3].copy()
    alpha = arr[:, :, 3]
    mask = alpha > 0
    for _ in range(5):
        m_pad = np.pad(mask, 1, constant_values=False)
        r_pad = np.pad(rgb, ((1, 1), (1, 1), (0, 0)), mode="edge")
        for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            fm = (~mask) & m_pad[1 + dy:1 + dy + h, 1 + dx:1 + dx + w]
            rgb[fm] = r_pad[1 + dy:1 + dy + h, 1 + dx:1 + dx + w][fm]
            mask = mask | fm
    vf = f"xbr={factor}" + (f",cas=strength={cas_strength}" if cas_strength > 0 else "")
    alp_vf = f"scale=iw*{factor}:ih*{factor}:flags=lanczos,unsharp=3:3:0.45:3:3:0.0"
    with tempfile.TemporaryDirectory() as td:
        td_path = Path(td)
        ri, ro = td_path / "rgb_in.png", td_path / "rgb_out.png"
        ai, ao = td_path / "alp_in.png", td_path / "alp_out.png"
        Image.fromarray(rgb, "RGB").save(ri)
        Image.fromarray(alpha, "L").save(ai)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(ri), "-vf", vf, str(ro)], check=True)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(ai), "-vf", alp_vf, str(ao)], check=True)
        r_im = Image.open(ro).convert("RGB")
        a_im = Image.open(ao).convert("L")
        if a_im.size != r_im.size:
            a_im = a_im.resize(r_im.size, Image.Resampling.LANCZOS)
        r_im.putalpha(a_im)
        return r_im


def silhouette() -> Image.Image:
    """Diagonal left edge from (50, 124) to (410, 720), everything right of it, soft edge."""
    m = Image.new("L", SIZE, 0)
    ImageDraw.Draw(m).polygon([(50, 0), (934, 0), (934, 720), (410, 720), (50, 124)], fill=255)
    return m.filter(ImageFilter.GaussianBlur(2.4))


def render_portrait(art: Image.Image, ex: float, ey: float, s: float, scale_mult: float = 1.0) -> Image.Image:
    art = art.convert("RGBA")
    if art.getbbox():
        art = art.crop(art.getbbox())
    w0, h0 = art.size
    k = (SCALE * scale_mult) / s
    # Pre-upscale small source art with edge-preserving xBR so zoomed portraits stay crisp
    if k > 1.35 and max(w0, h0) <= 1024:
        factor = 3 if k > 2.1 else 2
        art = xbr_upscale_rgba(art, factor=factor, cas_strength=0.25)
        w0, h0 = art.size
        ex *= factor
        ey *= factor
        s *= factor
        k = (SCALE * scale_mult) / s
    top_y = EYES[1] - ey * k
    bot_y = top_y + h0 * k
    if bot_y < SIZE[1]:
        shift = min(SIZE[1] - bot_y, max(0.0, 28.0 - top_y))
        top_y += shift
        bot_y = top_y + h0 * k
    if bot_y < SIZE[1]:
        anchor_y = max(4.0, top_y)
        zoom = min(1.38, (SIZE[1] - anchor_y) / max(1.0, (bot_y - anchor_y)))
        k *= zoom
        top_y = anchor_y
    rw, rh = max(1, round(w0 * k)), max(1, round(h0 * k))
    resized = art.resize((rw, rh), Image.Resampling.LANCZOS)
    px = round(EYES[0] - ex * k)
    if px + rw > SIZE[0]:
        px -= min(px + rw - SIZE[0], max(0, round(px + ex * k - 435)))
    layer = Image.new("RGBA", SIZE, (0, 0, 0, 0))
    layer.paste(resized, (px, round(top_y)), resized)
    alpha = Image.composite(layer.getchannel("A"), Image.new("L", SIZE, 0), silhouette())
    layer.putalpha(alpha)
    return layer


DEFAULT_SCALE_MULT = {"MG": 1.12, "HimawariTBV": 1.32, "Asuma": 1.22, "ShindenSasuke": 1.24, "KabutoSageMode": 1.22}
CUTIN_SRC_OVERRIDE = {
    "Aoba": (308.0, 212.0, 2.95, "Aoba.png"),
    "Itachi": (195.0, 120.0, 2.05, "Itachi_EdoCutIn.png"),
    "MinatoHokage": (481.0, 240.0, 3.1, "MinatoHokage_EdoCutIn.png"),
    "MinatoEdoKcm": (483.0, 300.0, 5.2, "MinatoEdoKcm_CutInSrc2.png"),  # KCM art (user, Dec 2026)
    "NarutoKCM": (365.0, 402.0, 5.0, "src/NarutoKCM_rasengan.png"),  # user art (Dec 2026), Rasengan pose
    "Tenten": (245.0, 165.0, 2.68, str(PROJECT_ROOT / "Resources" / "UI" / "NSWOS" / "hero" / "half" / "Tenten.png")),
}


def build(hero: str, scale_mult: float | None = None) -> Path:
    if hero in CUTIN_SRC_OVERRIDE:
        ex, ey, s, fname = CUTIN_SRC_OVERRIDE[hero]
        src_path = Path(fname)
        art = Image.open(src_path if src_path.is_absolute() else USER_HEROES / fname)
    else:
        faces = json.loads((TOOLS_DIR / "user_hero_faces.json").read_text(encoding="utf-8"))
        ex, ey, s = faces[hero][:3]
        art = Image.open(USER_HEROES / f"{hero}.png")
    sm = DEFAULT_SCALE_MULT.get(hero, 1.0) if scale_mult is None else scale_mult
    layer = render_portrait(art, ex, ey, s, scale_mult=sm)
    dst = OUT / f"{hero}_CutIn.png"
    layer.save(dst, optimize=True)
    return dst


if __name__ == "__main__":
    for h in sys.argv[1:]:
        print("[NSWOS_CUTIN]", build(h).relative_to(PROJECT_ROOT))
