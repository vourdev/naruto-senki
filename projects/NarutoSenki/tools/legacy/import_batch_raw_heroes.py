#!/usr/bin/env python3
"""
Import 8 official heroes from Naruto Senki v1.27 beta 4 raw assets:
  - Danzo (+ DanzoAwakened)
  - Fu
  - Torune
  - Jirobo
  - Kidomaru
  - Sakon&Ukon
  - Tayuya
  - Zetsu

Actions:
  1. Decodes encrypted CCZp .pvr.ccz texture atlases to clean PNG.
  2. Copies & converts XMLs (<animation> -> <unit>) for characters & summon entities.
  3. Re-maps / fixes missing audio references and registers in Resources/Audio/list.xml.
  4. Copies and normalizes official UI assets (Avatar, Select Card, Half, Font, CutIn, Small, RP, RPF, Skill Icons).
"""

import io
import os
import re
import shutil
import struct
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from PIL import Image, ImageFilter, ImageDraw

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_DIR = TOOLS_DIR.parent
RES = PROJECT_DIR / "Resources"
WORKSPACE_DIR = PROJECT_DIR.parents[2]
RAW_DIR = WORKSPACE_DIR / "raw_assets"

CACHE_DIR = RAW_DIR / "v1.27_beta4_assetcache" / "assetcache"
SLICED_DIR = RAW_DIR / "v1.27_beta4_sliced" / "Sliced_Sprites"
EXTRACTED_DIR = RAW_DIR / "extracted_v1.27_beta4"

sys.path.insert(0, str(TOOLS_DIR))
from extract_sprites import decode_pvr_ccz, load_plist_robust
from make_hero_ui import build_rpf

import plistlib

# Sound mapping for missing / typo files
SOUND_MAP = {
    "Audio/Fu/xzs_hold.ogg": "Audio/Fu/Fu_SkillB_xzs_head.ogg",
    "Audio/Fu/Fu_Adr_Atk101.ogg": "Audio/Fu/Fu_Adr_Atk104_End.ogg",
    "Audio/Torune/Torune_skill2_1.ogg": "Audio/Torune/Torune_skill2.ogg",
    "Audio/Torune/Torune_skill4_1.ogg": "Audio/Torune/Torune_skill4.ogg",
    "Audio/Torune/Torune_skill11.ogg": "Audio/Torune/Torune_skill12.ogg",
    "Audio/Effect/c_damage.ogg": "Audio/Effect/damage_c.ogg",
}

# Monster / Bullet entity mapping
ENTITIES = [
    # Danzo
    ("Monster/Baku.xml", "Unit/Mon/Baku.xml"),
    ("Monster/Taigyoku.xml", "Unit/Mon/Taigyoku.xml"),
    # Fu
    ("Monster/FuKunaiDamage.xml", "Unit/Mon/FuKunaiDamage.xml"),
    ("Monster/FuKunai.xml", "Unit/Mon/FuKunai.xml"),
    ("Monster/Kage2.xml", "Unit/Mon/Kage2.xml"),
    ("Monster/FakeTorune.xml", "Unit/Mon/FakeTorune.xml"),
    ("Monster/FakeTorune.xml", "Unit/Mon/FakeTorune1.xml"),
    ("Bullet/FuWave.xml", "Unit/Projectile/FuWave.xml"),
    ("Bullet/Shintenshin2.xml", "Unit/Projectile/Shintenshin2.xml"),
    # Torune
    ("Monster/Kodoku.xml", "Unit/Mon/Kodoku.xml"),
    # Kidomaru
    ("Monster/Stream.xml", "Unit/Mon/Stream.xml"),
    ("Monster/KidomaruJibaku.xml", "Unit/Mon/KidomaruJibaku.xml"),
    ("Monster/KidomaruJibakuEX.xml", "Unit/Mon/KidomaruJibakuEX.xml"),
    ("Monster/Spiderweb.xml", "Unit/Mon/Spiderweb.xml"),
    ("Monster/Monkey.xml", "Unit/Mon/Monkey.xml"),
    ("Monster/KidomaruTuji2.xml", "Unit/Mon/KidomaruTuji2.xml"),
    ("Monster/KidomaruTuji3.xml", "Unit/Mon/KidomaruTuji3.xml"),
    # Sakon & Ukon
    ("Monster/Punch1.xml", "Unit/Mon/Punch1.xml"),
    ("Monster/FakeUkon.xml", "Unit/Mon/FakeUkon.xml"),
    ("Monster/FakeUkon2.xml", "Unit/Mon/FakeUkon2.xml"),
    ("Monster/CurseMark.xml", "Unit/Mon/CurseMark.xml"),
    ("Monster/Punch.xml", "Unit/Mon/Punch.xml"),
    ("Monster/UkonHead.xml", "Unit/Mon/UkonHead.xml"),
    ("Monster/RedRashomon.xml", "Unit/Mon/RedRashomon.xml"),
    ("Monster/RedRashomon1.xml", "Unit/Mon/RedRashomon1.xml"),
    # Zetsu
    ("Monster/WhiteZetsu.xml", "Unit/Mon/WhiteZetsu.xml"),
    ("Monster/Zetsu1.xml", "Unit/Mon/Zetsu1.xml"),
    ("Monster/Zetsu2.xml", "Unit/Mon/Zetsu2.xml"),
    ("Monster/Zetsu3.xml", "Unit/Mon/Zetsu3.xml"),
    ("Monster/Narikitari.xml", "Unit/Mon/Narikitari.xml"),
]


