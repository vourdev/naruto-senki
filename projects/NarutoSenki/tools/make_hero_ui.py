#!/usr/bin/env python3
"""Standardized Blacksoul Hero UI Asset Generator.

Generates all required Naruto Senki Blacksoul UI PNG assets from clean input
artworks (1 main portrait, optional CutIn, optional Record, optional skill row/list)
with automatic background cleanup, face-centered tight framing for tilted or
asymmetrical poses, exact canvas dimensions, metallic frames, and an inspection
preview sheet.

Usage:
    ./narsen make-hero-ui --hero Onoki --main portrait.png --cutin cutin.png \
        --record record.png --skills skills.jpg
"""

from __future__ import annotations

import argparse
from collections import deque
from dataclasses import dataclass
from pathlib import Path
import sys
from typing import Iterable, Optional, Sequence, Tuple

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont


REPO_RESOURCES_DEFAULT = Path(__file__).resolve().parent.parent / "Resources"
SELECT_MASK_REF_REL = Path("Select/YugitoEdo_select.png")
# --face-width-from-box: size the face from the face box instead of the skin width at the cheeks
# (faces only partly skin-coloured, e.g. Obito under Zetsu control, would be over-zoomed)
FACE_WIDTH_FROM_BOX = False

SPEC_SIZES = {
    "select": (35, 65),
    "half": (160, 196),
    "avatar": (100, 88),
    "skill": (44, 44),
    "cutin": (200, 200),
    "record": (232, 205),
    "rp": (34, 34),
    "small": (32, 26),
}


def load_rgba(path: Path) -> Image.Image:
    """Load an image file as RGBA."""
    return Image.open(path).convert("RGBA")


def has_meaningful_alpha(img: Image.Image) -> bool:
    """Return True if the image already contains a non-trivial transparent margin."""
    alpha = np.asarray(img.getchannel("A"))
    transparent_ratio = float(np.mean(alpha < 15))
    return transparent_ratio > 0.03


def _flood_fill_mask(seed_mask: np.ndarray) -> np.ndarray:
    """BFS flood-fill from image borders across True pixels of seed_mask."""
    h, w = seed_mask.shape
    visited = np.zeros((h, w), dtype=bool)
    q: deque[Tuple[int, int]] = deque()

    for x in range(w):
        for y in (0, h - 1):
            if seed_mask[y, x] and not visited[y, x]:
                visited[y, x] = True
                q.append((y, x))
    for y in range(h):
        for x in (0, w - 1):
            if seed_mask[y, x] and not visited[y, x]:
                visited[y, x] = True
                q.append((y, x))

    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not visited[ny, nx] and seed_mask[ny, nx]:
                visited[ny, nx] = True
                q.append((ny, nx))
    return visited


def _remove_enclosed_white_pockets(
    bg_mask: np.ndarray,
    is_bg: np.ndarray,
    cmin: np.ndarray,
    sat: np.ndarray,
    lum: Optional[np.ndarray] = None,
) -> np.ndarray:
    """Clear trapped pure-white background gaps (e.g. under arms/ponytail) while keeping eyes/highlights.

    A trapped background gap is bounded by line art; a white-hot core inside a glow (rasengan,
    chakra light) is bounded by bright light. With lum given, pockets whose 2 px surround is
    bright all round (20th percentile above GLOW_RING_LUM) are kept as hero.
    """
    h, w = bg_mask.shape
    interior = is_bg & (~bg_mask)
    visited = np.zeros((h, w), dtype=bool)
    ys, xs = np.where(interior)

    for y0, x0 in zip(ys, xs):
        iy, ix = int(y0), int(x0)
        if visited[iy, ix]:
            continue
        comp: list[Tuple[int, int]] = []
        q: deque[Tuple[int, int]] = deque([(iy, ix)])
        visited[iy, ix] = True
        while q:
            cy, cx = q.popleft()
            comp.append((cy, cx))
            for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                if 0 <= ny < h and 0 <= nx < w and not visited[ny, nx] and interior[ny, nx]:
                    visited[ny, nx] = True
                    q.append((ny, nx))

        # Background pockets have solid white core (~253-255), unlike eye whites / metallic highlights (~248-252)
        if len(comp) >= 140:
            cys = [c[0] for c in comp]
            cxs = [c[1] for c in comp]
            vals = cmin[cys, cxs]
            svals = sat[cys, cxs]
            if np.percentile(vals, 90) >= 254 and float(np.mean(vals >= 253)) >= 0.20 and np.percentile(svals, 90) <= 10:
                if lum is not None and _is_glow_core(np.array(cys), np.array(cxs), interior, lum):
                    continue
                for py, px in comp:
                    bg_mask[py, px] = True
    return bg_mask


def _is_glow_core(ys: np.ndarray, xs: np.ndarray, interior: np.ndarray, lum: np.ndarray) -> bool:
    """True when the pocket (ys, xs) is surrounded by bright light rather than line art."""
    h, w = interior.shape
    y0, y1 = max(0, int(ys.min()) - 3), min(h, int(ys.max()) + 4)
    x0, x1 = max(0, int(xs.min()) - 3), min(w, int(xs.max()) + 4)
    comp = np.zeros((y1 - y0, x1 - x0), dtype=bool)
    comp[ys - y0, xs - x0] = True
    grown = comp
    for _ in range(2):
        p = np.pad(grown, 1, mode="constant", constant_values=False)
        grown = grown | p[:-2, 1:-1] | p[2:, 1:-1] | p[1:-1, :-2] | p[1:-1, 2:]
    ring = grown & ~comp & ~interior[y0:y1, x0:x1]
    if not ring.any():
        return False
    return float(np.percentile(lum[y0:y1, x0:x1][ring], 20)) > GLOW_RING_LUM


CLEAR_ALPHA = 15          # alpha below this counts as already transparent
SOLID_ALPHA = 200         # a leftover background box is fully opaque; faded edges are not
LEFTOVER_BOX_FRAC = 0.5   # opaque share of the content-bbox edge that means "a background box is still there"
LEFTOVER_BOX_UNIFORM = 0.6  # ... and that share of those edge pixels is one or two colours (a box, not a cropped hero)
PALETTE_STEP = 8          # colour bucket size used to learn the background palette from the border
PALETTE_CORE = 0.5        # the most common border buckets covering this share seed the palette
PALETTE_MAJOR = 0.15      # ... plus every bucket holding at least this share on its own
GENERIC_TOL_MIN = 4       # background tolerance = border noise (95th pct) + 3, clamped to this range,
GENERIC_TOL_MAX = 16      # so a clean background does not eat hero shades that are close to it
GENERIC_FRINGE = 24       # boundary pixels within tol + this get partial alpha
HALO_BAND = 8             # JPEG ringing reaches about one 8x8 block past the hero edge
HALO_DEPTH = 16           # hero colours are sampled at least this far from the background
HALO_MIN_SAMPLE = 200     # fewer deep hero pixels than this: hero too thin, halo pass stays strict
HALO_FRAC = 0.6           # halo tolerance = this share of the hero/background colour gap ...
HALO_CAP = 24             # ... capped here
GLOW_RING_LUM = 180       # pocket surround brighter than this (20th pct) = glow core, not background
HALO_POCKET_MIN = 24      # enclosed background patches at least this big are removed (generic mode)
AMBIGUOUS_GAP = 12        # gap below this: hero and background colours overlap, warn the user
NOISE_RADIUS = 2          # JPEG-noise test: local mean over a 5x5 window ...
NOISE_MEAN_MAX = 3        # ... within this of the background colour = background, just noisy
NOISE_MAX_STEPS = 64      # how far (px) noisy background may be followed from removed background
LOCAL_BG_RADIUS = 4       # despill compares a pixel with the removed background within this radius
DESPILL_BAND = 3          # edge pixels this close to the removed background get the spill taken out
DESPILL_KEY_SPREAD = 40   # background channels within this of its strongest channel are "key" channels
DESPILL_MIN_STRENGTH = 40 # key channels must beat the others by this much (grey/white: no despill)
DESPILL_ALPHA_FROM = 0.3  # pixels more than this share background start fading out
SPILL_REACH = 8           # local background colour is averaged up to this far (px) from removed background
GAP_MIN_SHARE = 0.6       # pixels at least this share background are leftover gaps ...
GAP_LOW_SHARE = 0.4       # ... together with touching pixels at least this share background
HUE_OVERLAP_FRAC = 0.002  # hero pixels that look this much like background: hero uses the bg colour


def _border_pixels(rgb: np.ndarray, clear: np.ndarray) -> np.ndarray:
    """Opaque pixels on the four image edges, as an (N, 3) int16 array."""
    rows = [(rgb[0, :], clear[0, :]), (rgb[-1, :], clear[-1, :]), (rgb[:, 0], clear[:, 0]), (rgb[:, -1], clear[:, -1])]
    return np.concatenate([px[~cl] for px, cl in rows]).astype(np.int16)


