#!/usr/bin/env python3
"""Import batch-1 heroes from the Naruto Senki 2.01 APK extraction.

Source: raw_assets/nswos_2.01_extracted/_raw_assets (plists, hero XML, audio)
        raw_assets/nswos_2.01_extracted/Sliced_Sprites (UI portraits)

Per hero:
  * repack every referenced sprite atlas into <=2048x2048 sheets (engine shard
    convention: <Hero>.plist, <Hero>_2.plist, ...)
  * rename frames that collide with the global SpriteFrameCache (Blank/blank)
  * drop unreferenced colliding effect frames (Dankato hsBuff_Effect_*)
  * copy + fix the unit XML, entity XMLs for summons/bullets
  * copy audio, remap missing references, register Audio/list.xml entries
  * build standardized UI assets (avatar/CutIn/record/font/rp/rpf)
"""

import plistlib
import re
import shutil
import textwrap
import subprocess
import sys
import xml.etree.ElementTree as ET
from copy import deepcopy
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

PROJECT = Path(__file__).resolve().parent.parent
RES = PROJECT / "Resources"
BASE = PROJECT.parents[2]
EXT = BASE / "raw_assets" / "nswos_2.01_extracted"
APK = EXT / "_raw_assets"
SLICED = EXT / "Sliced_Sprites"
sys.path.insert(0, str(Path(__file__).resolve().parent))
from make_hero_ui import build_rpf  # noqa: E402

HEROES = ["Shisui", "Zabuza", "Menma", "Dankato", "Genma"]
SKILL_SHEET_SKIP = {"Dankato", "Genma"}  # 1x1 placeholder sheets (single Blank frame)
EXTRA_ATLAS = {"Shisui": ["GroundBreak"]}  # summon sprites merged into the hero main sheet

FRAME_RENAMES = {
    "Shisui": {"Blank": "Shisui_Blank"},
    "Zabuza": {"blank": "Zabuza_blank"},
}
DROP_FRAMES = {
    "Dankato": lambda k: k.startswith("hsBuff_Effect_"),
    "Menma": lambda k: k == "Blank",  # zero-size placeholder in Menma_Skill, unreferenced
}

ENTITIES = {
    "GroundBreak": "Mon",
    "MenmaSRK": "Mon",
    "死神": "Mon",
    "虎": "Mon",
    "ExpPapper": "Mon",
    "siwak01": "Projectile",
    "siwak02": "Projectile",
    "Kotoamatsukami": "Projectile",
    "Kotoamatsukami1": "Mon",
}

SOUND_MAP = {
    "Shisui": {
        "Audio/Effect/susano2.ogg": "Audio/Effect/susano1.ogg",
        "Audio/Shisui/Shisui_Skill05_1.ogg": "Audio/Shisui/Shisui_Skill05.ogg",
    },
    "Menma": {
        "Audio/Menma/Menma_combo.ogg": "Audio/Effect/combo1.ogg",
        "Audio/Menma/Menma_dead.ogg": "Audio/Menma/SFX_Damage_01.ogg",
    },
    "Dankato": {
        "Audio/Dankato_hurt.mp3": "Audio/Dankato/blade_damage.ogg",
    },
    "ExpPapper": {"Audio/Ino/bom.ogg": "Audio/Effect/bom.ogg"},
    "siwak02": {"Audio/Ino/syuk.wav": "Audio/Effect/blades.ogg"},
    "死神": {"Audio/Menma/sring.ogg": "Audio/Effect/blade.ogg"},
    "GroundBreak": {"Audio/Shikamaru/Skill4.2.ogg": "Audio/Effect/ground_break.ogg"},
}

