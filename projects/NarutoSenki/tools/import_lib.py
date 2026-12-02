#!/usr/bin/env python3
"""
Generic, transactional character importer (`narsen import`).

Ports a character package from another Naruto Senki project (NSWOS, v1.27,
mod packs) into this engine without the usual breakage:

* legacy XML schema -> engine schema, typo/cheat cleanup, stat sanity
* every unit gets its own namespace: frames `{Hero}_*`, Mon `{Hero}Name`,
  Projectile `{Hero}Name`, audio `Audio/{Hero}/` (no more overwriting
  Jugo/Sai/Kimimaro slots or Mon/Tiger.xml)
* only frames the XMLs actually reference are kept; frames that exist only in
  another hero's sheet are vendored (copied) so the unit is self-contained
* atlases decoded (png / .pvr.ccz / CCZp), formats 0-3 normalised to format 2,
  crops clamped to the real PNG, repacked into <=2048 loader-compatible shards
* audio detected by magic bytes, transcoded to Ogg Vorbis, ASCII file names
* everything is written in a transaction: `narsen_lint` runs on the result and
  any error (or --dry-run) rolls every file back

The C++/Lua registration is printed as a checklist; `narsen check` verifies it.
"""

from __future__ import annotations

import io
import plistlib
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import narsen_lint as L  # noqa: E402

RES = L.RESOURCES_DIR
MAX_DIM = 2048
PAD = 2
FRAME_MARGIN = 1  # transparent border inside every frame rect (see with_margin)
AUDIO_EXT = {".ogg", ".mp3", ".wav", ".m4a"}
CHEAT_VALUE = 100000
SELECTABLE_MAX_HP = 6500  # stock max (Naruto); keep in sync with balance.py
DEFAULT_HP = 6000
DEFAULT_HEIGHT = 80       # Idle attackRangeY of stock heroes
JUNK_FRAMES = re.compile(r"(?i)^(watermark|zanuars)")
# misspelled event types seen in mod packs (the engine silently ignores unknown events)
EVENT_TYPOS = {"setDekay": "setDelay"}
# stock sounds that mod packs reference under another name (path in the source project -> ours)
SOUND_ALIASES = {"Audio/Effect/ougis_effect.ogg": "Audio/Effect/ougis.ogg"}
# package folders that hold the clips XMLs reference as Audio/<Folder>/<clip>
AUDIO_ROOT_DIRS = {"audio", "sound", "sounds"}


def media_group_dir(folder: str, group: str) -> bool:
    """Intro/Ougis clips sit in 'Intro', 'Ougis' or a combined folder such as 'Intro + Ougis'."""
    return group.lower() in re.split(r"[^a-z]+", folder.lower())


def log(msg):
    print(f"[IMPORT] {msg}")


# ---------------------------------------------------------------- XML conversion
def legacy_to_engine_xml(text: str) -> str:
    """Legacy NS-pack tags -> engine tags (same rules as the old import scripts)."""
    text = text.lstrip("﻿ \t\r\n")
    text = re.sub(r"(?m)^[ \t]*//[^\n]*\n", "", text)
    text = re.sub(r'encoding="utf8"', 'encoding="utf-8"', text)
    for a, b in ((r"<animation>", "<unit>"), (r"</animation>", "</unit>"),
                 (r'(<action\s+)neme="', r'\1name="'),  # mod packs misspell the attribute
                 (r'<action\s+value="', '<action name="'), (r"<date>", "<data>"), (r"</date>", "</data>"),
                 (r'<coldName\s+type="cold(?:Down|Name)">', '<p type="cd">'),
                 (r'<coldName\s+type="([^"]+)">', r'<p type="\1">'),
                 (r"</coldName>", "</p>"),
                 (r"<dateName\s+", "<p "), (r"</dateName>", "</p>"),
                 (r"<frameName>", "<f>"), (r"</frameName>", "</f>"),
                 (r"<eventName\s+", "<e "), (r"</eventName>", "</e>")):
        text = re.sub(a, b, text)
    return text


def strip_png(name: str) -> str:
    name = name.strip()
    return name[:-4] if name.lower().endswith(".png") else name


def parse_unit(path_or_text) -> ET.Element:
    text = path_or_text if isinstance(path_or_text, str) else Path(path_or_text).read_text(encoding="utf-8", errors="replace")
    return ET.fromstring(legacy_to_engine_xml(text).encode("utf-8"))


def clean_unit(root: ET.Element, label: str, notes: list[str]):
    """Engine-safety cleanup that applies to every imported unit."""
    for action in root:
        if action.find("frame") is None:
            ET.SubElement(action, "frame")
            notes.append(f"{label} '{action.get('name')}': added empty <frame>")
        frame = action.find("frame")
        # <f> written directly under <action> is read by KTools as attribute-less data (skipped):
        # move it into <frame> where the engine expects it
        for stray in [c for c in action if c.tag == "f"]:
            action.remove(stray)
            frame.append(stray)
            notes.append(f"{label} '{action.get('name')}': moved stray <f>{stray.text}</f> into <frame>")
        for e in list(frame):
            if e.tag == "f":
                e.text = strip_png(e.text or "")
                continue
            t = e.get("type", "")
            val = (e.text or "").strip()
            if not t:
                frame.remove(e)
                notes.append(f"{label} '{action.get('name')}': dropped event without type")
                continue
            if t == "setMon2":
                e.set("type", "setMon")
            if t in EVENT_TYPOS:
                e.set("type", EVENT_TYPOS[t])
                notes.append(f"{label} '{action.get('name')}': event type {t} -> {EVENT_TYPOS[t]}")
            if t == "setCommand":
                if val in ("setInvicible", "reInvicible"):
                    e.text = val.replace("Invicible", "Invincible")
                if val == "setCounter" or (val == "addHP" and action.get("name") == "Idle"):
                    frame.remove(e)
                    notes.append(f"{label} '{action.get('name')}': removed cheat command {val}")


