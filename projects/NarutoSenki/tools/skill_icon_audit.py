#!/usr/bin/env python3
"""Audit skill icons (skill1..5) against each hero's actual skill01..05 animations.

Produces a side-by-side contact sheet per hero (or batch sheet):
  [Hero icon 1..5]  |  [skill anim mid-frames + spawned Mon/Projectile mid-frame]

Usage:
    python3 tools/skill_icon_audit.py --priority
    python3 tools/skill_icon_audit.py --heroes Toneri SasukeRinnegan Guy
    python3 tools/skill_icon_audit.py --all
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from PIL import Image, ImageDraw

TOOLS_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS_DIR))
import import_lib  # noqa: E402
import narsen_lint as L  # noqa: E402

RES = L.RESOURCES_DIR
WORKSPACE = RES.parent.parent.parent.parent
DEFAULT_OUT = WORKSPACE / "docs" / "plans" / "evidence" / "2026-11-28" / "M3_audit"

PRIORITY_HEROES = [
    "Toneri",
    "SasukeRinnegan",
    "ShindenSasuke",
    "ObitoZetsu",
    "Deidara",
    "Itachi",
    "NarutoHokage",
    "NarutoBaryon",
    "Isshiki",
    "Menma",
    "NarutoKuramaLink",
    "FinalNaruto",
    "NarutoRikudou",
    "MinatoHokage",
    "MinatoEdoKcm",
    "Kaguya",
    "Hagoromo",
    "Ashura",
]


class AssetCache:
    def __init__(self):
        self.linter = L.Linter(RES)
        self.ui_sheets: dict[str, dict[str, import_lib.FrameImg]] = {}
        self.hero_sheets: dict[str, dict[str, import_lib.FrameImg]] = {}

    def _load_ui(self):
        if self.ui_sheets:
            return
        for rel in L.UI_ATLASES:
            p = RES / rel
            if p.exists():
                try:
                    self.ui_sheets[rel] = import_lib.read_sheet(p)
                except Exception:
                    pass

    def get_skill_icon(self, hero: str, idx: int) -> tuple[Image.Image | None, str]:
        self._load_ui()
        loose = RES / "UI" / f"{hero}_skill{idx}.png"
        if loose.exists():
            return Image.open(loose).convert("RGBA"), f"UI/{hero}_skill{idx}.png"
        # Special double names in Cocos2dxHelper (e.g. MG_skill1_1)
        if hero == "MG" and idx in (1, 2, 3):
            alt = RES / "UI" / f"MG_skill{idx}_1.png"
            if alt.exists():
                return Image.open(alt).convert("RGBA"), f"UI/MG_skill{idx}_1.png"
        key = f"{hero}_skill{idx}"
        for rel, frames in self.ui_sheets.items():
            for fname, fi in frames.items():
                if fname == key or fname.lower() == key.lower():
                    return _frame_to_pil(fi), f"{rel}:{fname}"
        return None, "MISSING"

    def sheets_for(self, unit_name: str, folder: str = "Ninja") -> dict[str, import_lib.FrameImg]:
        if unit_name in self.hero_sheets:
            return self.hero_sheets[unit_name]
        merged: dict[str, import_lib.FrameImg] = {}
        if folder == "Ninja":
            paths = self.linter.loader.sheets_for(unit_name)
        else:
            p = RES / "Unit" / folder / unit_name / f"{unit_name}.plist"
            paths = [str(p.relative_to(RES))] if p.exists() else []
        for rel in paths:
            try:
                sheet = import_lib.read_sheet(RES / rel)
                for k, v in sheet.items():
                    merged.setdefault(k, v)
            except Exception:
                pass
        self.hero_sheets[unit_name] = merged
        return merged

    def resolve_frame(self, hero: str, frame_name: str, extra_units: list[tuple[str, str]] = ()) -> Image.Image | None:
        key = L.norm_frame(frame_name)
        sheets = self.sheets_for(hero, "Ninja")
        if key in sheets and sheets[key].img is not None:
            return _frame_to_pil(sheets[key])
        for u, fld in extra_units:
            es = self.sheets_for(u, fld)
            if key in es and es[key].img is not None:
                return _frame_to_pil(es[key])
        return None


def _frame_to_pil(fi: import_lib.FrameImg) -> Image.Image | None:
    if fi.img is None:
        return None
    w = max(1, fi.src_w)
    h = max(1, fi.src_h)
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = max(0, int(round(fi.place_x)))
    py = max(0, int(round(fi.place_y)))
    canvas.alpha_composite(fi.img, (px, py))
    bbox = canvas.getbbox()
    return canvas.crop(bbox) if bbox else canvas


def fit_tile(im: Image.Image | None, size: int = 84) -> Image.Image:
    out = Image.new("RGBA", (size, size), (22, 24, 30, 255))
    if im is None or im.width == 0 or im.height == 0:
        d = ImageDraw.Draw(out)
        d.line((6, 6, size - 6, size - 6), fill=(180, 60, 60, 255), width=2)
        d.line((size - 6, 6, 6, size - 6), fill=(180, 60, 60, 255), width=2)
        return out
    pad = 6
    s = min((size - 2 * pad) / im.width, (size - 2 * pad) / im.height)
    nw, nh = max(1, round(im.width * s)), max(1, round(im.height * s))
    rs = im.resize((nw, nh), Image.Resampling.LANCZOS)
    out.alpha_composite(rs, ((size - nw) // 2, (size - nh) // 2))
    return out


def pick_skill_samples(cache: AssetCache, hero: str, slot_idx: int) -> tuple[list[Image.Image | None], str]:
    xml_path = RES / "Unit" / "Ninja" / hero / f"{hero}.xml"
    if not xml_path.exists():
        return [], "no xml"
    rep = L.Report()
    acts = L.parse_unit_xml(xml_path, hero, rep, f"Ninja/{hero}.xml") or []
    # Engine positional action list: 0..6 basic/dead, 7 nAttack, 8..12 skill01..skill05
    act_idx = 7 + slot_idx
    act = acts[act_idx] if act_idx < len(acts) else None
    if act is None:
        return [], "no action"

    frames = [f for f in act.frames if f and not f.endswith("_")]
    # Pick 2 representative hero frames (~35% and ~68%)
    samples: list[Image.Image | None] = []
    if frames:
        picks = [frames[min(len(frames) - 1, max(0, len(frames) // 3))], frames[min(len(frames) - 1, max(0, (2 * len(frames)) // 3))]]
        for fname in picks:
            samples.append(cache.resolve_frame(hero, fname))
    else:
        samples.extend([None, None])

    # Inspect spawned Mon / Bullet for third preview tile (very useful when caster just poses/teleports!)
    spawned: list[tuple[str, str]] = []
    notes = []
    for k, v in act.events:
        if k == "setMon" and v:
            spawned.append(("Mon", v))
            notes.append(f"Mon:{v}")
        elif k == "setBullet" and v:
            spawned.append(("Projectile", v))
            notes.append(f"Bul:{v}")
        elif k in ("setCommand", "setTransform") and v:
            notes.append(f"{k}={v}")

    spawn_img = None
    for fld, name in spawned:
        exml = RES / "Unit" / fld / f"{name}.xml"
        if exml.exists():
            eacts = L.parse_unit_xml(exml, hero, rep, f"{fld}/{name}.xml") or []
            # Try nAttack (7) or Idle (0) or any action with frames
            for ea in (eacts[7:8] + eacts[0:1] + eacts):
                if ea.frames:
                    mid = ea.frames[len(ea.frames) // 2]
                    spawn_img = cache.resolve_frame(hero, mid, [(name, fld)])
                    if spawn_img is not None:
                        break
        if spawn_img is not None:
            break
    if spawn_img is not None:
        samples.append(spawn_img)

    desc = " ".join(notes[:2]) if notes else f"{len(frames)}f"
    return samples[:3], desc


def render_hero_strip(cache: AssetCache, hero: str) -> Image.Image:
    # 5 rows (skill1..skill5): icon | src label | hero mid1 | hero mid2 | spawned/extra
    row_h = 92
    header_h = 30
    w = 640
    h = header_h + 5 * row_h
    im = Image.new("RGBA", (w, h), (16, 18, 24, 255))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w - 1, h - 1), outline=(72, 78, 96, 255))
    d.text((10, 8), f"HERO: {hero}", fill=(246, 210, 120, 255))

    for idx in range(1, 6):
        y = header_h + (idx - 1) * row_h
        d.line((0, y, w, y), fill=(44, 48, 60, 255))
        icon, src = cache.get_skill_icon(hero, idx)
        samples, desc = pick_skill_samples(cache, hero, idx)
        # Draw icon at x=12
        itile = fit_tile(icon, 80)
        im.alpha_composite(itile, (12, y + 6))
        d.text((100, y + 10), f"S{idx}: {src}", fill=(210, 220, 232, 255))
        d.text((100, y + 28), desc[:28], fill=(155, 175, 200, 255))
        if icon is not None:
            d.text((100, y + 46), f"{icon.width}x{icon.height}", fill=(125, 145, 165, 255))
        # Draw up to 3 frame tiles starting at x=360
        for s_i, simg in enumerate(samples):
            tile = fit_tile(simg, 80)
            im.alpha_composite(tile, (368 + s_i * 88, y + 6))
    return im


def render_grid_pages(cache: AssetCache, heroes: list[str], out_dir: Path, prefix: str, cols: int = 2, rows: int = 3):
    out_dir.mkdir(parents=True, exist_ok=True)
    per_page = cols * rows
    paths: list[Path] = []
    for p_idx in range(0, len(heroes), per_page):
        chunk = heroes[p_idx : p_idx + per_page]
        strips = [render_hero_strip(cache, h) for h in chunk]
        sw, sh = strips[0].size
        page = Image.new("RGBA", (cols * sw + 16, rows * sh + 16), (10, 12, 16, 255))
        for i, st in enumerate(strips):
            c, r = i % cols, i // cols
            page.alpha_composite(st, (8 + c * sw, 8 + r * sh))
        out_p = out_dir / f"{prefix}_{p_idx // per_page + 1:02d}.png"
        page.save(out_p, optimize=True)
        paths.append(out_p)
    return paths


def main() -> int:
    ap = argparse.ArgumentParser(description="Audit skill icons against skill01..05 animations.")
    ap.add_argument("--priority", action="store_true")
    ap.add_argument("--all", action="store_true")
    ap.add_argument("--heroes", nargs="*")
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = ap.parse_args()

    cache = AssetCache()
    if args.heroes:
        heroes = args.heroes
        prefix = "custom"
    elif args.all:
        heroes = sorted(
            u for u in L.reachable_units()
            if (RES / "Unit" / "Ninja" / u / f"{u}.xml").exists()
        )
        prefix = "roster"
    else:
        heroes = PRIORITY_HEROES
        prefix = "priority"

    pages = render_grid_pages(cache, heroes, args.out, prefix)
    print(f"Wrote {len(pages)} contact sheet page(s) for {len(heroes)} heroes to {args.out}:")
    for p in pages:
        print(f"  {p}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