def log(msg: str):
    print(f"[IMPORT_8] {msg}")


def legacy_to_engine_xml(text: str) -> str:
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
    text = text.replace('type="setMon2"', 'type="setMon"')
    text = text.replace("setInvicible", "setInvincible").replace("reInvicible", "reInvincible")
    return text


def clean_xml_frames_and_sounds(text: str, hero_name: str, frame_rename: dict = None, sound_map: dict = None) -> str:
    frame_rename = frame_rename or {}
    sound_map = sound_map or {}

    # Strip .png from frame names
    def _strip_f(m):
        name = m.group(1).strip()
        if name.lower().endswith(".png"):
            name = name[:-4]
        # Apply renames
        name = frame_rename.get(name, name)
        # In XML, ampersands inside tag text must be &amp;
        name = name.replace("&", "&amp;").replace("&amp;amp;", "&amp;")
        return f"<f>{name}</f>"

    text = re.sub(r"<f>\s*([^<]+?)\s*</f>", _strip_f, text)

    # Specific fix for Torune Idle_04 typo
    text = text.replace("<f>Torune_Idle_04</f>", "<f>Torune_Idle_02</f>")

    # Clean sounds
    for old, new in sound_map.items():
        text = text.replace(old, new)

    # In XML, any ampersand in sound paths must also be &amp;
    text = re.sub(r'<e type="set(?:D)?Sound">\s*([^<]+?)\s*</e>', 
                  lambda m: f'<e type="setSound">{m.group(1).replace("&", "&amp;").replace("&amp;amp;", "&amp;")}</e>', text)

    # Normalize attackType in Idle - must be &amp; for valid XML
    def _norm_attack_type(m):
        raw_type = m.group(1).replace("&amp;", "&").replace("&", "&amp;")
        return f'<p type="attackType">{raw_type}</p>'
    text = re.sub(r'<p type="attackType">\s*([^<]+?)\s*</p>', _norm_attack_type, text)

    return text


def process_spritesheet(src_plist: Path, src_img: Path, dst_plist: Path, dst_png: Path, frame_rename: dict = None):
    frame_rename = frame_rename or {}
    log(f"Processing sheet: {src_plist.name} -> {dst_plist.name}")

    # 1. Decode image if .pvr.ccz
    if src_img.suffix.lower() in (".ccz", ".pvr") or src_img.name.endswith(".pvr.ccz"):
        im = decode_pvr_ccz(src_img)
        if im is None:
            raise ValueError(f"Failed to decode PVR CCZ: {src_img}")
    else:
        im = Image.open(src_img).convert("RGBA")

    # 2. Check dimensions <= 2048
    if im.width > 2048 or im.height > 2048:
        log(f"WARN: Sheet {dst_png.name} is {im.width}x{im.height} (>2048)")

    dst_png.parent.mkdir(parents=True, exist_ok=True)
    im.save(dst_png, "PNG")

    # 3. Load plist, remove 'wm', rename frames, strip .png
    pl = load_plist_robust(src_plist)
    frames = pl.get("frames", {})
    new_frames = {}
    for k, v in frames.items():
        clean_k = k[:-4] if k.lower().endswith(".png") else k
        if clean_k == "wm":
            continue  # drop watermark frame
        new_k = frame_rename.get(clean_k, clean_k)
        new_k = new_k.replace("&amp;", "&")
        new_frames[new_k] = v

    pl["frames"] = new_frames
    meta = pl.setdefault("metadata", {})
    meta["textureFileName"] = dst_png.name
    meta["realTextureFileName"] = dst_png.name
    meta["size"] = f"{{{im.width},{im.height}}}"

    with open(dst_plist, "wb") as f:
        plistlib.dump(pl, f)