SKILL_HELP = {
    "Shisui": [
        "Teleport beside an enemy and land five rapid hits.",
        "Knock enemies back, then follow with repeated attacks in front.",
        "Chain close-range hits into a launcher and follow-up strikes.",
        "Become invincible while dealing repeated area hits; eye and ground effects are visual.",
        "Become invincible and unleash five powerful hits, including two launchers.",
    ],
    "Zabuza": [
        "Strike twice, then enter stealth for 32 seconds.",
        "Deal three hits in front, including a brief enemy launch.",
        "Deliver repeated area hits, ending with a brief enemy launch.",
        "Chain area strikes into a launcher and a final hit.",
        "Become invincible, teleport beside an enemy, and unleash a multi-hit combo.",
    ],
    "Menma": [
        "Summon a tiger that attacks immediately while you deliver a six-hit combo.",
        "Pull enemies toward you, then summon a reaper that attacks immediately.",
        "Dash forward and deal five repeated hits.",
        "Summon an attack that activates immediately at your position.",
        "Become invincible and unleash repeated area hits with an enemy launcher.",
    ],
    "Dankato": [
        "Deliver four close-range hits in front.",
        "Become briefly invincible while striking and pulling enemies toward you.",
        "Fully restore your HP and boost skills 1-3 damage by 800 for 15 seconds.",
        "After a wind-up, unleash an area attack that launches enemies high.",
        "Become invincible, pull enemies inward, and follow with repeated area strikes.",
    ],
    "Genma": [
        "Fire three forward-moving projectiles in a quick burst.",
        "Deliver three area hits, briefly launching enemies twice.",
        "Chain close-range hits into a launcher and repeated follow-up strikes.",
        "Teleport beside an enemy, then dash forward while leaving five stationary traps.",
        "Become invincible, dash twice, then teleport beside an enemy for a finishing combo.",
    ],
}

MAX_DIM = 2048
PAD = 2
AUDIO_EXT = {".ogg", ".mp3", ".wav"}


def log(msg):
    print(msg)


def load_plist(path):
    data = path.read_bytes()
    try:
        return plistlib.loads(data)
    except Exception:
        return plistlib.loads(data.lstrip(b"\xef\xbb\xbf \t\r\n"))


def project_frame_index(exclude):
    skip = [str(RES / "Unit" / "Ninja" / h) for h in exclude]
    index = set()
    for pl in RES.rglob("*.plist"):
        sp = str(pl)
        if any(sp.startswith(d + "/") for d in skip):
            continue
        try:
            index.update(load_plist(pl).get("frames", {}))
        except Exception:
            continue
    return index


def parse_rect(s):
    nums = [int(float(n)) for n in re.findall(r"-?\d+(?:\.\d+)?", s)]
    return nums[:4]


def load_atlas_image(hero, name):
    d = APK / "Unit" / "Ninja" / hero
    for cand in (d / f"{name}.png", d / f"{name}.ccz", APK / "Unit" / "Ninja" / f"{name}.png",
                 APK / "Unit" / "Ninja" / f"{name}.ccz"):
        if cand.exists():
            img = Image.open(cand)
            img.load()
            return img.convert("RGBA")
    raise FileNotFoundError(f"atlas image for {name} not found")


def collect_frames(hero, atlas_name, rename, drop, keep_zero):
    plist_path = APK / "Unit" / "Ninja" / hero / f"{atlas_name}.plist"
    if not plist_path.exists():
        plist_path = APK / "Unit" / "Ninja" / f"{atlas_name}.plist"
    if not plist_path.exists():
        return []
    data = load_plist(plist_path)
    image = load_atlas_image(hero, atlas_name)
    out = []
    for key, info in data.get("frames", {}).items():
        if drop and drop(key):
            continue
        new_key = rename.get(key, key) if rename else key
        fx, fy, fw, fh = parse_rect(info["frame"])
        rotated = bool(info.get("rotated"))
        if fw == 0 or fh == 0:
            if not (keep_zero and new_key):
                continue
            crop = Image.new("RGBA", (1, 1), (0, 0, 0, 0))
            w = h = 0
        elif rotated:
            crop = image.crop((fx, fy, fx + fh, fy + fw)).rotate(90, expand=True)
            w, h = fw, fh
        else:
            crop = image.crop((fx, fy, fx + fw, fy + fh))
            w, h = fw, fh
        entry = dict(info)
        entry.pop("aliases", None)
        out.append({"name": new_key, "w": w, "h": h, "data": entry, "img": crop})
    return out