def _learn_bg_palette(border: np.ndarray) -> np.ndarray:
    """Background colours seen on the border, as (K, 3) means.

    The most common border colour buckets (covering PALETTE_CORE of the border) seed the
    palette; any other border bucket that is a colour-space neighbour of a palette bucket joins
    it. That follows smooth gradients and JPEG noise but not a hero touching the edge, which is
    separated from the background by its outline.
    """
    if len(border) == 0:
        return np.zeros((0, 3), np.int16)
    keys = border // PALETTE_STEP
    uniq, inverse, counts = np.unique(keys, axis=0, return_inverse=True, return_counts=True)
    inverse = inverse.reshape(-1)
    order = np.argsort(-counts)
    picked = set()
    covered = 0
    for i in order:
        # checkerboards: every square colour holds a big share of the border on its own
        if covered >= PALETTE_CORE * len(border) and counts[i] < PALETTE_MAJOR * len(border):
            break
        picked.add(int(i))
        covered += int(counts[i])
    frontier = list(picked)
    while frontier:
        i = frontier.pop()
        near = np.where(np.max(np.abs(uniq - uniq[i]), axis=1) <= 1)[0]
        for j in near:
            j = int(j)
            if j not in picked and counts[j] >= 2:
                picked.add(j)
                frontier.append(j)
    return np.array([border[inverse == i].mean(axis=0) for i in sorted(picked)], np.int16)


def _palette_distance(rgb: np.ndarray, palette: np.ndarray) -> Tuple[np.ndarray, np.ndarray]:
    """Per-pixel max-channel distance to the closest palette colour, and that colour's index."""
    dist = np.full(rgb.shape[:2], 32767, np.int16)
    nearest = np.zeros(rgb.shape[:2], np.int32)
    for i, colour in enumerate(palette):
        d = np.abs(rgb - colour).max(axis=2)
        closer = d < dist
        dist[closer] = d[closer]
        nearest[closer] = i
    return dist, nearest


def _is_light_palette(palette: np.ndarray) -> bool:
    """White / light-gray checker backgrounds use the tuned legacy rules."""
    if len(palette) == 0:
        return True
    cmin = palette.min(axis=1)
    sat = palette.max(axis=1) - cmin
    return bool(np.all((cmin >= 188) & (sat <= 26)))


def _strip_light(rgba: np.ndarray, clear: np.ndarray) -> np.ndarray:
    """White/checkerboard removal with trapped-hole & halo cleanup."""
    rgb = rgba[:, :, :3].astype(np.int16)
    cmin = rgb.min(axis=2)
    sat = rgb.max(axis=2) - cmin

    # Only enable neutral-gray rule if the border itself contains checkerboard gray squares,
    # otherwise solid-white JPGs with light-gray sleeves touching edges would get eroded.
    border = _border_pixels(rgb, clear)
    border_cmin = border.min(axis=1) if len(border) else np.zeros(0, np.int16)
    border_sat = (border.max(axis=1) - border_cmin) if len(border) else np.zeros(0, np.int16)
    has_gray_checker = bool(len(border)) and float(
        np.mean((border_cmin >= 188) & (border_cmin <= 228) & (border_sat <= 10))) > 0.15

    if has_gray_checker:
        is_bg = ((cmin >= 228) & (sat <= 26)) | ((cmin >= 188) & (sat <= 12))
    else:
        is_bg = (cmin >= 240) & (sat <= 16)

    bg_mask = _flood_fill_mask(is_bg | clear)
    if not has_gray_checker:
        lum = rgb[:, :, 0] * 0.299 + rgb[:, :, 1] * 0.587 + rgb[:, :, 2] * 0.114
        bg_mask = _remove_enclosed_white_pockets(bg_mask, is_bg, cmin, sat, lum)

    rgba[bg_mask, 3] = 0

    # Two-pass anti-aliased fringe un-premultiplication along cleared background boundary
    bg_f = bg_mask.astype(np.float32)
    pad = np.pad(bg_f, 1, mode="constant", constant_values=0.0)
    nbr1_8 = (
        pad[:-2, 1:-1] + pad[2:, 1:-1] + pad[1:-1, :-2] + pad[1:-1, 2:]
        + pad[:-2, :-2] + pad[:-2, 2:] + pad[2:, :-2] + pad[2:, 2:]
    ) > 0
    fringe1 = (~bg_mask) & nbr1_8 & (cmin >= 100) & (sat <= 32)
    if fringe1.any():
        lum = cmin[fringe1].astype(np.float32)
        cov = np.clip((242.0 - lum) / (242.0 - 55.0), 0.0, 1.0)
        rgba[fringe1, 3] = np.minimum(rgba[fringe1, 3], np.clip(cov * 255.0, 0, 255).astype(np.uint8))
        a_safe = np.maximum(cov, 0.20)[:, None]
        fg_est = (rgb[fringe1].astype(np.float32) - (1.0 - cov[:, None]) * 255.0) / a_safe
        rgba[fringe1, :3] = np.clip(fg_est, 0, 255).astype(np.uint8)

    halo_base = (bg_mask | (fringe1 & (rgba[:, :, 3] < 90))).astype(np.float32)
    pad2 = np.pad(halo_base, 1, mode="constant", constant_values=0.0)
    nbr2 = (pad2[:-2, 1:-1] + pad2[2:, 1:-1] + pad2[1:-1, :-2] + pad2[1:-1, 2:]) > 0
    fringe2 = (~bg_mask) & (~fringe1) & nbr2 & (cmin >= 185) & (sat <= 24)
    if fringe2.any():
        lum2 = cmin[fringe2].astype(np.float32)
        cov2 = np.clip((242.0 - lum2) / (242.0 - 110.0), 0.15, 1.0)
        rgba[fringe2, 3] = np.minimum(rgba[fringe2, 3], np.clip(cov2 * 255.0, 0, 255).astype(np.uint8))
    return rgba


def _noise_tolerance(dist: np.ndarray, clear: np.ndarray) -> int:
    """Background tolerance from how noisy the background itself is along the border."""
    border_dist = _border_pixels(dist[:, :, None], clear)[:, 0]
    border_dist = border_dist[border_dist <= GENERIC_TOL_MAX]  # ignore hero pixels touching the edge
    noise = float(np.percentile(border_dist, 95)) if len(border_dist) else 0.0
    return int(np.clip(noise + 3, GENERIC_TOL_MIN, GENERIC_TOL_MAX))


def _dilate(mask: np.ndarray, steps: int = 1) -> np.ndarray:
    """8-neighbour binary dilation."""
    for _ in range(steps):
        p = np.pad(mask, 1, mode="constant", constant_values=False)
        mask = (mask | p[:-2, 1:-1] | p[2:, 1:-1] | p[1:-1, :-2] | p[1:-1, 2:]
                | p[:-2, :-2] | p[:-2, 2:] | p[2:, :-2] | p[2:, 2:])
    return mask


def _components(mask: np.ndarray):
    """Yield the 4-connected components of mask as (ys, xs) index arrays."""
    h, w = mask.shape
    seen = np.zeros_like(mask, dtype=bool)
    for y0, x0 in zip(*np.where(mask)):
        if seen[y0, x0]:
            continue
        comp = []
        q = deque([(int(y0), int(x0))])
        seen[y0, x0] = True
        while q:
            cy, cx = q.popleft()
            comp.append((cy, cx))
            for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not seen[ny, nx]:
                    seen[ny, nx] = True
                    q.append((ny, nx))
        ys, xs = zip(*comp)
        yield np.array(ys), np.array(xs)


def _clear_halo(rgba: np.ndarray, rgb: np.ndarray, near_bg: np.ndarray, dist: np.ndarray, tol: int,
                clear: np.ndarray, generic: bool) -> Tuple[int, Optional[float]]:
    """Remove the JPEG-noise halo left just outside the hero.

    Compression ringing makes background pixels within a few pixels of the hero drift away from
    the background colour, so the strict pass stops short and leaves a ring. Grow the removed
    area up to HALO_BAND px into pixels that are still close to the background. How close is
    allowed depends on the hero: HALO_FRAC of the distance between the background and the hero
    colours closest to it (sampled deep inside the hero, out of reach of the ringing).

    generic=True (coloured backgrounds) adds two steps that would hit eye whites/highlights on a
    white background:
      * noise patches: JPEG noise on a saturated colour spreads over whole 8x8/16x16 blocks, so
        gaps between arm and body never match strictly. Their colour still averages out to the
        background (a hero colour is offset consistently), so pixels whose local mean is within
        NOISE_MEAN_MAX of the background are removed when they touch removed background, and are
        never counted as hero colour;
      * enclosed pockets that match within the halo tolerance.
    Returns (halo tolerance, hero/background colour gap or None if the hero is too thin to tell).
    """
    removed = rgba[:, :, 3] == 0
    bg_noise = np.zeros_like(removed)
    if generic:
        off = rgb.astype(np.float64) - near_bg
        ones = np.ones(removed.shape, dtype=bool)
        local = np.stack([_masked_box_mean(off[:, :, ch], ones, NOISE_RADIUS)[0] for ch in range(3)], axis=2)
        bg_noise = (dist <= HALO_CAP) & (np.abs(local).max(axis=2) <= NOISE_MEAN_MAX) & ~clear
        for _ in range(NOISE_MAX_STEPS):
            grow = ~removed & bg_noise & _dilate(removed)
            if not grow.any():
                break
            removed |= grow
    deep = ~_dilate(removed, HALO_DEPTH) & ~clear & ~bg_noise
    gap = float(np.percentile(dist[deep], 1)) if int(deep.sum()) >= HALO_MIN_SAMPLE else None
    halo_tol = int(np.clip(HALO_FRAC * gap, tol, HALO_CAP)) if gap is not None else tol
    if generic and gap is not None:
        for ys, xs in _components(~removed & ~clear & (dist <= halo_tol)):
            if len(ys) >= HALO_POCKET_MIN:
                removed[ys, xs] = True
    for _ in range(HALO_BAND):
        grow = ~removed & _dilate(removed) & (dist <= halo_tol)
        if not grow.any():
            break
        removed |= grow
    rgba[removed, 3] = 0
    return halo_tol, gap