def frames_of(root: ET.Element) -> list[str]:
    return [strip_png(f.text or "") for f in root.iter("f") if (f.text or "").strip()]


def events_of(root: ET.Element, *types) -> list[ET.Element]:
    return [e for e in root.iter("e") if e.get("type") in types]


def write_xml(root: ET.Element, path: Path):
    ET.indent(root, space="\t")
    body = ET.tostring(root, encoding="unicode")
    path.write_text('<?xml version="1.0" encoding="utf-8"?>\n' + body + "\n", encoding="utf-8")


# ---------------------------------------------------------------- atlas reading
def load_image(png: Path):
    from PIL import Image
    if png.suffix == ".ccz" or png.name.endswith(".pvr.ccz"):
        import extract_sprites
        img = extract_sprites.decode_pvr_ccz(png)
        return img.convert("RGBA")
    im = Image.open(png)
    im.load()
    return im.convert("RGBA")


@dataclass
class FrameImg:
    name: str
    img: object          # PIL image of the trimmed frame (or None for zero-size)
    src_w: int
    src_h: int
    place_x: int         # trimmed rect position inside the source size (top-left origin)
    place_y: int


def read_sheet(plist: Path) -> dict[str, FrameImg]:
    """All frames of a sheet as trimmed crops + placement, independent of plist format."""
    import extract_sprites
    from PIL import Image
    data = extract_sprites.load_plist_robust(plist)
    meta = data.get("metadata", {}) or {}
    tex = meta.get("realTextureFileName") or meta.get("textureFileName") or plist.with_suffix(".png").name
    cands = [plist.parent / tex, plist.with_suffix(".png"), plist.with_suffix(".pvr.ccz")]
    png = next((c for c in cands if c.exists()), None)
    if png is None:
        raise FileNotFoundError(f"texture for {plist} not found ({tex})")
    image = load_image(png)
    W, H = image.size
    out = {}
    for key, fd in data.get("frames", {}).items():
        norm = extract_sprites.normalize_frame(fd)
        if norm is None:
            continue
        x, y, w, h, rotated, sw, sh, px, py = norm
        name = strip_png(key)
        if w <= 0 or h <= 0:
            out[name] = FrameImg(name, None, max(sw, 1), max(sh, 1), 0, 0)
            continue
        cw, ch = (h, w) if rotated else (w, h)
        # clamp crops that run past the real PNG (metadata/PNG size mismatch in mod packs)
        box = (max(0, x), max(0, y), min(W, x + cw), min(H, y + ch))
        crop = Image.new("RGBA", (cw, ch), (0, 0, 0, 0))
        if box[2] > box[0] and box[3] > box[1]:
            crop.paste(image.crop(box), (box[0] - x, box[1] - y))
        if rotated:
            crop = crop.rotate(90, expand=True)
        # trim fully transparent borders (mod packs often ship untrimmed frames)
        bbox = crop.getchannel("A").getbbox()
        if bbox is None:
            out[name] = FrameImg(name, None, max(sw, 1), max(sh, 1), 0, 0)
            continue
        if bbox != (0, 0, crop.width, crop.height):
            crop = crop.crop(bbox)
            px, py = px + bbox[0], py + bbox[1]
        out[name] = FrameImg(name, crop, sw, sh, px, py)
    return out


