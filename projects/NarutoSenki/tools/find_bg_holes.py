#!/usr/bin/env python3
"""Detect interior near-white background holes missed by border flood-fill.

Usage:
    python3 tools/find_bg_holes.py
    python3 tools/find_bg_holes.py --sheet docs/plans/evidence/2026-11-28/m5_holes_before.png
    python3 tools/find_bg_holes.py --min-area 12 --threshold 235
"""

from __future__ import annotations

import argparse
from collections import deque
from dataclasses import dataclass
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RES = PROJECT_ROOT / "Resources"
WORKSPACE = PROJECT_ROOT.parent.parent.parent
DEFAULT_EVIDENCE_DIR = WORKSPACE / "docs" / "plans" / "evidence" / "2026-11-28" / "m5"


@dataclass
class HoleCandidate:
    path: Path
    rel: str
    comp_id: int
    area: int
    bbox: tuple[int, int, int, int]  # x0, y0, x1, y1 (exclusive)
    mean_rgb: tuple[float, float, float]
    dark_border_frac: float
    mean_border_luma: float


def iter_target_files(include_branding: bool = False) -> list[tuple[str, Path]]:
    targets: list[tuple[str, Path]] = []
    seen: set[Path] = set()

    def add_glob(prefix: str, root: Path, pattern: str):
        if not root.exists():
            return
        for p in sorted(root.rglob(pattern) if "**" in pattern else root.glob(pattern)):
            if p.is_file() and p not in seen:
                seen.add(p)
                targets.append((prefix, p))

    add_glob("nswos_hero", RES / "UI" / "NSWOS" / "hero", "**/*.png")
    add_glob("select_half", RES / "Select", "*_half.png")
    add_glob("record_full", RES / "Record", "*_full.png")
    add_glob("ougis_nswos", RES / "OugisNSWOS", "*.png")
    add_glob("ougis_cutin", RES / "Ougis", "*_CutIn.png")
    add_glob("ui_avatar", RES / "UI", "*_avatar.png")
    if include_branding:
        add_glob("branding", WORKSPACE / "raw_assets" / "branding" / "heroes", "*.png")
    return targets


