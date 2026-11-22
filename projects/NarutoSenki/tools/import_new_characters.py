#!/usr/bin/env python3
"""
Import new characters / sprite replacements into NarutoSenki-Blacksoul.

Sources:
  - v1.27 beta4 server asset cache (Anko, Anko3, Kabuto, Kurenai)
  - "Naruto Senki PACK Sprite v1 / 5 Kage" mod pack (Hashirama, SageHashirama, Ay, Mei, Onoki)
    (its SasukeRinnegan sprite replacement was rolled back; the original sprites are kept)

Run afterwards: tools/generate_hero_ui.py (icons + name plates), tools/generate_select_cards.py,
tools/compress_hero_audio.py (the pack audio is raw PCM), then repack sheets > 2048 px.

What it does per character:
  * converts legacy unit XML (<animation>/<frameName>/<eventName>/...) to the engine format
    (<unit>/<f>/<e>/...), because KTools::readXMLToArray reads the first attribute of every
    non-<f> frame node and crashes on attribute-less <frameName> nodes
  * renames frame prefixes (Jugo_ -> Hashirama_, ...) in plists and XMLs, strips ".png" from keys
  * renames frames that would collide with frames already present in Resources (the
    SpriteFrameCache is global: unloading one character would otherwise delete the other's frames)
  * drops duplicate frame keys inside one character family (first plist wins)
  * fixes known typos (setInvicible, setMon2, Kabuto skill05 "setSound c_hit")
  * removes setTransform events for units that have no transform target registered in
    CharacterRegistry (CharacterBase::setTransform removes the "acceptAttack" observer first and
    only Hero::setID re-adds it, so a target-less transform makes the unit immune to damage)
  * copies audio, remapping references to files that do not exist
  * copies UI art from _cropped_portraits

Usage:
  python3 tools/import_new_characters.py            # import everything
  python3 tools/import_new_characters.py --dry-run  # report only
"""

import argparse
import io
import plistlib
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RES = PROJECT_ROOT / "Resources"
NARSEN = PROJECT_ROOT.parent.parent.parent  # /Users/.../NARSEN
RAW = NARSEN / "raw_assets"
SRV = RAW / "v1.27_beta4_assetcache" / "assetcache"
SRV_EL = SRV / "Element"
SRV_AUDIO = [RAW / "extracted_v1.27_beta4" / "assets" / "Audio", SRV / "Audio"]
KAGE = RAW / "custom_sprites" / "Naruto Senki PACK Sprite v1" / "5 Kage"
PORTRAITS = KAGE / "_cropped_portraits"

# Event keys handled by CharacterBase::createAnimation (anything else is silently ignored).
SUPPORTED_EVENTS = set(
    "setActionResume setActionResume2 setAttackBox setBuff setBullet setCharge setChargeB setClone "
    "setCommand setDMon setDSound setDelay setDetonation setFlipped setFont setJump setMon "
    "setMonAttack setMove setOugis setShadow setSkillEffect setSound setTransform setTrap stopFall "
    "stopJump".split()
)
SUPPORTED_COMMANDS = set(
    "addHP setInvincible setGainCKR reInvincible setInvisible reInvisible setTransport2 setTransport "
    "reTransport setDead findTarget setRevive setTrade addExtern pauseJump setCounter".split()
)

DRY_RUN = False
REPORT = []


def log(msg):
    print(msg)
    REPORT.append(msg)


# --------------------------------------------------------------------------------------------
# plist helpers
# --------------------------------------------------------------------------------------------

def load_plist(path: Path) -> dict:
    content = path.read_bytes()
    if b"<?xml" not in content[:60]:
        content = (
            b'<?xml version="1.0" encoding="UTF-8"?>\n'
            b'<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" '
            b'"http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n' + content
        )
    return plistlib.load(io.BytesIO(content))


def strip_png(name: str) -> str:
    name = name.strip()
    return name[:-4] if name.endswith(".png") else name


def existing_frame_owners(exclude_dirs) -> dict:
    """frame name -> plist path, for every plist currently in Resources (minus excluded dirs)."""
    owners = {}
    exclude = [str(RES / d) for d in exclude_dirs]
    for p in RES.rglob("*.plist"):
        sp = str(p)
        if any(sp.startswith(e + "/") or sp == e for e in exclude):
            continue
        if ".backup." in p.name:
            continue
        try:
            frames = load_plist(p).get("frames", {})
        except Exception:
            continue  # some legacy plists are binary/invalid; they are not hero sheets
        for k in frames:
            owners.setdefault(strip_png(k), str(p.relative_to(RES)))
    return owners