def _masked_box_mean(values: np.ndarray, mask: np.ndarray, r: int) -> Tuple[np.ndarray, np.ndarray]:
    """Mean of values over mask in a (2r+1)^2 window, and how many masked pixels it used."""
    def box(a: np.ndarray) -> np.ndarray:
        p = np.pad(a, ((r + 1, r), (r + 1, r)), mode="constant").cumsum(0).cumsum(1)
        k = 2 * r + 1
        return p[k:, k:] - p[:-k, k:] - p[k:, :-k] + p[:-k, :-k]
    m = mask.astype(np.float64)
    n = box(m)
    return box(values * m) / np.maximum(n, 1.0), n


def _local_background(rgb: np.ndarray, removed: np.ndarray, near_bg: np.ndarray) -> np.ndarray:
    """Background colour around each pixel: mean of the removed background nearby (gradients and
    checkers vary across the image), falling back to the closest palette colour."""
    pf = rgb.astype(np.float64)
    bg = near_bg.copy()
    for radius in (SPILL_REACH + 2, LOCAL_BG_RADIUS):  # wide first, then refine where possible
        for ch in range(3):
            mean, n = _masked_box_mean(pf[:, :, ch], removed, radius)
            bg[:, :, ch] = np.where(n > 0, mean, bg[:, :, ch])
    return bg


def _despill_edges(rgba: np.ndarray, rgb: np.ndarray, near_bg: np.ndarray, clear: np.ndarray) -> bool:
    """Take the background colour out of the hero's edge (thin green line after a green screen).

    Classic key-colour despill, for any coloured background: the key channels are the ones the
    local background is strong in (green for a green screen, red+blue for magenta). Spill = how
    far a pixel's key channels rise above its other channels, at most the background's own
    margin S. Spill is subtracted from the key channels; a pixel that is mostly background
    (spill / S above DESPILL_ALPHA_FROM) also loses alpha, so it fades instead of showing a line.
      * Edge band: visible pixels within DESPILL_BAND px of removed background.
      * Leftover gaps (between hair strands, inside a belt): JPEG smears them so they never match
        the background colour. Pixels at least GAP_MIN_SHARE background, plus touching pixels at
        least GAP_LOW_SHARE, are removed anywhere: safe because this only runs when (almost) no
        real hero pixel looks like that (see the return value).
    Grey/white backgrounds have no key channel and are skipped. Returns True, changing nothing,
    when the hero itself is drawn in the background's colour (blue clothes on a blue screen,
    green eyes on a green screen): hero and spill cannot be told apart.
    """
    removed = (rgba[:, :, 3] == 0) & ~clear
    visible = rgba[:, :, 3] > 0
    if not removed.any():
        return False
    pf = rgb.astype(np.float64)
    bg = _local_background(rgb, removed, near_bg)
    key = bg >= bg.max(axis=2, keepdims=True) - DESPILL_KEY_SPREAD
    has_other = ~key.all(axis=2)
    strength = (np.where(key, bg, np.inf).min(axis=2) - np.where(key, -np.inf, bg).max(axis=2))
    valid = has_other & (strength >= DESPILL_MIN_STRENGTH)
    strength = np.where(valid, strength, 1.0)
    spill = np.where(key, pf, np.inf).min(axis=2) - np.where(key, -np.inf, pf).max(axis=2)
    spill = np.where(valid, np.clip(spill, 0.0, strength), 0.0)
    share = spill / strength

    deep = visible & valid & ~_dilate(removed, HALO_DEPTH)
    enough = int(deep.sum()) >= HALO_MIN_SAMPLE
    if enough and float(np.mean(share[deep] >= GAP_MIN_SHARE)) > HUE_OVERLAP_FRAC:
        return True  # hero drawn in the background colour: spill and hero can't be told apart
    # following gaps into weaker pixels is only safe if the hero has no such pixels either
    follow = enough and float(np.mean(share[deep] >= GAP_LOW_SHARE)) <= HUE_OVERLAP_FRAC

    band = visible & _dilate(removed, DESPILL_BAND)
    fix = band & (spill > 0)
    if fix.any():
        rgba[fix, :3] = np.clip(pf[fix] - spill[fix][:, None] * key[fix], 0, 255).astype(np.uint8)
        fade = np.clip((share[fix] - DESPILL_ALPHA_FROM) / (1.0 - DESPILL_ALPHA_FROM), 0.0, 1.0)
        rgba[fix, 3] = np.minimum(rgba[fix, 3], ((1.0 - fade) * 255).astype(np.uint8))

    # leftover gaps: start from clearly-background pixels, follow their smeared JPEG edges
    gaps = visible & (share >= GAP_MIN_SHARE)
    loose = visible & (share >= GAP_LOW_SHARE)
    for _ in range(NOISE_MAX_STEPS if follow else 0):
        grow = loose & ~gaps & _dilate(gaps)
        if not grow.any():
            break
        gaps |= grow
    rgba[gaps, 3] = 0
    return False
    rgba[fix, :3] = np.clip(pf[fix] - spill[fix][:, None] * key[fix], 0, 255).astype(np.uint8)
    fade = np.clip((share[fix] - DESPILL_ALPHA_FROM) / (1.0 - DESPILL_ALPHA_FROM), 0.0, 1.0)
    rgba[fix, 3] = np.minimum(rgba[fix, 3], ((1.0 - fade) * 255).astype(np.uint8))
    return False


def _strip_generic(rgba: np.ndarray, clear: np.ndarray, near_bg: np.ndarray,
                   dist: np.ndarray, tol: int) -> np.ndarray:
    """Any solid colour, dark checkerboard or gradient background, learned from the border."""
    rgb = rgba[:, :, :3].astype(np.int16)
    is_bg = (dist <= tol) | clear
    bg_mask = _flood_fill_mask(is_bg)

    # trapped pockets (between arm and body ...): only when they match the palette almost exactly
    for ys, xs in _components(is_bg & ~bg_mask & ~clear):
        if len(ys) >= 140 and float(np.mean(dist[ys, xs] <= 4)) >= 0.6:
            bg_mask[ys, xs] = True

    rgba[bg_mask, 3] = 0

    # anti-aliased edge: partial alpha by distance to the background, then remove the colour spill
    pad = np.pad(bg_mask, 1, mode="constant", constant_values=False)
    nbr = (pad[:-2, 1:-1] | pad[2:, 1:-1] | pad[1:-1, :-2] | pad[1:-1, 2:]
           | pad[:-2, :-2] | pad[:-2, 2:] | pad[2:, :-2] | pad[2:, 2:])
    fringe = ~bg_mask & nbr & (dist < tol + GENERIC_FRINGE)
    if fringe.any():
        cov = np.clip((dist[fringe] - tol) / GENERIC_FRINGE, 0.15, 1.0).astype(np.float32)
        px = rgb[fringe].astype(np.float32)
        fg = (px - (1.0 - cov[:, None]) * near_bg[fringe]) / cov[:, None]
        rgba[fringe, :3] = np.clip(fg, 0, 255).astype(np.uint8)
        rgba[fringe, 3] = np.minimum(rgba[fringe, 3], (cov * 255).astype(np.uint8))
    return rgba


@dataclass
class BgReport:
    """What remove_background() found. ambiguous = some hero colours are so close to the
    background that edges may keep a little background or lose a little hero: check the
    preview, or use a PNG / cleaner source."""
    mode: str                     # "cutout" (already transparent), "light" or "generic"
    tol: int = 0                  # strict background tolerance
    halo_tol: int = 0             # tolerance used for the halo pass
    gap: Optional[float] = None   # distance from the background to the closest hero colours
    ambiguous: bool = False
    hue_overlap: bool = False     # hero drawn in the background's colour: edge tint left as is

    def __str__(self) -> str:
        gap = "n/a" if self.gap is None else f"{self.gap:.0f}"
        return (f"mode={self.mode} tol={self.tol} halo_tol={self.halo_tol} gap={gap} "
                f"hue_overlap={self.hue_overlap} ambiguous={self.ambiguous}")

    def warning(self) -> str:
        if self.hue_overlap:
            return ("parts of the hero use the background's colour (e.g. blue clothes on a blue "
                    "background), so its tint is left on the edges")
        return (f"hero colours are very close to the background (gap {self.gap:.0f}); edges may "
                "keep some background or lose some hero detail")