def copy_audio_files(hero: str, src_dirs: list):
    dst_dir = RES / "Audio" / hero
    dst_dir.mkdir(parents=True, exist_ok=True)
    copied = []
    for s_dir in src_dirs:
        if s_dir.exists():
            for f in s_dir.glob("*.ogg"):
                dst = dst_dir / f.name
                shutil.copy2(f, dst)
                copied.append(f"Audio/{hero}/{f.name}")
    
    # Also check Intro and Ougis
    for base in [EXTRACTED_DIR / "assets/Audio", CACHE_DIR / "Audio"]:
        intro = base / "Intro" / f"{hero}.ogg"
        if intro.exists():
            dst = RES / "Audio/Intro" / f"{hero}.ogg"
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(intro, dst)
            copied.append(f"Audio/Intro/{hero}.ogg")
        ougis = base / "Ougis" / f"{hero}_ougis.ogg"
        if not ougis.exists() and hero == "Sakon&Ukon":
            ougis = base / "Ougis/Sakon_ougis.ogg"
        if ougis.exists():
            dst = RES / "Audio/Ougis" / f"{hero}_ougis.ogg"
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ougis, dst)
            copied.append(f"Audio/Ougis/{hero}_ougis.ogg")

    log(f"Copied {len(copied)} audio clips for {hero}")
    return copied


def register_audio_list(entries: list):
    list_xml = RES / "Audio" / "list.xml"
    txt = list_xml.read_text(encoding="utf-8")
    existing = set(re.findall(r'<path src="([^"]+)">([^<]+)</path>', txt))
    new_lines = []
    for group, p in entries:
        norm = p.replace("/", "\\")
        if (group, norm) not in existing and (group, p) not in existing:
            new_lines.append(f'\t<path src="{group}">{norm}</path>')
            existing.add((group, norm))

    if new_lines:
        txt = txt.replace("</file>", "\n".join(new_lines) + "\n</file>")
        list_xml.write_text(txt, encoding="utf-8")
        log(f"Registered {len(new_lines)} entries in Audio/list.xml")