def pack(frames, out_dir, stem):
    pattern = re.compile(rf"{re.escape(stem)}(?:_\d+)?\.(?:plist|png)")
    for old in out_dir.iterdir():
        if pattern.fullmatch(old.name):
            old.unlink()

    zero = [f for f in frames if f["w"] == 0]
    solid = [f for f in frames if f["w"] > 0]
    solid.sort(key=lambda f: f["h"], reverse=True)

    bins, cur, x, y, row_h = [], [], PAD, PAD, 0
    for f in solid:
        if x + f["w"] + PAD > MAX_DIM:
            x, y, row_h = PAD, y + row_h + PAD, 0
        if y + f["h"] + PAD > MAX_DIM:
            bins.append(cur)
            cur, x, y, row_h = [], PAD, PAD, 0
        cur.append((f, x, y))
        x += f["w"] + PAD
        row_h = max(row_h, f["h"])
    if cur:
        bins.append(cur)
    if not bins:
        bins = [[]]

    written = []
    for idx, bin_frames in enumerate(bins):
        suffix = "" if idx == 0 else f"_{idx + 1}"
        sw = min(MAX_DIM, max((px + f["w"] for f, px, _ in bin_frames), default=0) + PAD)
        sh = min(MAX_DIM, max((py + f["h"] for f, _, py in bin_frames), default=0) + PAD)
        sheet = Image.new("RGBA", (max(1, sw), max(1, sh)), (0, 0, 0, 0))
        out_frames = {}
        for f, px, py in bin_frames:
            sheet.paste(f["img"], (px, py))
            d = dict(f["data"])
            d["frame"] = f"{{{{{px},{py}}},{{{f['w']},{f['h']}}}}}"
            d["rotated"] = False
            out_frames[f["name"]] = d
        if idx == 0:
            for f in zero:
                d = dict(f["data"])
                d["frame"] = "{{0,0},{0,0}}"
                d["rotated"] = False
                out_frames[f["name"]] = d
        png = out_dir / f"{stem}{suffix}.png"
        pl = out_dir / f"{stem}{suffix}.plist"
        sheet.save(png, "PNG")
        with open(pl, "wb") as fh:
            plistlib.dump({
                "frames": out_frames,
                "metadata": {
                    "format": 2,
                    "size": f"{{{sheet.width},{sheet.height}}}",
                    "textureFileName": png.name,
                    "realTextureFileName": png.name,
                },
            }, fh)
        written.append((pl, len(out_frames), sheet.size))
    for pl, n, size in written:
        log(f"  [PACK] {pl.relative_to(RES.parent)} frames={n} {size[0]}x{size[1]}")
    return written


def process_xml(src, dst, hero, renames, sounds):
    text = src.read_text(encoding="utf-8", errors="replace")
    text = re.sub(r"(?m)^[ \t]*//[^\n]*\n", "", text)
    text = text.replace('type="setMon2"', 'type="setMon"')
    text = text.replace("setInvicible", "setInvincible").replace("reInvicible", "reInvincible")

    def _frame(m):
        name = m.group(1).strip()
        if name.lower().endswith(".png"):
            name = name[:-4]
        return f"<f>{name}</f>"

    text = re.sub(r"<f>\s*([^<]+?)\s*</f>", _frame, text)
    for old, new in renames.items():
        text = re.sub(rf"<f>{re.escape(old)}</f>", f"<f>{new}</f>", text)
    for old, new in sounds.items():
        text = text.replace(old, new)

    # extensionless sound refs (Audio/Dankato/blade) -> append .ogg when it exists
    def _sound(m):
        ref = m.group(1).strip()
        if re.search(r"\.[A-Za-z0-9]{2,4}$", ref):
            return m.group(0)
        for base in (RES, APK):
            candidate = base / f"{ref}.ogg"
            if candidate.exists():
                return f'<e type="setSound">{ref}.ogg</e>'
        return m.group(0)

    text = re.sub(r'<e type="setSound">([^<]*)</e>', _sound, text)
    if hero in {"MenmaSRK", "GroundBreak", "Kotoamatsukami1", "虎", "死神", "Kotoamatsukami"}:
        root = ET.fromstring(text)
        actions = root.findall("action")
        if [a.get("name") for a in actions] != [
            "Idle", "Walk", "Hurt", "AirHurt", "KnockDown", "Float", "Dead", "nAttack"
        ]:
            raise ValueError(f"{src}: unexpected entity action ordering")
        frames = {a.get("name"): a.find("frame") for a in actions}
        if any(frame is None for frame in frames.values()):
            raise ValueError(f"{src}: missing entity action frame")
        idle, attack = frames["Idle"], frames["nAttack"]
        if hero in {"MenmaSRK", "GroundBreak", "Kotoamatsukami1"}:
            dead = frames["Dead"]
            sprite = idle.find("f")
            if sprite is None or not len(dead):
                raise ValueError(f"{src}: missing lifecycle sprite or Dead sequence")
            for child in list(dead):
                dead.remove(child)
                attack.append(child)
            dead.append(deepcopy(sprite))
            for event in list(idle):
                if event.tag == "e" and event.get("type") == "setCommand" and (event.text or "").strip() == "setDead":
                    idle.remove(event)
            ET.SubElement(attack, "e", {"type": "setDetonation"}).text = "0"
        elif hero in {"虎", "死神"}:
            teleports = [deepcopy(e) for e in idle.findall("e")
                         if e.get("type") == "setCommand" and (e.text or "").strip() in {"findTarget", "setTransport"}]
            for index, event in enumerate(teleports):
                attack.insert(index, event)
            for frame in (idle, frames["Walk"]):
                for event in frame.findall("e"):
                    if event.get("type") == "setDetonation":
                        frame.remove(event)
        if hero in {"MenmaSRK", "GroundBreak", "Kotoamatsukami1", "Kotoamatsukami"}:
            # Spawn is already grounded; reTransport would incorrectly reset Y to zero.
            for event in attack.findall("e"):
                if event.get("type") == "setCommand" and (event.text or "").strip() == "reTransport":
                    attack.remove(event)
        text = '<?xml version="1.0" encoding="utf-8"?>\n' + ET.tostring(root, encoding="unicode")
    dst.write_text(text, encoding="utf-8")
    log(f"  [XML] {dst.relative_to(RES)}")