# --------------------------------------------------------------------------------------------
# XML conversion
# --------------------------------------------------------------------------------------------

def legacy_to_engine_xml(text: str) -> str:
    # strip "// comment" lines some modders put between tags
    text = re.sub(r"(?m)^[ \t]*//[^\n]*\n", "", text)
    text = re.sub(r"<animation>", "<unit>", text)
    text = re.sub(r"</animation>", "</unit>", text)
    text = re.sub(r'<action\s+value="', '<action name="', text)
    text = re.sub(r"<date>", "<data>", text)
    text = re.sub(r"</date>", "</data>", text)
    text = re.sub(r'<coldName\s+type="coldDown">', '<p type="cd">', text)
    text = re.sub(r"</coldName>", "</p>", text)
    text = re.sub(r"<dateName\s+", "<p ", text)
    text = re.sub(r"</dateName>", "</p>", text)
    text = re.sub(r"<frameName>", "<f>", text)
    text = re.sub(r"</frameName>", "</f>", text)
    text = re.sub(r"<eventName\s+", "<e ", text)
    text = re.sub(r"</eventName>", "</e>", text)
    return text


def convert_xml(src: Path, dst: Path, *, frame_fn, idle_type=None, sound_map=None, mon_map=None,
                bullet_map=None, strip_transform=False, extra=None, label=""):
    text = src.read_text(encoding="utf-8", errors="replace")
    text = legacy_to_engine_xml(text)

    # frames: strip .png + rename
    def _f(m):
        return f"<f>{frame_fn(strip_png(m.group(1)))}</f>"

    text = re.sub(r"<f>\s*([^<]*?)\s*</f>", _f, text)

    # known event / command typos
    text = text.replace('type="setMon2"', 'type="setMon"')
    text = re.sub(r'(<e type="setCommand">)\s*setInvicible\s*<', r"\1setInvincible<", text)
    text = re.sub(r'(<e type="setCommand">)\s*reInvicible\s*<', r"\1reInvincible<", text)

    if sound_map:
        def _s(m):
            path = m.group(2).strip()
            for old, new in sound_map.items():
                if path == old or (old.endswith("/") and path.startswith(old)):
                    path = new + path[len(old):] if old.endswith("/") else new
                    break
            return f'{m.group(1)}{path}<'
        text = re.sub(r'(<e type="set(?:D)?Sound">)([^<]*)<', _s, text)

    for key, mapping in (("setMon", mon_map), ("setDMon", mon_map), ("setBullet", bullet_map)):
        if mapping:
            for old, new in mapping.items():
                text = re.sub(rf'(<e type="{key}">)\s*{re.escape(old)}\s*<', rf"\g<1>{new}<", text)

    if strip_transform:
        n = len(re.findall(r'<e type="setTransform">', text))
        text = re.sub(r'[ \t]*<e type="setTransform">[^<]*</e>[ \t]*\n?', "", text)
        if n:
            log(f"  [{label}] removed {n} setTransform event(s) (no transform target registered)")

    # setCounter is Hidan's ritual command: with no own summon within 40px it deals up to 2000 damage
    # to the caster per call (CommandSystem.hpp). The packs sprinkle it into Anko3 skill04/05 (~8000 self
    # damage per combo) and as leading junk in Mei's nAttack, so drop it for every imported unit.
    n = len(re.findall(r'<e type="setCommand">\s*setCounter\s*</e>', text))
    if n:
        text = re.sub(r'[ \t]*<e type="setCommand">\s*setCounter\s*</e>[ \t]*\n?', "", text)
        log(f"  [{label}] removed {n} setCounter event(s) (self-damage without a nearby summon)")

    if idle_type:
        # first attackType inside the Idle action is the unit name
        text = re.sub(r'(<action name="Idle">.*?<p type="attackType">)[^<]*(</p>)',
                      rf"\g<1>{idle_type}\g<2>", text, count=1, flags=re.S)

    if extra:
        text = extra(text)

    validate_xml(text, label or dst.name)
    if not DRY_RUN:
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_text(text, encoding="utf-8")
    return text