def _has_leftover_box(content: np.ndarray) -> bool:
    """content = RGBA cropped to its visible bounding box. True when an opaque background box
    still surrounds the hero: the bbox edge is mostly opaque AND mostly one or two colours.
    A clean bust cut by the canvas also has an opaque bbox edge, but in many hero colours."""
    edge = np.concatenate([content[0, :], content[-1, :], content[:, 0], content[:, -1]])
    opaque = edge[edge[:, 3] >= SOLID_ALPHA][:, :3].astype(np.int16)
    if len(opaque) < LEFTOVER_BOX_FRAC * len(edge):
        return False
    _, counts = np.unique(opaque // PALETTE_STEP, axis=0, return_counts=True)
    return float(np.sort(counts)[::-1][:2].sum()) >= LEFTOVER_BOX_UNIFORM * len(opaque)


def _strip_opaque_region(rgba: np.ndarray) -> Tuple[np.ndarray, BgReport]:
    clear = rgba[:, :, 3] < CLEAR_ALPHA
    rgb = rgba[:, :, :3].astype(np.int16)
    palette = _learn_bg_palette(_border_pixels(rgb, clear))
    if len(palette) == 0:
        palette = np.array([[255, 255, 255]], np.int16)  # whole border transparent: nothing to learn

    top_px = rgb[0, ~clear[0, :]]
    top_is_light = bool(len(top_px)) and float(
        np.mean((top_px.min(axis=1) >= 225) & ((top_px.max(axis=1) - top_px.min(axis=1)) <= 24))
    ) >= 0.45

    if top_is_light or _is_light_palette(palette):
        light_pal = palette[palette.min(axis=1) >= 188]
        use_pal = light_pal if len(light_pal) else _learn_bg_palette(top_px)
        if len(use_pal) == 0:
            use_pal = np.array([[255, 255, 255]], np.int16)
        dist, _ = _palette_distance(rgb, use_pal)
        tol = _noise_tolerance(dist, clear)
        rgba = _strip_light(rgba, clear)
        return rgba, BgReport("light", tol, tol, None, False)

    dist, nearest = _palette_distance(rgb, palette)
    near_bg = palette.astype(np.float64)[nearest]
    tol = _noise_tolerance(dist, clear)
    rgba = _strip_generic(rgba, clear, near_bg, dist, tol)
    halo_tol, gap = _clear_halo(rgba, rgb, near_bg, dist, tol, clear, True)
    hue_overlap = _despill_edges(rgba, rgb, near_bg, clear)
    ambiguous = (gap is not None and gap < AMBIGUOUS_GAP) or hue_overlap
    return rgba, BgReport("generic", tol, halo_tol, gap, ambiguous, hue_overlap)


def remove_background(img: Image.Image) -> Tuple[Image.Image, BgReport]:
    """Remove the background around a hero: white, checkerboard (light or dark), any solid
    colour or gradient, including JPEG noise around the hero. Inputs that are already cut out
    are returned unchanged unless a leftover opaque background box still surrounds the hero."""
    rgba = np.asarray(img.convert("RGBA")).copy()
    if has_meaningful_alpha(img):
        ys, xs = np.where(rgba[:, :, 3] >= CLEAR_ALPHA)
        if len(xs) == 0:
            return img.convert("RGBA"), BgReport("cutout")
        y0, y1, x0, x1 = int(ys.min()), int(ys.max()) + 1, int(xs.min()), int(xs.max()) + 1
        if not _has_leftover_box(rgba[y0:y1, x0:x1]):
            return img.convert("RGBA"), BgReport("cutout")  # clean cut-out: nothing to do
        rgba[y0:y1, x0:x1], report = _strip_opaque_region(rgba[y0:y1, x0:x1].copy())
        return Image.fromarray(rgba, mode="RGBA"), report
    out, report = _strip_opaque_region(rgba)
    return Image.fromarray(out, mode="RGBA"), report


def strip_solid_background(img: Image.Image) -> Image.Image:
    """remove_background() without the report."""
    return remove_background(img)[0]


def remove_small_components(img: Image.Image, min_frac: float = 0.015) -> Image.Image:
    """Drop tiny detached foreground specks/slivers so trimming reflects the main hero."""
    arr = np.asarray(img)
    mask = arr[:, :, 3] > 20
    h, w = mask.shape
    total_fg = int(mask.sum())
    if total_fg == 0:
        return img

    visited = np.zeros((h, w), dtype=bool)
    keep = np.zeros((h, w), dtype=bool)
    min_pixels = max(25, int(total_fg * min_frac))

    for y0 in range(h):
        xs = np.where(mask[y0] & (~visited[y0]))[0]
        for x0 in xs:
            comp: list[Tuple[int, int]] = []
            q: deque[Tuple[int, int]] = deque([(y0, int(x0))])
            visited[y0, int(x0)] = True
            while q:
                cy, cx = q.popleft()
                comp.append((cy, cx))
                for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                    if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not visited[ny, nx]:
                        visited[ny, nx] = True
                        q.append((ny, nx))
            if len(comp) >= min_pixels:
                for py, px in comp:
                    keep[py, px] = True

    if not keep.any():
        return img
    out = arr.copy()
    out[~keep, 3] = 0
    return Image.fromarray(out, mode="RGBA")


def trim_alpha(img: Image.Image, threshold: int = 12) -> Image.Image:
    """Crop an RGBA image tightly to pixels with alpha > threshold."""
    arr = np.asarray(img)
    ys, xs = np.where(arr[:, :, 3] > threshold)
    if len(xs) == 0 or len(ys) == 0:
        return img
    return img.crop((int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1))


def clean_foreground(img: Image.Image, label: str = "") -> Image.Image:
    """Strip background, drop stray specks, and trim tightly to hero bounds."""
    stripped, report = remove_background(img)
    if report.ambiguous:
        print(f"[HERO_UI][WARN] {label or 'image'}: {report.warning()}. Check the --preview "
              "sheet, or use a PNG / a source on a contrasting background.", file=sys.stderr)
    return trim_alpha(remove_small_components(stripped))


def dominant_costume_color(img: Image.Image) -> Tuple[int, int, int, int]:
    """Compute a warm dark-midtone edge fill color from opaque pixels."""
    arr = np.asarray(img)
    opaque = arr[arr[:, :, 3] > 200][:, :3]
    if len(opaque) == 0:
        return (48, 36, 30, 255)
    # Use lower-half pixels so collar/costume color dominates over hair highlights
    h = arr.shape[0]
    lower = arr[h // 3 :, :, :]
    lower_opaque = lower[lower[:, :, 3] > 200][:, :3]
    sample = lower_opaque if len(lower_opaque) > 50 else opaque
    med = np.median(sample, axis=0)
    return (int(med[0]), int(med[1]), int(med[2]), 255)


def fill_alpha_with_color(img: Image.Image, bg_rgba: Tuple[int, int, int, int]) -> Image.Image:
    """Composite an RGBA layer onto a solid background color."""
    bg = Image.new("RGBA", img.size, bg_rgba)
    return Image.alpha_composite(bg, img)


def _skin_mask(arr: np.ndarray) -> np.ndarray:
    """Detect anime skin-like pixels in RGBA array."""
    r = arr[:, :, 0].astype(np.float32)
    g = arr[:, :, 1].astype(np.float32)
    b = arr[:, :, 2].astype(np.float32)
    a = arr[:, :, 3] > 180
    # YCbCr bounds tuned for warm anime skin tones while rejecting yellow/gold ribbons
    cb = 128.0 - 0.168736 * r - 0.331264 * g + 0.5 * b
    cr = 128.0 + 0.5 * r - 0.418688 * g - 0.081312 * b
    return a & (r > g + 8) & (r > b + 16) & (cb >= 88) & (cb <= 132) & (cr >= 134) & (cr <= 182)


def _detect_eye_line(
    arr: np.ndarray, skin: np.ndarray, skull_y: int, cx: float, head_w: float
) -> Optional[float]:
    """Find vertical eye row inside upper head using bilateral sclera + pupil ink contrast."""
    h, w = arr.shape[:2]
    rgb = arr[:, :, :3].astype(np.float32)
    lum = 0.299 * rgb[:, :, 0] + 0.587 * rgb[:, :, 1] + 0.114 * rgb[:, :, 2]
    sat = rgb.max(axis=2) - rgb.min(axis=2)

    x_min = max(0, int(cx - head_w * 0.40))
    x_max = min(w, int(cx + head_w * 0.40))
    search_w = max(1, x_max - x_min)
    y_min = max(0, int(skull_y + head_w * 0.16))
    y_max = min(skin.shape[0], int(h * 0.65), int(skull_y + head_w * 1.45))

    scored: list[Tuple[int, int]] = []
    for y in range(y_min, y_max):
        row_lum = lum[y, x_min:x_max]
        row_sat = sat[y, x_min:x_max]
        n_skin = int(skin[y, x_min:x_max].sum())
        n_white = int(((row_lum >= 218) & (row_sat <= 20)).sum())
        n_dark = int((row_lum <= 65).sum())
        # Eye row combines surrounding skin, bounded sclera whites (<35% width), and dark pupils
        if n_skin >= max(4, int(search_w * 0.20)) and 2 <= n_white <= int(search_w * 0.35):
            scored.append((n_white * min(n_dark, 45), y))

    if not scored:
        return None
    scored.sort(key=lambda item: -item[0])
    top_ys = [y for sc, y in scored[:12] if sc > 0]
    return float(np.median(top_ys)) if top_ys else None


def detect_face_box(
    tight: Image.Image, override: Optional[Tuple[float, float, float, float]] = None
) -> Tuple[int, int, int, int]:
    """Detect or resolve the tight face square (x0, y0, x1, y1) inside trimmed portrait.

    Anchors vertically on the eye line when present so bald foreheads, tall headbands,
    and white beards/masks remain centered on the nose bridge rather than the forehead.
    """
    w, h = tight.size
    if override is not None:
        ox, oy, ow, oh = override
        if max(ox, oy, ow, oh) <= 1.05:
            x0 = int(round(ox * w))
            y0 = int(round(oy * h))
            x1 = int(round((ox + ow) * w))
            y1 = int(round((oy + oh) * h))
        else:
            x0, y0, x1, y1 = int(ox), int(oy), int(ox + ow), int(oy + oh)
        return (max(0, x0), max(0, y0), min(w, x1), min(h, y1))

    arr = np.asarray(tight)
    alpha = arr[:, :, 3] > 32

    # 1. Locate top crown and skip narrow topknots / bows / hair spikes
    top_probe_h = max(16, int(h * 0.25))
    row_widths = alpha[:top_probe_h].sum(axis=1)
    peak_probe_w = float(row_widths.max()) if top_probe_h > 0 else float(w)

    crown_y = 0
    for y in range(top_probe_h):
        if row_widths[y] >= max(8.0, 0.14 * peak_probe_w):
            crown_y = y
            break

    skull_y = crown_y
    for y in range(crown_y, top_probe_h):
        if row_widths[y] >= max(16.0, 0.36 * peak_probe_w):
            skull_y = y
            break

    # 2. Measure head width inside upper skull band above shoulder flare
    head_band_h = min(max(24, int(h * 0.13)), max(24, int(w * 0.36)))
    band_y1 = min(h, skull_y + head_band_h)
    band_ys, band_xs = np.where(alpha[skull_y:band_y1])
    if len(band_xs) > 0:
        band_cx = float(np.median(band_xs))
        band_row_w = np.percentile(alpha[skull_y:band_y1].sum(axis=1), 70)
        est_head_w = max(24.0, min(float(band_row_w), float(w * 0.55)))
    else:
        band_cx = w * 0.5
        est_head_w = w * 0.30

    # 3. Detect face skin & eye line to center accurately on nose/mid-face
    skin_limit_y = min(int(h * 0.58), int(round(skull_y + max(44.0, est_head_w * 1.45))))
    skin = _skin_mask(arr[:skin_limit_y])
    skin_ys, skin_xs = np.where(skin)

    if len(skin_xs) >= 25:
        near = (np.abs(skin_xs - band_cx) <= est_head_w * 0.72) & (skin_ys >= max(0, skull_y - 4))
        sxs = skin_xs[near] if near.sum() >= 25 else skin_xs
        sys_ = skin_ys[near] if near.sum() >= 25 else skin_ys

        has_skin_row = np.bincount(sys_, minlength=skin_limit_y) >= 3
        first_on = int(np.argmax(has_skin_row)) if has_skin_row.any() else skull_y
        gap = 0
        last_on = first_on
        max_face_span = max(30, int(round(est_head_w * 1.35)))
        for ry in range(first_on, min(skin_limit_y, first_on + max_face_span)):
            if has_skin_row[ry]:
                last_on = ry
                gap = 0
            else:
                gap += 1
                if gap >= max(4, int(est_head_w * 0.08)):
                    break

        in_face = (sys_ >= first_on) & (sys_ <= last_on)
        if in_face.sum() >= 20:
            sxs = sxs[in_face]
            sys_ = sys_[in_face]

        fcx = float(np.median(sxs))
        face_top = float(np.percentile(sys_, 4))
        face_bot = float(np.percentile(sys_, 96))
        skin_w = float(np.percentile(sxs, 95) - np.percentile(sxs, 5))
        skin_h = face_bot - face_top

        eye_y = _detect_eye_line(arr, skin, skull_y, fcx, est_head_w)
        if eye_y is not None:
            cheek_band = (sys_ >= eye_y - est_head_w * 0.05) & (sys_ <= eye_y + est_head_w * 0.45)
            cheek_w = (
                float(np.percentile(sxs[cheek_band], 95) - np.percentile(sxs[cheek_band], 5))
                if cheek_band.sum() >= 20
                else skin_w
            )
            fsize = max(cheek_w * 1.15, est_head_w * 0.90)
            fsize = min(fsize, est_head_w * 1.38, min(w, h) * 0.55)
            fcy = eye_y + fsize * 0.16
        else:
            fsize = max(skin_w * 1.05, skin_h * 1.15, est_head_w * 0.82)
            fsize = min(fsize, est_head_w * 1.25, min(w, h) * 0.55)
            fcy = face_top + skin_h * 0.50
    else:
        fcx = band_cx
        fsize = est_head_w * 0.92
        fcy = skull_y + fsize * 0.48

    half = fsize * 0.5
    x0 = int(round(max(0.0, fcx - half)))
    y0 = int(round(max(0.0, fcy - half)))
    x1 = int(round(min(float(w), fcx + half)))
    y1 = int(round(min(float(h), fcy + half)))

    if x1 - x0 < 12 or y1 - y0 < 12:
        side = max(16, int(min(w, h) * 0.30))
        cx, cy = int(round(band_cx)), max(side // 2, skull_y + side // 2)
        return (max(0, cx - side // 2), max(0, cy - side // 2), min(w, cx + side // 2), min(h, cy + side // 2))
    return (x0, y0, x1, y1)


def crop_padded_rgba(img: Image.Image, box: Tuple[float, float, float, float]) -> Image.Image:
    """Crop an arbitrary float box from img, padding transparent pixels if outside bounds."""
    x0, y0, x1, y1 = (int(round(v)) for v in box)
    cw, ch = max(1, x1 - x0), max(1, y1 - y0)
    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    ix0, iy0 = max(0, x0), max(0, y0)
    ix1, iy1 = min(img.width, x1), min(img.height, y1)
    if ix1 > ix0 and iy1 > iy0:
        patch = img.crop((ix0, iy0, ix1, iy1))
        canvas.paste(patch, (ix0 - x0, iy0 - y0))
    return canvas


def fit_box_on_canvas(
    img: Image.Image,
    canvas_size: Tuple[int, int],
    *,
    align_bottom: bool = True,
    max_width_frac: float = 0.98,
    max_height_frac: float = 0.98,
    bottom_pad: int = 0,
) -> Image.Image:
    """Fit trimmed RGBA character cleanly onto target canvas without distortion."""
    cw, ch = canvas_size
    scale = min((cw * max_width_frac) / img.width, (ch * max_height_frac) / img.height)
    tw = max(1, int(round(img.width * scale)))
    th = max(1, int(round(img.height * scale)))
    resized = img.resize((tw, th), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    px = (cw - tw) // 2
    py = (ch - th - bottom_pad) if align_bottom else (ch - th) // 2
    canvas.paste(resized, (px, py), resized)
    return canvas


def _face_metrics(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Tuple[float, float, float]:
    """(centre x, eye row, face width) of the face inside face_box.

    detect_face_box() sizes the box by the head, which long hair (Hashirama) makes far wider
    than the face, so portraits are scaled by the skin width measured at the cheeks instead."""
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fsize = float(max(fx1 - fx0, fy1 - fy0))
    eye_y = (fy0 + fy1) * 0.5 - fsize * 0.16
    face_w = fsize / 1.15

    if FACE_WIDTH_FROM_BOX:
        return fcx, eye_y, face_w
    arr = np.asarray(tight.convert("RGBA"))
    h, w = arr.shape[:2]
    ya, yb = int(max(0, eye_y)), int(min(h, eye_y + fsize * 0.30))
    xa, xb = int(max(0, fx0 - fsize * 0.1)), int(min(w, fx1 + fsize * 0.1))
    if yb > ya and xb > xa:
        skin = _skin_mask(arr[ya:yb, xa:xb])
        widths, centres = [], []
        for row in skin:
            xs = np.where(row)[0]
            if len(xs) >= 3:
                widths.append(xs.max() - xs.min() + 1)
                centres.append(xa + (xs.max() + xs.min()) * 0.5)
        if len(widths) >= 3 and np.median(widths) >= fsize * 0.25:
            face_w = float(np.median(widths))
            fcx = float(np.median(centres))
    return fcx, eye_y, face_w


def build_half(tight: Image.Image) -> Image.Image:
    """Select/GameOver half: hero fills the canvas from the top edge down to the bottom edge.

    Scaled to cover the canvas (excess width cropped around the head), never fitted by width:
    GameOver anchors the half at the bottom, so empty rows on top push the face down."""
    cw, ch = SPEC_SIZES["half"]
    tight = trim_alpha(tight)
    scale = max(cw / tight.width, ch / tight.height)
    tw, th = max(1, int(round(tight.width * scale))), max(1, int(round(tight.height * scale)))
    resized = tight.resize((tw, th), Image.Resampling.LANCZOS)
    alpha = np.asarray(resized)[:, :, 3] > 32
    head_rows = alpha[: max(1, int(th * 0.25))]
    xs = np.where(head_rows.any(axis=0))[0]
    head_cx = float(np.average(np.arange(tw), weights=head_rows.sum(axis=0))) if len(xs) else tw * 0.5
    x0 = int(round(min(max(0.0, head_cx - cw * 0.5), tw - cw)))
    return resized.crop((x0, 0, x0 + cw, ch))


RECORD_FACE_FRAC = 0.28      # stock close-ups: face ~28% of the preview width
RECORD_FACE_MIN_FRAC = 0.18  # zoom out to keep hair inside the frame, but not past this
RECORD_EYE_FRAC = 0.30       # eyes at ~30% of the height
RECORD_EYE_MAX_FRAC = 0.38   # may sit lower when tall hair needs room on top
RECORD_FADE_FRAC = 0.06      # side fade where the source itself cuts the hero
RECORD_CUT_MIN_FRAC = 0.08   # opaque run down an edge column this long = a straight cut


def _fade_sides(img: Image.Image, px: int) -> Image.Image:
    """Ramp alpha to 0 over px columns on each side where the hero ends in a straight cut.

    A trimmed hero always touches its bounds; only a long opaque run down the edge column
    (armour sliced by the image border) is a cut, a hand or hair tip touches briefly."""
    arr = np.asarray(img).copy()
    px = max(1, min(px, arr.shape[1] // 2))
    ramp = (np.arange(px, dtype=np.float32) + 0.5) / px
    a = arr[:, :, 3].astype(np.float32)
    min_run = max(3, int(arr.shape[0] * RECORD_CUT_MIN_FRAC))
    if int((a[:, 0] > 200).sum()) >= min_run:
        a[:, :px] *= ramp[None, :]
    if int((a[:, -1] > 200).sum()) >= min_run:
        a[:, -px:] *= ramp[None, ::-1]
    arr[:, :, 3] = np.clip(a, 0, 255).astype(np.uint8)
    return Image.fromarray(arr, mode="RGBA")


def build_record_preview(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Record (skill screen) preview: stock-style head + upper-body close-up, body off the bottom.

    The skill panel is wider than the preview, so hair or armour cut by the frame shows as a
    straight line: zoom out until the hero's width and top fit (down to a minimum face size),
    and fade the sides where the source image itself cuts the hero."""
    cw, ch = SPEC_SIZES["record"]
    fcx, eye_y, face_w = _face_metrics(tight, face_box)
    face_w = max(1.0, face_w)
    alpha = np.asarray(tight.convert("RGBA"))[:, :, 3] > 32
    rows_any = np.where(alpha.any(axis=1))[0]
    top = float(rows_any[0]) if len(rows_any) else 0.0

    crop_w = face_w / RECORD_FACE_FRAC
    max_w = face_w / RECORD_FACE_MIN_FRAC
    cx0, cx1 = fcx, fcx
    for _ in range(3):  # widening the crop lowers its bottom, which can bring in wider rows
        crop_h = crop_w * ch / cw
        bottom = int(min(alpha.shape[0], eye_y + crop_h * (1 - RECORD_EYE_FRAC)))
        cols = np.where(alpha[: max(1, bottom)].any(axis=0))[0]
        if len(cols):
            cx0, cx1 = float(cols[0]), float(cols[-1] + 1)
        need_w = (cx1 - cx0) * 1.04
        need_h = (eye_y - top) / RECORD_EYE_MAX_FRAC * 1.02
        crop_w = min(max_w, max(crop_w, need_w, need_h * cw / ch))
    crop_h = crop_w * ch / cw

    fits = cx1 - cx0 <= crop_w
    x0 = (cx0 + cx1 - crop_w) * 0.5 if fits else fcx - crop_w * 0.5
    y0 = eye_y - crop_h * RECORD_EYE_FRAC
    if top < y0:
        y0 = max(top - crop_h * 0.01, eye_y - crop_h * RECORD_EYE_MAX_FRAC)

    src = _fade_sides(tight.convert("RGBA"), int(round(crop_w * RECORD_FADE_FRAC)))
    raw = crop_padded_rgba(src, (x0, y0, x0 + crop_w, y0 + crop_h))
    out = raw.resize((cw, ch), Image.Resampling.LANCZOS)
    return _fade_sides(out, int(round(cw * RECORD_FADE_FRAC)))


def _get_official_select_template(res_dir: Optional[Path]) -> Tuple[np.ndarray, np.ndarray]:
    """Extract the exact official gold border overlay and card mask from None_select.png."""
    cw, ch = SPEC_SIZES["select"]
    template_path = None
    if res_dir:
        cand = res_dir / "Select" / "None_select.png"
        if cand.is_file():
            template_path = cand

    if template_path is None:
        # Fallback to scratch or internal cache if available
        scratch_cand = Path("/Users/zero/.gemini/antigravity/brain/195a99ee-1fdd-48f8-a5e2-20667b540a20/scratch/official_None_select.png")
        if scratch_cand.is_file():
            template_path = scratch_cand

    if template_path and template_path.is_file():
        none_im = Image.open(template_path).convert("RGBA")
        narr = np.asarray(none_im).copy()
        card_alpha = narr[:, :, 3]

        interior_mask = np.zeros((ch, cw), dtype=bool)
        for y in range(ch):
            xs = np.where(narr[y, :, 3] > 20)[0]
            if len(xs) >= 8 and 2 <= y <= 61:
                x_start = int(xs.min()) + 3
                x_end = int(xs.max()) - 2
                if x_end > x_start:
                    interior_mask[y, x_start:x_end] = True

        border_overlay = narr.copy()
        border_overlay[interior_mask, 3] = 0
        return border_overlay, card_alpha

    # Procedural fallback if template file is absent
    mask = np.zeros((ch, cw), dtype=np.uint8)
    border = np.zeros((ch, cw, 4), dtype=np.uint8)
    return border, mask


def build_select_card(
    tight: Image.Image,
    face_box: Tuple[int, int, int, int],
    mask_ref_path: Optional[Path],
) -> Image.Image:
    """Build 35x65 Select card using the 100% authentic official gold frame overlay."""
    cw, ch = SPEC_SIZES["select"]
    fcx, eye_y, face_w = _face_metrics(tight, face_box)

    # Stock cards: the face fills the card width, eyes at ~40% of the height
    crop_w = face_w * 1.02
    crop_h = crop_w * (ch / cw)
    crop_y0 = eye_y - crop_h * 0.40
    raw = crop_padded_rgba(tight, (fcx - crop_w * 0.5, crop_y0, fcx + crop_w * 0.5, crop_y0 + crop_h))
    filled = fill_alpha_with_color(raw, dominant_costume_color(tight))
    portrait = filled.resize((cw, ch), Image.Resampling.LANCZOS)

    border_overlay, card_alpha = _get_official_select_template(
        mask_ref_path.parent.parent if mask_ref_path else None
    )

    if card_alpha.any():
        card = portrait.copy()
        card.paste(
            Image.fromarray(border_overlay, mode="RGBA"),
            (0, 0),
            Image.fromarray(border_overlay, mode="RGBA"),
        )
        card.putalpha(Image.fromarray(card_alpha, mode="L"))
        return card

    return portrait


def _dilate_touches(ys: np.ndarray, xs: np.ndarray, target: np.ndarray) -> bool:
    """True when any 8-neighbour of the pixels (ys, xs) is set in target."""
    h, w = target.shape
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            ny, nx = ys + dy, xs + dx
            ok = (ny >= 0) & (ny < h) & (nx >= 0) & (nx < w)
            if target[ny[ok], nx[ok]].any():
                return True
    return False


AVATAR_EYE_Y = 34.0  # AGENTS.md §2.B: eyes at y~34 (Naruto SoT)


def build_avatar(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Build 100x88 UI avatar precisely aligned to HudLayer status bar circle at (53.5, 53.5)."""
    cw, ch = SPEC_SIZES["avatar"]
    fcx, eye_y, face_w = _face_metrics(tight, face_box)

    # In HudLayer, status_hpbar and status_ckrbar center is EXACTLY (X=53.5, Y=53.5) with r=33.5.
    cx_arc, cy_arc = 53.5, 53.5
    r_in, r_out = 31.0, 33.8

    yy, xx = np.mgrid[0:ch, 0:cw]
    dist = np.sqrt((xx - cx_arc) ** 2 + (yy - cy_arc) ** 2)

    badge = np.zeros((ch, cw, 4), dtype=np.uint8)
    inside = dist < r_in
    if inside.any():
        vig = np.clip(1.0 - (dist[inside] / r_in) * 0.45, 0.40, 1.0)
        badge[inside, 0] = (32 * vig).astype(np.uint8)
        badge[inside, 1] = (28 * vig).astype(np.uint8)
        badge[inside, 2] = (18 * vig).astype(np.uint8)
        badge[inside, 3] = 255

    ring = (dist >= r_in) & (dist <= r_out)
    ring_t = np.clip((dist[ring] - r_in) / (r_out - r_in), 0.0, 1.0)
    ring_bright = np.clip(1.0 - np.abs(ring_t - 0.45) * 1.8, 0.12, 1.0)
    badge[ring, 0] = np.clip(42 + 80 * ring_bright, 0, 255).astype(np.uint8)
    badge[ring, 1] = np.clip(38 + 72 * ring_bright, 0, 255).astype(np.uint8)
    badge[ring, 2] = np.clip(18 + 36 * ring_bright, 0, 255).astype(np.uint8)
    badge[ring, 3] = 255

    # Stock HUD avatars: face ~45px wide, eyes at y~40; the head breaks out of the medallion top
    scale = 45.0 / max(1.0, face_w)
    scaled_w = max(1, int(round(tight.width * scale)))
    scaled_h = max(1, int(round(tight.height * scale)))
    scaled = tight.resize((scaled_w, scaled_h), Image.Resampling.LANCZOS)

    paste_x = int(round(cx_arc - fcx * scale))
    paste_y = int(round(AVATAR_EYE_Y - eye_y * scale))

    hero_layer = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    hero_layer.paste(scaled, (paste_x, paste_y), scaled)
    hero_arr = np.asarray(hero_layer).copy()

    # Clip lower torso cleanly inside medallion below y=54 (official arc spec) and softly taper
    # wide side-hair/capes between y=34..54 outside the gold ring so no flat horizontal shelf appears
    outside_lower = (yy >= 54) & (dist > r_in)
    hero_arr[outside_lower] = [0, 0, 0, 0]
    side_zone = (yy >= 34) & (yy < 54) & (dist > r_out)
    if side_zone.any():
        taper = np.clip((52.0 - yy[side_zone]) / 18.0, 0.0, 1.0)
        hero_arr[side_zone, 3] = (hero_arr[side_zone, 3].astype(np.float32) * taper).astype(np.uint8)

    # Outside the medallion keep only what grows out of the inside (hair), not loose bits (flames)
    visible = hero_arr[:, :, 3] > 20
    for ys, xs in _components(visible & (dist > r_in)):
        if not _dilate_touches(ys, xs, visible & (dist <= r_in)):
            hero_arr[ys, xs] = [0, 0, 0, 0]

    out = Image.alpha_composite(
        Image.fromarray(badge, mode="RGBA"), Image.fromarray(hero_arr, mode="RGBA")
    )
    out_arr = np.asarray(out).copy()
    lower_ring = ring & (yy >= 52)
    out_arr[lower_ring] = badge[lower_ring]
    return Image.fromarray(out_arr, mode="RGBA")


def build_rp(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Build 34x34 tight face-only kill-report badge with gold/olive ring."""
    cw, ch = SPEC_SIZES["rp"]
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

    side = fsize * 1.15
    raw = crop_padded_rgba(tight, (fcx - side * 0.5, fcy - side * 0.48, fcx + side * 0.5, fcy + side * 0.52))
    filled = fill_alpha_with_color(raw, dominant_costume_color(tight))
    face_30 = filled.resize((30, 30), Image.Resampling.LANCZOS)

    canvas = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    canvas.paste(face_30, (2, 2))
    arr = np.asarray(canvas).copy()
    yy, xx = np.mgrid[0:ch, 0:cw]
    dist = np.sqrt((xx - 16.5) ** 2 + (yy - 16.5) ** 2)
    arr[dist > 15.8] = [0, 0, 0, 0]
    ring = (dist >= 14.2) & (dist <= 15.8)
    arr[ring] = [90, 82, 42, 255]
    return Image.fromarray(arr, mode="RGBA")


def build_small_result(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Build 32x26 rectangular face portrait showing >=75% of the face (eyes to chin) with 1px black border."""
    cw, ch = SPEC_SIZES["small"]
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

    # Size vertically from face height rather than landscape width so mouth/chin/beard aren't cut off
    crop_h = fsize * 1.18
    crop_w = crop_h * (cw / ch)
    crop_cy = fcy + fsize * 0.02
    raw = crop_padded_rgba(
        tight, (fcx - crop_w * 0.5, crop_cy - crop_h * 0.5, fcx + crop_w * 0.5, crop_cy + crop_h * 0.5)
    )
    filled = fill_alpha_with_color(raw, dominant_costume_color(tight))
    small = filled.resize((cw, ch), Image.Resampling.LANCZOS)
    draw = ImageDraw.Draw(small)
    draw.rectangle([0, 0, cw - 1, ch - 1], outline=(0, 0, 0, 255), width=1)
    return small


def _load_bold_font(size: int) -> ImageFont.FreeTypeFont | ImageFont.ImageFont:
    candidates = [
        "/System/Library/Fonts/Supplemental/Impact.ttf",
        "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    ]
    for path in candidates:
        if Path(path).is_file():
            try:
                return ImageFont.truetype(path, size)
            except OSError:
                continue
    return ImageFont.load_default()


def build_rpf(hero_name: str) -> Image.Image:
    """Build <Hero>_rpf.png banner text (height 23px, white + warm glow)."""
    font = _load_bold_font(18)
    dummy = Image.new("RGBA", (240, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(dummy)
    bbox = d.textbbox((0, 0), hero_name, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    cw, ch = max(44, tw + 12), 23

    glow = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    tx = (cw - tw) // 2 - bbox[0]
    ty = (ch - th) // 2 - bbox[1] - 1
    gd.text((tx, ty), hero_name, font=font, fill=(195, 155, 105, 255))
    glow = glow.filter(ImageFilter.GaussianBlur(1.5))

    fg = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    ImageDraw.Draw(fg).text((tx, ty), hero_name, font=font, fill=(255, 255, 255, 255))
    return Image.alpha_composite(glow, fg)


def build_select_font(hero_name: str) -> Image.Image:
    """Build <Hero>_font.png brushed title banner for hero select screen."""
    font = _load_bold_font(38)
    dummy = Image.new("RGBA", (420, 90), (0, 0, 0, 0))
    d = ImageDraw.Draw(dummy)
    bbox = d.textbbox((0, 0), hero_name.upper(), font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    cw, ch = max(140, tw + 24), 58

    out = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    draw = ImageDraw.Draw(out)
    tx = (cw - tw) // 2 - bbox[0]
    ty = (ch - th) // 2 - bbox[1]
    # Dark outer shadow + gold highlight stroke
    draw.text((tx + 2, ty + 2), hero_name.upper(), font=font, fill=(15, 10, 8, 220))
    draw.text((tx, ty), hero_name.upper(), font=font, fill=(248, 232, 185, 255))
    return out


def _apply_circle_mask(icon: Image.Image) -> Image.Image:
    """Wrap skill icon in official 44x44 glossy crystal orb with white bevel & shadow."""
    w, h = SPEC_SIZES["skill"]
    art_size = 36
    # Slightly inset art (36x36 centered) so 44x44 matches official Naruto orb spacing
    sq = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    resized = icon.resize((art_size, art_size), Image.Resampling.LANCZOS).convert("RGBA")
    pad = (w - art_size) // 2
    sq.paste(resized, (pad, pad), resized)

    arr = np.asarray(sq).astype(np.float32)
    yy, xx = np.mgrid[0:h, 0:w]
    cx, cy = (w - 1) * 0.5, (h - 1) * 0.5
    dist = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)

    # 1. Deeper inner radial vignette matching official Naruto Senki crystal orbs
    vig = np.clip(1.0 - np.maximum(dist - 10.5, 0.0) / 8.0 * 0.70, 0.25, 1.0)
    arr[:, :, :3] *= vig[:, :, None]

    # 2. Top-left glossy glass highlight
    hl_dist = np.sqrt((xx - (cx - 5.5)) ** 2 + (yy - (cy - 6.0)) ** 2)
    gloss = np.clip(1.0 - hl_dist / 9.2, 0.0, 1.0) ** 2.1 * 0.45
    arr[:, :, :3] = np.clip(arr[:, :, :3] * (1.0 - gloss[:, :, None]) + 255.0 * gloss[:, :, None], 0, 255)

    out = np.zeros((h, w, 4), dtype=np.uint8)
    inside = dist <= 17.2
    out[inside, :3] = np.clip(arr[inside, :3], 0, 255).astype(np.uint8)
    out[inside, 3] = 255

    # 3. Dark inner rim (r=16.8..18.2)
    dark_rim = (dist > 16.8) & (dist <= 18.2)
    out[dark_rim] = [28, 30, 22, 252]

    # 4. Soft translucent white/cream outer bevel glow (matching official alpha ~55-95)
    white_rim = (dist > 18.2) & (dist <= 20.1)
    rim_t = np.clip(1.0 - np.abs(dist[white_rim] - 19.0) / 1.1, 0.0, 1.0)
    out[white_rim, 0] = 232
    out[white_rim, 1] = 232
    out[white_rim, 2] = 208
    out[white_rim, 3] = np.clip(45 + 55 * rim_t, 0, 255).astype(np.uint8)

    # 5. Soft outer shadow halo (r=20.1..21.6)
    halo = (dist > 20.1) & (dist <= 21.6)
    halo_t = np.clip(1.0 - (dist[halo] - 20.1) / 1.5, 0.0, 1.0)
    out[halo, 0] = 36
    out[halo, 1] = 38
    out[halo, 2] = 28
    out[halo, 3] = np.clip(60 * halo_t, 0, 255).astype(np.uint8)

    return Image.fromarray(out, mode="RGBA")


def slice_skill_icons(skill_paths: Sequence[Path]) -> list[Image.Image]:
    """Produce 5 circular 44x44 skill icons from either 5 files or 1 horizontal strip."""
    if len(skill_paths) == 5:
        icons = []
        for sp in skill_paths:
            cleaned = trim_alpha(strip_solid_background(load_rgba(sp)))
            side = max(cleaned.width, cleaned.height)
            sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
            sq.paste(cleaned, ((side - cleaned.width) // 2, (side - cleaned.height) // 2), cleaned)
            icons.append(_apply_circle_mask(sq))
        return icons

    if len(skill_paths) != 1:
        raise ValueError("--skills expects either 1 strip image or 5 separate icon paths.")

    strip = load_rgba(skill_paths[0])
    arr = np.asarray(strip)
    # Use alpha if meaningful, otherwise detect non-white ink columns
    if has_meaningful_alpha(strip):
        fg = arr[:, :, 3] > 20
    else:
        rgb = arr[:, :, :3].astype(np.int16)
        fg = (rgb.min(axis=2) < 238) | ((rgb.max(axis=2) - rgb.min(axis=2)) > 20)

    col_has = fg.sum(axis=0) > max(3, int(strip.height * 0.02))
    spans: list[Tuple[int, int]] = []
    in_span = False
    start = 0
    for x, active in enumerate(col_has):
        if active and not in_span:
            start = x
            in_span = True
        elif not active and in_span:
            if x - start >= max(16, int(strip.width * 0.05)):
                spans.append((start, x))
            in_span = False
    if in_span and len(col_has) - start >= max(16, int(strip.width * 0.05)):
        spans.append((start, len(col_has)))

    # Merge accidental tiny interior gaps if > 5 spans
    while len(spans) > 5:
        gaps = [spans[i + 1][0] - spans[i][1] for i in range(len(spans) - 1)]
        idx = int(np.argmin(gaps))
        spans[idx : idx + 2] = [(spans[idx][0], spans[idx + 1][1])]

    if len(spans) != 5:
        # Equal horizontal partition fallback when strip icons touch or fail span detection
        cell_w = strip.width / 5.0
        spans = [(int(round(i * cell_w)), int(round((i + 1) * cell_w))) for i in range(5)]

    icons = []
    for x0, x1 in spans:
        col_fg = fg[:, x0:x1]
        ys = np.where(col_fg.any(axis=1))[0]
        y0 = int(ys.min()) if len(ys) else 0
        y1 = int(ys.max()) + 1 if len(ys) else strip.height
        raw = strip.crop((x0, y0, x1, y1))
        cleaned = trim_alpha(strip_solid_background(raw))
        side = max(cleaned.width, cleaned.height)
        sq = Image.new("RGBA", (side, side), (0, 0, 0, 0))
        sq.paste(cleaned, ((side - cleaned.width) // 2, (side - cleaned.height) // 2), cleaned)
        icons.append(_apply_circle_mask(sq))
    return icons


def build_preview_sheet(
    hero_name: str,
    assets: dict[str, Image.Image],
    skills: Sequence[Image.Image],
    face_box: Tuple[int, int, int, int],
    tight_main: Image.Image,
) -> Image.Image:
    """Create a dark-slate visual verification contact sheet with zoom boxes."""
    w, h = 920, 460
    sheet = Image.new("RGBA", (w, h), (30, 34, 42, 255))
    draw = ImageDraw.Draw(sheet)
    font = _load_bold_font(13)

    # Left: Main cutout with detected face rectangle drawn in cyan
    preview_main = tight_main.copy()
    mdraw = ImageDraw.Draw(preview_main)
    mdraw.rectangle(face_box, outline=(0, 235, 255, 255), width=max(2, tight_main.width // 140))
    main_fit = fit_box_on_canvas(preview_main, (180, 230), align_bottom=False)
    sheet.paste(main_fit, (18, 36), main_fit)
    draw.text((18, 12), f"{hero_name} Face Box", font=font, fill=(0, 235, 255, 255))

    # Top row: scaled 2x badges + half + cutin + record
    cards = [
        ("select 35x65 (2x)", assets["select"].resize((70, 130), Image.Resampling.NEAREST)),
        ("avatar 100x88", assets["avatar"]),
        ("rp 34x34 (2x)", assets["rp"].resize((68, 68), Image.Resampling.NEAREST)),
        ("small 32x26 (2x)", assets["small"].resize((64, 52), Image.Resampling.NEAREST)),
    ]
    cx = 216
    for label, im in cards:
        draw.rectangle([cx - 2, 34, cx + im.width + 2, 34 + im.height + 2], outline=(70, 78, 92, 255))
        sheet.paste(im, (cx, 36), im)
        draw.text((cx, 12), label, font=font, fill=(220, 225, 235, 255))
        cx += im.width + 24

    # Bottom row: half, cutin, full
    large_cards = [
        ("half 160x196", assets["half"]),
        ("CutIn 200x200", assets["cutin"]),
        ("full 232x205", assets["record"]),
    ]
    lx = 216
    for label, im in large_cards:
        draw.rectangle([lx - 2, 222, lx + im.width + 2, 222 + im.height + 2], outline=(70, 78, 92, 255))
        sheet.paste(im, (lx, 224), im)
        draw.text((lx, 200), label, font=font, fill=(220, 225, 235, 255))
        lx += im.width + 18

    # Lower-left: skills row
    if skills:
        draw.text((18, 286), "skill1..5 (44x44)", font=font, fill=(220, 225, 235, 255))
        sx = 18
        for idx, sk in enumerate(skills, start=1):
            col = (idx - 1) % 3
            row = (idx - 1) // 3
            px, py = sx + col * 52, 310 + row * 52
            sheet.paste(sk, (px, py), sk)

    return sheet


def parse_face_override(raw: Optional[str]) -> Optional[Tuple[float, float, float, float]]:
    """Parse --face x,y,w,h string into 4 floats."""
    if not raw:
        return None
    parts = [float(p.strip()) for p in raw.split(",")]
    if len(parts) != 4:
        raise ValueError("--face must have exactly 4 comma-separated numbers: x,y,w,h")
    return (parts[0], parts[1], parts[2], parts[3])


def generate_hero_ui(
    *,
    hero: str,
    main_path: Path,
    cutin_path: Optional[Path],
    record_path: Optional[Path],
    headshot_path: Optional[Path] = None,
    skill_paths: Sequence[Path],
    out_dir: Path,
    face_override: Optional[Tuple[float, float, float, float]],
    emit_font: bool = False,
    emit_legacy: bool = False,
    record_face_override: Optional[Tuple[float, float, float, float]] = None,
    preview_path: Optional[Path],
    select_mask_ref: Optional[Path],
) -> list[Path]:
    """Generate standardized Blacksoul UI asset tree under out_dir."""
    main_clean = clean_foreground(load_rgba(main_path), "--main")
    face_source = clean_foreground(load_rgba(headshot_path), "--headshot") if headshot_path else main_clean
    face_box = detect_face_box(face_source, override=face_override)

    cutin_clean = clean_foreground(load_rgba(cutin_path), "--cutin") if cutin_path else main_clean
    record_clean = clean_foreground(load_rgba(record_path), "--record") if record_path else main_clean
    record_face = detect_face_box(record_clean, override=record_face_override)

    assets = {
        "select": build_select_card(face_source, face_box, select_mask_ref),
        "half": build_half(main_clean),
        "avatar": build_avatar(face_source, face_box),
        "cutin": fit_box_on_canvas(cutin_clean, SPEC_SIZES["cutin"], align_bottom=True),
        "record": build_record_preview(record_clean, record_face),
        "rp": build_rp(face_source, face_box),
        "rpf": build_rpf(hero),
        "small": build_small_result(face_source, face_box),
    }

    skills = slice_skill_icons(skill_paths) if skill_paths else []

    targets: dict[Path, Image.Image] = {}
    if emit_legacy:
        targets = {
            out_dir / "Select" / f"{hero}_select.png": assets["select"],
            out_dir / "Select" / f"{hero}_half.png": assets["half"],
            out_dir / "UI" / f"{hero}_avatar.png": assets["avatar"],
            out_dir / "Ougis" / f"{hero}_CutIn.png": assets["cutin"],
            out_dir / "Record" / f"{hero}_full.png": assets["record"],
            out_dir / "Report" / f"{hero}_rp.png": assets["rp"],
            out_dir / "Report" / f"{hero}_rpf.png": assets["rpf"],
            out_dir / "Result" / f"{hero}_small.png": assets["small"],
        }
        if emit_font:
            targets[out_dir / "Select" / f"{hero}_font.png"] = build_select_font(hero)

    for idx, skill_im in enumerate(skills, start=1):
        targets[out_dir / "UI" / f"{hero}_skill{idx}.png"] = skill_im

    written: list[Path] = []
    for path, im in targets.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        im.save(path, format="PNG")
        written.append(path)

    if preview_path:
        preview_path.parent.mkdir(parents=True, exist_ok=True)
        build_preview_sheet(hero, assets, skills, face_box, face_source).save(preview_path, format="PNG")

    return written


def build_parser() -> argparse.ArgumentParser:
    """Construct CLI argument parser."""
    p = argparse.ArgumentParser(description="Generate standardized Blacksoul hero UI assets.")
    p.add_argument("--hero", required=True, help="Exact character name prefix (e.g. Onoki, Naruto)")
    p.add_argument("--main", required=True, type=Path, help="Main portrait image (PNG/JPG)")
    p.add_argument("--cutin", type=Path, default=None, help="CutIn burst portrait (defaults to --main)")
    p.add_argument("--record", type=Path, default=None, help="Record action pose (defaults to --main)")
    p.add_argument(
        "--headshot",
        type=Path,
        default=None,
        help="Dedicated front-facing headshot for avatar and select card (optional)",
    )
    p.add_argument(
        "--skills",
        nargs="+",
        type=Path,
        default=[],
        help="Either 1 horizontal strip of 5 skill icons OR 5 individual icon paths",
    )
    p.add_argument(
        "--face",
        default=None,
        help="Optional face box override x,y,w,h (normalized 0..1 floats or pixels in trimmed --main)",
    )
    p.add_argument(
        "--out",
        type=Path,
        default=REPO_RESOURCES_DEFAULT,
        help=f"Target Resources directory (default: {REPO_RESOURCES_DEFAULT})",
    )
    p.add_argument(
        "--record-face",
        default=None,
        help="Face box override x,y,w,h for the --record image (same format as --face)",
    )
    p.add_argument("--no-font", action="store_true", help="Skip generating Select/<Hero>_font.png")
    p.add_argument("--legacy", action="store_true", help="Also write deprecated legacy UI files (Select/, Record/, Report/, Result/, Ougis/, *_avatar.png)")
    p.add_argument("--face-width-from-box", action="store_true",
                   help="Size the face from --face/detected box, not the skin width (half-skin faces)")
    p.add_argument(
        "--preview",
        type=Path,
        default=None,
        help="Optional output path for visual verification sheet PNG",
    )
    return p


def main(argv: Optional[Iterable[str]] = None) -> int:
    """CLI entrypoint."""
    args = build_parser().parse_args(list(argv) if argv is not None else None)
    global FACE_WIDTH_FROM_BOX
    FACE_WIDTH_FROM_BOX = args.face_width_from_box
    mask_ref = REPO_RESOURCES_DEFAULT / SELECT_MASK_REF_REL
    if not mask_ref.is_file():
        mask_ref = None

    written = generate_hero_ui(
        hero=args.hero,
        main_path=args.main,
        cutin_path=args.cutin,
        record_path=args.record,
        headshot_path=args.headshot,
        skill_paths=args.skills,
        out_dir=args.out,
        face_override=parse_face_override(args.face),
        record_face_override=parse_face_override(args.record_face),
        emit_font=args.legacy and not args.no_font,
        emit_legacy=args.legacy,
        preview_path=args.preview,
        select_mask_ref=mask_ref,
    )
    print(f"[HERO_UI] Generated {len(written)} standardized assets for '{args.hero}' -> {args.out}")
    if args.preview:
        print(f"[HERO_UI] Preview sheet saved to {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