def copy_audio(hero):
    dst_dir = RES / "Audio" / hero
    entries = []
    src_dir = APK / "Audio" / hero
    if src_dir.exists():
        for f in sorted(src_dir.iterdir()):
            if f.suffix.lower() in AUDIO_EXT:
                dst_dir.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(f, dst_dir / f.name)
                entries.append((hero, f"Audio/{hero}/{f.name}"))
    for src, group, name in (
        (APK / "Audio/Intro" / f"{hero}.ogg", "Intro", f"{hero}.ogg"),
        (APK / "Audio/Ougis" / f"{hero}_ougis.ogg", "Ougis", f"{hero}_ougis.ogg"),
    ):
        if src.exists():
            out = RES / "Audio" / group / name
            out.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, out)
            entries.append((group, f"Audio/{group}/{name}"))
    xml = RES / "Unit" / "Ninja" / hero / f"{hero}.xml"
    refs = {e.text.strip() for e in ET.parse(xml).getroot().iter("e")
            if e.get("type") in ("setSound", "setDSound") and e.text}
    for ref in sorted(refs):
        dst = RES / ref
        if not dst.exists():
            src = APK / ref
            if not src.is_file():
                raise FileNotFoundError(f"Missing referenced audio: {ref}")
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(src, dst)
        entries.append((hero, ref))
    return entries


def register_audio(entries):
    list_path = RES / "Audio" / "list.xml"
    text = list_path.read_text(encoding="utf-8")
    existing = {(p.get("src"), (p.text or "").strip().replace("\\", "/"))
                for p in ET.fromstring(text).iter("path")}
    lines = []
    for group, rel in entries:
        key = (group, rel.replace("\\", "/"))
        if key in existing:
            continue
        norm = rel.replace("/", "\\")
        lines.append(f'\t<path src="{group}">{norm}</path>')
        existing.add(key)
    if not lines:
        return
    text = text.replace("</file>", "\n".join(lines) + "\n</file>")
    list_path.write_text(text, encoding="utf-8")
    log(f"  [AUDIO] list.xml +{len(lines)} entries")


