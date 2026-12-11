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
  python3 tools/compress_hero_audio.py --manifest # write Resources/Audio/preload/<Hero>.txt
  python3 tools/compress_hero_audio.py --shrink   # re-encode battle clips > 300 KB (mono 22050 Hz)

Preload manifests: LoadLayer::preloadMatchAudio reads Audio/preload/<Hero>.txt for every hero in the
match, so the first skill voice / ougi clip is already decoded by SoundPool. A manifest lists the sound
closure of the hero, its transform forms and its summons (unit XML + every Mon/Projectile they spawn,
recursively) plus Intro/<Unit>.ogg, Ougis/<Unit>_ougis.ogg and Audio/<Unit>/ougis.ogg, ordered by
priority (ougi cues, hero voices, Audio/Effect hits, intros) because LoadLayer only preloads the first
MATCH_AUDIO_BUDGET / heroes lines of each manifest (SoundPool keeps decoded PCM in memory).
"""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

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


PRELOAD_DIR = AUDIO / "preload"
# mirrors LoadLayer.h kMatchAudioBudget: clips preloaded per match, split evenly between its heroes
MATCH_AUDIO_BUDGET = 192
MAX_BATTLE_CLIP = 300 * 1024
# streamed background music and one-shot menu intros are never held by SoundPool during a battle
LARGE_CLIP_EXEMPT = ("Audio/Music/", "Audio/Intro/")
ENTITY_EVENTS = {"setMon": "Mon", "setDMon": "Mon", "setTrap": "Mon", "setBullet": "Projectile"}


def _lint():
    import narsen_lint
    return narsen_lint


def _unit_xml(unit):
    for folder in _lint().UNIT_FOLDERS:
        p = RES / "Unit" / folder / unit / f"{unit}.xml"
        if p.exists():
            return p
    return None


def _actions(path):
    L = _lint()
    return L.parse_unit_xml(path, path.stem, L.Report(), path.name) or []


def match_units(hero):
    """hero + transform forms (forward chain) + summons / preloaded extras, transitively."""
    L = _lint()
    tmap = L.transform_map()
    linter = L.Linter(RES, check_registry=False)
    out, stack = [], [hero]
    while stack:
        u = stack.pop(0)
        if u in out or _unit_xml(u) is None:
            continue
        out.append(u)
        if u in tmap:
            stack.append(tmap[u])
        for e in L.PRELOAD_EXTRAS.get(u, []):
            stack.append(e[1] if e[0] in ("char", "deferred") else
                         Path(e[1]).parent.name if e[0] == "plist" else (e[3] or e[1]))
        stack.extend(linter.spawned_summons(u, _actions(_unit_xml(u))))
    return out


def sound_closure(hero):
    L = _lint()
    case = L.CaseIndex(RES)
    sounds, seen = [], set()

    def add(rel):
        rel = rel.replace("\\", "/").lstrip("/")
        if rel.startswith("Audio/") and rel not in sounds and case.exists(rel):
            sounds.append(rel)

    def walk(path):
        if path in seen or not path.exists():
            return
        seen.add(path)
        for a in _actions(path):
            for snd in L.sound_refs(a):
                add(snd)
            for k, v in a.events:
                if k in ENTITY_EVENTS and v:
                    walk(RES / "Unit" / ENTITY_EVENTS[k] / f"{v}.xml")

    for u in match_units(hero):
        add(f"Audio/Intro/{u}.ogg")
        add(f"Audio/Ougis/{u}_ougis.ogg")
        add(f"Audio/{u}/ougis.ogg")
        walk(_unit_xml(u))
    return sorted(sounds, key=_tier)


def _tier(rel):
    """Preload priority (LoadLayer stops at its per-hero budget): ougi cues, hero voices, shared hits, intros."""
    if rel.startswith("Audio/Ougis/") or rel.endswith("/ougis.ogg"):
        return 0
    if rel.startswith("Audio/Intro/"):
        return 3
    if rel.startswith("Audio/Effect/"):
        return 2
    return 1


def manifest_heroes():
    L = _lint()
    return sorted(u for u in L.reachable_units() if (RES / "Unit" / "Ninja" / u / f"{u}.xml").exists())


def render_manifests():
    """{file name: text} for every reachable Ninja unit."""
    return {f"{h}.txt": "".join(s + "\n" for s in sound_closure(h)) for h in manifest_heroes()}


def write_manifests():
    PRELOAD_DIR.mkdir(parents=True, exist_ok=True)
    want = render_manifests()
    for old in PRELOAD_DIR.glob("*.txt"):
        if old.name not in want:
            old.unlink()
    for name, text in want.items():
        (PRELOAD_DIR / name).write_text(text, encoding="utf-8")
    print(f"[preload] {len(want)} manifests in {PRELOAD_DIR.relative_to(PROJECT_ROOT)}")


def large_clips():
    out = []
    for p in sorted(AUDIO.rglob("*.ogg")):
        rel = str(p.relative_to(RES))
        if p.stat().st_size > MAX_BATTLE_CLIP and not rel.startswith(LARGE_CLIP_EXEMPT):
            out.append(p)
    return out


def shrink(path):
    """mono 22050 Hz Vorbis, peak normalized to about -1 dB (ffmpeg -> WAV -> oggenc), same name."""
    out = subprocess.run(["ffmpeg", "-nostats", "-i", str(path), "-af", "volumedetect", "-f", "null", "-"],
                         capture_output=True, text=True).stderr
    peak = float(re.search(r"max_volume: (-?[\d.]+) dB", out).group(1))
    wav = path.with_name(path.stem + ".__tmp__.wav")
    ogg = path.with_name(path.stem + ".__tmp__.ogg")
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", str(path), "-ac", "1", "-ar", "22050",
                    "-af", f"volume={-1.0 - peak:.2f}dB", str(wav)], check=True)
    subprocess.run(["oggenc", "-Q", "-q", "3", "-o", str(ogg), str(wav)], check=True)
    wav.unlink()
    if ogg.read_bytes()[:4] != b"OggS":
        raise RuntimeError(f"{ogg} is not Ogg")
    before = path.stat().st_size
    ogg.replace(path)
    print(f"{path.relative_to(RES)} {before // 1024} KB -> {path.stat().st_size // 1024} KB")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--manifest", action="store_true")
    ap.add_argument("--shrink", action="store_true")
    args = ap.parse_args()
    if args.shrink:
        for p in large_clips():
            shrink(p)
    if args.manifest:
        write_manifests()
    if args.manifest or args.shrink:
        return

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
