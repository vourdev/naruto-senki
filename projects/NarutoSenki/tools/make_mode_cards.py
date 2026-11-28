#!/usr/bin/env python3
"""Generate 2D cel-shaded NSWOS mode cards for Training and Boss matching 1.png..6.png."""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
WORKSPACE = PROJECT_ROOT.parent.parent.parent
N1 = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted"
NL = WORKSPACE / "raw_assets" / "nswos_ninja_legends_extracted"
GM_DIR = N1 / "Standalone_PNG" / "UI" / "GameMode"
HALF_DIR = N1 / "Standalone_PNG" / "UI" / "HeroHalf"
BRANDING = WORKSPACE / "raw_assets" / "branding"
FONT_FNT = NL / "_raw_assets" / "Fonts" / "nswos.fnt"
FONT_PNG = NL / "_raw_assets" / "Fonts" / "nswos.png"

CARD_W, CARD_H = 328, 496


@dataclass(frozen=True)
class Glyph:
    x: int
    y: int
    w: int
    h: int
    xoffset: int
    yoffset: int
    xadvance: int


def _parse_kv(tokens: list[str]) -> dict[str, int]:
    out: dict[str, int] = {}
    for tok in tokens:
        if "=" in tok:
            k, v = tok.split("=", 1)
            v = v.strip('"')
            if v.lstrip("-").isdigit():
                out[k] = int(v)
    return out


def load_nswos_font() -> tuple[Image.Image, dict[int, Glyph], dict[tuple[int, int], int]]:
    sheet = Image.open(FONT_PNG).convert("RGBA")
    glyphs: dict[int, Glyph] = {}
    kernings: dict[tuple[int, int], int] = {}
    for line in FONT_FNT.read_text(encoding="utf-8", errors="ignore").splitlines():
        parts = line.split()
        if not parts:
            continue
        if parts[0] == "char":
            kv = _parse_kv(parts[1:])
            glyphs[kv["id"]] = Glyph(
                kv["x"],
                kv["y"],
                kv["width"],
                kv["height"],
                kv["xoffset"],
                kv["yoffset"],
                kv["xadvance"],
            )
        elif parts[0] == "kerning":
            kv = _parse_kv(parts[1:])
            kernings[(kv["first"], kv["second"])] = kv["amount"]
    return sheet, glyphs, kernings


def render_nswos_label(text: str, target_h: int = 36) -> Image.Image:
    """Render uppercase label from NSWOS bitmap font scaled to match 1..6.png (h=36)."""
    sheet, glyphs, kernings = load_nswos_font()
    canvas = Image.new("RGBA", (1200, 160), (0, 0, 0, 0))
    pen_x = 40
    base_y = 30
    prev: int | None = None
    for ch in text:
        cid = ord(ch)
        g = glyphs[cid]
        if prev is not None:
            pen_x += kernings.get((prev, cid), 0)
        if g.w > 0 and g.h > 0:
            crop = sheet.crop((g.x, g.y, g.x + g.w, g.y + g.h))
            canvas.alpha_composite(crop, (pen_x + g.xoffset, base_y + g.yoffset))
        pen_x += g.xadvance
        prev = cid
    bbox = canvas.getbbox()
    assert bbox is not None
    trimmed = canvas.crop(bbox)
    scale = target_h / trimmed.height
    w = max(1, round(trimmed.width * scale))
    return trimmed.resize((w, target_h), Image.Resampling.LANCZOS)


def _interior_mask() -> Image.Image:
    """Return antialiased alpha mask covering the octagonal interior of NSWOS mode cards."""
    ss = 4
    m = Image.new("L", (CARD_W * ss, CARD_H * ss), 0)
    d = ImageDraw.Draw(m)
    poly = [
        (30, 11),
        (297, 11),
        (316, 30),
        (316, 462),
        (294, 484),
        (33, 484),
        (11, 462),
        (11, 30),
    ]
    d.polygon([(x * ss, y * ss) for x, y in poly], fill=255)
    return m.resize((CARD_W, CARD_H), Image.Resampling.LANCZOS)


def _clean_plate_and_flare(accent_rgb: tuple[int, int, int]) -> Image.Image:
    """Create the NSWOS bottom dark nameplate and glowing horizon flare."""
    overlay = Image.new("RGBA", (CARD_W, CARD_H), (0, 0, 0, 0))
    arr = np.zeros((CARD_H, CARD_W, 4), dtype=np.float32)

    # Smooth fade from art into opaque bottom plate so underlying 8.png text never shows through
    for y in range(385, 486):
        if y < 424:
            t = (y - 385) / (424 - 385)
            arr[y, :, :3] = (14, 11, 11)
            arr[y, :, 3] = 250 * (t ** 1.7)
        else:
            t = (y - 424) / (485 - 424)
            arr[y, :, 0] = 18 + 22 * t
            arr[y, :, 1] = 14 + 17 * t
            arr[y, :, 2] = 14 + 17 * t
            arr[y, :, 3] = 255
    plate = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")
    overlay.alpha_composite(plate)

    # Signature horizontal light beam right above nameplate (y=421)
    flare = Image.new("RGBA", (CARD_W, CARD_H), (0, 0, 0, 0))
    farr = np.zeros((CARD_H, CARD_W, 4), dtype=np.float32)
    xs = np.arange(CARD_W, dtype=np.float32)[None, :]
    ys = np.arange(CARD_H, dtype=np.float32)[:, None]
    x_falloff = np.exp(-((xs - 164.0) / 115.0) ** 2)
    y_outer = np.exp(-((ys - 421.0) / 11.0) ** 2)
    y_core = np.exp(-((ys - 421.0) / 2.2) ** 2)
    ar, ag, ab = accent_rgb
    farr[:, :, 0] = np.clip(ar * y_outer + 255 * y_core * 0.72, 0, 255)
    farr[:, :, 1] = np.clip(ag * y_outer + 150 * y_core * 0.65, 0, 255)
    farr[:, :, 2] = np.clip(ab * y_outer + 150 * y_core * 0.65, 0, 255)
    farr[:, :, 3] = np.clip((185 * y_outer + 210 * y_core) * x_falloff, 0, 255)
    flare = Image.fromarray(farr.astype(np.uint8), "RGBA")
    overlay.alpha_composite(flare)
    return overlay


