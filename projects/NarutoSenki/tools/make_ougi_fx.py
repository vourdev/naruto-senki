#!/usr/bin/env python3
"""Render the ougi (skill 4/5) readiness overlays for the round NSWOS skill buttons.

Outputs (1 texel = 1 pixel of the 176x176 skill icon, centred on the icon):
  Resources/UI/ougi_ring.png  200x200  chakra arc drawn over the icon's black ring;
                                       HUD shows it as a radial ProgressTimer while
                                       chakra fills towards the next cast.
  Resources/UI/ougi_aura.png  320x320  circular blue chakra flame ring around the icon,
                                       shown (two counter-rotating copies) when the
                                       ougi can be cast.

Deterministic (fixed seed): re-running rewrites identical files.
"""
from __future__ import annotations

import math
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Resources" / "UI"

ICON_RING_R = 84.0  # HUD hud/skill_ring overlay ring (r 20-22.5 design units = 80-90 icon texels)


def _polar(size: int):
    c = (size - 1) / 2.0
    y, x = np.mgrid[0:size, 0:size].astype(np.float64)
    dx, dy = x - c, c - y
    return np.hypot(dx, dy), np.arctan2(dy, dx)


def _save(rgb: np.ndarray, alpha: np.ndarray, path: Path) -> None:
    a = np.clip(alpha, 0.0, 1.0)
    img = np.dstack([np.clip(rgb, 0, 255), a * 255.0]).astype(np.uint8)
    Image.fromarray(img, "RGBA").save(path, optimize=True)
    print(f"[ougi_fx] wrote {path.relative_to(ROOT)} {img.shape[1]}x{img.shape[0]}")


def make_ring(size: int = 200) -> None:
    r, _ = _polar(size)
    d = np.abs(r - ICON_RING_R)
    core = np.exp(-(d / 3.2) ** 2)          # bright band over the ring
    glow = np.exp(-(d / 7.0) ** 2) * 0.55   # soft halo either side
    alpha = np.maximum(core, glow)
    t = core[..., None]
    deep = np.array([40.0, 140.0, 255.0])
    white = np.array([215.0, 245.0, 255.0])
    rgb = deep * (1 - t) + white * t
    _save(rgb, alpha, OUT / "ougi_ring.png")


def make_aura(size: int = 320, seed: int = 7) -> None:
    rng = np.random.default_rng(seed)
    r, th = _polar(size)
    # flame height around the circle: sum of sines (integer frequencies keep it seamless)
    h = np.full_like(th, 0.0)
    for k, amp in ((3, 5.0), (5, 6.0), (8, 5.0), (11, 4.0), (17, 3.0), (23, 2.2), (31, 1.6)):
        h += amp * np.sin(k * th + rng.uniform(0, 2 * math.pi))
    height = 30.0 + h  # 30 +/- ~20 px of flame outside the ring
    inner = ICON_RING_R - 2.0
    out = np.clip((r - inner) / np.maximum(height, 6.0), 0.0, None)
    # tongues: thin bright streaks that run outwards
    streak = 0.65 + 0.35 * np.sin(40 * th + 0.09 * r + rng.uniform(0, 6.28)) * np.sin(13 * th + rng.uniform(0, 6.28))
    alpha = np.where(r < inner, np.exp(-((inner - r) / 3.5) ** 2), np.exp(-(out ** 1.6) * 2.2)) * streak
    alpha *= np.clip((r - (ICON_RING_R - 6.0)) / 4.0, 0.0, 1.0)  # keep the icon face clear
    heat = np.clip(1.0 - out, 0.0, 1.0)[..., None]  # 1 at the ring, 0 at the tips
    deep = np.array([25.0, 70.0, 230.0])
    mid = np.array([70.0, 170.0, 255.0])
    white = np.array([225.0, 248.0, 255.0])
    rgb = np.where(heat > 0.6, mid + (white - mid) * ((heat - 0.6) / 0.4), deep + (mid - deep) * (heat / 0.6))
    _save(rgb, alpha * 0.95, OUT / "ougi_aura.png")


def main() -> int:
    make_ring()
    make_aura()
    return 0


if __name__ == "__main__":
    sys.exit(main())
