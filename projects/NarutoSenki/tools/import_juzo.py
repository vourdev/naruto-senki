#!/usr/bin/env python3
import plistlib
import re
import shutil
from pathlib import Path

BASE = Path("/Users/zero/Projects/NARSEN")
RAW = BASE / "raw_assets"
RES = BASE / "NarutoSenki-Blacksoul/projects/NarutoSenki/Resources"

def strip_png(s: str) -> str:
    s = s.strip()
    return s[:-4] if s.lower().endswith(".png") else s

def process_plist(src_path: Path, dst_path: Path):
    with open(src_path, "rb") as f:
        data = plistlib.load(f)
    new_frames = {}
    for k, v in data.get("frames", {}).items():
        clean_k = strip_png(k)
        new_frames[clean_k] = v
    data["frames"] = new_frames
    dst_path.parent.mkdir(parents=True, exist_ok=True)
    with open(dst_path, "wb") as f:
        plistlib.dump(data, f)
    print(f"Processed plist: {dst_path} ({len(new_frames)} frames)")

def convert_xml_text(text: str) -> str:
    # Comments
    text = re.sub(r"(?m)^[ \t]*//[^\n]*\n", "", text)
    # Root
    text = re.sub(r"<animation>", "<unit>", text)
    text = re.sub(r"</animation>", "</unit>", text)
    # Actions
    text = re.sub(r'<action\s+value="([^"]+)">', r'<action name="\1">', text)
    # Data tags
    text = re.sub(r"<date>", "<data>", text)
    text = re.sub(r"</date>", "</data>", text)
    text = re.sub(r'<coldName\s+type="coldDown">', '<p type="cd">', text)
    text = re.sub(r"</coldName>", "</p>", text)
    text = re.sub(r'<dateName\s+type="([^"]+)">', r'<p type="\1">', text)
    text = re.sub(r"</dateName>", "</p>", text)
    # Frames
    def _clean_frame(m):
        return f"<f>{strip_png(m.group(1))}</f>"
    text = re.sub(r"<frameName>\s*([^<]+?)\s*</frameName>", _clean_frame, text)
    # Events
    text = re.sub(r'<eventName\s+type="([^"]+)">', r'<e type="\1">', text)
    text = re.sub(r"</eventName>", "</e>", text)
    # Typos & fixes
    text = text.replace('type="setMon2"', 'type="setMon"')
    text = text.replace("Audio/Effect/suiryudan.mp3", "Audio/Effect/suiryudan.ogg")
    text = text.replace("setInvicible", "setInvincible")
    text = text.replace("reInvicible", "reInvincible")
    return text

def convert_xml_file(src_path: Path, dst_path: Path):
    text = src_path.read_text(encoding="utf-8", errors="replace")
    converted = convert_xml_text(text)
    dst_path.parent.mkdir(parents=True, exist_ok=True)
    dst_path.write_text(converted, encoding="utf-8")
    print(f"Converted XML: {dst_path}")

def main():
    juzo_dir = RES / "Unit/Ninja/Juzo"
    juzo_dir.mkdir(parents=True, exist_ok=True)

    # 1. Juzo Plist & PNG
    src_juzo_plist = RAW / "v1.27_beta4_assetcache/assetcache/Element/Juzo/Juzo.plist"
    dst_juzo_plist = juzo_dir / "Juzo.plist"
    process_plist(src_juzo_plist, dst_juzo_plist)

    src_juzo_png = RAW / "v1.27_beta4_assetcache/assetcache/Element/Juzo/Juzo.png"
    dst_juzo_png = juzo_dir / "Juzo.png"
    shutil.copyfile(src_juzo_png, dst_juzo_png)
    print(f"Copied PNG: {dst_juzo_png}")

    # 2. Juzo_Skill Plist & PNG
    src_skill_plist = RAW / "v1.27_beta4_assetcache/assetcache/Element/Skills/Juzo_Skill.plist"
    dst_skill_plist = juzo_dir / "Juzo_Skill.plist"
    process_plist(src_skill_plist, dst_skill_plist)

    src_skill_png = RAW / "v1.27_beta4_assetcache/assetcache/Element/Skills/Juzo_Skill.png"
    dst_skill_png = juzo_dir / "Juzo_Skill.png"
    shutil.copyfile(src_skill_png, dst_skill_png)
    print(f"Copied PNG: {dst_skill_png}")

    # 3. Juzo XML
    src_juzo_xml = RAW / "v1.27_beta4_assetcache/assetcache/Element/Juzo/Juzo.xml"
    dst_juzo_xml = juzo_dir / "Juzo.xml"
    convert_xml_file(src_juzo_xml, dst_juzo_xml)

    # 4. Summons in Unit/Mon
    mon_dir = RES / "Unit/Mon"
    convert_xml_file(RAW / "v1.27_beta4_assetcache/assetcache/Element/Monster/SuitonBunshin.xml", mon_dir / "SuitonBunshin.xml")
    convert_xml_file(RAW / "v1.27_beta4_assetcache/assetcache/Element/Monster/SuiRyuDan2.xml", mon_dir / "SuiRyuDan2.xml")
    convert_xml_file(RAW / "v1.27_beta4_assetcache/assetcache/Element/Monster/Fog.xml", mon_dir / "Fog.xml")

    print("Juzo assets import complete!")

if __name__ == "__main__":
    main()