def maxrects_bin(frames: list[FrameImg]):
    """MaxRects best-short-side-fit into one MAX_DIM sheet. Returns (placed, leftover)."""
    free = [(0, 0, MAX_DIM, MAX_DIM)]
    placed, left = [], []
    for f in frames:
        w, h = f.img.width + PAD, f.img.height + PAD
        best = None
        for fx, fy, fw, fh in free:
            if w <= fw and h <= fh:
                score = (min(fw - w, fh - h), max(fw - w, fh - h))
                if best is None or score < best[0]:
                    best = (score, fx, fy)
        if best is None:
            left.append(f)
            continue
        _, x, y = best
        placed.append((f, x + PAD // 2, y + PAD // 2))
        new_free = []
        for fx, fy, fw, fh in free:
            if x >= fx + fw or x + w <= fx or y >= fy + fh or y + h <= fy:
                new_free.append((fx, fy, fw, fh))
                continue
            if x > fx:
                new_free.append((fx, fy, x - fx, fh))
            if x + w < fx + fw:
                new_free.append((x + w, fy, fx + fw - x - w, fh))
            if y > fy:
                new_free.append((fx, fy, fw, y - fy))
            if y + h < fy + fh:
                new_free.append((fx, y + h, fw, fy + fh - y - h))
        free = [r for i, r in enumerate(new_free)
                if not any(j != i and r[0] >= o[0] and r[1] >= o[1] and r[0] + r[2] <= o[0] + o[2]
                           and r[1] + r[3] <= o[1] + o[3] and (r != o or j < i) for j, o in enumerate(new_free))]
    return placed, left


def with_margin(f: FrameImg, m: int = FRAME_MARGIN) -> FrameImg:
    """Frame grown by `m` transparent px on every side, placement unchanged on screen.

    cocos2d-x draws sprites with CC_FIX_ARTIFACTS_BY_STRECHING_TEXEL: the texture rect is shrunk
    by half a texel on each side. Art touching the rect edge (staff tips, hair, rings) loses its
    outer pixel, which shows as a flat cut once the game scales sprites ~3x. A transparent margin
    keeps the shrink inside empty pixels."""
    from PIL import Image
    if f.img is None or m <= 0:
        return f
    big = Image.new("RGBA", (f.img.width + 2 * m, f.img.height + 2 * m), (0, 0, 0, 0))
    big.paste(f.img, (m, m))
    return FrameImg(f.name, big, f.src_w, f.src_h, f.place_x - m, f.place_y - m)


def pack(frames: list[FrameImg], out_dir: Path, stem: str) -> list[Path]:
    """Shelf-pack into {stem}.png/.plist, {stem}_2 ... (<= MAX_DIM, format 2, no rotation)."""
    from PIL import Image
    frames = [with_margin(f) for f in frames]
    solid = sorted((f for f in frames if f.img is not None),
                   key=lambda f: (f.img.width * f.img.height, f.img.height), reverse=True)
    zero = [f for f in frames if f.img is None]
    for f in solid:
        if f.img.width + 2 * PAD > MAX_DIM or f.img.height + 2 * PAD > MAX_DIM:
            raise ValueError(f"frame {f.name} is {f.img.size}, larger than {MAX_DIM}")
    bins = []
    remaining = solid
    while remaining:
        placed, remaining = maxrects_bin(remaining)
        bins.append(placed)
    if not bins:
        bins.append([])
    written = []
    for idx, items in enumerate(bins):
        suffix = "" if idx == 0 else f"_{idx + 1}"
        sw = max([px + f.img.width for f, px, _ in items] + [1]) + PAD
        sh = max([py + f.img.height for f, _, py in items] + [1]) + PAD
        sheet = Image.new("RGBA", (min(sw, MAX_DIM), min(sh, MAX_DIM)), (0, 0, 0, 0))
        out = {}
        for f, px, py in items:
            sheet.paste(f.img, (px, py))
            w, h = f.img.size
            # cocos offset: trimmed-rect centre relative to source centre, y up
            ox = f.place_x + w / 2 - f.src_w / 2
            oy = f.src_h / 2 - (f.place_y + h / 2)
            out[f.name] = {"frame": f"{{{{{px},{py}}},{{{w},{h}}}}}", "offset": f"{{{ox:g},{oy:g}}}",
                           "rotated": False,
                           "sourceColorRect": f"{{{{{int(round(f.place_x))},{int(round(f.place_y))}}},{{{w},{h}}}}}",
                           "sourceSize": f"{{{f.src_w},{f.src_h}}}"}
        if idx == 0:
            for f in zero:
                out[f.name] = {"frame": "{{0,0},{0,0}}", "offset": "{0,0}", "rotated": False,
                               "sourceColorRect": "{{0,0},{0,0}}", "sourceSize": f"{{{f.src_w},{f.src_h}}}"}
        png = out_dir / f"{stem}{suffix}.png"
        pl = out_dir / f"{stem}{suffix}.plist"
        sheet.save(png, "PNG", optimize=True)
        with open(pl, "wb") as fh:
            plistlib.dump({"frames": out, "metadata": {"format": 2, "size": f"{{{sheet.width},{sheet.height}}}",
                                                       "textureFileName": png.name,
                                                       "realTextureFileName": png.name}}, fh)
        written += [png, pl]
    return written


# ---------------------------------------------------------------- audio
def safe_audio_name(name: str) -> str:
    stem = Path(name).stem
    stem = re.sub(r"[^A-Za-z0-9_]+", "_", stem).strip("_") or "sound"
    return stem + ".ogg"


def to_ogg(src: Path, dst: Path):
    dst.parent.mkdir(parents=True, exist_ok=True)
    if L.audio_kind(src) == "ogg":
        shutil.copyfile(src, dst)
        return
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(src), "-map", "0:a:0", "-vn",
                    "-ac", "2", "-q:a", "3", "-c:a", "vorbis", "-strict", "-2", str(dst)], check=True)


# ---------------------------------------------------------------- transaction
class Transaction:
    def __init__(self, root: Path, backup_dir: Path):
        self.root = root
        self.backup = backup_dir
        self.created: list[Path] = []
        self.saved: dict[Path, Path] = {}

    def touch(self, path: Path):
        """Call before writing/removing `path` so it can be restored."""
        path = path.resolve()
        if path in self.saved or path in self.created:
            return
        if path.exists():
            dst = self.backup / path.relative_to(self.root.resolve())
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(path, dst)
            self.saved[path] = dst
        else:
            self.created.append(path)

    def remove_tree(self, d: Path):
        for p in sorted(d.rglob("*")):
            if p.is_file():
                self.touch(p)
                p.unlink()

    def rollback(self):
        for p in self.created:
            if p.exists():
                p.unlink()
        for p, b in self.saved.items():
            p.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(b, p)
        for p in sorted({c.parent for c in self.created}, key=lambda q: len(q.parts), reverse=True):
            while p != self.root.resolve() and p.exists() and not any(p.iterdir()):
                p.rmdir()
                p = p.parent


# ---------------------------------------------------------------- importer
@dataclass
class UnitSpec:
    src_xml: Path
    name: str
    stem: str = ""
    slot_map: dict[str, str] = field(default_factory=dict)   # dst slot -> "skillNN" | "@Hero:skillNN"
    max_actions: int | None = None
    stats_from: str | None = None
    append_events: list[tuple[str, str, str]] = field(default_factory=list)  # (action, type, value)
    prefer_sheet: str | None = None   # among the unit's own sheets, those whose path contains this win
    folder: str = "Ninja"             # Unit/<folder>/<name>: Ninja, or Kuchiyose for a summon (--unit-folder)