def copy_and_normalize_ui(hero: str):
    log(f"Copying and normalizing UI assets for {hero}...")
    sel = SLICED_DIR / "Select"
    ui = SLICED_DIR / "UI"
    rec = SLICED_DIR / "Record"
    res = SLICED_DIR / "Result"
    rep = SLICED_DIR / "Report"
    oug = SLICED_DIR / "Ougis2" if (SLICED_DIR / "Ougis2").exists() else SLICED_DIR / "Ougis"

    # 1. Select Card (35x65)
    src_sel = sel / f"{hero}_select.png"
    dst_sel = RES / "Select" / f"{hero}_select.png"
    if src_sel.exists():
        with Image.open(src_sel) as im:
            if im.size != (35, 65):
                im = im.resize((35, 65), Image.LANCZOS)
            im.save(dst_sel, "PNG")

    # 2. Half Portrait (Height ~180-260, dynamic width >= 120)
    src_half = sel / f"{hero}_half.png"
    dst_half = RES / "Select" / f"{hero}_half.png"
    if src_half.exists():
        with Image.open(src_half) as im:
            if im.height < 180:
                scale = 196 / im.height
                im = im.resize((round(im.width * scale), 196), Image.LANCZOS)
            elif im.height > 265:
                scale = 250 / im.height
                im = im.resize((round(im.width * scale), 250), Image.LANCZOS)
            im.save(dst_half, "PNG")

    # 3. Font Label (Height 58 or 63, width >= 140)
    src_font = sel / f"{hero}_font.png"
    dst_font = RES / "Select" / f"{hero}_font.png"
    if src_font.exists():
        with Image.open(src_font) as im:
            h = 58
            nw = round(im.width * (h / im.height))
            scaled = im.resize((nw, h), Image.LANCZOS)
            cw = max(140, nw + 24)
            canvas = Image.new("RGBA", (cw, h), (0, 0, 0, 0))
            canvas.paste(scaled, ((cw - nw) // 2, 0))
            canvas.save(dst_font, "PNG")

    # 4. CutIn (200x200 or 226x236)
    src_cutin = oug / f"{hero}_CutIn.png"
    if not src_cutin.exists():
        src_cutin = SLICED_DIR / "Ougis" / f"{hero}_CutIn.png"
    dst_cutin = RES / "Ougis" / f"{hero}_CutIn.png"
    if src_cutin.exists():
        with Image.open(src_cutin) as im:
            if im.size not in [(200, 200), (226, 236)]:
                s = min(200 / im.width, 200 / im.height)
                nw, nh = max(1, round(im.width * s)), max(1, round(im.height * s))
                scaled = im.resize((nw, nh), Image.LANCZOS)
                canvas = Image.new("RGBA", (200, 200), (0, 0, 0, 0))
                canvas.paste(scaled, ((200 - nw) // 2, (200 - nh) // 2))
                canvas.save(dst_cutin, "PNG")
            else:
                shutil.copy2(src_cutin, dst_cutin)

    # 5. Record Full (232x205 or 234x229)
    src_full = rec / f"{hero}_full.png"
    dst_full = RES / "Record" / f"{hero}_full.png"
    if src_full.exists():
        with Image.open(src_full) as im:
            if im.size not in [(232, 205), (234, 229)]:
                s = min(232 / im.width, 205 / im.height)
                nw, nh = round(im.width * s), round(im.height * s)
                scaled = im.resize((nw, nh), Image.LANCZOS)
                canvas = Image.new("RGBA", (232, 205), (0, 0, 0, 0))
                # Right aligned for victory screen table
                canvas.paste(scaled, (232 - nw, (205 - nh) // 2))
                canvas.save(dst_full, "PNG")
            else:
                shutil.copy2(src_full, dst_full)

    # 6. Small Icon (32x26)
    src_small = res / f"{hero}_small.png"
    dst_small = RES / "Result" / f"{hero}_small.png"
    if src_small.exists():
        with Image.open(src_small) as im:
            if im.size != (32, 26):
                im = im.resize((32, 26), Image.LANCZOS)
            im.save(dst_small, "PNG")

    # 7. RP Icon (34x34)
    src_rp = rep / f"{hero}_rp.png"
    dst_rp = RES / "Report" / f"{hero}_rp.png"
    if src_rp.exists():
        with Image.open(src_rp) as im:
            if im.size != (34, 34):
                im = im.resize((34, 34), Image.LANCZOS)
            im.save(dst_rp, "PNG")

    # 8. RPF Icon
    rpf_im = build_rpf(hero)
    rpf_dst = RES / "Report" / f"{hero}_rpf.png"
    rpf_im.save(rpf_dst, "PNG")

    # 9. Avatar (100x88)
    src_av = ui / f"{hero}_avator.png"
    if not src_av.exists():
        src_av = ui / f"{hero}_avatar.png"
    dst_av = RES / "UI" / f"{hero}_avatar.png"
    if src_av.exists():
        with Image.open(src_av) as im:
            if im.size == (100, 88):
                shutil.copy2(src_av, dst_av)
            else:
                s = min(100 / im.width, 88 / im.height)
                nw, nh = round(im.width * s), round(im.height * s)
                scaled = im.resize((nw, nh), Image.LANCZOS)
                canvas = Image.new("RGBA", (100, 88), (0, 0, 0, 0))
                canvas.paste(scaled, ((100 - nw) // 2, (88 - nh) // 2))
                canvas.save(dst_av, "PNG")

    # 10. Skill Icons 1..5
    for s in range(1, 6):
        src_sk = ui / f"{hero}_skill{s}.png"
        dst_sk = RES / "UI" / f"{hero}_skill{s}.png"
        if src_sk.exists():
            shutil.copy2(src_sk, dst_sk)


def main():
    log("=== Starting Batch Import of 8 Heroes ===")

    # 1. Convert Entities
    log("Converting entity XMLs...")
    for src_rel, dst_rel in ENTITIES:
        src = CACHE_DIR / "Element" / src_rel
        dst = RES / dst_rel
        if src.exists():
            txt = src.read_text(encoding="utf-8", errors="replace")
            txt = legacy_to_engine_xml(txt)
            txt = clean_xml_frames_and_sounds(txt, "entity", {}, SOUND_MAP)
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_text(txt, encoding="utf-8")
            log(f"  Entity: {src_rel} -> {dst_rel}")
        else:
            log(f"  WARN: Missing entity {src_rel}")

    # 2. Hero specifics
    audio_entries = []

    # ---------------- DANZO ----------------
    log("--- Danzo ---")
    d_dir = RES / "Unit" / "Ninja" / "Danzo"
    process_spritesheet(
        CACHE_DIR / "Element/Danzo/Danzo.plist",
        CACHE_DIR / "Element/Danzo/Danzo.pvr.ccz",
        d_dir / "Danzo.plist",
        d_dir / "Danzo.png",
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Danzo_Skill.plist",
        CACHE_DIR / "Element/Skills/Danzo_Skill.pvr.ccz",
        d_dir / "Danzo_Skill.plist",
        d_dir / "Danzo_Skill.png",
        frame_rename={"Blank": "Danzo_Blank"}
    )
    # Danzo XML
    d_xml = CACHE_DIR / "Element/Danzo/Danzo.xml"
    d_txt = legacy_to_engine_xml(d_xml.read_text(encoding="utf-8"))
    d_txt = clean_xml_frames_and_sounds(d_txt, "Danzo", {"Blank": "Danzo_Blank"}, SOUND_MAP)
    (d_dir / "Danzo.xml").write_text(d_txt, encoding="utf-8")

    # DanzoAwakened
    da_dir = RES / "Unit" / "Ninja" / "DanzoAwakened"
    process_spritesheet(
        CACHE_DIR / "Element/DanzoAwakened/DanzoAwakened.plist",
        CACHE_DIR / "Element/DanzoAwakened/DanzoAwakened.pvr.ccz",
        da_dir / "DanzoAwakened.plist",
        da_dir / "DanzoAwakened.png",
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/DanzoAwakened_Skill.plist",
        CACHE_DIR / "Element/Skills/DanzoAwakened_Skill.pvr.ccz",
        da_dir / "DanzoAwakened_Skill.plist",
        da_dir / "DanzoAwakened_Skill.png",
    )
    da_xml = CACHE_DIR / "Element/DanzoAwakened/DanzoAwakened.xml"
    da_txt = legacy_to_engine_xml(da_xml.read_text(encoding="utf-8"))
    da_txt = clean_xml_frames_and_sounds(da_txt, "DanzoAwakened", {}, SOUND_MAP)
    (da_dir / "DanzoAwakened.xml").write_text(da_txt, encoding="utf-8")

    # Audio
    d_audio = copy_audio_files("Danzo", [CACHE_DIR / "Audio/Danzo", EXTRACTED_DIR / "assets/Audio/Danzo"])
    audio_entries.extend([("Danzo", p) for p in d_audio])
    da_audio = copy_audio_files("DanzoAwakened", [CACHE_DIR / "Audio/DanzoAwakened", EXTRACTED_DIR / "assets/Audio/DanzoAwakened"])
    audio_entries.extend([("DanzoAwakened", p) for p in da_audio])
    copy_and_normalize_ui("Danzo")

    # ---------------- FU ----------------
    log("--- Fu ---")
    f_dir = RES / "Unit" / "Ninja" / "Fu"
    process_spritesheet(
        CACHE_DIR / "Element/Fu/Fu.plist",
        CACHE_DIR / "Element/Fu/Fu.pvr.ccz",
        f_dir / "Fu.plist",
        f_dir / "Fu.png",
        frame_rename={"Blank": "Fu_Blank"}
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Fu_Skill.plist",
        CACHE_DIR / "Element/Skills/Fu_Skill.pvr.ccz",
        f_dir / "Fu_Skill.plist",
        f_dir / "Fu_Skill.png",
    )
    f_xml = CACHE_DIR / "Element/Fu/Fu.xml"
    f_txt = legacy_to_engine_xml(f_xml.read_text(encoding="utf-8"))
    f_txt = clean_xml_frames_and_sounds(f_txt, "Fu", {"Blank": "Fu_Blank"}, SOUND_MAP)
    (f_dir / "Fu.xml").write_text(f_txt, encoding="utf-8")

    f_audio = copy_audio_files("Fu", [CACHE_DIR / "Audio/Fu", EXTRACTED_DIR / "assets/Audio/Fu"])
    audio_entries.extend([("Fu", p) for p in f_audio])
    copy_and_normalize_ui("Fu")

    # ---------------- TORUNE ----------------
    log("--- Torune ---")
    t_dir = RES / "Unit" / "Ninja" / "Torune"
    process_spritesheet(
        CACHE_DIR / "Element/Torune/Torune.plist",
        CACHE_DIR / "Element/Torune/Torune.pvr.ccz",
        t_dir / "Torune.plist",
        t_dir / "Torune.png",
        frame_rename={"Blank": "Torune_Blank"}
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Torune_Skill.plist",
        CACHE_DIR / "Element/Skills/Torune_Skill.pvr.ccz",
        t_dir / "Torune_Skill.plist",
        t_dir / "Torune_Skill.png",
    )
    t_xml = CACHE_DIR / "Element/Torune/Torune.xml"
    t_txt = legacy_to_engine_xml(t_xml.read_text(encoding="utf-8"))
    t_txt = clean_xml_frames_and_sounds(t_txt, "Torune", {"Blank": "Torune_Blank"}, SOUND_MAP)
    (t_dir / "Torune.xml").write_text(t_txt, encoding="utf-8")

    t_audio = copy_audio_files("Torune", [CACHE_DIR / "Audio/Torune", EXTRACTED_DIR / "assets/Audio/Torune"])
    audio_entries.extend([("Torune", p) for p in t_audio])
    copy_and_normalize_ui("Torune")

    # ---------------- JIROBO ----------------
    log("--- Jirobo ---")
    # Sprites & XML already present in Resources/Unit/Ninja/Jirobo
    copy_and_normalize_ui("Jirobo")
    j_audio_dir = RES / "Audio/Jirobo"
    if j_audio_dir.exists():
        for f in j_audio_dir.glob("*.ogg"):
            audio_entries.append(("Jirobo", f"Audio/Jirobo/{f.name}"))

    # ---------------- KIDOMARU ----------------
    log("--- Kidomaru ---")
    k_dir = RES / "Unit" / "Ninja" / "Kidomaru"
    process_spritesheet(
        CACHE_DIR / "Element/Kidomaru/Kidomaru.plist",
        CACHE_DIR / "Element/Kidomaru/Kidomaru.png",
        k_dir / "Kidomaru.plist",
        k_dir / "Kidomaru.png",
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Kidomaru_Skill.plist",
        CACHE_DIR / "Element/Skills/Kidomaru_Skill.png",
        k_dir / "Kidomaru_Skill.plist",
        k_dir / "Kidomaru_Skill.png",
    )
    k_xml = CACHE_DIR / "Element/Kidomaru/Kidomaru.xml"
    k_txt = legacy_to_engine_xml(k_xml.read_text(encoding="utf-8"))
    k_txt = clean_xml_frames_and_sounds(k_txt, "Kidomaru", {}, SOUND_MAP)
    (k_dir / "Kidomaru.xml").write_text(k_txt, encoding="utf-8")

    k_audio = copy_audio_files("Kidomaru", [CACHE_DIR / "Audio/Kidomaru", EXTRACTED_DIR / "assets/Audio/Kidomaru"])
    audio_entries.extend([("Kidomaru", p) for p in k_audio])
    copy_and_normalize_ui("Kidomaru")

    # ---------------- SAKON & UKON ----------------
    log("--- Sakon&Ukon ---")
    s_dir = RES / "Unit" / "Ninja" / "Sakon&Ukon"
    process_spritesheet(
        CACHE_DIR / "Element/Sakon&Ukon/Sakon&Ukon.plist",
        CACHE_DIR / "Element/Sakon&Ukon/Sakon&Ukon.png",
        s_dir / "Sakon&Ukon.plist",
        s_dir / "Sakon&Ukon.png",
        frame_rename={"Blank": "Sakon_Blank"}
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Sakon&Ukon_Skill.plist",
        CACHE_DIR / "Element/Skills/Sakon&Ukon_Skill.png",
        s_dir / "Sakon&Ukon_Skill.plist",
        s_dir / "Sakon&Ukon_Skill.png",
    )
    s_xml = CACHE_DIR / "Element/Sakon&Ukon/Sakon&Ukon.xml"
    s_txt = legacy_to_engine_xml(s_xml.read_text(encoding="utf-8"))
    s_txt = clean_xml_frames_and_sounds(s_txt, "Sakon&Ukon", {"Blank": "Sakon_Blank"}, SOUND_MAP)
    (s_dir / "Sakon&Ukon.xml").write_text(s_txt, encoding="utf-8")

    s_audio = copy_audio_files("Sakon&Ukon", [CACHE_DIR / "Audio/Sakon&Ukon", EXTRACTED_DIR / "assets/Audio/Sakon&Ukon"])
    audio_entries.extend([("Sakon&Ukon", p) for p in s_audio])
    copy_and_normalize_ui("Sakon&Ukon")

    # ---------------- TAYUYA ----------------
    log("--- Tayuya ---")
    # Sprites & XML already present in Resources/Unit/Ninja/Tayuya
    copy_and_normalize_ui("Tayuya")
    t_audio_dir = RES / "Audio/Tayuya"
    if t_audio_dir.exists():
        for f in t_audio_dir.glob("*.ogg"):
            audio_entries.append(("Tayuya", f"Audio/Tayuya/{f.name}"))

    # ---------------- ZETSU ----------------
    log("--- Zetsu ---")
    z_dir = RES / "Unit" / "Ninja" / "Zetsu"
    process_spritesheet(
        CACHE_DIR / "Element/Zetsu/Zetsu.plist",
        CACHE_DIR / "Element/Zetsu/Zetsu.pvr.ccz",
        z_dir / "Zetsu.plist",
        z_dir / "Zetsu.png",
    )
    process_spritesheet(
        CACHE_DIR / "Element/Skills/Zetsu_Skill.plist",
        CACHE_DIR / "Element/Skills/Zetsu_Skill.pvr.ccz",
        z_dir / "Zetsu_Skill.plist",
        z_dir / "Zetsu_Skill.png",
    )
    # Add Zetsu_blank dummy frame to Zetsu_Skill.plist
    with open(z_dir / "Zetsu_Skill.plist", "rb") as f:
        z_pl = plistlib.load(f)
    z_pl["frames"]["Zetsu_blank"] = {
        "frame": "{{0,0},{0,0}}",
        "offset": "{0,0}",
        "rotated": False,
        "sourceColorRect": "{{0,0},{0,0}}",
        "sourceSize": "{0,0}",
    }
    with open(z_dir / "Zetsu_Skill.plist", "wb") as f:
        plistlib.dump(z_pl, f)

    z_xml = CACHE_DIR / "Element/Zetsu/Zetsu.xml"
    z_txt = legacy_to_engine_xml(z_xml.read_text(encoding="utf-8"))
    z_txt = clean_xml_frames_and_sounds(z_txt, "Zetsu", {"blank": "Zetsu_blank"}, SOUND_MAP)
    (z_dir / "Zetsu.xml").write_text(z_txt, encoding="utf-8")

    z_audio = copy_audio_files("Zetsu", [CACHE_DIR / "Audio/Zetsu", EXTRACTED_DIR / "assets/Audio/Zetsu"])
    audio_entries.extend([("Zetsu", p) for p in z_audio])
    copy_and_normalize_ui("Zetsu")

    # 3. Audio List Registration
    register_audio_list(audio_entries)

    log("=== Batch Import Completed Successfully ===")


if __name__ == "__main__":
    main()
