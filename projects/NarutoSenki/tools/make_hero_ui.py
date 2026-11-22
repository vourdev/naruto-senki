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
from pathlib import Path
import sys
from typing import Iterable, Optional, Sequence, Tuple

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont


REPO_RESOURCES_DEFAULT = Path(__file__).resolve().parent.parent / "Resources"
SELECT_MASK_REF_REL = Path("Select/YugitoEdo_select.png")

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


def strip_solid_background(img: Image.Image) -> Image.Image:
    """Flood-fill remove outer white or checkerboard backgrounds from non-alpha art."""
    rgba = np.asarray(img.convert("RGBA")).copy()
    h, w = rgba.shape[:2]

    if has_meaningful_alpha(img):
        return img.convert("RGBA")

    rgb = rgba[:, :, :3].astype(np.int16)
    cmax = rgb.max(axis=2)
    cmin = rgb.min(axis=2)
    sat = cmax - cmin

    # Match pure/near-white and light neutral checkerboard squares near borders
    is_bg = ((cmin >= 228) & (sat <= 26)) | ((cmin >= 188) & (sat <= 12))

    visited = np.zeros((h, w), dtype=bool)
    q: deque[Tuple[int, int]] = deque()

    for x in range(w):
        for y in (0, h - 1):
            if is_bg[y, x] and not visited[y, x]:
                visited[y, x] = True
                q.append((y, x))
    for y in range(h):
        for x in (0, w - 1):
            if is_bg[y, x] and not visited[y, x]:
                visited[y, x] = True
                q.append((y, x))

    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not visited[ny, nx] and is_bg[ny, nx]:
                visited[ny, nx] = True
                q.append((ny, nx))

    rgba[visited, 3] = 0

    # Soften 1px white fringe immediately bordering cleared background
    bg_float = visited.astype(np.float32)
    padded = np.pad(bg_float, 1, mode="constant", constant_values=0.0)
    neighbor_bg = (
        padded[:-2, 1:-1] + padded[2:, 1:-1] + padded[1:-1, :-2] + padded[1:-1, 2:]
    ) > 0
    fringe = (~visited) & neighbor_bg & (cmin >= 205) & (sat <= 24)
    rgba[fringe, 3] = np.minimum(rgba[fringe, 3], 70)
    return Image.fromarray(rgba, mode="RGBA")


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


def clean_foreground(img: Image.Image) -> Image.Image:
    """Strip background, drop stray specks, and trim tightly to hero bounds."""
    return trim_alpha(remove_small_components(strip_solid_background(img)))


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
    # YCbCr bounds tuned for warm anime skin tones across shaded/lit regions
    cb = 128.0 - 0.168736 * r - 0.331264 * g + 0.5 * b
    cr = 128.0 + 0.5 * r - 0.418688 * g - 0.081312 * b
    return a & (r > g + 8) & (r > b + 16) & (cb >= 74) & (cb <= 132) & (cr >= 134) & (cr <= 182)