# Package folders holding Mon / Projectile XMLs (case-insensitive). Packs vary: V5 "Shisui" ships
# "Mons/", V6 "Ouga Yatsume" ships "Blt/". A folder missing here makes setMon/setBullet fall back to
# the game's own entity of the same name (Shisui's eye flash became Shikamaru's KageBom trap,
# whose frame names hit stale rects in the pack sheet = sliced Sharingan pieces).
MON_DIRS = ("monster", "monsters", "mon", "mons")
BULLET_DIRS = ("bullet", "bullets", "projectile", "projectiles", "blt")


class Importer:
    def __init__(self, src: Path, units: list[UnitSpec], replace=False, res: Path = RES, base: str | None = None,
                 graft_dirs: dict[str, Path] | None = None):
        self.graft_dirs = graft_dirs or {}
        self.src = src
        self.units = units
        self.replace = replace
        self.res = res
        self.base = base or units[0].name
        self.notes: list[str] = []
        self.stem_map = {u.stem or u.src_xml.stem: u.name for u in units}
        for u in units:
            u.stem = u.stem or u.src_xml.stem
        self.pack_sheets = [p for p in src.rglob("*.plist") if not self._is_entity_dir(p)]
        self._pack_frames: dict[str, FrameImg] | None = None
        self.mon_defs = self._defs(MON_DIRS)
        self.bullet_defs = self._defs(BULLET_DIRS)
        self.loader = L.Loader(res)
        self._graft_of: dict[int, dict] = {}

    def _is_entity_dir(self, p: Path) -> bool:
        return any(part.lower() in MON_DIRS + BULLET_DIRS for part in p.relative_to(self.src).parts[:-1])

    def _defs(self, names) -> dict[str, Path]:
        out = {}
        for p in self.src.rglob("*.xml"):
            parts = p.relative_to(self.src).parts[:-1]
            idx = next((i for i, part in enumerate(parts) if part.lower() in names), None)
            if idx is not None:
                sub = parts[idx + 1:]
                if sub:
                    out["/".join((*sub, p.stem))] = p
                out.setdefault(p.stem, p)
        return out

    # -- frames
    def pack_frames(self) -> dict[str, FrameImg]:
        if self._pack_frames is None:
            self._pack_frames = {}
            for pl in self.pack_sheets:
                for n, f in read_sheet(pl).items():
                    self._pack_frames.setdefault(n, f)
        return self._pack_frames

    def unit_frames(self, u: UnitSpec) -> dict[str, FrameImg]:
        """Frames of the sheets in the unit's own folder (the package folder its XML sits under).
        Forms of one package often reuse frame names (Naruto_Idle_01 in both Hokage and Baryon):
        each unit must take its own. --prefer-sheet orders same-named frames inside the unit."""
        cache = self.__dict__.setdefault("_unit_frames", {})
        if u.name in cache:
            return cache[u.name]
        rel = u.src_xml.resolve().relative_to(self.src.resolve()) if u.src_xml.is_absolute() else u.src_xml
        top = self.src / rel.parts[0] if len(rel.parts) > 1 else self.src
        sheets = [p for p in self.pack_sheets if top in p.parents]
        if u.prefer_sheet:
            sheets.sort(key=lambda p: u.prefer_sheet not in str(p.relative_to(self.src)))
        frames: dict[str, FrameImg] = {}
        for pl in sheets:
            for n, f in read_sheet(pl).items():
                frames.setdefault(n, f)
        cache[u.name] = frames
        return frames

    def resource_frame(self, name: str, hint_hero: str | None = None) -> FrameImg | None:
        owners = L.global_frame_owners(str(self.res)).get(name, set())
        sheets = []
        if hint_hero:
            sheets += self.loader.sheets_for(hint_hero)
        for o in sorted(owners):
            for kind in L.UNIT_FOLDERS:
                d = self.res / "Unit" / kind / o
                if d.is_dir():
                    sheets += [str(p.relative_to(self.res)) for p in d.glob("*.plist")]
        for rel in sheets:
            if name in {L.norm_frame(k) for k in self.loader.frames_of(rel)}:
                fr = read_sheet(self.res / rel)
                return fr.get(name)
        return None

    def rename_frame(self, unit: UnitSpec, name: str) -> str:
        if unit.stem and name.startswith(unit.stem + "_"):
            return unit.name + name[len(unit.stem):]
        for stem, new in self.stem_map.items():
            if name.startswith(stem + "_"):
                return new + name[len(stem):]
        if name.startswith(unit.name + "_"):
            return name
        return f"{unit.name}_{name}"

    # -- main
    def run(self, dry_run=False, scratch: Path | None = None) -> int:
        scratch = scratch or Path("/tmp")
        tx = Transaction(self.res, scratch / "narsen_import_backup")
        try:
            self._apply(tx)
            L._plist_cached.cache_clear()          # sheets were rewritten
            L.global_frame_owners.cache_clear()
            rc = L.run([u.name for u in self.units], strict=False, resources=self.res)
            if rc != 0:
                log("lint failed on the imported units -> rolling back")
                tx.rollback()
                return 1
            if dry_run:
                log("dry run OK -> rolling back")
                tx.rollback()
            else:
                log(f"wrote {len(tx.created)} new file(s), modified {len(tx.saved)}")
            self.print_checklist()
            return 0
        except Exception:
            tx.rollback()
            raise

    def _apply(self, tx: Transaction):
        audio_jobs: dict[str, str] = {}      # src ref -> dst ref
        list_entries: list[tuple[str, str]] = []
        grafted: dict[str, dict] = {}
        # snapshot grafts before --replace removes anything
        for u in self.units:
            for dst, spec in u.slot_map.items():
                if spec.startswith("@"):
                    hero, slot = spec[1:].split(":")
                    grafted[(u.name, dst)] = self._graft(hero, slot)
        stats_ref = {u.name: self._stats(u.stats_from) for u in self.units if u.stats_from}

        for u in self.units:
            unit_dir = self.res / "Unit" / u.folder / u.name
            if unit_dir.exists():
                if not self.replace:
                    raise SystemExit(f"[IMPORT] Unit/{u.folder}/{u.name} already exists (pass --replace to swap it)")
                log(f"replacing Unit/{u.folder}/{u.name}")
                tx.remove_tree(unit_dir)
            unit_dir.mkdir(parents=True, exist_ok=True)

            root = parse_unit(u.src_xml)
            clean_unit(root, u.name, self.notes)
            root = self._apply_slots(root, u, grafted)
            if u.max_actions:
                for a in list(root)[u.max_actions:]:
                    root.remove(a)
            self._sanitize_stats(root, u, stats_ref.get(u.name))
            for act_name, etype, value in u.append_events:
                self._append_event(root, act_name, etype, value)
            idle = list(root)[0].find("data")
            if idle is not None and len(idle):
                idle[0].text = u.name

            needed: dict[str, FrameImg] = {}
            frame_map: dict[str, str] = {}

            def want(name, graft=None):
                if not name or JUNK_FRAMES.match(name):
                    return None
                if name in frame_map:
                    return frame_map[name]
                if graft is not None:
                    img = graft["frames"].get(name)
                    new = f"{u.name}_G{graft['slot']}_{name.split('_', 1)[-1]}"
                else:
                    img = self.unit_frames(u).get(name) or self.pack_frames().get(name) or self.resource_frame(name)
                    new = self.rename_frame(u, name)
                if img is None:
                    self.notes.append(f"{u.name}: frame '{name}' not found in package or Resources")
                    frame_map[name] = name
                    return name
                frame_map[name] = new
                needed[new] = FrameImg(new, img.img, img.src_w, img.src_h, img.place_x, img.place_y)
                return new

            for action in root:
                g = self._graft_of.get(id(action))
                for f in action.iter("f"):
                    f.text = want(strip_png(f.text or ""), g)
            self._vendor_buff_frames(u, root, needed)

            # Mon / Projectile
            for e in events_of(root, "setMon", "setDMon", "setTrap", "setBullet"):
                name = (e.text or "").strip()
                folder = "Projectile" if e.get("type") == "setBullet" else "Mon"
                defs = self.bullet_defs if folder == "Projectile" else self.mon_defs
                new = self._entity(tx, u, folder, name, defs, want,
                                   lambda r: self._fix_audio(tx, u, r, audio_jobs, list_entries))
                if new:
                    e.text = new

            # audio
            self._fix_audio(tx, u, root, audio_jobs, list_entries)

            xml_path = unit_dir / f"{u.name}.xml"
            tx.touch(xml_path)
            write_xml(root, xml_path)
            stage = tx.backup / "_stage" / u.name
            shutil.rmtree(stage, ignore_errors=True)
            stage.mkdir(parents=True)
            written = []
            for p in pack(list(needed.values()), stage, u.name):
                dst = unit_dir / p.name
                tx.touch(dst)
                shutil.move(str(p), dst)
                written.append(dst)
            log(f"{u.name}: {len(root)} actions, {len(needed)} frames -> {len(written) // 2} sheet(s)")

            # intro / ougi clips named after the source slot (either in Intro/Ougis subdirs or pack root)
            for group, pattern in (("Intro", "{}.ogg"), ("Ougis", "{}_ougis.ogg")):
                clip = self.media_clip(group, pattern.format(u.stem))
                if clip is not None:
                    dst = self.res / "Audio" / group / pattern.format(u.name)
                    tx.touch(dst)
                    to_ogg(clip, dst)
                    list_entries.append((group, f"Audio/{group}/{dst.name}"))
        self._register_audio(tx, list_entries)

    def _vendor_buff_frames(self, u: UnitSpec, root: ET.Element, needed: dict[str, FrameImg]):
        """Buff skills (hsBuff, sBuff, ...) make Effect.cpp play fixed-name frames ('hsBuff_Effect_01'..)
        that no XML lists: copy them under their engine name into the unit's own sheets."""
        for action in root:
            data = action.find("data")
            atype = next((p.text or "" for p in (data if data is not None else []) if p.get("type") == "attackType"), "")
            spec = L.BUFF_EFFECT_FRAMES.get(atype.strip())
            if not spec:
                continue
            prefix, count = spec
            for i in range(1, count + 1):
                name = f"{prefix}{i:02d}"
                if name in needed:
                    continue
                img = self.unit_frames(u).get(name) or self.pack_frames().get(name) or self.resource_frame(name)
                if img is None:
                    self.notes.append(f"{u.name}: buff frame '{name}' not found in package or Resources")
                    continue
                needed[name] = FrameImg(name, img.img, img.src_w, img.src_h, img.place_x, img.place_y)

    def media_clip(self, group: str, name: str) -> Path | None:
        """Intro/Ougis clip `name` (any audio extension, any case: packs write Kisame_Ougis.ogg) in an
        Intro/Ougis folder, else at the package root."""
        want = Path(name).stem.lower()
        cands = [c for c in self.src.rglob("*")
                 if c.is_file() and c.suffix.lower() in AUDIO_EXT and c.stem.lower() == want
                 and (media_group_dir(c.parent.name, group) or c.parent == self.src)]
        cands.sort(key=lambda c: (0 if media_group_dir(c.parent.name, group) else 1, str(c)))
        return cands[0] if cands else None

    # -- slots / grafts / stats
    def _graft(self, hero: str, slot: str) -> dict:
        src_dir = self.graft_dirs.get(hero)
        if src_dir is not None:
            # clean copy of a unit (e.g. `git show <rev>:...` exported to scratch): read its XML and
            # every sheet in the folder, so a graft never picks up already-repacked frames
            root = parse_unit(src_dir / f"{hero}.xml")
            action = next(a for a in root if a.get("name") == slot)
            want = set(frames_of(action))
            frames = {}
            for pl in sorted(src_dir.glob("*.plist")):
                for n, f in read_sheet(pl).items():
                    if n in want and n not in frames:
                        frames[n] = f
            return {"action": action, "frames": frames, "slot": slot.replace("skill", "")}
        path = self.res / "Unit" / "Ninja" / hero / f"{hero}.xml"
        root = ET.parse(path).getroot()
        action = next(a for a in root if a.get("name") == slot)
        frames = {}
        for rel in self.loader.sheets_for(hero):
            if not self.loader.case.exists(rel):
                continue
            names = {L.norm_frame(k) for k in self.loader.frames_of(rel)}
            want = set(frames_of(action)) - set(frames)
            if want & names:
                sheet = read_sheet(self.res / rel)
                for n in want & names:
                    frames[n] = sheet[n]
        return {"action": action, "frames": frames, "slot": slot.replace("skill", "")}

    def _apply_slots(self, root: ET.Element, u: UnitSpec, grafted) -> ET.Element:
        if not u.slot_map:
            return root
        by_name = {a.get("name"): a for a in root}
        new_root = ET.Element(root.tag)
        for a in root:
            name = a.get("name")
            spec = u.slot_map.get(name)
            if spec is None:
                new_root.append(a)
            elif spec.startswith("@"):
                g = grafted[(u.name, name)]
                import copy
                ga = copy.deepcopy(g["action"])
                ga.set("name", name)
                self._graft_of[id(ga)] = g
                new_root.append(ga)
                self.notes.append(f"{u.name} {name}: grafted {spec}")
            else:
                import copy
                src_a = copy.deepcopy(by_name[spec])
                src_a.set("name", name)
                new_root.append(src_a)
                self.notes.append(f"{u.name} {name}: <- source {spec}")
        # grafts into slots the package does not have (e.g. a hero's skill11/skill12), in slot order
        present = {a.get("name") for a in new_root}
        missing = [n for n, spec in u.slot_map.items() if n not in present and spec.startswith("@")]
        for name in sorted(missing, key=lambda n: (not n.startswith("skill"), n)):
            import copy
            g = grafted[(u.name, name)]
            ga = copy.deepcopy(g["action"])
            ga.set("name", name)
            self._graft_of[id(ga)] = g
            new_root.append(ga)
            self.notes.append(f"{u.name} {name}: grafted {u.slot_map[name]} (slot not in package)")
        return new_root

    def _append_event(self, root, act_name, etype, value):
        """Add an event at the end of an action (before a trailing reInvincible), e.g. the
        setTransform that chains a form into the next one (SasukeRinnegan -> ShindenSasuke)."""
        action = next((a for a in root if a.get("name") == act_name), None)
        if action is None:
            raise SystemExit(f"[IMPORT] --append-event: no action '{act_name}'")
        frame = action.find("frame")
        if any(e.get("type") == etype and (e.text or "").strip() == value for e in frame.iter("e")):
            return
        ev = ET.Element("e", {"type": etype})
        ev.text = value
        kids = list(frame)
        if kids and kids[-1].tag == "e" and (kids[-1].text or "").strip() == "reInvincible":
            frame.insert(len(kids) - 1, ev)
        else:
            frame.append(ev)
        self.notes.append(f"{act_name}: appended {etype}={value}")

    def _stats(self, hero):
        path = self.res / "Unit" / "Ninja" / hero / f"{hero}.xml"
        out = {}
        for a in ET.parse(path).getroot():
            d = {p.get("type"): (p.text or "").strip() for p in a.iter("p")}
            out[a.get("name")] = d
        return out

    def _sanitize_stats(self, root, u, ref):
        for i, a in enumerate(root):
            if i < 7 or id(a) in self._graft_of:
                continue
            ps = {p.get("type"): p for p in a.iter("p")}
            name = a.get("name")
            av = ps.get("attackValue")
            try:
                bad = av is not None and float(av.text or 0) >= CHEAT_VALUE
            except ValueError:
                bad = True
            if bad:
                new = (ref or {}).get(name, {}).get("attackValue") or "3000"
                self.notes.append(f"{u.name} {name}: attackValue {av.text} -> {new}")
                av.text = new
            cd = ps.get("cd")
            if 8 <= i <= 12 and cd is not None and (cd.text or "0").strip() in ("0", ""):
                new = (ref or {}).get(name, {}).get("cd") or "10"
                self.notes.append(f"{u.name} {name}: cd 0 -> {new}")
                cd.text = new
        idle = list(root)[0]
        idle_ref = (ref or {}).get("Idle", {})
        ps = {p.get("type"): p for p in idle.iter("p")}
        hp = ps.get("attackValue")
        if hp is not None:
            try:
                bad_hp = float(hp.text or 0) > SELECTABLE_MAX_HP
            except ValueError:
                bad_hp = True
            if bad_hp:  # mod packs ship 25000-200000 HP; stock heroes top out at 6500
                new = idle_ref.get("attackValue") or str(DEFAULT_HP)
                self.notes.append(f"{u.name} Idle: maxHP {hp.text} -> {new}")
                hp.text = new
        height = ps.get("attackRangeY")
        if height is not None:
            try:
                bad_h = float(height.text or 0) <= 0
            except ValueError:
                bad_h = True
            if bad_h:  # Idle attackRangeY = unit height: HP bar / name sit there (<= 0 covers the feet)
                new = idle_ref.get("attackRangeY") or str(DEFAULT_HEIGHT)
                self.notes.append(f"{u.name} Idle: height {height.text} -> {new}")
                height.text = new

    # -- entities
    def _fix_audio(self, tx, u, root, jobs, entries):
        for e in events_of(root, "setSound", "setDSound"):
            e.text = self._audio(tx, u, (e.text or "").strip(), jobs, entries)
        for e in events_of(root, "setRandomSound"):
            parts, base = [], ""
            for item in [x for x in (e.text or "").split(",") if x]:
                if "/" in item:
                    base = item[: item.rfind("/") + 1]
                else:
                    item = base + item
                parts.append(self._audio(tx, u, item, jobs, entries))
            e.text = ",".join(parts)

    def _entity(self, tx, u, folder, name, defs, want, fix_audio=None) -> str | None:
        if not name:
            return None
        norm_name = name.replace("\\", "/").strip()
        leaf = Path(norm_name).stem
        src = defs.get(norm_name) or defs.get(leaf)
        if src is None:
            # existing engine entity: fine if all its frames are already reachable globally
            res_xml = self.res / "Unit" / folder / f"{norm_name}.xml"
            if not res_xml.exists():
                self.notes.append(f"{u.name}: {folder} '{name}' not in package nor Resources")
                return None
            root = ET.parse(res_xml).getroot()
            missing = [f for f in frames_of(root) if f not in L.global_frame_owners(str(self.res))
                       and f not in self.loader.frame_set(L.GLOBAL_SHEETS)]
            if not missing and not self._needs_vendor(root, u):
                return None
            src_root = root
        else:
            src_root = parse_unit(src)
        new = leaf if leaf.startswith(u.name) else f"{u.name}{leaf}"
        dst = self.res / "Unit" / folder / f"{new}.xml"
        if dst in tx.created or (dst.exists() and dst.resolve() in tx.saved):
            return new
        if dst.exists() and not self.replace:
            raise SystemExit(f"[IMPORT] Unit/{folder}/{new}.xml already exists")
        import copy
        root = copy.deepcopy(src_root)
        clean_unit(root, f"{folder}/{new}", self.notes)
        for f in root.iter("f"):
            f.text = want(strip_png(f.text or ""))
        if fix_audio:
            fix_audio(root)
        # Mons / Projectiles this entity spawns belong to the hero's closure too (AGENTS §12 #3)
        self._entity_stack = getattr(self, "_entity_stack", set())
        self._entity_stack.add((folder, norm_name))
        for e in events_of(root, "setMon", "setDMon", "setTrap", "setBullet"):
            sub_name = (e.text or "").strip().replace("\\", "/")
            sub_folder = "Projectile" if e.get("type") == "setBullet" else "Mon"
            if (sub_folder, sub_name) in self._entity_stack:
                continue
            sub_defs = self.bullet_defs if sub_folder == "Projectile" else self.mon_defs
            sub_new = self._entity(tx, u, sub_folder, sub_name, sub_defs, want, fix_audio)
            if sub_new:
                e.text = sub_new
        self._entity_stack.discard((folder, norm_name))
        idle = list(root)[0].find("data") if len(root) else None
        if idle is not None and len(idle) and idle[0].get("type") == "attackType":
            idle[0].text = new
        if idle is not None and new != leaf and folder == "Mon":
            # keep the spawn/positioning behaviour CharacterBase::setMon keys on the original name
            if not any(p.get("type") == "behaviour" for p in idle):
                beh = leaf if leaf in L.setmon_behaviours() else "Effect"
                ET.SubElement(idle, "p", {"type": "behaviour"}).text = beh
                self.notes.append(f"{folder}/{new}: behaviour={beh}"
                                  + ("" if beh == leaf else " (no engine behaviour for this name; one-shot effect)"))
        tx.touch(dst)
        write_xml(root, dst)
        log(f"{u.name}: {folder}/{name} -> {folder}/{new}")
        return new

    def _needs_vendor(self, root, u) -> bool:
        """Existing entity whose frames live in a sheet this unit will not load."""
        frames = set(frames_of(root))
        loaded = self.loader.frame_set(self.loader.sheets_for(u.name)) if (self.res / "Unit" / u.folder / u.name).exists() else set()
        loaded |= self.loader.frame_set(L.GLOBAL_SHEETS)
        return bool(frames - loaded)

    # -- audio
    def _audio(self, tx, u, ref, jobs, entries) -> str:
        ref = ref.replace("\\", "/").strip()
        if not ref:
            return ref
        if ref in jobs:
            return jobs[ref]
        rel = ref.lstrip("/")
        if not rel.startswith("Audio/"):
            rel = "Audio/Effect/" + rel + ("" if Path(rel).suffix else ".ogg")
        parts = rel.split("/")
        src = self._find_pack_audio(rel)
        if src is None and rel in SOUND_ALIASES and L.CaseIndex(self.res).exists(SOUND_ALIASES[rel]):
            jobs[ref] = SOUND_ALIASES[rel]
            self.notes.append(f"{u.name}: sound '{ref}' -> {jobs[ref]} (stock alias)")
            return jobs[ref]
        if src is None:
            # not shipped by the package: keep a valid Resources path (fixing case / extension)
            case = L.CaseIndex(self.res)
            for cand in [rel] + [str(Path(rel).with_suffix(e)) for e in AUDIO_EXT]:
                if case.exists(cand):
                    jobs[ref] = cand
                    return cand
                v = case.case_variant(cand)
                if v:
                    jobs[ref] = v
                    return v
            self.notes.append(f"{u.name}: sound '{ref}' missing everywhere -> dropped to Audio/Effect/combo1.ogg")
            jobs[ref] = "Audio/Effect/combo1.ogg"
            return jobs[ref]
        if parts[1] == "Effect" and L.CaseIndex(self.res).exists(rel):
            jobs[ref] = rel
            return rel
        folder = self.stem_map.get(parts[1], self.base) if parts[1] not in ("Effect",) else self.base
        dst_rel = f"Audio/{folder}/{safe_audio_name(parts[-1])}"
        dst = self.res / dst_rel
        if not (dst.resolve() in tx.saved or dst.resolve() in tx.created):
            tx.touch(dst)
            to_ogg(src, dst)
        jobs[ref] = dst_rel
        entries.append((folder, dst_rel))
        return dst_rel

    def _find_pack_audio(self, rel: str) -> Path | None:
        target = Path(rel)
        idx = getattr(self, "_pack_audio_idx", None)
        if idx is None:
            idx = {}
            for p in self.src.rglob("*"):
                if p.is_file() and p.suffix.lower() in AUDIO_EXT:
                    try:
                        r = p.relative_to(self.src)
                    except ValueError:
                        continue
                    parts = r.parts
                    # packs ship their clips under Audio/ or Sound/ (XML refs always say Audio/...)
                    root_i = next((i for i, part in enumerate(parts[:-1])
                                   if part.lower() in AUDIO_ROOT_DIRS), None)
                    if root_i is not None:
                        r = Path("Audio", *parts[root_i + 1:])
                    else:
                        a = Path("Audio") / r
                        idx.setdefault(str(a).lower(), p)
                        idx.setdefault(str(a.with_suffix("")).lower(), p)
                    idx[str(r).lower()] = p
                    idx[str(r.with_suffix("")).lower()] = p
            self._pack_audio_idx = idx
        return idx.get(str(target).lower()) or idx.get(str(target.with_suffix("")).lower())

    def _register_audio(self, tx, entries):
        path = self.res / "Audio" / "list.xml"
        text = path.read_text(encoding="utf-8")
        existing = {(p.get("src"), (p.text or "").strip().replace("\\", "/"))
                    for p in ET.fromstring(text).iter("path")}
        lines = []
        for group, rel in entries:
            key = (group, rel)
            if key in existing:
                continue
            existing.add(key)
            src = group.replace("&", "&amp;")
            lines.append(f'\t<path src="{src}">{rel.replace("/", chr(92)).replace("&", "&amp;")}</path>')
        if lines:
            tx.touch(path)
            close = text.rindex("</")
            path.write_text(text[:close] + "\n".join(lines) + "\n" + text[close:], encoding="utf-8")
            log(f"Audio/list.xml +{len(lines)} entries")

    def print_checklist(self):
        for n in self.notes:
            log("note: " + n)
        names = [u.name for u in self.units]
        log("Registration checklist (AGENTS.md §9.8) — `narsen check <Hero> --strict` verifies it:")
        for n in names:
            log(f"  - {n}: Enums/HeroEnum.h mk_const({n}); Core/Provider.hpp is(\"{n}\"); "
                f"CharacterRegistry getCustomHeroes {{\"{n}\", ...}}; lua/utils/utils.lua heroes list")
        log("  - selectable: lua/class/basic.lua slot + Data/UnitDefines.h kHeroList")
        log("  - forms: CharacterRegistry getTransformTarget/getBaseCharacter + LoadLayer preload/unload branch "
            "+ narsen_lint.PRELOAD_EXTRAS + lua/ui/SkillLayer.lua mapping")
        log("  - NSWOS UI art: tools/build_nswos_ui.py + tools/nswos_user_cutin.py + tools/make_skill_icons.py (AGENTS.md §2-§3)")