def find_holes_in_image(
    path: Path,
    threshold: int = 235,
    alpha_min: int = 24,
    exterior_alpha_max: int = 16,
    min_area: int = 12,
    dark_luma: int = 155,
    min_dark_frac: float = 0.25,
) -> tuple[list[HoleCandidate], np.ndarray, np.ndarray]:
    """Return candidate holes plus RGBA array and binary component label map."""
    im = Image.open(path).convert("RGBA")
    arr = np.asarray(im)
    h, w, _ = arr.shape
    if h == 0 or w == 0:
        return [], arr, np.zeros((h, w), dtype=np.int32)

    r = arr[:, :, 0].astype(np.int32)
    g = arr[:, :, 1].astype(np.int32)
    b = arr[:, :, 2].astype(np.int32)
    a = arr[:, :, 3].astype(np.int32)

    # Near-white opaque pixels
    near_white = (r >= threshold) & (g >= threshold) & (b >= threshold) & (a >= alpha_min)
    # Exterior / passable: transparent edge pixels OR near-white pixels reachable from canvas edge / transparency
    passable_exterior = (a <= exterior_alpha_max)

    # First, mark all transparent pixels connected to canvas border, or actually ANY pixel adjacent to a <= exterior_alpha_max
    # Wait: if a transparent hole ALREADY exists, transparent pixels inside a closed loop would mark adjacent pixels as outside!
    # Therefore ONLY canvas-edge-connected transparent pixels count as true exterior!
    exterior_bg = np.zeros((h, w), dtype=bool)
    q: deque[tuple[int, int]] = deque()
    for x in range(w):
        if passable_exterior[0, x] or near_white[0, x]:
            exterior_bg[0, x] = True
            q.append((0, x))
        if h > 1 and (passable_exterior[h - 1, x] or near_white[h - 1, x]):
            if not exterior_bg[h - 1, x]:
                exterior_bg[h - 1, x] = True
                q.append((h - 1, x))
    for y in range(1, h - 1):
        if passable_exterior[y, 0] or near_white[y, 0]:
            exterior_bg[y, 0] = True
            q.append((y, 0))
        if w > 1 and (passable_exterior[y, w - 1] or near_white[y, w - 1]):
            if not exterior_bg[y, w - 1]:
                exterior_bg[y, w - 1] = True
                q.append((y, w - 1))

    while q:
        cy, cx = q.popleft()
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not exterior_bg[ny, nx]:
                if passable_exterior[ny, nx] or near_white[ny, nx]:
                    exterior_bg[ny, nx] = True
                    q.append((ny, nx))

    interior_white = near_white & (~exterior_bg)
    if not np.any(interior_white):
        return [], arr, np.zeros((h, w), dtype=np.int32)

    labels = np.zeros((h, w), dtype=np.int32)
    luma = (0.299 * r + 0.587 * g + 0.114 * b)
    candidates: list[HoleCandidate] = []
    comp_id = 0

    ys, xs = np.where(interior_white)
    for sy, sx in zip(ys.tolist(), xs.tolist()):
        if labels[sy, sx] != 0:
            continue
        comp_id += 1
        cq: deque[tuple[int, int]] = deque([(sy, sx)])
        labels[sy, sx] = comp_id
        pixels: list[tuple[int, int]] = []
        border_opaque: set[tuple[int, int]] = set()
        touches_transparent = False
        min_y = max_y = sy
        min_x = max_x = sx

        while cq:
            cy, cx = cq.popleft()
            pixels.append((cy, cx))
            if cy < min_y:
                min_y = cy
            if cy > max_y:
                max_y = cy
            if cx < min_x:
                min_x = cx
            if cx > max_x:
                max_x = cx
            for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
                if not (0 <= ny < h and 0 <= nx < w):
                    continue
                if interior_white[ny, nx]:
                    if labels[ny, nx] == 0:
                        labels[ny, nx] = comp_id
                        cq.append((ny, nx))
                elif a[ny, nx] <= exterior_alpha_max:
                    touches_transparent = True
                else:
                    border_opaque.add((ny, nx))

        area = len(pixels)
        if area < min_area or not border_opaque:
            continue
        if touches_transparent:
            # Already partially cut out or touches an existing transparent cutout
            pass

        b_ys = np.fromiter((p[0] for p in border_opaque), dtype=np.int32)
        b_xs = np.fromiter((p[1] for p in border_opaque), dtype=np.int32)
        b_luma = luma[b_ys, b_xs]
        dark_frac = float(np.mean(b_luma <= dark_luma))
        mean_bl = float(np.mean(b_luma))
        if dark_frac < min_dark_frac:
            continue

        p_ys = np.fromiter((p[0] for p in pixels), dtype=np.int32)
        p_xs = np.fromiter((p[1] for p in pixels), dtype=np.int32)
        mean_rgb = (
            float(np.mean(r[p_ys, p_xs])),
            float(np.mean(g[p_ys, p_xs])),
            float(np.mean(b[p_ys, p_xs])),
        )
        try:
            rel = str(path.relative_to(RES))
        except ValueError:
            rel = str(path.relative_to(WORKSPACE))
        candidates.append(
            HoleCandidate(
                path=path,
                rel=rel,
                comp_id=comp_id,
                area=area,
                bbox=(min_x, min_y, max_x + 1, max_y + 1),
                mean_rgb=mean_rgb,
                dark_border_frac=dark_frac,
                mean_border_luma=mean_bl,
            )
        )

    candidates.sort(key=lambda c: (-c.dark_border_frac, -c.area))
    return candidates, arr, labels