def validate_xml(text: str, label: str):
    root = ET.fromstring(text.encode("utf-8"))
    if root.tag != "unit":
        raise SystemExit(f"[{label}] root is <{root.tag}>, expected <unit>")
    for action in root:
        if action.tag != "action" or "name" not in action.attrib:
            raise SystemExit(f"[{label}] bad action node <{action.tag} {action.attrib}>")
        for node in action:
            for child in node:
                if node.tag == "frame" and child.tag != "f" and not child.attrib:
                    raise SystemExit(f"[{label}] frame child <{child.tag}> has no attribute")
                if node.tag != "frame" and not child.attrib:
                    raise SystemExit(f"[{label}] data child <{child.tag}> has no attribute")
                if node.tag == "frame" and child.tag == "e":
                    key = child.attrib.get("type", "")
                    val = (child.text or "").strip()
                    if key not in SUPPORTED_EVENTS:
                        log(f"  [{label}] WARN unsupported event '{key}' ({val}) - ignored by engine")
                    if key == "setCommand" and val not in SUPPORTED_COMMANDS:
                        log(f"  [{label}] WARN unknown command '{val}' - CommandSystem logs an error")


def xml_frames(text: str):
    return set(re.findall(r"<f>([^<]*)</f>", text))


def xml_sounds(text: str):
    return set(s.strip() for s in re.findall(r'<e type="set(?:D)?Sound">([^<]*)<', text))


# --------------------------------------------------------------------------------------------
# Family import (one playable + its transform forms + summons share one frame namespace)
# --------------------------------------------------------------------------------------------

class Family:
    def __init__(self, name, prefix_map, sheets, xmls, protect_prefixes, replace_dirs=()):
        self.name = name
        self.prefix_map = prefix_map            # {"Jugo_": "Hashirama_"}
        self.sheets = sheets                    # [(src_plist, src_png, dst_dir_rel, dst_stem, owner_hero)]
        self.xmls = xmls                        # [dict(src=..., dst=..., **convert_xml kwargs)]
        self.protect_prefixes = protect_prefixes  # frames starting with these are "ours"
        self.replace_dirs = replace_dirs        # Resources dirs this family replaces (ignored for collisions)
        self.rename = {}                        # full-name renames for collisions

    def frame_fn(self, name):
        for old, new in self.prefix_map.items():
            if name.startswith(old):
                name = new + name[len(old):]
                break
        return self.rename.get(name, name)

    def run(self, owners):
        # pass 1: compute final keys, collisions, duplicates
        seen = {}
        plans = []
        for src_plist, src_png, dst_dir, dst_stem, owner in self.sheets:
            data = load_plist(src_plist)
            frames = data.get("frames", {})
            keys = []
            for k in frames:
                nk = self.frame_fn(strip_png(k))
                if not nk.startswith(tuple(self.protect_prefixes)) and nk in owners:
                    renamed = f"{owner}_{nk}"
                    self.rename[nk] = renamed
                    log(f"  [{self.name}] frame '{nk}' collides with {owners[nk]} -> '{renamed}'")
                keys.append((k, nk))
            plans.append((src_plist, src_png, dst_dir, dst_stem, owner, data, keys))

        written_keys = set()
        for src_plist, src_png, dst_dir, dst_stem, owner, data, keys in plans:
            frames = data["frames"]
            new_frames = {}
            dropped = 0
            for k, nk in keys:
                nk = self.rename.get(nk, nk)
                if nk in seen:
                    dropped += 1
                    continue
                seen[nk] = dst_stem
                new_frames[nk] = frames[k]
            data["frames"] = new_frames
            meta = data.setdefault("metadata", {})
            meta["textureFileName"] = f"{dst_stem}.png"
            meta["realTextureFileName"] = f"{dst_stem}.png"
            out_dir = RES / dst_dir
            log(f"  [{self.name}] {src_plist.name} -> {dst_dir}/{dst_stem}.plist "
                f"({len(new_frames)} frames{', dropped %d duplicate' % dropped if dropped else ''})")
            if not DRY_RUN:
                out_dir.mkdir(parents=True, exist_ok=True)
                with open(out_dir / f"{dst_stem}.plist", "wb") as fh:
                    plistlib.dump(data, fh)
                shutil.copy2(src_png, out_dir / f"{dst_stem}.png")
            written_keys |= set(new_frames)

        # pass 2: XMLs
        all_refs = set()
        for spec in self.xmls:
            spec = dict(spec)
            src, dst = spec.pop("src"), spec.pop("dst")
            text = convert_xml(src, RES / dst, frame_fn=self.frame_fn, label=f"{self.name}:{Path(dst).name}",
                               **spec)
            refs = xml_frames(text)
            all_refs |= refs
            log(f"  [{self.name}] {src.name} -> {dst} ({len(refs)} frame refs)")

        missing = sorted(r for r in all_refs if r not in written_keys and r not in owners)
        if missing:
            log(f"  [{self.name}] WARN {len(missing)} referenced frame(s) not found in any sheet: {missing[:10]}")
        return written_keys