# ---------------------------------------------------------------- CLI glue
def parse_unit_arg(src: Path, value: str) -> UnitSpec:
    xml, _, name = value.partition("=")
    if not name:
        raise SystemExit(f"--unit expects <xml path in package>=<NewName>, got '{value}'")
    p = (src / xml)
    if not p.exists():
        raise SystemExit(f"{p} not found")
    return UnitSpec(p, name)


def main(args) -> int:
    src = Path(args.src).expanduser().resolve()
    units = [parse_unit_arg(src, v) for v in args.unit]
    by_name = {u.name: u for u in units}
    for v in args.slot_map or []:
        name, _, spec = v.partition(":")
        for item in spec.split(","):
            dst, _, s = item.partition("=")
            by_name[name].slot_map[dst.strip()] = s.strip()
    for v in getattr(args, "prefer_sheet", None) or []:
        name, _, sub = v.partition("=")
        by_name[name].prefer_sheet = sub
    for v in args.max_actions or []:
        name, _, n = v.partition(":")
        by_name[name].max_actions = int(n)
    for v in getattr(args, "append_event", None) or []:
        name, act, rest = v.split(":", 2)
        etype, _, value = rest.partition("=")
        by_name[name].append_events.append((act, etype, value))
    for v in args.stats_from or []:
        name, _, hero = v.partition(":")
        by_name[name].stats_from = hero
    for v in getattr(args, "unit_folder", None) or []:
        name, _, folder = v.partition("=")
        if folder not in L.UNIT_FOLDERS:
            raise SystemExit(f"--unit-folder: '{folder}' is not one of {', '.join(L.UNIT_FOLDERS)}")
        by_name[name].folder = folder
    scratch = Path(args.scratch) if args.scratch else Path("/tmp")
    graft_dirs = {}
    for v in getattr(args, "graft_from", None) or []:
        hero, _, d = v.partition("=")
        graft_dirs[hero] = Path(d).expanduser().resolve()
    imp = Importer(src, units, replace=args.replace, base=args.base, graft_dirs=graft_dirs)
    return imp.run(dry_run=args.dry_run, scratch=scratch)
