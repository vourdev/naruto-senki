#!/usr/bin/env python3
"""
Re-encode imported hero audio to Ogg Vorbis like the stock sounds.

The 5 Kage packs ship raw PCM: real .wav files and PCM WAVs renamed to .ogg (200-900 KB each, stock
sounds are 10-30 KB Vorbis). With "isPreload" off (the default) every effect is loaded on first use, and
Cocos2dxSound queues an effect until SoundPool finishes decoding it, so these big files play noticeably
late the first time a skill is used.

For every audio file in the given hero folders (plus the heroes' Intro/Ougis files and the Audio/Effect
files their XMLs use) that is not already Vorbis:
  * transcode to Vorbis (ffmpeg native encoder, q3 ~ stock bitrate);
  * .wav/.mp3 become .ogg, and every reference in Resources/Unit/**/*.xml and Audio/list.xml is rewritten.

Usage:
  python3 tools/compress_hero_audio.py            # default hero set
  python3 tools/compress_hero_audio.py --dry-run
"""

import argparse
import json
import re
import subprocess
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RES = PROJECT_ROOT / "Resources"
AUDIO = RES / "Audio"

HERO_DIRS = ["Ay", "Mei", "Onoki", "柱间", "Anko", "Anko3", "Kurenai"]
HEROES = ["Ay", "Mei", "Onoki", "Hashirama", "SageHashirama", "Anko", "Anko3", "Kabuto", "Kurenai"]
XMLS = [f"Unit/Ninja/{h}/{h}.xml" for h in HEROES] + [
    "Unit/Mon/MeiHasan.xml", "Unit/Mon/OnokiRain.xml", "Unit/Mon/AnkoSnake.xml", "Unit/Mon/明神门.xml",
    "Unit/Projectile/柱间伤害.xml", "Unit/Projectile/柱间伤害2.xml", "Unit/Projectile/Audio_Hashirama.xml",
    "Unit/Projectile/Audio_Effect.xml"]
SOUND_RE = re.compile(r'(<e type="set(?:D)?Sound">)\s*([^<]+?)\s*<')


def codec(path):
    out = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "a:0", "-show_entries",
                          "stream=codec_name", "-of", "json", str(path)], capture_output=True, text=True)
    try:
        return json.loads(out.stdout)["streams"][0]["codec_name"]
    except (KeyError, IndexError, ValueError):
        return None


def candidates():
    files = set()
    for d in HERO_DIRS:
        files.update(p for p in (AUDIO / d).glob("*") if p.suffix.lower() in (".ogg", ".wav", ".mp3"))
    for h in HEROES:
        for p in (AUDIO / "Intro" / f"{h}.ogg", AUDIO / "Ougis" / f"{h}_ougis.ogg"):
            if p.exists():
                files.add(p)
    for x in XMLS:
        if (RES / x).exists():
            for _, s in SOUND_RE.findall((RES / x).read_text(encoding="utf-8")):
                if s.startswith("Audio/Effect/") and (RES / s).exists():
                    files.add(RES / s)
    return sorted(files)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    renames = {}  # "Audio/Ay/aa.wav" -> "Audio/Ay/aa.ogg"
    before = after = 0
    for src in candidates():
        c = codec(src)
        if c == "vorbis":
            continue
        dst = src.with_suffix(".ogg")
        size = src.stat().st_size
        if args.dry_run:
            print(f"would encode {src.relative_to(RES)} ({c}, {size // 1024} KB)")
            continue
        tmp = dst.with_name(dst.stem + ".__tmp__.ogg")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(src), "-ac", "2", "-q:a", "3",
                        "-c:a", "vorbis", "-strict", "-2", str(tmp)], check=True)
        if src != dst:
            src.unlink()
            renames[str(src.relative_to(RES))] = str(dst.relative_to(RES))
        tmp.replace(dst)
        before += size
        after += dst.stat().st_size
        print(f"{src.relative_to(RES)} ({c}) {size // 1024} KB -> {dst.name} {dst.stat().st_size // 1024} KB")

    if renames:
        for xml in (RES / "Unit").rglob("*.xml"):
            text = xml.read_text(encoding="utf-8")
            new = SOUND_RE.sub(lambda m: m.group(1) + renames.get(m.group(2), m.group(2)) + "<", text)
            if new != text:
                xml.write_text(new, encoding="utf-8")
                print(f"  refs updated: {xml.relative_to(RES)}")
        lst = AUDIO / "list.xml"
        text = lst.read_text(encoding="utf-8")
        for old, new in renames.items():
            text = text.replace(old.replace("/", "\\"), new.replace("/", "\\"))
        lst.write_text(text, encoding="utf-8")
    if not args.dry_run:
        print(f"total {before // 1024} KB -> {after // 1024} KB, {len(renames)} renamed")


if __name__ == "__main__":
    main()