def normalize_audio():
    audio = RES / "Audio"
    files = set()
    for hero in HEROES:
        files.update(p for p in (audio / hero).iterdir() if p.suffix in AUDIO_EXT)
        files.update((audio / "Intro" / f"{hero}.ogg", audio / "Ougis" / f"{hero}_ougis.ogg"))
    for name in ("susano1.ogg", "break_sound4.ogg", "gokakyou.ogg", "wakaring.ogg", "dash_eff.ogg"):
        files.add(audio / "Effect" / name)
    renames = {}
    for src in sorted(files):
        if src.read_bytes()[:4] == b"OggS":
            continue
        dst = src.with_suffix(".ogg")
        tmp = dst.with_name(dst.stem + ".__tmp__.ogg")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(src),
                        "-map", "0:a:0", "-vn", "-ac", "2", "-q:a", "3", "-c:a", "vorbis",
                        "-strict", "-2", str(tmp)], check=True)
        tmp.replace(dst)
        if src != dst:
            renames[str(src.relative_to(RES))] = str(dst.relative_to(RES))
            src.unlink()
    xmls = [RES / "Unit" / "Ninja" / hero / f"{hero}.xml" for hero in HEROES]
    xmls += [RES / "Unit" / kind / f"{name}.xml" for name, kind in ENTITIES.items()]
    xmls.append(audio / "list.xml")
    target_paths = {renames.get(str(p.relative_to(RES)), str(p.relative_to(RES))) for p in files}
    for xml in xmls:
        text = xml.read_text(encoding="utf-8")
        new = text
        for old, replacement in renames.items():
            new = new.replace(old, replacement).replace(old.replace("/", "\\"), replacement.replace("/", "\\"))
        if xml == audio / "list.xml":
            seen = set()

            def _deduplicate(m):
                path = ET.fromstring(m.group(0))
                normalized = (path.text or "").strip().replace("\\", "/")
                if normalized not in target_paths:
                    return m.group(0)
                key = (path.get("src"), normalized)
                if key in seen:
                    return ""
                seen.add(key)
                return m.group(0)

            new = re.sub(r"<path\b[^>]*>[^<]*</path>", _deduplicate, new)
        if text != new:
            xml.write_text(new, encoding="utf-8")


def trim(im):
    bb = im.getbbox()
    return im.crop(bb) if bb else im