# --------------------------------------------------------------------------------------------
# Audio / UI copying
# --------------------------------------------------------------------------------------------

def copy_file(src: Path, dst: Path, overwrite=True):
    if not src.exists():
        log(f"  WARN missing source {src}")
        return False
    if dst.exists() and not overwrite:
        return False
    if not DRY_RUN:
        dst.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(src, dst)
    return True


def copy_tree(src_dir: Path, dst_dir: Path):
    n = 0
    for f in sorted(src_dir.glob("*")):
        if f.is_file() and not f.name.startswith("."):
            n += copy_file(f, dst_dir / f.name)
    log(f"  audio {src_dir.relative_to(RAW)} -> {dst_dir.relative_to(RES)} ({n} files)")


def to_ogg(src: Path, dst: Path):
    if DRY_RUN:
        return
    dst.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(src), "-ac", "2", "-c:a", "vorbis",
                    "-strict", "-2", str(dst)], check=True)
    log(f"  audio {src.name} -> {dst.relative_to(RES)} (converted to ogg)")


def ensure_sounds(texts, search_roots):
    """Copy referenced sounds (e.g. Audio/Effect/*.ogg) that exist in a source but not in Resources."""
    for text in texts:
        for s in sorted(xml_sounds(text)):
            if not s.startswith("Audio/") or (RES / s).exists():
                continue
            for root in search_roots:  # every root is an "Audio" directory
                cand = root / s.split("/", 1)[1]
                if cand.exists():
                    copy_file(cand, RES / s, overwrite=False)
                    log(f"  audio + {s}")
                    break
            else:
                if not DRY_RUN:
                    log(f"  WARN sound not available anywhere: {s}")


UI_SUBDIRS = {
    "UI": ["_avatar.png"],
    "Select": ["_select.png", "_half.png"],
    "Record": ["_full.png"],
    "Ougis": ["_CutIn.png"],
    "Report": ["_rp.png", "_rpf.png"],
    "Result": ["_small.png"],
}


def copy_ui(hero):
    n = 0
    for sub, suffixes in UI_SUBDIRS.items():
        for suf in suffixes:
            n += copy_file(PORTRAITS / sub / f"{hero}{suf}", RES / sub / f"{hero}{suf}")
    log(f"  UI art for {hero}: {n} files")


# --------------------------------------------------------------------------------------------
# Character specs
# --------------------------------------------------------------------------------------------

