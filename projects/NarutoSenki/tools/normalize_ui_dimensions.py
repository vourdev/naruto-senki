#!/usr/bin/env python3
"""Normalize imported hero UI PNGs to the Blacksoul dimension standard without distortion.

Rules (see AGENTS.md / docs/HERO_UI_STANDARD.md):
  avatar  100x88  -> aspect-preserving fit, centered (no crop, no stretch)
  CutIn   200x200 -> cover-crop centered (turns a wide raw pose into a bust close-up)
  Record  232x205 -> aspect-preserving fit, aligned right (battle table covers the left)
  *font    *x58   -> uniform scale to height 58, then transparent pad width to >= 140

Only files whose current size differs from the target are touched. Originals are kept as
"<stem>.orig.png" (ignored by `narsen sync` and `narsen check`). Idempotent.
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
RES = ROOT / "Resources"
NINJA = RES / "Unit" / "Ninja"

TARGETS = {
    "avatar": (RES / "UI", "_avatar.png", (100, 88), "fit"),
    "CutIn": (RES / "Ougis", "_CutIn.png", (200, 200), "cover"),
    "record": (RES / "Record", "_full.png", (232, 205), "fit-right"),
    "font": (RES / "Select", "_font.png", None, "font"),
}

FONT_HEIGHT = 58
FONT_MIN_WIDTH = 140


def fit(im: Image.Image, w: int, h: int, align: str = "center") -> Image.Image:
    im = im.convert("RGBA")
    s = min(w / im.width, h / im.height)
    nw, nh = max(1, round(im.width * s)), max(1, round(im.height * s))
    scaled = im.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    x = (w - nw) // 2 if align == "center" else w - nw - 2
    canvas.paste(scaled, (x, (h - nh) // 2), scaled)
    return canvas


def cover(im: Image.Image, w: int, h: int) -> Image.Image:
    im = im.convert("RGBA")
    s = max(w / im.width, h / im.height)
    nw, nh = max(w, round(im.width * s)), max(h, round(im.height * s))
    big = im.resize((nw, nh), Image.LANCZOS)
    return big.crop(((nw - w) // 2, (nh - h) // 2, (nw - w) // 2 + w, (nh - h) // 2 + h))


def font(im: Image.Image) -> Image.Image:
    im = im.convert("RGBA")
    nw = max(1, round(im.width * (FONT_HEIGHT / im.height)))
    scaled = im.resize((nw, FONT_HEIGHT), Image.LANCZOS)
    cw = max(FONT_MIN_WIDTH, nw)
    canvas = Image.new("RGBA", (cw, FONT_HEIGHT), (0, 0, 0, 0))
    canvas.paste(scaled, ((cw - nw) // 2, 0), scaled)
    return canvas


def needs_fix(kind: str, size) -> bool:
    if kind == "font":
        return size[1] != FONT_HEIGHT or size[0] < FONT_MIN_WIDTH
    return size != TARGETS[kind][2]


def main() -> int:
    changed = 0
    for hdir in sorted(p for p in NINJA.iterdir() if p.is_dir()):
        name = hdir.name
        for kind, (folder, suffix, target, how) in TARGETS.items():
            path = folder / f"{name}{suffix}"
            if not path.exists():
                continue
            with Image.open(path) as src:
                img = src.convert("RGBA")
            size = img.size
            if not needs_fix(kind, size):
                continue
            if how == "font":
                out = font(img)
            elif how == "cover":
                out = cover(img, *target)
            else:
                out = fit(img, *target, "right" if how == "fit-right" else "center")
            backup = path.with_name(f"{path.stem}.orig.png")
            if not backup.exists():
                path.rename(backup)
            out.save(path, "PNG")
            changed += 1
            print(f"[NORM] {path.relative_to(RES)}: {size[0]}x{size[1]} -> {out.width}x{out.height}")
    print(f"[NORM] Done: {changed} file(s) normalized.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