def _place_hero(
    canvas: Image.Image,
    filename: str,
    target_h: int,
    cx: int,
    top_y: int,
    brightness: float = 1.0,
    mirror: bool = False,
    tint: tuple[int, int, int, float] | None = None,
) -> None:
    im = Image.open(HALF_DIR / filename).convert("RGBA")
    bbox = im.getbbox()
    if bbox:
        im = im.crop(bbox)
    if mirror:
        im = im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    scale = target_h / im.height
    w = max(1, round(im.width * scale))
    im = im.resize((w, target_h), Image.Resampling.LANCZOS)
    if brightness != 1.0:
        r, g, b, a = im.split()
        rgb = ImageEnhance.Brightness(Image.merge("RGB", (r, g, b))).enhance(brightness)
        r, g, b = rgb.split()
        im = Image.merge("RGBA", (r, g, b, a))
    if tint is not None:
        tr, tg, tb, strength = tint
        arr = np.array(im, dtype=np.float32)
        arr[:, :, 0] = arr[:, :, 0] * (1.0 - strength) + tr * strength
        arr[:, :, 1] = arr[:, :, 1] * (1.0 - strength) + tg * strength
        arr[:, :, 2] = arr[:, :, 2] * (1.0 - strength) + tb * strength
        im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")
    canvas.alpha_composite(im, (round(cx - w / 2), top_y))


def _apply_atmospheric_bg(base: Image.Image, color: tuple[int, int, int], strength: float) -> Image.Image:
    """Tint interior backdrop without altering transparency."""
    bg = base.crop((0, 0, CARD_W, 430)).copy()
    wash = Image.new("RGBA", bg.size, (*color, int(255 * strength)))
    bg = Image.alpha_composite(bg, wash)
    out = base.copy()
    out.paste(bg, (0, 0))
    return out


def _compose_card(
    label: str,
    specs: list[tuple[str, int, int, int, float, bool, tuple[int, int, int, float] | None]],
    bg_tint: tuple[int, int, int, float],
    flare_rgb: tuple[int, int, int],
    out_path: Path,
) -> None:
    frame_base = Image.open(GM_DIR / "8.png").convert("RGBA")
    interior = Image.new("RGBA", (CARD_W, CARD_H), (0, 0, 0, 0))
    bg = _apply_atmospheric_bg(frame_base, bg_tint[:3], bg_tint[3])
    interior.paste(bg, (0, 0))

    # Subtle radial backlight behind the front focal hero
    glow = Image.new("RGBA", (CARD_W, CARD_H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((34, 48, 294, 348), fill=(*flare_rgb, 65))
    glow = glow.filter(ImageFilter.GaussianBlur(36))
    interior.alpha_composite(glow)

    for fname, h, cx, top_y, bright, mirror, tint in specs:
        _place_hero(interior, fname, h, cx, top_y, brightness=bright, mirror=mirror, tint=tint)

    interior.alpha_composite(_clean_plate_and_flare(flare_rgb))

    # Clip composite cleanly to interior octagon so 8.png bevel frame + shadow stay untouched
    mask = _interior_mask()
    clipped = Image.composite(interior, frame_base, mask)

    lbl = render_nswos_label(label, target_h=37)
    if lbl.width > 240:
        scale = 240 / lbl.width
        lbl = lbl.resize((240, max(1, round(lbl.height * scale))), Image.Resampling.LANCZOS)
    lx = (CARD_W - lbl.width) // 2
    ly = 430 + (37 - lbl.height) // 2
    clipped.alpha_composite(lbl, (lx, ly))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    clipped.save(out_path)


def generate_all() -> None:
    # TRAINING: 2D cel Team Guy + Kakashi coaching pose on classic dark charcoal NSWOS card
    _compose_card(
        "TRAINING",
        [
            ("Lee.png", 300, 84, 38, 0.68, False, (25, 32, 42, 0.14)),
            ("Kakashi.png", 310, 240, 24, 0.68, True, (25, 32, 42, 0.14)),
            ("Guy.png", 350, 166, 66, 1.02, False, None),
        ],
        bg_tint=(18, 24, 30, 0.25),
        flare_rgb=(215, 32, 32),
        out_path=BRANDING / "mode_training_src.png",
    )

    # BOSS: 2D cel Six Paths endgame bosses on ominous crimson NSWOS card
    _compose_card(
        "BOSS",
        [
            ("Kaguya.png", 318, 86, 16, 0.72, False, (85, 18, 22, 0.18)),
            ("Rikudo Obito.png", 315, 248, 24, 0.72, False, (85, 18, 22, 0.18)),
            ("Rikudo Madara.png", 342, 164, 86, 1.0, False, (95, 18, 18, 0.06)),
        ],
        bg_tint=(95, 10, 12, 0.34),
        flare_rgb=(235, 28, 28),
        out_path=BRANDING / "mode_boss.png",
    )


if __name__ == "__main__":
    generate_all()
    print("[make_mode_cards] generated mode_training_src.png and mode_boss.png")