def render_contact_sheet(
    grouped: list[tuple[Path, str, list[HoleCandidate]]],
    out_path: Path,
    cols: int = 3,
):
    """Render candidate holes on a dark backdrop with zoomed crop + highlight."""
    if not grouped:
        return
    tile_w, tile_h = 420, 210
    rows = (len(grouped) + cols - 1) // cols
    sheet = Image.new("RGBA", (cols * tile_w, rows * tile_h), (24, 26, 34, 255))
    draw = ImageDraw.Draw(sheet)

    for idx, (path, rel, holes) in enumerate(grouped):
        col = idx % cols
        row = idx // cols
        ox, oy = col * tile_w, row * tile_h
        draw.rectangle((ox + 2, oy + 2, ox + tile_w - 3, oy + tile_h - 3), outline=(64, 70, 90, 255))

        im = Image.open(path).convert("RGBA")
        # Left half: full image fit into 180x165 on dark checkerboard/charcoal
        full_box = (ox + 8, oy + 28, ox + 196, oy + 198)
        draw.rectangle(full_box, fill=(18, 22, 28, 255), outline=(48, 54, 68, 255))
        scale = min(184 / max(1, im.width), 166 / max(1, im.height))
        fw, fh = max(1, round(im.width * scale)), max(1, round(im.height * scale))
        im_fit = im.resize((fw, fh), Image.Resampling.LANCZOS)
        fx = ox + 10 + (184 - fw) // 2
        fy = oy + 30 + (166 - fh) // 2
        sheet.alpha_composite(im_fit, (fx, fy))
        for h in holes:
            x0, y0, x1, y1 = h.bbox
            rx0 = fx + int(x0 * scale)
            ry0 = fy + int(y0 * scale)
            rx1 = max(rx0 + 2, fx + int(x1 * scale))
            ry1 = max(ry0 + 2, fy + int(y1 * scale))
            draw.rectangle((rx0 - 1, ry0 - 1, rx1 + 1, ry1 + 1), outline=(255, 64, 64, 255), width=2)

        # Right half: zoomed crop around primary holes union bbox
        ux0 = min(h.bbox[0] for h in holes)
        uy0 = min(h.bbox[1] for h in holes)
        ux1 = max(h.bbox[2] for h in holes)
        uy1 = max(h.bbox[3] for h in holes)
        pad = max(24, max(ux1 - ux0, uy1 - uy0) // 2)
        cx0 = max(0, ux0 - pad)
        cy0 = max(0, uy0 - pad)
        cx1 = min(im.width, ux1 + pad)
        cy1 = min(im.height, uy1 + pad)
        crop = im.crop((cx0, cy0, cx1, cy1))

        zoom_box = (ox + 206, oy + 28, ox + 408, oy + 198)
        draw.rectangle(zoom_box, fill=(18, 22, 28, 255), outline=(48, 54, 68, 255))
        zscale = min(198 / max(1, crop.width), 166 / max(1, crop.height))
        zw, zh = max(1, round(crop.width * zscale)), max(1, round(crop.height * zscale))
        crop_fit = crop.resize((zw, zh), Image.Resampling.NEAREST if zscale > 2 else Image.Resampling.LANCZOS)
        zx = ox + 208 + (198 - zw) // 2
        zy = oy + 30 + (166 - zh) // 2
        sheet.alpha_composite(crop_fit, (zx, zy))
        for h in holes:
            hx0 = zx + int((h.bbox[0] - cx0) * zscale)
            hy0 = zy + int((h.bbox[1] - cy0) * zscale)
            hx1 = max(hx0 + 2, zx + int((h.bbox[2] - cx0) * zscale))
            hy1 = max(hy0 + 2, zy + int((h.bbox[3] - cy0) * zscale))
            draw.rectangle((hx0 - 1, hy0 - 1, hx1 + 1, hy1 + 1), outline=(255, 196, 64, 255), width=1)

        total_area = sum(h.area for h in holes)
        max_dark = max(h.dark_border_frac for h in holes)
        title = f"{rel} ({len(holes)} comp, {total_area}px, dark={max_dark:.2f})"
        draw.text((ox + 8, oy + 6), title[:62], fill=(235, 240, 248, 255))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    sheet.save(out_path, optimize=True)


def remove_hole_components(
    path: Path,
    comp_ids: set[int] | None = None,
    threshold: int = 235,
    alpha_min: int = 24,
    exterior_alpha_max: int = 16,
    min_area: int = 12,
    dark_luma: int = 155,
    min_dark_frac: float = 0.25,
    defringe_luma: int = 190,
) -> int:
    """Set confirmed enclosed white hole components to alpha=0 and defringe 1px neighbor ring."""
    cands, arr, labels = find_holes_in_image(
        path,
        threshold=threshold,
        alpha_min=alpha_min,
        exterior_alpha_max=exterior_alpha_max,
        min_area=min_area,
        dark_luma=dark_luma,
        min_dark_frac=min_dark_frac,
    )
    if not cands:
        return 0
    keep_ids = comp_ids if comp_ids is not None else {c.comp_id for c in cands}
    mask = np.isin(labels, list(keep_ids))
    if not np.any(mask):
        return 0

    out = arr.copy()
    # Zero out hole interior
    out[mask] = [0, 0, 0, 0]

    # 1px defringe around removed hole boundary
    h, w, _ = out.shape
    ring = np.zeros((h, w), dtype=bool)
    ring[1:, :] |= mask[:-1, :]
    ring[:-1, :] |= mask[1:, :]
    ring[:, 1:] |= mask[:, :-1]
    ring[:, :-1] |= mask[:, 1:]
    ring &= (~mask) & (out[:, :, 3] > 0)

    ry, rx = np.where(ring)
    for y, x in zip(ry.tolist(), rx.tolist()):
        r0, g0, b0, a0 = int(out[y, x, 0]), int(out[y, x, 1]), int(out[y, x, 2]), int(out[y, x, 3])
        luma = 0.299 * r0 + 0.587 * g0 + 0.114 * b0
        if luma >= defringe_luma:
            # Semi-white fringe pixel blended with white BG: reduce alpha & pull color toward dark/gray neighbor
            out[y, x, 3] = int(a0 * 0.45)
            out[y, x, 0] = int(r0 * 0.65)
            out[y, x, 1] = int(g0 * 0.65)
            out[y, x, 2] = int(b0 * 0.65)
        elif luma >= 150:
            # Mild anti-aliased edge: strip excess white halo
            factor = max(0.55, 1.0 - (luma - 150) / 140.0)
            out[y, x, 0] = int(r0 * factor)
            out[y, x, 1] = int(g0 * factor)
            out[y, x, 2] = int(b0 * factor)

    Image.fromarray(out, "RGBA").save(path, optimize=True)
    return int(np.sum(mask))


def main() -> int:
    ap = argparse.ArgumentParser(description="Find enclosed near-white background holes in hero assets.")
    ap.add_argument("--sheet", type=Path, default=DEFAULT_EVIDENCE_DIR / "holes_candidates.png")
    ap.add_argument("--threshold", type=int, default=235)
    ap.add_argument("--min-area", type=int, default=12)
    ap.add_argument("--min-dark-frac", type=float, default=0.25)
    ap.add_argument("--include-branding", action="store_true")
    ap.add_argument("--only", nargs="*", help="Filter relative paths containing any substring")
    args = ap.parse_args()

    grouped: list[tuple[Path, str, list[HoleCandidate]]] = []
    targets = iter_target_files(include_branding=args.include_branding)
    if args.only:
        targets = [(k, p) for k, p in targets if any(tok in str(p) for tok in args.only)]

    for kind, p in targets:
        cands, _, _ = find_holes_in_image(
            p,
            threshold=args.threshold,
            min_area=args.min_area,
            min_dark_frac=args.min_dark_frac,
        )
        if cands:
            grouped.append((p, cands[0].rel, cands))

    grouped.sort(key=lambda g: (-max(h.dark_border_frac for h in g[2]), -sum(h.area for h in g[2])))
    print(f"Scanned {len(targets)} images -> {len(grouped)} candidate images with interior near-white holes:")
    for _, rel, cands in grouped:
        comp_desc = ", ".join(
            f"#{c.comp_id}:area={c.area},bbox={c.bbox},dark={c.dark_border_frac:.2f},bluma={c.mean_border_luma:.0f}"
            for c in cands[:5]
        )
        print(f"  {rel}: {comp_desc}")

    if grouped and args.sheet:
        render_contact_sheet(grouped, args.sheet)
        print(f"Saved contact sheet: {args.sheet}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
