#!/usr/bin/env python3
"""Render clean 44x44 effect-only skill icons (zero character face/body) using the official ring.

Usage:
    python3 tools/render_effect_icons.py --apply
"""

from __future__ import annotations

import argparse
import shutil
import sys
from pathlib import Path

from PIL import Image

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import import_lib as I  # noqa: E402
import make_skill_icons as M  # noqa: E402
import skill_icon_audit as A  # noqa: E402

RES = TOOLS_DIR.parent / "Resources"


def render_from_frame(
    cache: A.AssetCache,
    hero: str,
    frame_name: str,
    crop_norm: tuple[float, float, float, float] = (0.0, 0.0, 1.0, 1.0),
    extra_units: tuple[tuple[str, str], ...] = (),
    pad_frac: float = 0.08,
    bg_rgb: tuple[int, int, int] = (14, 16, 22),
    ring: Image.Image | None = None,
) -> Image.Image:
    im = cache.resolve_frame(hero, frame_name, extra_units)
    if im is None:
        raise FileNotFoundError(f"Frame {frame_name!r} not found for {hero} (+ {extra_units})")
    u0, v0, u1, v1 = crop_norm
    x0 = max(0, int(round(im.width * u0)))
    y0 = max(0, int(round(im.height * v0)))
    x1 = min(im.width, max(x0 + 1, int(round(im.width * u1))))
    y1 = min(im.height, max(y0 + 1, int(round(im.height * v1))))
    sub = im.crop((x0, y0, x1, y1))
    bb = sub.getbbox()
    if bb:
        sub = sub.crop(bb)
    side = max(sub.width, sub.height)
    pad = round(side * pad_frac)
    canvas_sz = max(32, side + 2 * pad)
    sq = Image.new("RGBA", (canvas_sz, canvas_sz), bg_rgb + (255,))
    sq.alpha_composite(sub, ((canvas_sz - sub.width) // 2, (canvas_sz - sub.height) // 2))
    r_img = ring or M.official_ring()
    return M.icon(sq.convert("RGB"), r_img)


def apply_all() -> list[Path]:
    cache = A.AssetCache()
    ring = M.official_ring()
    written: list[Path] = []

    def save_icon(hero: str, slot: int, img: Image.Image):
        dst = RES / "UI" / f"{hero}_skill{slot}.png"
        img.save(dst, optimize=True)
        written.append(dst)
        print(f"[M3] wrote {dst.relative_to(RES.parent)}")

    # Preserve existing files when swapping slots cleanly (e.g. MinatoEdoKcm S1/S5 kunai & comet)
    def save_file(hero: str, slot: int, src_rel: str):
        im = Image.open(RES / src_rel).convert("RGBA")
        save_icon(hero, slot, im)

    # 1. Read MinatoEdoKcm's original kunai (skill1 on HEAD) & comet (skill5 on HEAD) idempotently
    import io, subprocess
    def _git_head_icon(name: str, fallback: str) -> Image.Image:
        try:
            raw = subprocess.check_output(
                ["git", "show", f"HEAD:projects/NarutoSenki/Resources/UI/{name}"],
                cwd=RES.parent.parent.parent,
                stderr=subprocess.DEVNULL,
            )
            return Image.open(io.BytesIO(raw)).convert("RGBA")
        except Exception:
            return Image.open(RES / "UI" / fallback).convert("RGBA")

    kcm_kunai = _git_head_icon("MinatoEdoKcm_skill1.png", "MinatoEdoKcm_skill3.png")
    kcm_comet = _git_head_icon("MinatoEdoKcm_skill5.png", "MinatoEdoKcm_skill4.png")
    save_icon("MinatoEdoKcm", 1, render_from_frame(cache, "MinatoEdoKcm", "MinatoEdoKcm_Skill1_01_11", (0.72, 0.25, 1.0, 0.72), bg_rgb=(10, 20, 38), ring=ring))
    save_icon("MinatoEdoKcm", 2, render_from_frame(cache, "MinatoEdoKcm", "MinatoEdoKcm_Skill2_01_07", (0.0, 0.0, 1.0, 1.0), bg_rgb=(28, 18, 8), ring=ring))
    save_icon("MinatoEdoKcm", 3, kcm_kunai)
    save_icon("MinatoEdoKcm", 4, kcm_comet)
    save_icon("MinatoEdoKcm", 5, render_from_frame(cache, "MinatoEdoKcm", "MinatoEdoKcm_Skill5_02_26", (0.48, 0.12, 1.0, 1.0), bg_rgb=(18, 16, 28), ring=ring))

    # 2. Toneri
    save_icon("Toneri", 1, render_from_frame(cache, "Toneri", "Toneri_Skill01_05", (0.45, 0.0, 1.0, 1.0), bg_rgb=(8, 28, 22), ring=ring))
    save_icon("Toneri", 3, render_from_frame(cache, "Toneri", "Toneri_Skill03_05", (0.45, 0.42, 1.0, 1.0), bg_rgb=(14, 24, 20), ring=ring))
    save_icon("Toneri", 4, render_from_frame(cache, "Toneri", "Toneri_Skill04_12", (0.40, 0.42, 1.0, 0.90), bg_rgb=(6, 24, 34), ring=ring))
    save_icon("Toneri", 5, render_from_frame(cache, "Toneri", "Toneri_Skill05_09", (0.48, 0.15, 0.98, 0.92), bg_rgb=(6, 28, 26), ring=ring))

    # 3. SasukeRinnegan (S3 Amaterasu/Susanoo blaze, S4 Chibaku boulder, S5 Indra lightning arrow)
    save_icon("SasukeRinnegan", 3, render_from_frame(cache, "SasukeRinnegan", "SasukeRinnegan_G03_Skill03_05", (0.48, 0.05, 0.98, 0.85), bg_rgb=(26, 8, 32), ring=ring))
    save_icon("SasukeRinnegan", 4, render_from_frame(cache, "Hagoromo", "CB_07", (0.0, 0.0, 1.0, 1.0), bg_rgb=(18, 14, 12), ring=ring))
    save_icon("SasukeRinnegan", 5, render_from_frame(cache, "SasukeRinnegan", "SasukeRinnegan_G05_Skill05_07", (0.46, 0.14, 1.0, 0.88), bg_rgb=(12, 16, 34), ring=ring))

    # 4. MinatoHokage (override UI.plist S1,S2,S4,S5; copy clean S3 seal)
    ui_sheet = I.read_sheet(RES / "UI.plist")
    if "MinatoHokage_skill3" in ui_sheet and ui_sheet["MinatoHokage_skill3"].img is not None:
        fi = ui_sheet["MinatoHokage_skill3"]
        s3 = Image.new("RGBA", (fi.src_w, fi.src_h), (0, 0, 0, 0))
        s3.alpha_composite(fi.img, (int(round(fi.place_x)), int(round(fi.place_y))))
        save_icon("MinatoHokage", 3, s3)
    save_icon("MinatoHokage", 1, render_from_frame(cache, "MinatoHokage", "HiraishinMark_Move_02", (0.0, 0.0, 1.0, 1.0), (("HiraishinMark", "Mon"),), bg_rgb=(26, 22, 12), ring=ring))
    save_icon("MinatoHokage", 2, render_from_frame(cache, "MinatoHokage", "HiraishinKunai_Move_02", (0.0, 0.0, 1.0, 1.0), (("HiraishinKunai", "Projectile"),), bg_rgb=(20, 22, 14), ring=ring))
    save_icon("MinatoHokage", 4, render_from_frame(cache, "MinatoHokage", "MinatoHokage_Skill04_011", (0.0, 0.0, 1.0, 1.0), bg_rgb=(24, 20, 12), ring=ring))
    save_icon("MinatoHokage", 5, render_from_frame(cache, "MinatoHokage", "FackMinato_Move_007", (0.0, 0.0, 1.0, 1.0), (("FakeMinato", "Mon"),), bg_rgb=(22, 20, 12), ring=ring))

    # 5. Menma (remove all masked character icons)
    save_icon("Menma", 1, render_from_frame(cache, "Menma", "Menma_EFX01_01", (0.0, 0.0, 1.0, 1.0), (("MenmaEFX01", "Projectile"),), bg_rgb=(26, 10, 30), ring=ring))
    efx02_frame = "Menma_EFX02_16" if cache.resolve_frame("Menma", "Menma_EFX02_16", (("MenmaMaS2", "Mon"), ("MenmaEFX02Puppet1", "Projectile"))) else "Menma_EFX02_06"
    save_icon("Menma", 2, render_from_frame(cache, "Menma", efx02_frame, (0.0, 0.0, 1.0, 1.0), (("MenmaMaS2", "Mon"), ("MenmaEFX02Puppet1", "Projectile")), bg_rgb=(22, 10, 28), ring=ring))
    save_icon("Menma", 3, render_from_frame(cache, "Menma", "Menma_Rasenin3_03", (0.0, 0.0, 1.0, 1.0), (("MenmaDust", "Projectile"), ("MenmaN1SAP", "Projectile")), bg_rgb=(24, 10, 30), ring=ring))
    save_icon("Menma", 5, render_from_frame(cache, "Menma", "Menma_BijuDama_08", (0.0, 0.0, 1.0, 1.0), (("MenmaBijuDama", "Projectile"),), bg_rgb=(30, 14, 10), ring=ring))

    # 6. NarutoKuramaLink -> FinalNaruto -> NarutoRikudou chain
    save_icon("NarutoKuramaLink", 2, render_from_frame(cache, "NarutoKuramaLink", "NarutoKuramaLink_Skill02_11", (0.0, 0.0, 1.0, 1.0), bg_rgb=(28, 18, 8), ring=ring))
    save_icon("NarutoKuramaLink", 4, render_from_frame(cache, "NarutoKuramaLink", "NarutoKuramaLink_Skill04_16", (0.34, 0.05, 1.0, 0.95), bg_rgb=(8, 22, 36), ring=ring))
    save_icon("NarutoKuramaLink", 5, render_from_frame(cache, "NarutoKuramaLink", "NarutoKuramaLink_Skill05_33", (0.64, 0.05, 1.0, 0.95), bg_rgb=(30, 14, 8), ring=ring))

    save_icon("FinalNaruto", 1, render_from_frame(cache, "FinalNaruto", "FinalNaruto_Skill01_07", (0.0, 0.14, 0.46, 0.72), bg_rgb=(8, 24, 38), ring=ring))
    save_icon("FinalNaruto", 2, render_from_frame(cache, "FinalNaruto", "FinalNaruto_Skill02_08", (0.0, 0.0, 1.0, 0.62), bg_rgb=(22, 22, 24), ring=ring))
    save_icon("FinalNaruto", 4, render_from_frame(cache, "FinalNaruto", "FinalNaruto_Meledak_Njir_07", (0.0, 0.0, 1.0, 1.0), (("FinalNarutoFinalPillar", "Mon"),), bg_rgb=(32, 16, 8), ring=ring))

    save_icon("NarutoRikudou", 2, render_from_frame(cache, "NarutoRikudou", "NarutoRikudou_Skill02_11", (0.38, 0.42, 1.0, 1.0), bg_rgb=(28, 22, 12), ring=ring))
    save_icon("NarutoRikudou", 5, render_from_frame(cache, "NarutoRikudou", "NarutoRikudou_s5Exp_03", (0.0, 0.0, 1.0, 1.0), bg_rgb=(22, 10, 32), ring=ring))

    # 7. NarutoHokage & NarutoBaryon
    save_icon("NarutoHokage", 1, render_from_frame(cache, "FinalNaruto", "FinalNaruto_Skill01_07", (0.0, 0.14, 0.46, 0.72), bg_rgb=(8, 24, 38), ring=ring))
    save_icon("NarutoHokage", 3, render_from_frame(cache, "NarutoHokage", "NarutoHokage_RS_Move_01", (0.0, 0.0, 1.0, 1.0), (("NarutoHokageFudonSRK", "Projectile"),), bg_rgb=(8, 26, 36), ring=ring))
    save_icon("NarutoHokage", 4, render_from_frame(cache, "NarutoHokage", "NarutoHokage_Transform_01", (0.0, 0.0, 1.0, 1.0), (("NarutoHokageTransform", "Projectile"),), bg_rgb=(32, 16, 8), ring=ring))
    save_icon("NarutoBaryon", 4, render_from_frame(cache, "NarutoBaryon", "NarutoBaryon_BaryonNaruto_Skill10_27", (0.44, 0.05, 1.0, 0.95), bg_rgb=(34, 10, 10), ring=ring))

    # 8. Kaguya, Hagoromo, Ashura
    save_icon("Kaguya", 2, render_from_frame(cache, "Kaguya", "Kaguya_Skill05_19", (0.0, 0.0, 0.46, 1.0), bg_rgb=(18, 10, 26), ring=ring))
    save_icon("Kaguya", 5, render_from_frame(cache, "Kaguya", "Kaguya_Skill05_31", (0.0, 0.0, 1.0, 1.0), bg_rgb=(22, 10, 30), ring=ring))
    save_icon("Hagoromo", 3, render_from_frame(cache, "Hagoromo", "Hagoromo_Skill03_03", (0.0, 0.0, 1.0, 1.0), bg_rgb=(20, 20, 24), ring=ring))
    save_icon("Ashura", 5, render_from_frame(cache, "Ashura", "Ashura_Skill05_18", (0.0, 0.0, 1.0, 1.0), bg_rgb=(32, 18, 8), ring=ring))

    # 9. Ay (replace all 5 face/body icons with Lightning Release effects)
    save_icon("Ay", 1, render_from_frame(cache, "Ay", "Ay_Skill01_05", (0.48, 0.0, 1.0, 0.85), bg_rgb=(8, 20, 38), ring=ring))
    save_icon("Ay", 2, render_from_frame(cache, "Ay", "Ay_Skill02_17", (0.0, 0.0, 1.0, 1.0), bg_rgb=(8, 20, 38), ring=ring))
    save_icon("Ay", 3, render_from_frame(cache, "Ay", "Ay_Skill03_10", (0.46, 0.16, 1.0, 0.65), bg_rgb=(10, 22, 38), ring=ring))
    save_icon("Ay", 4, render_from_frame(cache, "Ay", "Raidon_Bom_04", (0.0, 0.0, 1.0, 1.0), bg_rgb=(8, 20, 34), ring=ring))
    save_icon("Ay", 5, render_from_frame(cache, "Ay", "Raidon_Beam_10", (0.20, 0.10, 1.0, 0.90), bg_rgb=(8, 24, 38), ring=ring))

    # 10. Guy (fix S2 face, S4 Hirudora, S5 8-Gates crimson aura)
    save_icon("Guy", 2, render_from_frame(cache, "Guy", "MG_Skill02_007", (0.0, 0.25, 0.72, 0.98), bg_rgb=(10, 28, 16), ring=ring))
    save_file("Guy", 4, "UI/MG_skill4.png")
    save_icon("Guy", 5, render_from_frame(cache, "Guy", "MG_Skill05_004", (0.0, 0.0, 1.0, 1.0), bg_rgb=(36, 8, 8), ring=ring))

    return written


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--apply", action="store_true")
    args = ap.parse_args()
    if not args.apply:
        print("Pass --apply to write UI/<Hero>_skill{1..5}.png")
        return 0
    apply_all()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
