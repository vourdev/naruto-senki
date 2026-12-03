#!/usr/bin/env python3
"""Generate 2D cel-shaded NSWOS mode cards for Training and Boss matching 1.png..6.png."""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter, ImageFont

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
OUT_W, OUT_H = 656, 992  # 2x HD output matching build_user_cards USER_CARD_HD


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
    """Render bold condensed Impact label with dark outline to match NSWOS 1..6.png."""
    font_candidates = [
        Path("/System/Library/Fonts/Supplemental/Impact.ttf"),
        Path("/System/Library/Fonts/Supplemental/Arial Narrow Bold.ttf"),
        PROJECT_ROOT / "Resources" / "Fonts" / "SilkRoad.ttf",
    ]
    font_path = next((p for p in font_candidates if p.exists()), None)
    if font_path is None:
        sheet, glyphs, kernings = load_nswos_font()
        canvas = Image.new("RGBA", (1200, 160), (0, 0, 0, 0))
        pen_x, base_y, prev = 40, 30, None
        for ch in text:
            g = glyphs[ord(ch)]
            if prev is not None:
                pen_x += kernings.get((prev, ord(ch)), 0)
            if g.w > 0 and g.h > 0:
                canvas.alpha_composite(sheet.crop((g.x, g.y, g.x + g.w, g.y + g.h)), (pen_x + g.xoffset, base_y + g.yoffset))
            pen_x += g.xadvance
            prev = ord(ch)
        bbox = canvas.getbbox()
        trimmed = canvas.crop(bbox)
        w = max(1, round(trimmed.width * (target_h / trimmed.height)))
        return trimmed.resize((w, target_h), Image.Resampling.LANCZOS)

    ss = 4
    font = ImageFont.truetype(str(font_path), 44 * ss)
    canvas = Image.new("RGBA", (1400, 360), (0, 0, 0, 0))
    d = ImageDraw.Draw(canvas)
    stroke_w = 4 * ss
    # Slight drop shadow behind stroked Impact lettering matching 1..6.png
    shadow = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).text((80, 70 + 2 * ss), text, font=font, fill=(0, 0, 0, 180), stroke_width=stroke_w, stroke_fill=(0, 0, 0, 220))
    shadow = shadow.filter(ImageFilter.GaussianBlur(1.5 * ss))
    canvas.alpha_composite(shadow)
    d.text((80, 70), text, font=font, fill=(255, 255, 255, 255), stroke_width=stroke_w, stroke_fill=(8, 8, 8, 255))
    bbox = canvas.getbbox()
    assert bbox is not None
    trimmed = canvas.crop(bbox)
    scale = (target_h * 2) / trimmed.height
    # Subtle horizontal condense (0.94x) matches NSWOS's Impact proportions on 1..6.png
    w = max(1, round(trimmed.width * scale * 0.92))
    out_lbl = trimmed.resize((w, target_h * 2), Image.Resampling.LANCZOS)
    # Apply subtle vertical white-to-silver inner highlight gradient matching Kartu Bos & 6.png
    arr = np.array(out_lbl, dtype=np.float32)
    h_l = arr.shape[0]
    grad = np.linspace(1.0, 0.84, h_l, dtype=np.float32)[:, None, None]
    bright_mask = (arr[:, :, :3].min(axis=2, keepdims=True) > 160).astype(np.float32)
    arr[:, :, :3] = arr[:, :, :3] * (1.0 - bright_mask + bright_mask * grad)
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")


def _interior_mask(w: int = OUT_W, h: int = OUT_H) -> Image.Image:
    """Return antialiased alpha mask covering the octagonal interior of NSWOS mode cards."""
    ss = 2
    sx = w / float(CARD_W)
    sy = h / float(CARD_H)
    m = Image.new("L", (w * ss, h * ss), 0)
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
    d.polygon([(x * sx * ss, y * sy * ss) for x, y in poly], fill=255)
    return m.resize((w, h), Image.Resampling.LANCZOS)


def _clean_plate_and_flare(accent_rgb: tuple[int, int, int], w: int = OUT_W, h: int = OUT_H) -> Image.Image:
    """Create the NSWOS bottom dark nameplate and glowing horizon flare at HD resolution."""
    overlay = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    arr = np.zeros((h, w, 4), dtype=np.float32)
    sy = h / float(CARD_H)
    y0, yf, y1 = int(round(368 * sy)), int(round(409 * sy)), min(h, int(round(486 * sy)))

    # Smooth fade from art into opaque dark nameplate aligned with 1..6.png & Kartu Bos
    for y in range(y0, y1):
        if y < yf:
            t = (y - y0) / max(1, (yf - y0))
            arr[y, :, :3] = (14, 11, 11)
            arr[y, :, 3] = 248 * (t ** 1.65)
        else:
            t = (y - yf) / max(1, (y1 - 1 - yf))
            arr[y, :, 0] = 14 + 14 * t
            arr[y, :, 1] = 12 + 12 * t
            arr[y, :, 2] = 12 + 12 * t
            arr[y, :, 3] = 255
    plate = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8), "RGBA")
    overlay.alpha_composite(plate)

    # Signature horizontal light beam matching NSWOS 1..6.png & Kartu Bos
    farr = np.zeros((h, w, 4), dtype=np.float32)
    xs = np.arange(w, dtype=np.float32)[None, :]
    ys = np.arange(h, dtype=np.float32)[:, None]
    x_falloff = np.exp(-((xs - (w * 0.5)) / (115.0 * (w / float(CARD_W)))) ** 2)
    y_outer = np.exp(-((ys - float(yf)) / (10.5 * sy)) ** 2)
    y_core = np.exp(-((ys - float(yf)) / (2.2 * sy)) ** 2)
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
    ly = 426 + (37 - lbl.height) // 2
    clipped.alpha_composite(lbl, (lx, ly))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    clipped.save(out_path)