def main():
    global DRY_RUN
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()
    DRY_RUN = args.dry_run

    N = "Unit/Ninja"
    H = KAGE / "Hashirama"

    # Frames already in Resources (the imported heroes' own folders don't count).
    owners = existing_frame_owners([f"{N}/{h}" for h in (
        "Anko", "Anko3", "Kabuto", "Kurenai", "Hashirama", "SageHashirama", "Ay", "Mei", "Onoki")])

    def add_owned(keys, plist):
        for k in keys:
            owners.setdefault(k, plist)

    # ---------------- Anko ----------------
    log("== Anko")
    fam = Family("Anko", {}, [(SRV_EL / "Anko/Anko.plist", SRV_EL / "Anko/Anko.png", f"{N}/Anko", "Anko", "Anko")],
                 [dict(src=SRV_EL / "Anko/Anko.xml", dst=f"{N}/Anko/Anko.xml", idle_type="Anko",
                       sound_map={"Audio/Anko/Anko_dead.ogg": "Audio/Anko/Anko_Hurt.ogg"},
                       strip_transform=True)],  # no Anko -> Anko3 transform (removed on request)
                 ["Anko_"])
    add_owned(fam.run(owners), "Anko")

    # ---------------- Anko3 (former transform of Anko, assets kept but unused) ----------------
    log("== Anko3")
    fam = Family("Anko3", {"Anko_": "Anko3_"},
                 [(SRV_EL / "Anko3/Anko.plist", SRV_EL / "Anko3/Anko.png", f"{N}/Anko3", "Anko3", "Anko3"),
                  (SRV_EL / "Skills/Anko3_Skill.plist", SRV_EL / "Skills/Anko3_Skill.png", f"{N}/Anko3",
                   "Anko3_Skill", "Anko3")],
                 [dict(src=SRV_EL / "Anko3/Anko.xml", dst=f"{N}/Anko3/Anko3.xml", idle_type="Anko3",
                       sound_map={"Audio/Anko3/Anko_dead.ogg": "Audio/Anko3/Anko_hurt.ogg"},
                       strip_transform=True),
                  dict(src=SRV_EL / "Monster/AnkoSnake.xml", dst="Unit/Mon/AnkoSnake.xml")],
                 ["Anko3_", "AnkoSnake_"])
    add_owned(fam.run(owners), "Anko3")

    # ---------------- Kabuto ----------------
    log("== Kabuto")

    def kabuto_fix(t):
        # server typo inside skill05: a hit-box event was exported as setSound
        n = len(re.findall(r'<e type="setSound">\s*c_hit\s*</e>', t))
        if n:
            log(f"  [Kabuto] fixed {n}x <e type=\"setSound\">c_hit</e> -> setAttackBox")
        return re.sub(r'<e type="setSound">\s*c_hit\s*</e>', '<e type="setAttackBox">c_hit</e>', t)

    fam = Family("Kabuto", {},
                 [(SRV_EL / "Kabuto/Kabuto.plist", SRV_EL / "Kabuto/Kabuto.png", f"{N}/Kabuto", "Kabuto", "Kabuto"),
                  (SRV_EL / "Skills/Kabuto_Skill.plist", SRV_EL / "Skills/Kabuto_Skill.png", f"{N}/Kabuto",
                   "Kabuto_Skill", "Kabuto")],
                 [dict(src=SRV_EL / "Kabuto/Kabuto.xml", dst=f"{N}/Kabuto/Kabuto.xml", idle_type="Kabuto",
                       strip_transform=True, extra=kabuto_fix)],
                 ["Kabuto_"])
    add_owned(fam.run(owners), "Kabuto")

    # ---------------- Kurenai ----------------
    log("== Kurenai")
    # Kurenai2.plist carries exactly the same 79 frame names as Kurenai.plist (alternate skin),
    # so only the default sheet is imported.
    fam = Family("Kurenai", {},
                 [(SRV_EL / "Kurenai/Kurenai.plist", SRV_EL / "Kurenai/Kurenai.png", f"{N}/Kurenai", "Kurenai",
                   "Kurenai")],
                 [dict(src=SRV_EL / "Kurenai/Kurenai.xml", dst=f"{N}/Kurenai/Kurenai.xml", idle_type="Kurenai",
                       strip_transform=True)],
                 ["Kurenai_"])
    add_owned(fam.run(owners), "Kurenai")

    # server audio
    for hero in ("Anko", "Anko3", "Kurenai"):
        copy_tree(SRV_AUDIO[0] / hero, RES / "Audio" / hero)
    for hero in ("Anko", "Kabuto", "Kurenai"):
        copy_file(SRV_AUDIO[0] / "Intro" / f"{hero}.ogg", RES / "Audio/Intro" / f"{hero}.ogg")
    copy_file(SRV_AUDIO[0] / "Ougis/Anko_ougis.ogg", RES / "Audio/Ougis/Anko_ougis.ogg")
    copy_file(SRV_AUDIO[0] / "Ougis/Kurenai_ougis.ogg", RES / "Audio/Ougis/Kurenai_ougis.ogg")
    to_ogg(SRV_AUDIO[0] / "Ougis/Anko3_ougis.mp3", RES / "Audio/Ougis/Anko3_ougis.ogg")

    # ---------------- Hashirama + SageHashirama ----------------
    log("== Hashirama / SageHashirama")
    hmap = {"Jugo_": "Hashirama_", "Kimimaro_": "SageHashirama_"}
    hsound = {"Audio/Effect/damage_b.ogg": "Audio/Effect/damage_l.ogg"}
    fam = Family("Hashirama", hmap,
                 [(H / "Element/Jugo/Jugo.plist", H / "Element/Jugo/Jugo.png", f"{N}/Hashirama", "Hashirama",
                   "Hashirama"),
                  (H / "Element/Skills/Jugo_Skill.plist", H / "Element/Skills/Jugo_Skill.png", f"{N}/Hashirama",
                   "Hashirama_Skill", "Hashirama"),
                  (H / "Element/Kimimaro/Kimimaro.plist", H / "Element/Kimimaro/Kimimaro.png",
                   f"{N}/SageHashirama", "SageHashirama", "SageHashirama")],
                 [dict(src=H / "Element/Jugo/Jugo.xml", dst=f"{N}/Hashirama/Hashirama.xml", idle_type="Hashirama",
                       sound_map=hsound),
                  dict(src=H / "Element/Kimimaro/Kimimaro.xml", dst=f"{N}/SageHashirama/SageHashirama.xml",
                       idle_type="SageHashirama", sound_map=hsound, strip_transform=True),
                  dict(src=H / "Element/Monster/明神门.xml", dst="Unit/Mon/明神门.xml"),
                  dict(src=H / "Element/Bullet/柱间伤害.xml", dst="Unit/Projectile/柱间伤害.xml"),
                  dict(src=H / "Element/Bullet/柱间伤害2.xml", dst="Unit/Projectile/柱间伤害2.xml"),
                  dict(src=H / "Element/Bullet/Audio_Hashirama.xml", dst="Unit/Projectile/Audio_Hashirama.xml"),
                  dict(src=H / "Element/Bullet/Audio_Effect.xml", dst="Unit/Projectile/Audio_Effect.xml")],
                 ["Hashirama_", "SageHashirama_"])
    add_owned(fam.run(owners), "Hashirama")
    copy_tree(H / "Audio/柱间", RES / "Audio/柱间")
    for f in (H / "Audio/Effect").glob("*.ogg"):
        if copy_file(f, RES / "Audio/Effect" / f.name, overwrite=False):
            log(f"  audio + Audio/Effect/{f.name}")
    copy_file(H / "Audio/Intro/Jugo.ogg", RES / "Audio/Intro/Hashirama.ogg")
    copy_file(H / "Audio/Ougis/Jugo_ougis.ogg", RES / "Audio/Ougis/Hashirama_ougis.ogg")
    copy_file(H / "Audio/Ougis/Kimimaro_ougis.ogg", RES / "Audio/Ougis/SageHashirama_ougis.ogg")

    # ---------------- Ay (Raikage, from Lee) ----------------
    log("== Ay")
    R = KAGE / "Raikage"
    fam = Family("Ay", {"Lee_": "Ay_"},
                 [(R / "Lee/Lee.plist", R / "Lee/Ay.png", f"{N}/Ay", "Ay", "Ay")],
                 [dict(src=R / "Lee/Lee.xml", dst=f"{N}/Ay/Ay.xml", idle_type="Ay", strip_transform=True)],
                 ["Ay_"])
    add_owned(fam.run(owners), "Ay")
    copy_tree(R / "Audio/Ay", RES / "Audio/Ay")
    copy_file(R / "Audio/Intro/Lee.ogg", RES / "Audio/Intro/Ay.ogg")
    copy_file(R / "Audio/Ougis/Lee_ougis.ogg", RES / "Audio/Ougis/Ay_ougis.ogg")

    # ---------------- Mei (from Neji) ----------------
    log("== Mei")
    M = KAGE / "Mei"
    # Resources/Unit/Mon/Hasan.xml already belongs to Neji -> Mei gets her own "MeiHasan" summon.
    fam = Family("Mei", {"Neji_": "Mei_"},
                 [(M / "Neji/Neji.plist", M / "Neji/Mei.png", f"{N}/Mei", "Mei", "Mei"),
                  (M / "Skill/Neji_Skill.plist", M / "Skill/Neji_Skill.png", f"{N}/Mei", "Mei_Skill", "Mei")],
                 [dict(src=M / "Neji/Neji.xml", dst=f"{N}/Mei/Mei.xml", idle_type="Mei",
                       mon_map={"Hasan": "MeiHasan"}, strip_transform=True),
                  dict(src=M / "Monster/Hasan.xml", dst="Unit/Mon/MeiHasan.xml", idle_type="MeiHasan")],
                 ["Mei_"])
    add_owned(fam.run(owners), "Mei")
    copy_tree(M / "Audio/Mei", RES / "Audio/Mei")
    copy_file(M / "Audio/Intro/Neji.ogg", RES / "Audio/Intro/Mei.ogg")
    copy_file(M / "Audio/Ougis/Neji_ougis.ogg", RES / "Audio/Ougis/Mei_ougis.ogg")

    # ---------------- Onoki (from Konan) ----------------
    log("== Onoki")
    O = KAGE / "Onoki"
    mon_name = "OnokiRain" if (RES / "Unit/Mon/PaperRain.xml").exists() else "PaperRain"
    osound = {"Audio/Konan/": "Audio/Onoki/"}
    fam = Family("Onoki", {"Konan_": "Onoki_"},
                 [(O / "Konan/Konan.plist", O / "Konan/Konan.png", f"{N}/Onoki", "Onoki", "Onoki"),
                  (O / "Skills/Konan_Skill.plist", O / "Skills/Konan_Skill.png", f"{N}/Onoki", "Onoki_Skill",
                   "Onoki")],
                 [dict(src=O / "Konan/Konan.xml", dst=f"{N}/Onoki/Onoki.xml", idle_type="Onoki",
                       sound_map=osound, mon_map={"PaperRain": mon_name}, strip_transform=True),
                  dict(src=O / "Monster/PaperRain.xml", dst=f"Unit/Mon/{mon_name}.xml", idle_type=mon_name,
                       sound_map=osound)],
                 ["Onoki_"])
    add_owned(fam.run(owners), "Onoki")
    copy_tree(O / "Audio/Konan", RES / "Audio/Onoki")
    copy_file(O / "Audio/Intro/intro.ogg", RES / "Audio/Intro/Onoki.ogg")
    copy_file(O / "Audio/Ougis/Ougis.ogg", RES / "Audio/Ougis/Onoki_ougis.ogg")

    # SasukeRinnegan keeps its original sprites: the 5 Kage RinneganSasuke replacement was rolled back
    # on request (archived in backups/sasuke_rinnegan_5kage_*), so it is no longer imported.
    S = KAGE / "Sasuke Rinnegan"

    # ---------------- shared Effect sounds referenced by new XMLs ----------------
    log("== shared sounds")
    texts = []
    for p in [f"{N}/{h}/{h}.xml" for h in ("Anko", "Anko3", "Kabuto", "Kurenai", "Hashirama", "SageHashirama",
                                            "Ay", "Mei", "Onoki")] + [
              "Unit/Mon/AnkoSnake.xml", "Unit/Mon/明神门.xml", "Unit/Mon/MeiHasan.xml", f"Unit/Mon/{mon_name}.xml",
              "Unit/Projectile/柱间伤害.xml"]:
        if (RES / p).exists():
            texts.append((RES / p).read_text(encoding="utf-8"))
    ensure_sounds(texts, SRV_AUDIO + [H / "Audio", S / "Audio"])

    # ---------------- UI art ----------------
    log("== UI art")
    for hero in ("Anko", "Anko3", "Kabuto", "Kurenai", "Hashirama", "SageHashirama", "Ay", "Mei", "Onoki"):
        copy_ui(hero)

    print("\nDone." + (" (dry run)" if DRY_RUN else ""))


def add_transform_at_end(text: str, action: str) -> str:
    """Append <e type="setTransform">40</e> as the last event of the given action (if absent)."""
    m = re.search(rf'(<action name="{action}">.*?)(\n[ \t]*</frame>)', text, flags=re.S)
    if not m:
        raise SystemExit(f"action {action} not found for setTransform")
    if 'type="setTransform"' in m.group(1):
        return text
    log(f"  [Anko] added setTransform at end of {action}")
    return text[:m.end(1)] + '\n\t\t\t<e type="setTransform">40</e>' + text[m.end(1):]


if __name__ == "__main__":
    sys.exit(main())