def detect_face_box(
    tight: Image.Image, override: Optional[Tuple[float, float, float, float]] = None
) -> Tuple[int, int, int, int]:
    """Detect or resolve the tight face square (x0, y0, x1, y1) inside trimmed portrait.

    Isolates the character's head/face near the top crown (before shoulder flare
    or exposed chest skin) so tilted poses and wide cloaks stay face-centered.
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

    # Walk down to find where actual skull/forehead starts (>= 38% of peak upper width)
    skull_y = crown_y
    for y in range(crown_y, top_probe_h):
        if row_widths[y] >= max(16.0, 0.36 * peak_probe_w):
            skull_y = y
            break

    # 2. Measure head width ONLY inside a shallow upper band above shoulder flare
    head_band_h = min(max(24, int(h * 0.13)), max(24, int(w * 0.36)))
    band_y1 = min(h, skull_y + head_band_h)
    band_ys, band_xs = np.where(alpha[skull_y:band_y1])
    if len(band_xs) > 0:
        band_cx = float(np.median(band_xs))
        # Per-row median width inside shallow skull band avoids shoulder edge outliers
        band_row_w = np.percentile(alpha[skull_y:band_y1].sum(axis=1), 70)
        est_head_w = max(24.0, min(float(band_row_w), float(w * 0.55)))
    else:
        band_cx = w * 0.5
        est_head_w = w * 0.30

    # 3. Constrain face skin search vertically to skull_y + 1.18 * est_head_w so bare chest/arms never leak in
    skin_limit_y = min(int(h * 0.48), int(round(skull_y + max(36.0, est_head_w * 1.18))))
    skin = _skin_mask(arr[:skin_limit_y])
    skin_ys, skin_xs = np.where(skin)

    # Reject pixels outside horizontal vicinity of top skull center
    if len(skin_xs) >= 25:
        near = (np.abs(skin_xs - band_cx) <= est_head_w * 0.65) & (skin_ys >= max(0, skull_y - 4))
        sxs = skin_xs[near] if near.sum() >= 25 else skin_xs
        sys_ = skin_ys[near] if near.sum() >= 25 else skin_ys

        # Keep first contiguous skin-row run (stops at chin/neck gap if shirtless)
        has_skin_row = np.bincount(sys_, minlength=skin_limit_y) >= 3
        first_on = int(np.argmax(has_skin_row)) if has_skin_row.any() else skull_y
        gap = 0
        last_on = first_on
        max_face_span = max(30, int(round(est_head_w * 1.12)))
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
        fsize = max(skin_w * 1.05, skin_h * 1.15, est_head_w * 0.78)
        fsize = min(fsize, est_head_w * 1.15, min(w, h) * 0.50)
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
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

    # Frame crop centered around eyes and nose
    crop_w = fsize * 1.10
    crop_h = crop_w * (ch / cw)
    crop_cx = fcx
    crop_cy = fcy + fsize * 0.35
    raw = crop_padded_rgba(
        tight, (crop_cx - crop_w * 0.5, crop_cy - crop_h * 0.5, crop_cx + crop_w * 0.5, crop_cy + crop_h * 0.5)
    )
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


def build_avatar(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Build 100x88 UI avatar precisely aligned to HudLayer status bar circle at (53.5, 53.5)."""
    cw, ch = SPEC_SIZES["avatar"]
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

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

    # Scale face so head width fills ~54px of the 62px inner circle width
    scale = 54.0 / max(1.0, float(fsize))
    scaled_w = max(1, int(round(tight.width * scale)))
    scaled_h = max(1, int(round(tight.height * scale)))
    scaled = tight.resize((scaled_w, scaled_h), Image.Resampling.LANCZOS)

    # Position nose/mouth at (cx_arc, cy_arc) directly centered inside HUD circle
    paste_x = int(round(cx_arc - fcx * scale))
    paste_y = int(round((cy_arc - 6.0) - fcy * scale))
    if paste_y + int(round(fy0 * scale)) < 2:
        paste_y = 2 - int(round(fy0 * scale))

    hero_layer = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
    hero_layer.paste(scaled, (paste_x, paste_y), scaled)
    hero_arr = np.asarray(hero_layer).copy()

    # Clip lower torso outside medallion below y=52 (hair above y=52 overlaps freely)
    outside_lower = (yy >= 52) & (dist > r_in)
    hero_arr[outside_lower] = [0, 0, 0, 0]

    out = Image.alpha_composite(
        Image.fromarray(badge, mode="RGBA"), Image.fromarray(hero_arr, mode="RGBA")
    )
    out_arr = np.asarray(out).copy()
    lower_ring = ring & (yy >= 50)
    out_arr[lower_ring] = badge[lower_ring]
    return Image.fromarray(out_arr, mode="RGBA")


def build_rp(tight: Image.Image, face_box: Tuple[int, int, int, int]) -> Image.Image:
    """Build 34x34 tight face-only kill-report badge with gold/olive ring."""
    cw, ch = SPEC_SIZES["rp"]
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

    side = fsize * 0.96
    raw = crop_padded_rgba(tight, (fcx - side * 0.5, fcy - side * 0.45, fcx + side * 0.5, fcy + side * 0.55))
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
    """Build 32x26 rectangular eye/face close-up with crisp 1px black border."""
    cw, ch = SPEC_SIZES["small"]
    fx0, fy0, fx1, fy1 = face_box
    fcx = (fx0 + fx1) * 0.5
    fcy = (fy0 + fy1) * 0.5
    fsize = max(fx1 - fx0, fy1 - fy0)

    crop_w = fsize * 0.98
    crop_h = crop_w * (ch / cw)
    raw = crop_padded_rgba(
        tight, (fcx - crop_w * 0.5, fcy - crop_h * 0.48, fcx + crop_w * 0.5, fcy + crop_h * 0.52)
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
    emit_font: bool,
    preview_path: Optional[Path],
    select_mask_ref: Optional[Path],
) -> list[Path]:
    """Generate standardized Blacksoul UI asset tree under out_dir."""
    main_clean = clean_foreground(load_rgba(main_path))
    face_source = clean_foreground(load_rgba(headshot_path)) if headshot_path else main_clean
    face_box = detect_face_box(face_source, override=face_override)

    cutin_clean = clean_foreground(load_rgba(cutin_path)) if cutin_path else main_clean
    record_clean = clean_foreground(load_rgba(record_path)) if record_path else main_clean

    assets = {
        "select": build_select_card(face_source, face_box, select_mask_ref),
        "half": fit_box_on_canvas(main_clean, SPEC_SIZES["half"], align_bottom=True),
        "avatar": build_avatar(face_source, face_box),
        "cutin": fit_box_on_canvas(cutin_clean, SPEC_SIZES["cutin"], align_bottom=True),
        "record": fit_box_on_canvas(record_clean, SPEC_SIZES["record"], align_bottom=True),
        "rp": build_rp(face_source, face_box),
        "rpf": build_rpf(hero),
        "small": build_small_result(face_source, face_box),
    }

    skills = slice_skill_icons(skill_paths) if skill_paths else []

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
        build_preview_sheet(hero, assets, skills, face_box, main_clean).save(preview_path, format="PNG")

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
    p.add_argument("--no-font", action="store_true", help="Skip generating Select/<Hero>_font.png")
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
        emit_font=not args.no_font,
        preview_path=args.preview,
        select_mask_ref=mask_ref,
    )
    print(f"[HERO_UI] Generated {len(written)} standardized assets for '{args.hero}' -> {args.out}")
    if args.preview:
        print(f"[HERO_UI] Preview sheet saved to {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