def _compose_scene_card(
    label: str,
    scene_path: Path,
    flare_rgb: tuple[int, int, int],
    out_path: Path,
) -> None:
    """Composite a full-bleed HD scene illustration cleanly into the NSWOS metallic card bevel & nameplate."""
    frame_base = Image.open(GM_DIR / "8.png").convert("RGBA").resize((OUT_W, OUT_H), Image.Resampling.LANCZOS)
    scene = Image.open(scene_path).convert("RGBA")
    # Center-crop scene to match OUT_W / OUT_H aspect and resize crisply
    target_ar = OUT_W / float(OUT_H)
    src_ar = scene.width / float(scene.height)
    if src_ar > target_ar:
        crop_w = round(scene.height * target_ar)
        x0 = (scene.width - crop_w) // 2
        scene = scene.crop((x0, 0, x0 + crop_w, scene.height))
    elif src_ar < target_ar:
        crop_h = round(scene.width / target_ar)
        y0 = max(0, round((scene.height - crop_h) * 0.30))
        scene = scene.crop((0, y0, scene.width, min(scene.height, y0 + crop_h)))
    interior = scene.resize((OUT_W, OUT_H), Image.Resampling.LANCZOS)
    interior.alpha_composite(_clean_plate_and_flare(flare_rgb, OUT_W, OUT_H))

    mask = _interior_mask(OUT_W, OUT_H)
    clipped = Image.composite(interior, frame_base, mask)

    lbl = render_nswos_label(label, target_h=39)
    if lbl.width > 480:
        scale = 480 / lbl.width
        lbl = lbl.resize((480, max(1, round(lbl.height * scale))), Image.Resampling.LANCZOS)
    lx = (OUT_W - lbl.width) // 2
    ly = 852 + (74 - lbl.height) // 2
    clipped.alpha_composite(lbl, (lx, ly))

    out_path.parent.mkdir(parents=True, exist_ok=True)
    clipped.save(out_path)


def generate_all(force: bool = False) -> None:
    # TRAINING: preserve existing custom artwork unless force=True
    training_out = BRANDING / "mode_training_src.png"
    if force or not training_out.exists():
        training_scene = BRANDING / "chatgpt_narsen_gen" / "training_scene_clean.png"
        if training_scene.exists():
            _compose_scene_card(
                "TRAINING",
                training_scene,
                flare_rgb=(228, 32, 32),
                out_path=training_out,
            )
        else:
            frame_base = Image.open(GM_DIR / "8.png").convert("RGBA").resize((OUT_W, OUT_H), Image.Resampling.LANCZOS)
            interior = Image.new("RGBA", (OUT_W, OUT_H), (0, 0, 0, 0))
            bg = _apply_atmospheric_bg(frame_base, (95, 10, 14), 0.36)
            interior.paste(bg, (0, 0))
            glow = Image.new("RGBA", (OUT_W, OUT_H), (0, 0, 0, 0))
            ImageDraw.Draw(glow).ellipse((68, 96, 588, 696), fill=(225, 28, 28, 90))
            interior.alpha_composite(glow.filter(ImageFilter.GaussianBlur(64)))
            for fname, h, cx, top_y, bright, mirror, tint in [
                ("Lee.png", 600, 168, 76, 0.72, False, (80, 18, 22, 0.16)),
                ("Kakashi.png", 620, 480, 48, 0.72, True, (80, 18, 22, 0.16)),
                ("Guy.png", 700, 332, 132, 1.04, False, None),
            ]:
                _place_hero(interior, fname, h, cx, top_y, brightness=bright, mirror=mirror, tint=tint)
            interior.alpha_composite(_clean_plate_and_flare((225, 32, 32), OUT_W, OUT_H))
            clipped = Image.composite(interior, frame_base, _interior_mask(OUT_W, OUT_H))
            lbl = render_nswos_label("TRAINING", target_h=39)
            if lbl.width > 480:
                scale = 480 / lbl.width
                lbl = lbl.resize((480, max(1, round(lbl.height * scale))), Image.Resampling.LANCZOS)
            clipped.alpha_composite(lbl, ((OUT_W - lbl.width) // 2, 852 + (74 - lbl.height) // 2))
            clipped.save(training_out)

    # BOSS: preserve existing custom artwork unless force=True
    boss_out = BRANDING / "mode_boss.png"
    if force or not boss_out.exists():
        kartu_bos = GM_DIR / "Kartu Bos Madara Rikudou Berenergi Merah.png"
        if kartu_bos.exists():
            f8 = Image.open(GM_DIR / "8.png").convert("RGBA").resize((OUT_W, OUT_H), Image.Resampling.LANCZOS)
            kb = Image.open(kartu_bos).convert("RGBA").resize((OUT_W, OUT_H), Image.Resampling.LANCZOS)
            kb.putalpha(f8.getchannel("A"))
            kb.save(boss_out)
        else:
            _compose_card(
                "BOSS",
                [
                    ("Kaguya.png", 318, 86, 16, 0.72, False, (85, 18, 22, 0.18)),
                    ("Rikudo Obito.png", 315, 248, 24, 0.72, False, (85, 18, 22, 0.18)),
                    ("Rikudo Madara.png", 342, 164, 86, 1.0, False, (95, 18, 18, 0.06)),
                ],
                bg_tint=(95, 10, 12, 0.34),
                flare_rgb=(235, 28, 28),
                out_path=boss_out,
            )


if __name__ == "__main__":
    generate_all(force=True)
    print("[make_mode_cards] generated mode_training_src.png and mode_boss.png")