def fit(im, w, h, align="center"):
    s = min(w / im.width, h / im.height)
    nw, nh = max(1, round(im.width * s)), max(1, round(im.height * s))
    scaled = im.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    x = (w - nw) // 2 if align == "center" else w - nw
    canvas.paste(scaled, (x, (h - nh) // 2))
    return canvas


def norm_font(im, height=58, min_w=140):
    nw = max(1, round(im.width * (height / im.height)))
    scaled = im.resize((nw, height), Image.LANCZOS)
    canvas = Image.new("RGBA", (max(min_w, nw), height), (0, 0, 0, 0))
    canvas.paste(scaled, ((canvas.width - nw) // 2, 0))
    return canvas


def norm_half(im):
    if im.height >= 180:
        return im
    scale = 196 / im.height
    return im.resize((round(im.width * scale), 196), Image.LANCZOS)


def build_skill_help(hero):
    font = ImageFont.truetype("/System/Library/Fonts/Supplemental/Arial.ttf", 13)
    width = 420
    measure = ImageDraw.Draw(Image.new("RGBA", (1, 1)))
    for index, description in enumerate(SKILL_HELP[hero], 1):
        lines, line = [], ""
        for word in description.split():
            candidate = f"{line} {word}".strip()
            if line and measure.textbbox((0, 0), candidate, font=font)[2] > width - 16:
                lines.append(line)
                line = word
            else:
                line = candidate
        lines.append(line)
        panel = Image.new("RGBA", (width, 32), (38, 65, 49, 255))
        draw = ImageDraw.Draw(panel)
        y = (32 - 14 * len(lines)) // 2
        for line in lines:
            draw.text((8, y), line, font=font, fill=(255, 255, 255, 255), stroke_width=1,
                      stroke_fill=(0, 0, 0, 255))
            y += 14
        dst = RES / "Record" / f"{hero}_label{index}.png"
        panel.save(dst, "PNG")
    log(f"  [UI] {hero}: five skill help panels")


def build_ui(hero):
    sel = SLICED / "Select"
    ui = SLICED / "UI"
    out = {
        "select": (sel / f"{hero}_select.png", RES / "Select" / f"{hero}_select.png", None),
        "half": (sel / f"{hero}_half.png", RES / "Select" / f"{hero}_half.png", lambda im: norm_half(im)),
        "font": (sel / f"{hero}_font.png", RES / "Select" / f"{hero}_font.png", lambda im: norm_font(im)),
        "avatar": (ui / f"{hero}_avator.png", RES / "UI" / f"{hero}_avatar.png",
                   lambda im: fit(trim(im), 100, 88)),
        "record": (SLICED / "Record" / f"{hero}_full.png", RES / "Record" / f"{hero}_full.png",
                   lambda im: fit(im, 232, 205, "right")),
        "small": (SLICED / "Result" / f"{hero}_small.png", RES / "Result" / f"{hero}_small.png", None),
        "rp": (SLICED / "Report" / f"{hero}_chiyan.png", RES / "Report" / f"{hero}_rp.png", None),
    }
    cutin_src = SLICED / "Ougis2" / f"{hero}_CutIn.png"
    if not cutin_src.exists():
        cutin_src = SLICED / "Record" / f"{hero}_full.png"  # user rule: fall back to Record Full
    out["cutin"] = (cutin_src, RES / "Ougis" / f"{hero}_CutIn.png", lambda im: fit(im, 200, 200))

    for label, (src, dst, fn) in out.items():
        if not src.exists():
            log(f"  [UI] MISSING {label}: {src}")
            continue
        im = Image.open(src).convert("RGBA")
        if fn:
            im = fn(im)
        dst.parent.mkdir(parents=True, exist_ok=True)
        im.save(dst, "PNG")
        log(f"  [UI] {dst.relative_to(RES)} {im.width}x{im.height}")

    for n in range(1, 6):
        src = ui / f"{hero}_skill{n}.png"
        dst = RES / "UI" / f"{hero}_skill{n}.png"
        if src.exists():
            shutil.copyfile(src, dst)
    rpf = build_rpf(hero)
    rpf_path = RES / "Report" / f"{hero}_rpf.png"
    rpf_path.parent.mkdir(parents=True, exist_ok=True)
    rpf.save(rpf_path, "PNG")
    log(f"  [UI] {rpf_path.relative_to(RES)} {rpf.width}x{rpf.height}")


def main():
    if not EXT.exists():
        print(f"[INFO] Source directory {EXT} not found. Batch-1 heroes have already been imported into Resources/.")
        return 0
    collisions = project_frame_index(HEROES)
    for hero in HEROES:
        log(f"=== {hero} ===")
        hero_dir = RES / "Unit" / "Ninja" / hero
        hero_dir.mkdir(parents=True, exist_ok=True)

        renames = dict(FRAME_RENAMES.get(hero, {}))
        rename = {k: v for k, v in renames.items()}
        drop = DROP_FRAMES.get(hero)

        frames = collect_frames(hero, hero, rename, drop, True)
        renamed = [f for f in frames if f["name"] in renames.values()]
        clash = sorted(k for k in (f["name"] for f in frames) if k in collisions)
        if clash:
            raise SystemExit(f"[ERR] {hero}: unresolved frame collisions {clash[:8]}")
        pack(frames, hero_dir, hero)
        log(f"  [FRAMES] {len(frames)} total, renamed={len(renamed)}")

        # summon/bullet atlases are packed as their own sheets inside the hero folder
        # and loaded/unloaded together with the hero (see LoadLayer.cpp).
        for extra in EXTRA_ATLAS.get(hero, []):
            extra_frames = collect_frames(hero, extra, None, None, True)
            clash = sorted(k for k in (f["name"] for f in extra_frames) if k in collisions)
            if clash:
                raise SystemExit(f"[ERR] {hero}/{extra}: frame collisions {clash[:8]}")
            if extra_frames:
                pack(extra_frames, hero_dir, f"{hero}_Skill2")
                log(f"  [FRAMES] {extra}: {len(extra_frames)}")

        if hero not in SKILL_SHEET_SKIP:
            skill_frames = collect_frames(hero, f"{hero}_Skill", None, None, True)
            if skill_frames:
                pack(skill_frames, hero_dir, f"{hero}_Skill")

        sounds = SOUND_MAP.get(hero, {})
        process_xml(APK / "Unit" / "Ninja" / hero / f"{hero}.xml",
                    hero_dir / f"{hero}.xml", hero, renames, sounds)

        build_ui(hero)
        build_skill_help(hero)
        entries = copy_audio(hero)
        register_audio(entries)

    # entity XMLs (frames already packed into the owning hero sheets)
    for name, kind in ENTITIES.items():
        src = APK / "Unit" / kind / f"{name}.xml"
        if not src.is_file():
            raise FileNotFoundError(f"Missing required entity: {src}")
        renames = {"Blank": "Shisui_Blank"} if name in {"Kotoamatsukami", "Kotoamatsukami1"} else {}
        process_xml(src, RES / "Unit" / kind / f"{name}.xml", name, renames, SOUND_MAP.get(name, {}))

    normalize_audio()
    log("Done.")


if __name__ == "__main__":
    main()
