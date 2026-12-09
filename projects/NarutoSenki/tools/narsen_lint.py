#!/usr/bin/env python3
"""
Strict character linter for Naruto Senki.

Mirrors what the engine actually does at runtime so problems show up offline
instead of as "skill without visuals", force closes, blinking or invisible
characters on the device (release builds strip CCLOG/CCAssert):

* sheet set  = exactly what LoadLayer::perloadCharIMG loads (shard gap stop,
               _Skill/_Skill2/_Skill_2 naming, transform/summon branches)
* XML        = positional action layout read by Hero::setID / Monster::setID
* frames     = exact-case lookup in the loaded sheet set
* Mon/Bullet = Unit/Mon|Projectile/{name}.xml and their frames
* audio      = case-exact existence (Android is case-sensitive) + magic bytes
* textures   = <= 2048, plist metadata sane, frame rects inside the PNG
* registry   = Provider / HeroEnum / CharacterRegistry / Lua lists

Used by `narsen check`; importable for tests (no third-party dependencies).
"""

from __future__ import annotations

import io
import json
import os
import plistlib
import re
import struct
import xml.etree.ElementTree as ET
from dataclasses import dataclass, field
from functools import lru_cache
from pathlib import Path

try:
    import tomllib  # py3.11+
except ImportError:  # pragma: no cover
    tomllib = None

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RESOURCES_DIR = PROJECT_ROOT / "Resources"
CLASSES_DIR = PROJECT_ROOT / "Classes"
LUA_DIR = PROJECT_ROOT / "lua"
ALLOWLIST_PATH = Path(__file__).resolve().parent / "lint_allowlist.toml"

MAX_TEXTURE = 2048
PIVOT_TOLERANCE = 24  # px a skill's first frame may sit above the Idle feet
SELECTABLE_MAX_HP = 6500  # stock max HP (Naruto); forms keep the base HP
WALK_PIVOT_TOLERANCE = 12  # px any Walk frame may drift from the Idle feet
MIN_HERO_ACTIONS = 13
MIN_ENTITY_ACTIONS = 8
HERO_ACTION_NAMES = ["Idle", "Walk", "Hurt", "AirHurt", "KnockDown", "Float", "Dead", "nAttack",
                     "skill01", "skill02", "skill03", "skill04", "skill05"]
DATA_KEYS = ["attackType", "attackValue", "attackRangeX", "attackRangeY", "cd", "combatPoint"]
UNIT_FOLDERS = ["Ninja", "Kuchiyose", "Kugutsu", "Guardian"]

# Event keys handled in CharacterBase::createAnimation (CharacterBase.cpp ~1022-1230).
# Anything else is silently ignored by the engine.
KNOWN_EVENTS = {
    "setDelay", "setAttackBox", "setSound", "setDSound", "setRandomSound", "setMove",
    "setSkillEffect", "setJump", "setCharge", "setChargeM", "setChargeB", "setChargeMB",
    "setSlideL", "setClone", "setSpawn", "setMon", "setDMon", "setFont", "setBuff", "setCommand",
    "setDetonation", "setBullet", "setMonAttack", "setTrap", "setActionResume",
    "setActionResume2", "setShadow", "setTransform", "setOugis", "stopJump", "stopFall",
    "setFlipped",
}

# Sheets every battle keeps resident (GameLayer / HudLayer / LoadLayer).
GLOBAL_SHEETS = [
    "Effects/SkillEffect.plist", "Effects/DamageEffect.plist", "Effects/Shadows.plist",
    "UI/HUD.plist", "UI/hpBar/hpBar.plist", "UI/hpBar/flogBar.plist",
]

# Extra sheets LoadLayer::perloadCharIMG loads for a hero (mirror of its name branches).
#   ("plist", path)         -> addSprites(path)
#   ("char", name)          -> toggleCharSheets(name)  (main, _Skill, shards, _Skill2)
#   ("shards", name, suffix, folder) -> toggleAtlasShards(name, suffix, folder)
#   ("deferred", name)      -> formsheets::defer(name): a transform form whose sheets load on
#                              demand (Utils/FormSheets.hpp), so they are NOT resident with the
#                              base hero before setTransform
# tests/test_narsen_lint.py checks every HeroEnum branch in LoadLayer.cpp is listed here.
def _ninja(n):
    return ("plist", f"Unit/Ninja/{n}/{n}.plist")


def _kugutsu(n):
    return ("plist", f"Unit/Kugutsu/{n}/{n}.plist")


def _kuchiyose(n):
    return ("plist", f"Unit/Kuchiyose/{n}/{n}.plist")


PRELOAD_EXTRAS: dict[str, list[tuple]] = {
    "Jiraiya": [_ninja("SageJiraiya")],
    "Kankuro": [_kugutsu("Karasu"), _kugutsu("Sanshouuo"), _kugutsu("Saso")],
    "Chiyo": [_kugutsu("Parents")],
    "Eida": [_kugutsu("EidaDaemon")],
    "Naruto": [_ninja("RikudoNaruto"), _ninja("SageNaruto"), _kuchiyose("Kurama")],
    "NarutoKuramaLink": [("deferred", "FinalNaruto"), ("deferred", "NarutoRikudou")],
    "Lee": [_ninja("RockLee")],
    "Tsunade": [_kuchiyose("Slug")],
    "Deidara": [_kuchiyose("Centipede")],
    "PainChikusudo": [_kuchiyose("PainBanteng"), _kuchiyose("PainBadak"),
                      _kuchiyose("PainKepiting"), _kuchiyose("PainKadal"),
                      _kuchiyose("PainDevaPath"), _kuchiyose("PainChikusudoNaraka")],
    "ImmortalSasuke": [("deferred", "SasukeRinnegan")],
    "Kiba": [_kuchiyose("Akamaru")],
    "OugaYatsume": [_kuchiyose("OugaYatsumeDog")],
    "SumireKakei": [_kuchiyose("SumireKakeiNue")],
    "Sasori": [_kugutsu("ThirdKazekage")],
    "MinatoHokage": [_ninja("MinatoEdoKcm"), ("shards", "MinatoEdoKcm", "", "")],
    "Guy": [("plist", "Unit/Ninja/Guy/MGRed.plist"), ("shards", "MGRed", "", "Guy"),
            ("plist", "Unit/Ninja/Guy/MGRed_Skill.plist"), ("shards", "MGRed_Skill", "", "Guy")],
    "MadaraEMS": [("char", "MadaraUchiha"), ("char", "MadaraSixPaths")],
    "MadaraUchiha": [("shards", "MadaraUchiha", "_Skill", ""), _ninja("MadaraSixPaths"),
                     ("plist", "Unit/Ninja/MadaraSixPaths/MadaraSixPaths_Skill.plist"),
                     ("shards", "MadaraSixPaths", "_Skill", "")],
    "Hashirama": [("char", "SageHashirama")],
    "ObitoRikudou": [("deferred", "ObitoZetsu")],
    "ObitoWar": [("deferred", "ObitoUnmask")],
    "NarutoHokage": [("deferred", "NarutoBaryon")],
    "Borushiki": [("deferred", "BorutoTBV")],
    "Kawaki": [("deferred", "KawakiAdult")],
    "Momoshiki": [("char", "MomoshikiImmortal")],
    "Danzo": [("char", "DanzoAwakened")],
    "Fu": [("char", "Torune")],
    "Kabuto": [("deferred", "KabutoSageMode")],
    "Pain": [("deferred", "PainBreakArmor")],
    "Sarada": [("deferred", "SaradaAdult")],
    "Mitsuki": [("deferred", "MitsukiTBV")],
    "Menma": [("deferred", "MenmaUnmasked")],
    "LeeBruceLee": [("deferred", "RockLeeBruceLee")],
}
PRELOAD_EXTRAS["HokageMinato"] = PRELOAD_EXTRAS["MinatoHokage"]

# Sheets holding UI art for original heroes (frames named {Hero}_avatar.png etc.).
UI_ATLASES = ["UI/HUD.plist"]

NSWOS_CUTIN_ALIASES = {
    "YugitoEdo": "Yugito",
    "HanJinchuriki": "Han",
    "NarutoSage": "SageNaruto",
    "NarutoRikudo": "NarutoRikudou",
    "SasukeImmortal": "ImmortalSasuke",
    "JiraiyaSage": "SageJiraiya",
    "Sasuke": "ImmortalSasuke",
    "HinataWar": "Hinata",
    "Choji2": "Choji",
    "Jugo2": "Jugo",
    "Kimimaro2": "Kimimaro",
    "Anko3": "Anko",
    "ETMadara": "MadaraUchiha",
    "NarutoHarem": "Naruto",
    "AnimalPath": "Nagato",
    "AsuraPath": "Nagato",
    "DevaPath": "Nagato",
    "NarakaPath": "Nagato",
}
NSWOS_HERO_ASSETS = [
    ("nswos-sel", "UI/NSWOS/hero/sel/{h}.png"),
    ("nswos-half", "UI/NSWOS/hero/half/{h}.png"),
    ("nswos-head", "UI/NSWOS/hero/head/{h}.png"),
    ("nswos-slain", "UI/NSWOS/hero/slain/{h}.png"),
    ("nswos-small", "UI/NSWOS/result/small/{h}.png"),
]
NSWOS_FORM_ASSETS = {"nswos-head", "nswos-slain"}

# Legacy loose UI dimensions (checked only when legacy files exist on disk; never required).
UI_ASSETS = [
    ("avatar", "UI/{h}_avatar.png", "{h}_avatar.png", [(100, 88)]),
    ("CutIn", "Ougis/{h}_CutIn.png", "{h}_CutIn.png", [(200, 200), (226, 236)]),
    ("full", "Record/{h}_full.png", "{h}_full.png", [(232, 205), (234, 229)]),
    ("select", "Select/{h}_select.png", "{h}_select.png", [(35, 65)]),
    ("half", "Select/{h}_half.png", "{h}_half.png", None),
    ("font", "Select/{h}_font.png", "{h}_font.png", None),
    ("small", "Result/{h}_small.png", "{h}_small.png", [(32, 26)]),
    ("rp", "Report/{h}_rp.png", "{h}_rp.png", [(34, 34)]),
]
FORM_UI_ASSETS = {"avatar", "CutIn"}

# Effect.cpp buff animations: attackType -> (frame prefix, frame count). Every frame is
# dereferenced, so they must live in the hero's own loaded sheets.
BUFF_EFFECT_FRAMES = {
    "hBuff": ("hBuff_Effect_", 3), "sBuff": ("sBuff_Effect_", 10), "hsBuff": ("hsBuff_Effect_", 12),
    "tBuff": ("tBuff_Effect_", 12), "dcBuff": ("dcBuff_Effect_", 10), "jdBuff": ("jdBuff_Effect_", 8),
    "bmBuff": ("bmBuff_Effect_", 8),
}


# Issues
# Online Battle isolation: online code lives in Classes/Online and lua/online; offline files
# may reach it only from this list (each stage that needs a new hook adds it with a reason).
ONLINE_HOOK_FILES = {
    "Classes/StartMenu.cpp",               # "Online Battle" main-menu entry & mode handler table
    "Classes/AppDelegate.cpp",             # registers the `online` Lua table
    "Classes/GameMode/Impl/Online.hpp",    # online battle mode handler reading lineup & match settings
    "Classes/LoadLayer.cpp",               # online load barrier + guardian preload alignment
    "Classes/GameLayer.cpp",               # host snapshot/event broadcast & client puppet sync
    "lua/ui/init.lua",                     # requires the online screens
}
_ONLINE_CPP = re.compile(r'\bonline::|\bOnlineService\b|#include\s+"Online/')
_ONLINE_LUA = re.compile(r"(?<![\w.])online\.\w+|require\s*\(?\s*['\"]online[./]")


def online_hook_violations(root: Path) -> list[tuple[str, int]]:
    """(relative path, line) of offline files that reference the online code outside the allowlist."""
    out = []
    for base, exts, pattern in (("Classes", (".cpp", ".h", ".hpp", ".mm"), _ONLINE_CPP), ("lua", (".lua",), _ONLINE_LUA)):
        top = root / base
        if not top.exists():
            continue
        for path in sorted(top.rglob("*")):
            if path.suffix not in exts or not path.is_file():
                continue
            rel = path.relative_to(root).as_posix()
            if rel.startswith(("Classes/Online/", "lua/online/")) or rel in ONLINE_HOOK_FILES:
                continue
            for n, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
                if pattern.search(line):
                    out.append((rel, n))
                    break
    return out


@dataclass
class Issue:
    hero: str
    code: str
    severity: str  # "error" | "warning"
    message: str

    def fmt(self) -> str:
        tag = "NARSEN_ERR" if self.severity == "error" else "NARSEN_WARN"
        return f"[{tag}] [{self.hero}] {self.code}: {self.message}"


@dataclass
class Report:
    issues: list[Issue] = field(default_factory=list)
    allowed: int = 0

    def add(self, hero, code, severity, message):
        if any(i.hero == hero and i.code == code and i.message == message for i in self.issues):
            return
        self.issues.append(Issue(hero, code, severity, message))

    def errors(self, strict=False):
        return [i for i in self.issues if i.severity == "error" or (strict and i.severity == "warning")]


# File helpers
class CaseIndex:
    """Case-exact existence checks. macOS is case-insensitive but Android
    assets are not, so Path.exists() alone hides real bugs."""

    def __init__(self, root: Path):
        self.root = root
        self._dirs: dict[Path, set[str]] = {}

    def _list(self, d: Path) -> set[str]:
        if d not in self._dirs:
            try:
                self._dirs[d] = set(os.listdir(d))
            except OSError:
                self._dirs[d] = set()
        return self._dirs[d]

    def exists(self, rel: str) -> bool:
        parts = [p for p in rel.replace("\\", "/").split("/") if p]
        cur = self.root
        for p in parts:
            if p not in self._list(cur):
                return False
            cur = cur / p
        return True

    def case_variant(self, rel: str) -> str | None:
        """Return the on-disk spelling if rel exists only with a different case."""
        parts = [p for p in rel.replace("\\", "/").split("/") if p]
        cur = self.root
        out = []
        for p in parts:
            names = self._list(cur)
            if p in names:
                hit = p
            else:
                low = {n.lower(): n for n in names}
                hit = low.get(p.lower())
                if hit is None:
                    return None
            out.append(hit)
            cur = cur / hit
        return "/".join(out)


def png_size(path: Path) -> tuple[int, int] | None:
    try:
        with open(path, "rb") as f:
            head = f.read(24)
    except OSError:
        return None
    if head[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    w, h = struct.unpack(">II", head[16:24])
    return w, h


def audio_kind(path: Path) -> str:
    try:
        with open(path, "rb") as f:
            head = f.read(12)
    except OSError:
        return "missing"
    if head[:4] == b"OggS":
        return "ogg"
    if head[:3] == b"ID3" or (len(head) > 1 and head[0] == 0xFF and (head[1] & 0xE0) == 0xE0):
        return "mp3"
    if head[:4] == b"RIFF":
        return "wav"
    if head[4:8] == b"ftyp":
        return "m4a"
    return "unknown"


def load_plist(path: Path) -> dict | None:
    try:
        content = path.read_bytes()
    except OSError:
        return None
    try:
        if b"<?xml" not in content[:60] and content[:6] != b"bplist":
            content = (b'<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" '
                       b'"http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n' + content)
        return plistlib.load(io.BytesIO(content))
    except Exception:
        return None


@lru_cache(maxsize=None)
def _plist_cached(path_str: str):
    return load_plist(Path(path_str))


def parse_nums(s) -> list[float]:
    return [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", str(s))]


def frame_rect(fd: dict) -> tuple[float, float, float, float] | None:
    for key in ("frame", "textureRect"):
        if key in fd:
            n = parse_nums(fd[key])
            if len(n) == 4:
                return n[0], n[1], n[2], n[3]
    if all(k in fd for k in ("x", "y", "width", "height")):
        return float(fd["x"]), float(fd["y"]), float(fd["width"]), float(fd["height"])
    return None


def norm_frame(name: str) -> str:
    name = name.strip()
    return name[:-4] if name.endswith(".png") else name


# Source parsing (C++/Lua registries)
def _read(path: Path) -> str:
    try:
        return path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return ""


@lru_cache(maxsize=None)
def hero_enum() -> dict[str, str]:
    text = _read(CLASSES_DIR / "Enums" / "HeroEnum.h")
    out = {m: m for m in re.findall(r"mk_const\((\w+)\)", text)}
    for val in re.findall(r'constexpr\s+const\s+char\s*\*\s*\w+\s*=\s*"([^"]+)"', text):
        out[val] = val
    return out


@lru_cache(maxsize=None)
def _hero_enum_aliases() -> dict[str, str]:
    text = _read(CLASSES_DIR / "Enums" / "HeroEnum.h")
    return dict(re.findall(r'constexpr\s+const\s+char\s*\*\s*(\w+)\s*=\s*"([^"]+)"', text))


def _resolve_names(expr: str) -> list[str]:
    aliases = _hero_enum_aliases()
    names = re.findall(r'"([^"]+)"', expr)
    names += [aliases.get(c, c) for c in re.findall(r"HeroEnum::(\w+)", expr)]
    return names


@lru_cache(maxsize=None)
def transform_map() -> dict[str, str]:
    text = _read(CLASSES_DIR / "Data" / "CharacterRegistry.h")
    m = re.search(r"getTransformTarget\([^)]*\)\s*\{(.*?)\n\t\}", text, re.S)
    out = {}
    if m:
        for cond, target in re.findall(r"if\s*\((.*?)\)\s*return\s+HeroEnum::(\w+);", m.group(1), re.S):
            for src in _resolve_names(cond):
                out[src] = target
    return out


@lru_cache(maxsize=None)
def custom_heroes_cpp() -> list[str]:
    text = _read(CLASSES_DIR / "Data" / "CharacterRegistry.h")
    m = re.search(r"kCustomHeroes\s*=\s*\{(.*?)\};", text, re.S)
    return re.findall(r'\{"([^"]+)",\s*(?:true|false)\}', m.group(1)) if m else []


@lru_cache(maxsize=None)
def provider_names() -> set[str]:
    text = _read(CLASSES_DIR / "Core" / "Provider.hpp")
    m = re.search(r"static Hero \*create\(.*?\n\t\}", text, re.S)
    body = m.group(0) if m else text
    names = set(re.findall(r'is\("([^"]+)"\)', body))
    for a, b in re.findall(r'is_or\("([^"]+)",\s*"([^"]+)"\)', body):
        names.update((a, b))
    names.update(re.findall(r'name == "([^"]+)"', body))
    return names


@lru_cache(maxsize=None)
def provider_classes() -> dict[str, set[str]]:
    """unit name -> C++ class Provider::create instantiates for it."""
    text = _read(CLASSES_DIR / "Core" / "Provider.hpp")
    out: dict[str, set[str]] = {}
    for line in text.splitlines():
        found = re.findall(r"ptr = new (\w+)\(\)", line)
        if not found:
            continue
        for name in re.findall(r'"([^"]+)"', line.split("ptr =")[0]):
            out.setdefault(name, set()).update(found)
    return out


def class_name(unit: str) -> str:
    return re.sub(r"[^A-Za-z0-9]", "", unit)


_CREATE_SUMMON = re.compile(r'create(?:Clone|Summon)Hero<\w+>\(\s*(?:\w+::(\w+)|"([^"]+)")\s*\)')


@lru_cache(maxsize=None)
def class_summons(unit: str) -> tuple[str, ...]:
    """Units the unit's C++ class creates in createClone() (createCloneHero<T>(SummonEnum::X) /
    createSummonHero<T>("X")): what its setClone events actually spawn."""
    out: list[str] = []
    for cls in sorted(provider_classes().get(unit, set()) | {class_name(unit)}):
        for sub in ("Shinobi", "Kuchiyose"):
            path = CLASSES_DIR / "Core" / sub / f"{cls}.hpp"
            if path.exists():
                for enum_name, literal in _CREATE_SUMMON.findall(_read(path)):
                    name = enum_name or literal
                    if name not in out:
                        out.append(name)
    return tuple(out)


@lru_cache(maxsize=None)
def hero_list_cpp() -> set[str]:
    text = _read(CLASSES_DIR / "Data" / "UnitDefines.h")
    m = re.search(r"kHeroList\[\]\s*=\s*\{(.*?)\};", text, re.S)
    body = m.group(1) if m else ""
    body = re.sub(r"//[^\n]*", "", body)
    return set(_resolve_names(body))


@lru_cache(maxsize=None)
def select_heroes_lua() -> list[str]:
    text = _read(LUA_DIR / "class" / "basic.lua")
    m = re.search(r"ns\.CharactersLayout\s*=\s*\{(.*?)\n\}", text, re.S)
    body = re.sub(r"--[^\n]*", "", m.group(1)) if m else ""
    return re.findall(r"'([^']+)'", body)


@lru_cache(maxsize=None)
def skin_heroes_lua() -> list[str]:
    path = LUA_DIR / "class" / "HeroSkins.lua"
    if not path.exists():
        return []
    text = _read(path)
    m = re.search(r"HeroSkins\.ByBase\s*=\s*\{(.*?)\n\}", text, re.S)
    body = re.sub(r"--[^\n]*", "", m.group(1)) if m else ""
    return re.findall(r"id\s*=\s*'([^']+)'", body)


@lru_cache(maxsize=None)
def custom_heroes_lua() -> list[str]:
    text = _read(LUA_DIR / "utils" / "utils.lua")
    m = re.search(r"registerCustomHeroUISprites\(\).*?local heroes\s*=\s*\{(.*?)\}", text, re.S)
    return re.findall(r"'([^']+)'", m.group(1)) if m else []


@lru_cache(maxsize=None)
def setmon_behaviours() -> set[str]:
    """Mon behaviour keys CharacterBase::setMon or MonProvider handles; anything else falls
    to doAI() (the Mon walks/idles forever: 'effect never disappears')."""
    text = _read(CLASSES_DIR / "CharacterBase.cpp")
    m = re.search(r"void CharacterBase::setMon\(.*?\n\}", text, re.S)
    body = m.group(0) if m else ""
    out = set(re.findall(r'monName == "([^"]+)"', body))
    for enum, const in re.findall(r"monName == (\w+)::(\w+)", body):
        out.add(const)
    mp = CLASSES_DIR / "Core" / "Mon" / "MonProvider.hpp"
    if mp.exists():
        mp_text = _read(mp)
        out.update(re.findall(r'key == "([^"]+)"', mp_text))
        for enum, const in re.findall(r"key == (\w+)::(\w+)", mp_text):
            out.add(const)
    return out


# Mons that are removed by code (timers, master callbacks), not by setDetonation
PERSISTENT_MONS = {"CircleMark", "Kubi", "Aura_01", "Aura_02"}


@lru_cache(maxsize=None)
def monprovider_behaviours() -> set[str]:
    """Behaviour keys with their own Mon class (lifetime handled in C++)."""
    mp = CLASSES_DIR / "Core" / "Mon" / "MonProvider.hpp"
    if not mp.exists():
        return set()
    text = _read(mp)
    out = set(re.findall(r'key == "([^"]+)"', text))
    out.update(c for _, c in re.findall(r"key == (\w+)::(\w+)", text))
    out.update(re.findall(r'monFile == "([^"]+)"', text))
    return out


def mon_behaviour(acts) -> str | None:
    if not acts:
        return None
    for k, v in acts[0].data:
        if k == "behaviour" and v:
            return v
    return None


@lru_cache(maxsize=None)
def special_traps() -> set[str]:
    """setTrap names handled in C++ without a Unit/Mon XML (CharacterBase::setTrap & onSetTrap)."""
    traps = set(re.findall(r'trapName == "([^"]+)"', _read(CLASSES_DIR / "CharacterBase.cpp")))
    for p in (CLASSES_DIR / "Core" / "Shinobi").glob("*.hpp"):
        traps.update(re.findall(r'trapType == "([^"]+)"', _read(p)))
    return traps


def base_chain(hero: str) -> list[str]:
    """Hero followed by every form that transforms into it (its ancestors)."""
    inverse: dict[str, list[str]] = {}
    for src, dst in transform_map().items():
        inverse.setdefault(dst, []).append(src)
    seen, stack = [], [hero]
    while stack:
        h = stack.pop()
        if h in seen:
            continue
        seen.append(h)
        stack.extend(inverse.get(h, []))
    return seen


def extras_owner_map() -> dict[str, list[str]]:
    """unit name -> heroes whose PRELOAD_EXTRAS load that unit's sheets."""
    out: dict[str, list[str]] = {}
    for owner, extras in PRELOAD_EXTRAS.items():
        for e in extras:
            if e[0] in ("char", "deferred"):
                unit = e[1]
            elif e[0] == "plist":
                unit = Path(e[1]).parent.name
            else:
                unit = e[3] or e[1]
            if unit != owner:
                out.setdefault(unit, []).append(owner)
    return out


def resident_with(hero: str) -> list[str]:
    """hero + every unit whose preload is active whenever hero is on screen."""
    owners = extras_owner_map()
    seen, stack = [], [hero]
    while stack:
        h = stack.pop()
        if h in seen:
            continue
        seen.append(h)
        stack.extend(base_chain(h)[1:])
        stack.extend(owners.get(h, []))
    return seen


@lru_cache(maxsize=None)
def display_aliases() -> dict[str, str]:
    """CharacterDisplayMeta::resolveCanonicalBase kExtraAliases (unit -> base for portraits/names)."""
    text = _read(CLASSES_DIR / "Data" / "CharacterDisplayMeta.h")
    m = re.search(r"kExtraAliases\s*=\s*\{(.*?)\};", text, re.S)
    return dict(re.findall(r'\{"([^"]+)",\s*"([^"]+)"\}', m.group(1))) if m else {}


def reachable_units() -> set[str]:
    """Units the game can actually spawn as heroes: select roster, random COM
    pool, transform closure and LoadLayer-preloaded forms."""
    out = set(select_heroes_lua()) | set(skin_heroes_lua()) | hero_list_cpp()
    # units spawned by name from game-mode code (Training dummies, Musou boss, ...)
    for f in (CLASSES_DIR / "GameMode").rglob("*.h*"):
        out.update(re.findall(r'"([A-Z][A-Za-z0-9&]+)"', _read(f)))
    out.discard("None")
    tmap = transform_map()
    changed = True
    while changed:
        changed = False
        for src, dst in tmap.items():
            if src in out and dst not in out:
                out.add(dst)
                changed = True
    for unit, owners in extras_owner_map().items():
        if any(o in out for o in owners):
            out.add(unit)
    return out


# Loader mirror
class Loader:
    def __init__(self, resources: Path = RESOURCES_DIR):
        self.res = resources
        self.case = CaseIndex(resources)

    def _shards(self, name, suffix, folder=""):
        folder = folder or name
        out = []
        for i in range(2, 61):
            rel = f"Unit/Ninja/{folder}/{name}{suffix}_{i}.plist"
            if not self.case.exists(rel):
                break
            out.append(rel)
        return out

    def _skill2(self, name):
        out = [rel for rel in (f"Unit/Ninja/{name}/{name}_Skill2.plist", f"Unit/Ninja/{name}/{name}_Skill_2.plist")
               if self.case.exists(rel)]
        return out + self._shards(name, "_Skill2") + self._shards(name, "_Skill_2")

    def char_sheets(self, name) -> list[str]:
        out = [rel for rel in (f"Unit/Ninja/{name}/{name}.plist", f"Unit/Ninja/{name}/{name}_Skill.plist")
               if self.case.exists(rel)]
        return out + self._shards(name, "") + self._shards(name, "_Skill") + self._skill2(name)

    def preload(self, name) -> list[str]:
        """Sheets LoadLayer::perloadCharIMG(name) loads (missing files included, so they get reported)."""
        out = []
        if self.case.exists(f"Unit/Ninja/{name}/{name}_Skill.plist"):
            out.append(f"Unit/Ninja/{name}/{name}_Skill.plist")
        out.append(f"Unit/Ninja/{name}/{name}.plist")
        out += self._shards(name, "") + self._shards(name, "_Skill") + self._skill2(name)
        for extra in PRELOAD_EXTRAS.get(name, []):
            if extra[0] == "plist":
                out.append(extra[1])
            elif extra[0] == "char":
                out += self.char_sheets(extra[1])
            elif extra[0] == "shards":
                out += self._shards(extra[1], extra[2], extra[3])
        return out

    def sheets_for(self, hero) -> list[str]:
        """Sheets resident when `hero` is on screen: its own preload plus the
        preload of every base form that transforms into it and of every hero
        whose LoadLayer branch preloads it (Pain -> AsuraPath, ...)."""
        out = []
        for h in resident_with(hero):
            folder_hero = h
            if self.case.exists(f"Unit/Ninja/{folder_hero}/{folder_hero}.xml"):
                out += self.preload(folder_hero)
        if not out:
            # Kuchiyose/Kugutsu/Guardian units: their own plist only
            for folder in UNIT_FOLDERS[1:]:
                rel = f"Unit/{folder}/{hero}/{hero}.plist"
                if self.case.exists(rel):
                    out.append(rel)
        seen, uniq = set(), []
        for s in out:
            if s not in seen:
                seen.add(s)
                uniq.append(s)
        return uniq

    def frames_of(self, rel) -> dict:
        data = _plist_cached(str(self.res / rel))
        return (data or {}).get("frames", {}) if isinstance(data, dict) else {}

    def frame_set(self, sheets) -> set[str]:
        out = set()
        for rel in sheets:
            for name in self.frames_of(rel):
                out.add(norm_frame(name))
        return out


@lru_cache(maxsize=None)
def global_frame_owners(res_str: str) -> dict[str, set[str]]:
    """frame name -> set of top-level owners (Unit/<kind>/<Owner>) defining it."""
    res = Path(res_str)
    owners: dict[str, set[str]] = {}
    for pl in res.glob("Unit/*/*/*.plist"):
        data = _plist_cached(str(pl))
        if not isinstance(data, dict):
            continue
        owner = pl.parent.name
        for name in data.get("frames", {}):
            owners.setdefault(norm_frame(name), set()).add(owner)
    return owners


# XML parsing (mirrors KTools::readXMLToArray)
@dataclass
class Action:
    index: int
    name: str
    data: list[tuple[str, str]]
    frames: list[str]
    events: list[tuple[str, str]]  # (key, value)
    has_frame_tag: bool


def parse_unit_xml(path: Path, hero: str, report: Report, label: str) -> list[Action] | None:
    try:
        raw = path.read_bytes()
    except OSError:
        report.add(hero, "xml-missing", "error", f"{label} not found: {path.name}")
        return None
    if raw[:3] == b"\xef\xbb\xbf" or raw[:1].isspace():
        report.add(hero, "xml-parse", "warning", f"{label} starts with BOM/whitespace before <?xml (tinyxml2 may reject it)")
    try:
        root = ET.fromstring(raw)
    except ET.ParseError as e:
        report.add(hero, "xml-parse", "error", f"{label} parse error: {e}")
        return None
    actions = []
    for idx, act in enumerate(list(root)):
        data, frames, events, has_frame = [], [], [], False
        for node in act:
            if node.tag == "frame":
                has_frame = True
                for fe in node:
                    if fe.tag == "f":
                        frames.append(fe.text or "")
                        continue
                    if not fe.attrib:
                        report.add(hero, "xml-attr", "error",
                                   f"{label} action #{idx} '{act.get('name')}': <{fe.tag}> without attribute (NULL deref in KTools)")
                        continue
                    key = next(iter(fe.attrib.values()))
                    events.append((key, (fe.text or "").strip()))
            else:
                if node.tag.lower() == "frame" or node.tag == "frames":
                    report.add(hero, "xml-attr", "error",
                               f"{label} action #{idx}: tag <{node.tag}> must be exactly <frame>")
                for de in node:
                    if not de.attrib:
                        report.add(hero, "xml-attr", "error",
                                   f"{label} action #{idx} '{act.get('name')}': data <{de.tag}> without attribute")
                        continue
                    data.append((next(iter(de.attrib.values())), (de.text or "").strip()))
        actions.append(Action(idx, act.get("name") or act.tag, data, frames, events, has_frame))
        for k, v in data:
            if k != "attackValue":
                continue
            try:
                negative = float(v) < 0
            except ValueError:
                negative = False
            if negative:
                # CharacterBase::readData reads it with uintValue(): -660 becomes ~4.29e9
                report.add(hero, "stat-negative", "error",
                           f"{label} '{act.get('name')}': attackValue {v} < 0 (read as unsigned -> huge value)")
    return actions


def class_has_override(cls: str, method: str, seen: set[str] | None = None) -> bool:
    """True when class `cls` (or a class it includes) overrides `method`.

    Heroes share implementations through small bases (ImmortalSasuke : Sasuke,
    Sasori : Kankuro, Hashirama : StanceShinobi), so a plain text search of the unit's own header
    would report a working stance as missing.
    """
    seen = seen or set()
    if cls in seen:
        return False
    seen.add(cls)
    for sub in ("Shinobi", "Kuchiyose"):
        header = CLASSES_DIR / "Core" / sub / f"{cls}.hpp"
        if not header.exists():
            continue
        text = _read(header)
        if re.search(rf"\b{method}\s*\(", text):
            return True
        for inc in re.findall(r'#include\s+"([^"]+\.hpp)"', text):
            # includes are written both flat ("Sasuke.hpp") and path-qualified
            # ("Core/Shinobi/GenericShinobi.hpp"); the class is the file stem either way
            if class_has_override(inc.rsplit("/", 1)[-1][: -len(".hpp")], method, seen):
                return True
        return False
    return False


def check_data_layout(hero, label, act: Action, report: Report):
    keys = [k for k, _ in act.data]
    for pos, (got, want) in enumerate(zip(keys, DATA_KEYS)):
        if got != want:
            report.add(hero, "data-order", "warning",
                       f"{label} '{act.name}': data slot {pos} is '{got}', engine reads '{want}' there (positional)")
            return


def sound_refs(act: Action) -> list[str]:
    out = []
    for key, val in act.events:
        if key in ("setSound", "setDSound") and val:
            out.append(val)
        elif key == "setRandomSound" and val:
            base = ""
            for item in [x for x in val.split(",") if x]:
                if "/" in item:
                    base = item[: item.rfind("/") + 1]
                    out.append(item)
                else:
                    out.append(base + item)
    return out


# Allowlist
def load_allowlist(path: Path = ALLOWLIST_PATH) -> list[dict]:
    if not path.exists() or tomllib is None:
        return []
    with open(path, "rb") as f:
        return tomllib.load(f).get("allow", [])


def is_allowed(issue: Issue, allow: list[dict]) -> bool:
    for a in allow:
        if a.get("hero") not in (issue.hero, "*"):
            continue
        if a.get("code") != issue.code:
            continue
        needle = a.get("match")
        if needle and needle not in issue.message:
            continue
        return True
    return False


# Per-hero checks
class Linter:
    def __init__(self, resources: Path = RESOURCES_DIR, check_registry: bool = True):
        self.res = resources
        self.loader = Loader(resources)
        self.check_registry = check_registry
        self._entity_cache: dict[tuple, list[Action] | None] = {}
        self._summon_cache: dict[str, list[Issue]] = {}
        self._summon_stack: set[str] = set()

    # -- helpers
    def kind(self, hero) -> str:
        if hero in select_heroes_lua() or hero in skin_heroes_lua():
            return "select"
        if hero in transform_map().values():
            return "form"
        return "internal"

    def ui_frames(self) -> set[str]:
        if not hasattr(self, "_ui_frames"):
            self._ui_frames = self.loader.frame_set(UI_ATLASES)
        return self._ui_frames

    def _entity(self, folder, name, hero, report):
        key = (folder, name)
        if key not in self._entity_cache:
            path = self.res / "Unit" / folder / f"{name}.xml"
            if not self.loader.case.exists(f"Unit/{folder}/{name}.xml"):
                self._entity_cache[key] = None
            else:
                sub = Report()
                self._entity_cache[key] = parse_unit_xml(path, hero, sub, f"{folder}/{name}.xml")
                self._entity_cache[key + ("issues",)] = sub.issues
        return self._entity_cache[key]

    # -- main
    def lint_hero(self, hero: str, report: Report):
        """Errors of units the game never spawns (old variants such as Jugo2)
        are reported as warnings tagged 'unreachable'."""
        sub = Report()
        self._lint_hero(hero, sub)
        unreachable = hero not in reachable_units()
        for i in sub.issues:
            if unreachable and i.severity == "error":
                i.severity = "warning"
                i.message = "(unreachable unit) " + i.message
            report.issues.append(i)

    def _lint_hero(self, hero: str, report: Report):
        rel_xml = None
        for folder in UNIT_FOLDERS:
            if self.loader.case.exists(f"Unit/{folder}/{hero}/{hero}.xml"):
                rel_xml = f"Unit/{folder}/{hero}/{hero}.xml"
                break
        if rel_xml is None:
            report.add(hero, "xml-missing", "error",
                       f"no Unit/{{Ninja,Kuchiyose,Kugutsu,Guardian}}/{hero}/{hero}.xml (exact case) — Hero::setID returns early, unit invisible")
            return
        actions = parse_unit_xml(self.res / rel_xml, hero, report, f"{hero}.xml")
        if actions is None:
            return
        is_ninja = rel_xml.startswith("Unit/Ninja/")
        need = MIN_HERO_ACTIONS if is_ninja else MIN_ENTITY_ACTIONS
        if len(actions) < need:
            report.add(hero, "action-count", "error",
                       f"{len(actions)} actions, engine needs >= {need} ({', '.join(HERO_ACTION_NAMES[:need])}); "
                       f"missing slots read out of bounds (now padded empty -> no animation)")
        for a in actions[:need]:
            if not a.has_frame_tag:
                report.add(hero, "action-frame", "warning", f"action #{a.index} '{a.name}' has no <frame> element")
            check_data_layout(hero, f"{hero}.xml", a, report)
        for i, a in enumerate(actions[:len(HERO_ACTION_NAMES)]):
            expect = HERO_ACTION_NAMES[i]
            if a.name and a.name.lower() != expect.lower():
                report.add(hero, "action-order", "warning",
                           f"action #{i} is named '{a.name}', engine treats slot {i} as {expect}")

        sheets = self.loader.sheets_for(hero) if is_ninja else self.loader.sheets_for(hero)
        self.lint_sheets(hero, sheets, report, own_folder=Path(rel_xml).parent)
        available = self.loader.frame_set(sheets) | self.loader.frame_set(GLOBAL_SHEETS)
        if is_ninja:
            self.lint_pivot(hero, actions, sheets, report)
        owners = global_frame_owners(str(self.res))
        own_frames = self.loader.frame_set([pl for pl in sheets if Path(pl).parent.name == hero])
        co_resident = set(resident_with(hero))
        for u, own_list in extras_owner_map().items():
            if hero in own_list:
                co_resident.add(u)
        if hero in transform_map():
            co_resident.add(transform_map()[hero])
        collisions: dict[str, list[str]] = {}
        for f in own_frames:
            for other in (owners.get(f, set()) & co_resident) - {hero}:
                if (self.res / "Unit" / "Ninja" / other).is_dir():
                    collisions.setdefault(other, []).append(f)
        for other, fs in sorted(collisions.items()):
            report.add(hero, "frame-collision", "error",
                       f"{len(fs)} frame(s) in {hero}'s own sheets also defined by co-resident {other} "
                       f"(global SpriteFrameCache collision): {sorted(fs)[:4]}")

        for a in actions:
            refs = [norm_frame(f) for f in a.frames if f.strip()]
            missing = [f for f in refs if f not in available]
            ws = [f for f in a.frames if f != f.strip()]
            if ws:
                report.add(hero, "frame-whitespace", "error",
                           f"'{a.name}': frame names with surrounding whitespace never match: {ws[:3]}")
            if missing:
                foreign = [f for f in missing if f in owners]
                absent = [f for f in missing if f not in owners]
                if absent:
                    report.add(hero, "frame-missing", "error",
                               f"'{a.name}': {len(set(absent))} frame(s) exist in no sheet: {sorted(set(absent))[:5]}")
                if foreign:
                    who = sorted({o for f in foreign for o in owners[f]})
                    report.add(hero, "frame-foreign", "warning",
                               f"'{a.name}': {len(set(foreign))} frame(s) only in sheets this hero does not load "
                               f"(owners: {who[:4]}); visible only if that unit is in the match: {sorted(set(foreign))[:4]}")
            if refs and len(missing) == len(refs):
                report.add(hero, "action-empty", "error",
                           f"'{a.name}': none of its {len(refs)} frames resolve -> action runs instantly/null (blink or invisible)")
            if a.index == 0 and not refs:
                report.add(hero, "frame-missing", "error", "Idle has no frames -> unit not rendered")
            buff = BUFF_EFFECT_FRAMES.get(dict(a.data).get("attackType", ""))
            if buff and any(k == "setBuff" for k, _ in a.events):
                need = [f"{buff[0]}{i:02d}" for i in range(1, buff[1] + 1)]
                lack = [f for f in need if f not in available]
                if lack:
                    report.add(hero, "buff-frame-missing", "error",
                               f"'{a.name}': buff effect frames missing from loaded sheets: {lack[:4]}")
            # events
            for key, val in a.events:
                if key not in KNOWN_EVENTS:
                    report.add(hero, "event-unknown", "warning", f"'{a.name}': event '{key}' is ignored by the engine")
                elif key == "setTrap" and val in special_traps():
                    pass
                elif key in ("setMon", "setDMon", "setTrap") and val:
                    self.lint_entity(hero, "Mon", val, available, report, a.name, key)
                elif key == "setSpawn" and val:
                    self.lint_spawn(hero, val, report, a.name)
                elif key == "setBullet" and val:
                    self.lint_entity(hero, "Projectile", val, available, report, a.name, key)
                elif key == "setTransform":
                    if hero not in transform_map():
                        report.add(hero, "transform-unregistered", "error",
                                   f"'{a.name}': setTransform but CharacterRegistry::getTransformTarget has no entry for {hero}")
            for snd in sound_refs(a):
                self.lint_sound(hero, a.name, snd, report)
            # stats sanity (skills only)
            if a.index >= 7:
                d = dict(a.data)
                try:
                    if int(float(d.get("attackValue", "0") or 0)) >= 100000:
                        report.add(hero, "stat-sanity", "warning", f"'{a.name}': attackValue {d['attackValue']} looks like a cheat")
                except ValueError:
                    pass
                if 8 <= a.index <= 12 and d.get("cd", "1").strip() in ("0", "") and any(f.strip() for f in a.frames):
                    report.add(hero, "stat-sanity", "warning", f"'{a.name}': cooldown 0")
            if a.index == 0 and is_ninja:
                d = dict(a.data)
                try:
                    if int(float(d.get("attackRangeY", "80") or 0)) <= 0:
                        report.add(hero, "stat-sanity", "warning",
                                   f"Idle attackRangeY (unit height) {d.get('attackRangeY')}: HP bar drawn over the feet")
                    if hero in select_heroes_lua() and int(float(d.get("attackValue", "0") or 0)) > SELECTABLE_MAX_HP:
                        report.add(hero, "stat-sanity", "warning",
                                   f"Idle attackValue (max HP) {d.get('attackValue')} > {SELECTABLE_MAX_HP} (stock max)")
                except ValueError:
                    pass
            if a.index == 0 and any(k == "setCounter" for k, _ in a.events):
                report.add(hero, "stat-sanity", "warning", "Idle contains setCounter (mod-pack cheat loop)")

        if self.check_registry and is_ninja:
            self.lint_registry(hero, report)
            self.lint_ui(hero, report)
        if is_ninja and len(actions) > 1:
            for k, v in actions[1].events:
                try:
                    fast = k == "setDelay" and float(v) < -2
                except (TypeError, ValueError):
                    fast = False
                if fast:
                    report.add(hero, "walk-speed", "warning",
                               f"'Walk' setDelay {v}: frames play at {max(0.01, 0.1 + float(v) / 100):.2f} s instead "
                               f"of 0.10 s, legs cycle faster than the stock walk")
                    break
        summoned_only = hero in extras_owner_map() and hero not in transform_map().values()
        ougi_idx = 11 if hero in {"NagatoKid"} else 12
        if is_ninja and len(actions) > ougi_idx and hero in reachable_units() and not summoned_only and \
                not any(k == "setOugis" for k, _ in actions[ougi_idx].events):
            report.add(hero, "ougi-cutin", "warning",
                       "skill05 (ougi 2) has no setOugis event: the ougi plays without the CutIn panel")
        if is_ninja and hero not in reachable_units():
            report.add(hero, "unreachable", "warning",
                       "not in select roster, kHeroList or any transform/preload chain: game never spawns it")
        self.lint_summons(hero, actions, report)

    def spawned_summons(self, hero, actions) -> list[str]:
        """Kuchiyose/Kugutsu/Guardian units the hero puts on the field: every `setSpawn <Unit>` target,
        and for `setClone` the units its class creates in createClone() plus the Kuchiyose sheets its
        LoadLayer branch preloads. Ninja units are left out (they are linted as heroes themselves)."""
        names: list[str] = []
        events = [(k, v) for a in actions for k, v in a.events]
        for k, v in events:
            if k == "setSpawn" and v and v.split(",")[0].strip():
                names.append(v.split(",")[0].strip())
        if any(k == "setClone" for k, _ in events):
            names += list(class_summons(hero))
            names += [Path(e[1]).parent.name for e in PRELOAD_EXTRAS.get(hero, [])
                      if e[0] == "plist" and e[1].startswith("Unit/Kuchiyose/")]
        out = []
        for n in names:
            if n == hero or n in out:
                continue
            if any(self.loader.case.exists(f"Unit/{f}/{n}/{n}.xml") for f in UNIT_FOLDERS[1:]):
                out.append(n)
        return out

    def lint_summons(self, hero, actions, report):
        """A summon's broken data (case-mismatched sound, missing frame) is the summoner's bug: lint
        each spawned unit like a hero and report its issues under the summoner, so `check <Hero>
        --strict` and `check --all` both catch it."""
        for unit in self.spawned_summons(hero, actions):
            if unit in self._summon_stack:
                continue
            if unit not in self._summon_cache:
                sub = Report()
                self._summon_stack.add(unit)
                try:
                    self._lint_hero(unit, sub)
                finally:
                    self._summon_stack.discard(unit)
                self._summon_cache[unit] = sub.issues
            for i in self._summon_cache[unit]:
                report.add(hero, i.code, i.severity, f"summon {unit}: {i.message}")

    def lint_entity(self, hero, folder, name, available, report, action, key):
        acts = self._entity(folder, name, hero, report)
        if acts is None:
            sev = "warning" if key == "setTrap" else "error"
            report.add(hero, "mon-missing", sev,
                       f"'{action}': {key} '{name}' but Unit/{folder}/{name}.xml does not exist (exact case)")
            return
        for iss in self._entity_cache.get((folder, name, "issues"), []):
            report.add(hero, iss.code, iss.severity, iss.message)
        if len(acts) < MIN_ENTITY_ACTIONS:
            report.add(hero, "action-count", "error",
                       f"Unit/{folder}/{name}.xml has {len(acts)} actions, needs {MIN_ENTITY_ACTIONS}")
        if folder == "Mon" and key in ("setMon", "setDMon"):
            beh = mon_behaviour(acts) or name
            if beh not in setmon_behaviours():
                report.add(hero, "mon-default-ai", "warning",
                           f"'{action}': Mon '{name}' (behaviour '{beh}') has no setMon branch -> doAI(): "
                           f"walks/idles until killed. Effects need <p type=\"behaviour\">Effect</p> (or an existing name)")
            ends = {k for k, _ in acts[7].events} if len(acts) > 7 else set()
            if not ends & {"setDetonation", "setResume"} and beh not in monprovider_behaviours() \
                    and beh not in PERSISTENT_MONS:
                report.add(hero, "mon-no-end", "warning",
                           f"'{action}': Mon '{name}' nAttack has no setDetonation: after its animation it stays "
                           f"in the game (invisible/idle) until the match ends")
        for a in acts:
            for snd in sound_refs(a):
                self.lint_sound(hero, f"{folder}/{name}", snd, report)
        missing = sorted({norm_frame(f) for a in acts for f in a.frames if f.strip() and norm_frame(f) not in available})
        if missing:
            report.add(hero, "mon-frame-missing", "error",
                       f"'{action}': {folder}/{name} frames not in sheets loaded for {hero}: {missing[:5]}")

    def lint_spawn(self, hero, spec, report, action):
        """`setSpawn <Unit>,<seconds>`: the named unit must exist and be resident (one-sheet summons
        are preloaded by LoadLayer::perloadCharIMG; a missing preload = invisible spawn)."""
        unit = spec.split(",")[0].strip()
        if not unit:
            report.add(hero, "spawn-missing", "error", f"'{action}': setSpawn without a unit name")
            return
        folder = next((f for f in UNIT_FOLDERS if self.loader.case.exists(f"Unit/{f}/{unit}/{unit}.xml")), None)
        if folder is None:
            report.add(hero, "spawn-missing", "error",
                       f"'{action}': setSpawn '{unit}' but no Unit/{'{Ninja,Kuchiyose,Kugutsu,Guardian}'}/{unit}/{unit}.xml exists")
            return
        plist = f"Unit/{folder}/{unit}/{unit}.plist"
        if self.loader.case.exists(plist) and plist not in self.loader.sheets_for(hero):
            report.add(hero, "spawn-unloaded", "error",
                       f"'{action}': setSpawn '{unit}' but {plist} is not preloaded for {hero} "
                       f"(add a LoadLayer branch + PRELOAD_EXTRAS entry)")

    def lint_sound(self, hero, action, snd, report):
        rel = snd.replace("\\", "/").lstrip("/")
        if not rel.startswith("Audio/"):
            report.add(hero, "sound-missing", "error", f"'{action}': sound path '{snd}' is not under Audio/")
            return
        if self.loader.case.exists(rel):
            kind = audio_kind(self.res / rel)
            ext = Path(rel).suffix.lower().lstrip(".")
            if kind != ext and not (kind == "unknown"):
                report.add(hero, "sound-format", "warning", f"'{action}': {rel} is {kind} data with .{ext} extension")
            return
        variant = self.loader.case.case_variant(rel)
        if variant:
            report.add(hero, "sound-case", "error",
                       f"'{action}': '{rel}' only exists as '{variant}' (works on macOS, silent on Android)")
        else:
            report.add(hero, "sound-missing", "error", f"'{action}': '{rel}' does not exist")

    # -- pivot / foot baseline
    def _frame_foot(self, sheets, name):
        """Height (px) of the lowest opaque pixel above the sprite anchor (0.5, 0), computed the
        way cocos2d-x draws format-2 frames (offset + (sourceSize-rect)/2) plus the transparent
        rows at the bottom of the packed rect. None when it cannot be measured."""
        try:
            from PIL import Image
        except ImportError:
            return None
        for rel in sheets:
            frames = self.loader.frames_of(rel)
            fd = frames.get(name) or frames.get(name + ".png")
            if fd is None:
                continue
            nums = lambda k: [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", str(fd.get(k, "")))]
            if "frame" not in fd or "offset" not in fd:
                return None
            x, y, w, h = nums("frame")
            sw, sh = (nums("sourceSize") + [w, h])[:2]
            ox, oy = (nums("offset") + [0, 0])[:2]
            if w <= 0 or h <= 0:
                return None
            data = _plist_cached(str(self.res / rel)) or {}
            tex = (data.get("metadata") or {}).get("textureFileName") or Path(rel).with_suffix(".png").name
            png = self.res / Path(rel).parent / tex
            if png.suffix != ".png" or not png.exists():
                return None
            img = self._png_cache.get(png)
            if img is None:
                img = Image.open(png).convert("RGBA")
                self._png_cache[png] = img
            rotated = fd.get("rotated") or fd.get("textureRotated")
            cw, ch = (h, w) if rotated else (w, h)
            crop = img.crop((int(x), int(y), int(x + cw), int(y + ch)))
            if rotated:
                crop = crop.rotate(90, expand=True)
            bbox = crop.getchannel("A").getbbox()
            if bbox is None:
                return None
            bottom_gap = crop.height - bbox[3]
            return (sh - h) / 2 + oy + bottom_gap
        return None

    def _frame_size(self, sheets, name):
        """sourceSize (w, h) of a frame, the way the engine draws it. None when unknown."""
        if not name:
            return None
        for rel in sheets:
            fd = self.loader.frames_of(rel).get(name) or self.loader.frames_of(rel).get(name + ".png")
            if fd is None or "frame" not in fd:
                continue
            nums = lambda k: [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", str(fd.get(k, "")))]
            rect = nums("frame")
            if len(rect) < 4:
                return None
            sw, sh = (nums("sourceSize") + rect[2:4])[:2]
            return sw, sh
        return None

    @staticmethod
    def _is_backdrop(size, base) -> bool:
        """A cinematic / arena panel drawn around the caster (e.g. PainRoninSamurai skill05's
        515x370 ougi panels) is not the hero body: its first-frame foot says nothing about the
        hero's pivot, so it must not be reported as a jump."""
        if not size or not base:
            return False
        return size[0] > base[0] * 2.0 and size[1] > base[1] * 1.5

    def lint_pivot(self, hero, actions, sheets, report):
        """Skill frames drawn far above the Idle feet = lost pivot (the 'jumps to the top of the
        screen when casting' bug), and Walk frames drifting vertically from the Idle feet."""
        if not hasattr(self, "_png_cache"):
            self._png_cache = {}
        idle = next((norm_frame(f) for f in actions[0].frames if f.strip()), None) if actions else None
        base = self._frame_foot(sheets, idle) if idle else None
        base_size = self._frame_size(sheets, idle)
        if base is None:
            return
        if len(actions) > 1:
            for wf in actions[1].frames:
                fname = norm_frame(wf)
                foot = self._frame_foot(sheets, fname) if fname else None
                if foot is not None and abs(foot - base) > WALK_PIVOT_TOLERANCE:
                    report.add(hero, "pivot-drift", "warning",
                               f"'Walk': frame {fname} drifts {foot - base:+.0f} px vertically from Idle feet")
                    break
        for a in actions[7:]:
            first = next((norm_frame(f) for f in a.frames if f.strip()), None)
            if self._is_backdrop(self._frame_size(sheets, first), base_size):
                continue
            foot = self._frame_foot(sheets, first) if first else None
            if foot is not None and foot - base > PIVOT_TOLERANCE:
                report.add(hero, "pivot-drift", "warning",
                           f"'{a.name}': first frame {first} is drawn {foot - base:.0f} px above the Idle feet "
                           f"(lost offset/pivot -> hero jumps up when casting; allowlist only real aerial skills)")
            # No "sinks below the feet" rule: ground splashes, smoke and craters legitimately extend
            # below the feet, and raising those frames lifted the whole body (NarutoRikudou skill02
            # "jumps up" bug). Frame placement must stay identical to the source package.

    def lint_sheets(self, hero, sheets, report, own_folder: Path):
        loaded = set(sheets)
        for rel in sheets:
            if not self.loader.case.exists(rel):
                variant = self.loader.case.case_variant(rel)
                if rel.endswith(f"/{hero}.plist") and own_folder.name == hero:
                    if variant:
                        report.add(hero, "plist-missing", "error", f"main sheet {rel} only exists as {variant} (force close on Android)")
                    elif any((self.res / own_folder).glob("*.plist")):
                        report.add(hero, "plist-missing", "error", f"main sheet {rel} missing (other plists exist but are named off-pattern)")
                elif not rel.endswith(f"/{hero}.plist"):
                    report.add(hero, "plist-missing", "error", f"preload sheet {rel} missing")
                continue
            data = _plist_cached(str(self.res / rel))
            if not isinstance(data, dict):
                report.add(hero, "plist-format", "error", f"{rel} is not a readable plist")
                continue
            meta = data.get("metadata", {}) or {}
            fmt = meta.get("format", 0)
            tex = meta.get("realTextureFileName") or meta.get("textureFileName") or Path(rel).with_suffix(".png").name
            tex_rel = str(Path(rel).parent / tex)
            if not self.loader.case.exists(tex_rel):
                report.add(hero, "texture-missing", "error", f"{rel}: texture '{tex}' not found (exact case)")
                continue
            if tex_rel.endswith(".png"):
                size = png_size(self.res / tex_rel)
                if size and (size[0] > MAX_TEXTURE or size[1] > MAX_TEXTURE):
                    report.add(hero, "texture-size", "error",
                               f"{tex_rel} is {size[0]}x{size[1]} > {MAX_TEXTURE}: GPU refuses it, whole sheet invisible")
                if size:
                    out = []
                    for fname, fd in data.get("frames", {}).items():
                        if fmt == 3 and "anchor" not in fd:
                            report.add(hero, "plist-format", "error",
                                       f"{rel}: format 3 frame '{fname}' without 'anchor' -> engine offsets it by (-50,-50)")
                            break
                        r = frame_rect(fd)
                        if not r:
                            continue
                        x, y, w, h = r
                        rotated = fd.get("rotated") or fd.get("textureRotated")
                        if rotated:
                            w, h = h, w
                        if x + w > size[0] + 0.5 or y + h > size[1] + 0.5:
                            out.append(fname)
                    if out:
                        report.add(hero, "frame-bounds", "error", f"{rel}: {len(out)} frame rect(s) outside the PNG: {out[:3]}")
        own_dir = self.res / own_folder
        for pl in sorted(own_dir.glob("*.plist")):
            rel = f"{own_folder.as_posix()}/{pl.name}"
            if rel not in loaded and not _is_extra_sheet(rel):
                report.add(hero, "sheet-unloaded", "warning",
                           f"{pl.name} is never loaded by LoadLayer (name off-pattern or shard numbering gap)")

    def lint_registry(self, hero, report):
        kind = self.kind(hero)
        if kind == "internal":
            return
        if hero not in provider_names():
            report.add(hero, "registry", "error", "not in Core/Provider.hpp -> falls back to DefaultAI (COM stands still)")
        if hero not in hero_enum():
            report.add(hero, "registry", "warning", "no mk_const in Enums/HeroEnum.h")
        if kind == "select" and hero in select_heroes_lua() and hero not in hero_list_cpp():
            report.add(hero, "registry", "warning", "not in Data/UnitDefines.h kHeroList (never a random COM)")

    def lint_ui(self, hero, report):
        kind = self.kind(hero)
        if kind == "internal":
            return
        ui = self.ui_frames()

        # UI asset validation (required for all new/existing select & form heroes).
        for label, tmpl in NSWOS_HERO_ASSETS:
            if kind == "form" and label not in NSWOS_FORM_ASSETS:
                continue
            rel = tmpl.format(h=hero)
            if not self.loader.case.exists(rel) or png_size(self.res / rel) is None:
                sev = "error" if kind == "select" else "warning"
                report.add(hero, "ui-missing", sev, f"no {label} art ({rel})")
        cutin_id = NSWOS_CUTIN_ALIASES.get(hero, hero)
        cutin_rel = f"OugisNSWOS/{cutin_id}_CutIn.png"
        if not self.loader.case.exists(cutin_rel) or png_size(self.res / cutin_rel) is None:
            sev = "error" if kind == "select" else "warning"
            report.add(hero, "ui-missing", sev, f"no nswos-CutIn art ({cutin_rel})")

        # Legacy UI files are optional/deprecated: validate format & bounds only if present on disk.
        for label, loose, frame, sizes in UI_ASSETS:
            if kind == "form" and label not in FORM_UI_ASSETS:
                continue
            rel = loose.format(h=hero)
            if self.loader.case.exists(rel):
                size = png_size(self.res / rel)
                if size is None:
                    report.add(hero, "ui-format", "error", f"{rel} is not a PNG")
                    continue
                w, h = size
                if sizes and (w, h) not in sizes:
                    report.add(hero, "ui-size", "error", f"{rel} is {w}x{h}, expected {' or '.join(f'{a}x{b}' for a, b in sizes)}")
                if label == "half" and (h < 180 or h > 270 or w < 120):
                    report.add(hero, "ui-size", "error", f"{rel} is {w}x{h}, expected height 180-270 and width >= 120")
                if label == "font" and (h not in (58, 63) or w < 140):
                    report.add(hero, "ui-size", "error", f"{rel} is {w}x{h}, expected height 58 (legacy 63) and width >= 140")
        # skill icons: present and not the same placeholder copied five times
        import hashlib
        seen = {}
        icon_max = 5 if hero in {"NagatoKid"} else 6
        for i in range(1, icon_max):
            rel = f"UI/{hero}_skill{i}.png"
            if self.loader.case.exists(rel):
                digest = hashlib.md5((self.res / rel).read_bytes()).hexdigest()
                seen.setdefault(digest, []).append(i)
            elif norm_frame(f"{hero}_skill{i}") not in ui:
                report.add(hero, "ui-skill-icon", "warning", f"skill{i} has no icon ({rel})")
        for digest, idx in seen.items():
            if len(idx) > 1:
                report.add(hero, "ui-skill-icon", "warning",
                           f"skill icons {idx} are the same image (blank placeholder?): pick a matching icon per skill")

    # -- global checks
    def lint_global(self, report: Report):
        cpp, lua = custom_heroes_cpp(), custom_heroes_lua()
        for h in sorted(set(cpp) - set(lua)):
            report.add(h, "registry", "warning", "in CharacterRegistry::getCustomHeroes but not in lua/utils/utils.lua list")
        for h in sorted(set(lua) - set(cpp)):
            report.add(h, "registry", "warning", "in lua/utils/utils.lua list but not in CharacterRegistry::getCustomHeroes")
        for h in select_heroes_lua():
            if h == "None":
                continue
            if not self.loader.case.exists(f"Unit/Ninja/{h}/{h}.xml"):
                report.add(h, "registry", "error", "listed in lua/class/basic.lua but Unit/Ninja/{h}/{h}.xml missing")
        for src, dst in transform_map().items():
            if not self.loader.case.exists(f"Unit/Ninja/{dst}/{dst}.xml"):
                report.add(src, "transform-unregistered", "error", f"transform target {dst} has no Unit/Ninja/{dst}/{dst}.xml")
        self.lint_audio_list(report)
        self.lint_lua_api(report)
        self.lint_classes(report)
        self.lint_mon_classes(report)
        self.lint_stance_kits(report)
        self.lint_reachable_portraits(report)

    @staticmethod
    def _head_portrait_bounds_error(head_path: Path) -> str | None:
        try:
            from PIL import Image
            import numpy as np
        except ImportError:
            return None
        try:
            with Image.open(head_path) as im:
                if im.size != (748, 206):
                    return None
                arr = np.asarray(im.convert("RGBA").crop((0, 0, 280, 206)))
        except Exception:
            return None
        a = arr[:, :, 3]
        ys, xs = np.where(a > 24)
        if len(xs) == 0:
            return f"{head_path.name}: portrait region (x<280) is empty"
        w = a[ys, xs].astype(np.float64)
        mx = float((xs * w).sum() / w.sum())
        my = float((ys * w).sum() / w.sum())
        bw = int(xs.max()) - int(xs.min())
        if bw < 75 or not (85.0 <= mx <= 165.0) or not (68.0 <= my <= 122.0):
            return (f"{head_path.name}: portrait centroid/width out of HUD bounds "
                    f"(mean=({mx:.1f},{my:.1f}), w={bw}; expected x in [85,165], y in [68,122], w>=75)")
        return None

    def lint_reachable_portraits(self, report: Report):
        """Every reachable unit must have HUD head art and a valid HasSlain portrait.
        A summon listed in CharacterDisplayMeta kExtraAliases (no HUD of its own) may use the
        art of the unit it aliases: HasSlainTemplate falls back to resolveCanonicalBase()."""
        ui = self.ui_frames()
        aliases = display_aliases()
        for u in sorted(reachable_units()):
            if u in aliases and (self.res / "Unit" / "Kuchiyose" / u).is_dir():
                u = aliases[u]
            head_rel = f"UI/NSWOS/hero/head/{u}.png"
            if not self.loader.case.exists(head_rel) or png_size(self.res / head_rel) is None:
                report.add(u, "ui-head-missing", "error", f"reachable unit missing {head_rel}")
            else:
                err = self._head_portrait_bounds_error(self.res / head_rel)
                if err:
                    report.add(u, "ui-head-bounds", "error", err)
            slain_rel = f"UI/NSWOS/hero/slain/{u}.png"
            if not (self.loader.case.exists(slain_rel) and png_size(self.res / slain_rel) is not None):
                report.add(u, "ui-slain-missing", "error",
                           f"reachable unit missing NSWOS HasSlain portrait ({slain_rel})")
        if self.check_registry and self.res.resolve() == RESOURCES_DIR.resolve():
            uf_path = Path(__file__).resolve().parent / "user_hero_faces.json"
            start = PROJECT_ROOT.parent.parent.parent
            branding = next((p / "raw_assets" / "branding" for p in (start, *start.parents)
                             if (p / "raw_assets" / "branding").is_dir()), start / "raw_assets" / "branding")
            if uf_path.exists() and branding.is_dir():
                try:
                    from PIL import Image
                    faces = json.loads(uf_path.read_text(encoding="utf-8"))
                    for hero, entry in faces.items():
                        if not isinstance(entry, list) or len(entry) < 4 or entry[3] not in ("heroes", "face_refs"):
                            report.add(hero, "ui-face-source", "error",
                                       f"user_hero_faces.json entry must be [ex, ey, s, 'heroes'|'face_refs']")
                            continue
                        ex, ey, _, src = float(entry[0]), float(entry[1]), float(entry[2]), entry[3]
                        img_p = branding / src / f"{hero}.png"
                        if not img_p.exists():
                            report.add(hero, "ui-face-source", "error",
                                       f"user_hero_faces.json source missing: raw_assets/branding/{src}/{hero}.png")
                            continue
                        with Image.open(img_p) as src_im:
                            bb = src_im.getbbox()
                            cw = (bb[2] - bb[0]) if bb else src_im.width
                            ch = (bb[3] - bb[1]) if bb else src_im.height
                        if not (0.0 <= ex < cw and 0.0 <= ey < ch):
                            report.add(hero, "ui-face-source", "error",
                                       f"user_hero_faces.json eye ({ex},{ey}) outside cropped {src}/{hero}.png ({cw}x{ch})")
                except ImportError:
                    pass
        for rel, line in online_hook_violations(PROJECT_ROOT):
            report.add("Online", "online-hook", "error",
                       f"{rel}:{line} references Online Battle code; only {sorted(ONLINE_HOOK_FILES)} may (isolation rule)")

    def lint_mon_classes(self, report: Report):
        """Priority Mons & Bullets have dedicated Core/Mon|Projectile/<Name>.hpp classes
        registered in MonProvider/BulletProvider; no migrated branch may remain in setMon/setBullet."""
        priority_mons = [
            "HiraishinMark", "ItachiSusano", "SasukeSusano", "ShindenSusano",
            "Kage", "Kage2", "KageFeng", "KageHand", "KageHands", "KageBom", "IbikiKage2",
            "Shenwei", "Sabaku", "SandBall", "SandBox", "SandHand", "SandWave",
            "Mouse", "InkBird", "InkDragon", "Snake", "Tiger", "SmallSlug",
        ]
        mon_provider = CLASSES_DIR / "Core" / "Mon" / "MonProvider.hpp"
        mp_text = _read(mon_provider) if mon_provider.exists() else ""
        for name in priority_mons:
            if not (CLASSES_DIR / "Core" / "Mon" / f"{name}.hpp").exists():
                report.add(name, "mon-class", "error", f"missing Classes/Core/Mon/{name}.hpp")
            elif f"{name}::create()" not in mp_text:
                report.add(name, "mon-class", "error", f"{name} not registered in MonProvider.hpp")

        priority_bullets = [
            "Amaterasu", "HiraishinKunai", "PaperSrk", "PaperSpear",
            "HugeSRK", "FlyKnife", "TentenSRK", "Shintenshin", "Shintenshin2",
            "Shinkujin1", "Shinkujin2",
        ]
        bullet_provider = CLASSES_DIR / "Core" / "Projectile" / "BulletProvider.hpp"
        bp_text = _read(bullet_provider) if bullet_provider.exists() else ""
        for name in priority_bullets:
            if not (CLASSES_DIR / "Core" / "Projectile" / f"{name}.hpp").exists():
                report.add(name, "mon-class", "error", f"missing Classes/Core/Projectile/{name}.hpp")
            elif f"{name}::create()" not in bp_text:
                report.add(name, "mon-class", "error", f"{name} not registered in BulletProvider.hpp")

        cb_path = CLASSES_DIR / "CharacterBase.cpp"
        if cb_path.exists():
            cb_text = _read(cb_path)
            s_mon = cb_text.find("void CharacterBase::setMon(")
            e_mon = cb_text.find("void CharacterBase::setMonPer(")
            if s_mon != -1 and e_mon != -1:
                set_mon_body = cb_text[s_mon:e_mon]
                migrated_mons = {p.stem for p in (CLASSES_DIR / "Core" / "Mon").glob("*.hpp")
                                 if p.stem not in ("MonCommon", "MonProvider")}
                for m in re.finditer(r'monName\s*==\s*(?:"(\w+)"|(?:SkillEnum|SummonEnum)::(\w+))', set_mon_body):
                    bname = m.group(1) or m.group(2)
                    if bname in priority_mons or bname in migrated_mons:
                        report.add(bname, "mon-class", "error",
                                   f"CharacterBase::setMon still branches on migrated Mon '{bname}'")
            s_bul = cb_text.find("void CharacterBase::setBullet(")
            e_bul = cb_text.find("void CharacterBase::setBulletGroup(")
            if s_bul != -1 and e_bul != -1:
                set_bul_body = cb_text[s_bul:e_bul]
                if "bulletName ==" in set_bul_body:
                    report.add("Bullet", "mon-class", "error",
                               "CharacterBase::setBullet must dispatch through BulletProvider/onSpawn")

    def lint_classes(self, report: Report):
        """Every playable unit, transform form, and guardian has its own C++ class (a form may
        share its base form's class); GenericShinobi/DefaultAI/Guardian are only bases."""
        classes = provider_classes()
        guardian_dir = RESOURCES_DIR / "Unit" / "Guardian"
        guardians = {d.name for d in guardian_dir.iterdir() if d.is_dir() and (d / f"{d.name}.xml").exists()} if guardian_dir.exists() else set()
        units = {h for h in select_heroes_lua() if h != "None"} | set(skin_heroes_lua()) | set(transform_map().values()) | guardians
        for unit in sorted(units):
            found = classes.get(unit)
            if not found:
                report.add(unit, "class", "error", "no Provider.hpp mapping")
                continue
            allowed = {class_name(u) for u in base_chain(unit)}
            # Provider may pick a clone/summon class by role on other lines (Naruto -> NarutoClone)
            cls = next((c for c in found if c in allowed), sorted(found)[0])
            if cls in ("GenericShinobi", "DefaultAI", "Guardian"):
                subdir = "Guardian" if unit in guardians else "Shinobi"
                report.add(unit, "class", "error",
                           f"uses the shared {cls}; give it Classes/Core/{subdir}/{class_name(unit)}.hpp")
            elif cls not in allowed:
                report.add(unit, "class", "error",
                           f"mapped to {cls}, expected its own class {class_name(unit)} (or its base form's)")
            elif unit in guardians:
                if not (CLASSES_DIR / "Core" / "Guardian" / f"{cls}.hpp").exists():
                    report.add(unit, "class", "error", f"class header Core/Guardian/{cls}.hpp missing")
            elif not any((CLASSES_DIR / "Core" / d / f"{cls}.hpp").exists() for d in ("Shinobi", "Kuchiyose")):
                report.add(unit, "class", "error", f"class header Core/Shinobi/{cls}.hpp missing")

    def lint_stance_kits(self, report: Report):
        """Stance kits (`*Buff` skill with setBuff 17/18 + positional actions 17-19) must apply
        their buff art and must not outlive their own cooldown.

        A pack ships the buffed idle/walk/nAttack as actions 17-19 (engine: skillSPC1..3). When the
        class has no changeAction() override those frames are never played (the buff is invisible),
        and CharacterBase::setBuff reads the duration from the skill's attackRangeY: 0 ends the
        stance on the next tick, a value above the cd keeps the stance running when it can be cast
        again. Both were real bugs (Hashirama skill03, PainRoninSamurai skill03).
        """
        classes = provider_classes()
        roster = {h for h in select_heroes_lua() if h != "None"} | set(skin_heroes_lua()) | set(transform_map().values())
        for hero in sorted(roster):
            path = self.res / "Unit" / "Ninja" / hero / f"{hero}.xml"
            try:
                actions = list(ET.parse(path).getroot())
            except (OSError, ET.ParseError):
                continue  # xml-missing / xml-parse already reported by lint_hero
            if len(actions) < 18:
                continue  # no stance actions (17-19) at all
            mapped = classes.get(hero, set())
            own = class_name(hero)
            if own in mapped:
                cls = own
            else:
                # a selectable unit may also be created as a Clone (Naruto -> NarutoClone); the
                # stance logic lives in the player/COM class, not the clone one
                cls = next(iter(sorted(c for c in mapped if not c.endswith("Clone"))), None)
            has_change_action = bool(cls) and class_has_override(cls, "changeAction")
            for act in actions[8:13]:
                data = {}
                events = []
                frames = 0
                for node in act:
                    if node.tag == "frame":
                        for fe in node:
                            if fe.tag == "f":
                                frames += 1
                            elif fe.attrib:
                                events.append((next(iter(fe.attrib.values())), (fe.text or "").strip()))
                    else:
                        for de in node:
                            if de.attrib:
                                data[next(iter(de.attrib.values()))] = (de.text or "").strip()
                if not data.get("attackType", "").endswith("Buff"):
                    continue
                buffs = [v for k, v in events if k == "setBuff"]
                if not any(b in ("17", "18") for b in buffs):
                    continue
                stance = [a for a in actions[17:20]
                          if any(n.tag == "frame" and any(f.tag == "f" for f in n) for n in a)]
                if not stance:
                    continue
                name = act.get("name", "?")
                if not has_change_action:
                    report.add(hero, "stance-no-change", "error",
                               f"{name}: setBuff {buffs[0]} stance art (actions 17-19) but {cls or 'class'} "
                               f"has no changeAction() override -> the stance never plays")
                try:
                    stay = float(int(float(data.get("attackRangeY", "0") or 0)))
                    cd = float(int(float(data.get("cd", "0") or 0)))
                except ValueError:
                    stay, cd = 0.0, 0.0
                # Ougis are chakra-gated with cd 1 by design: their stance can last longer.
                timed = act in actions[8:11]
                if stay <= 0:
                    report.add(hero, "stance-duration", "error",
                               f"{name}: setBuff {buffs[0]} duration (attackRangeY) is 0 -> stance ends immediately")
                elif timed and cd >= 5 and stay > cd:
                    report.add(hero, "stance-duration", "error",
                               f"{name}: setBuff {buffs[0]} duration {stay:g}s > cd {cd:g}s -> stance outlives its cooldown")

    def lint_lua_api(self, report: Report):
        """The engine is cocos2d-x 2.2 with tolua bindings: cocos2d-x 3 style calls
        (cc.FileUtils:getInstance(), :isFileExist()) are nil and raise a LUA ERROR at runtime."""
        bad = re.compile(r"\bcc\.[A-Z][a-z]\w*\s*:\s*\w+\(|:isFileExist\(")
        for f in sorted(LUA_DIR.rglob("*.lua")):
            for n, line in enumerate(_read(f).splitlines(), 1):
                code = line.split("--", 1)[0]
                if bad.search(code):
                    report.add("Lua", "lua-api", "error",
                               f"{f.relative_to(LUA_DIR)}:{n}: cocos2d-x 3 API not bound in this 2.x engine: {code.strip()[:80]}")

    def lint_audio_list(self, report: Report):
        path = self.res / "Audio" / "list.xml"
        try:
            root = ET.parse(path).getroot()
        except (ET.ParseError, OSError) as e:
            report.add("Audio", "audio-list", "error", f"Audio/list.xml unreadable: {e}")
            return
        for p in root.iter("path"):
            rel = (p.text or "").strip().replace("\\", "/")
            if rel and not self.loader.case.exists(rel):
                variant = self.loader.case.case_variant(rel)
                report.add(p.get("src", "Audio"), "audio-list", "error",
                           f"Audio/list.xml entry '{rel}' " + (f"only exists as '{variant}'" if variant else "does not exist"))


def _is_extra_sheet(rel: str) -> bool:
    for extras in PRELOAD_EXTRAS.values():
        for e in extras:
            if e[0] == "plist" and e[1] == rel:
                return True
    return False


# Entry points
def all_heroes(resources: Path = RESOURCES_DIR) -> list[str]:
    ninja = resources / "Unit" / "Ninja"
    return sorted(d.name for d in ninja.iterdir() if d.is_dir() and (d / f"{d.name}.xml").exists())


def run(heroes: list[str] | None, strict: bool = False, as_json: bool = False,
        resources: Path = RESOURCES_DIR, use_allowlist: bool = True, quiet_warnings: bool = False) -> int:
    linter = Linter(resources)
    report = Report()
    targets = heroes or all_heroes(resources)
    for h in targets:
        linter.lint_hero(h, report)
    if not heroes:
        linter.lint_global(report)
    allow = load_allowlist() if use_allowlist else []
    kept = []
    for i in report.issues:
        if allow and is_allowed(i, allow):
            report.allowed += 1
        else:
            kept.append(i)
    report.issues = kept
    errors = report.errors(strict)
    if as_json:
        print(json.dumps({"heroes": targets, "strict": strict, "allowed": report.allowed,
                          "issues": [i.__dict__ for i in report.issues]}, indent=1))
    else:
        for i in report.issues:
            if i.severity == "warning" and quiet_warnings and not strict:
                continue
            print(i.fmt())
        counts: dict[str, int] = {}
        for i in report.issues:
            counts[f"{i.severity}:{i.code}"] = counts.get(f"{i.severity}:{i.code}", 0) + 1
        n_err = sum(1 for i in report.issues if i.severity == "error")
        n_warn = len(report.issues) - n_err
        print(f"[NARSEN] Checked {len(targets)} unit(s): {n_err} error(s), {n_warn} warning(s), "
              f"{report.allowed} allowlisted" + (" [strict: warnings count as errors]" if strict else ""))
        if counts:
            print("[NARSEN] By code: " + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    return 1 if errors else 0


if __name__ == "__main__":
    import argparse
    ap = argparse.ArgumentParser(description="Strict Naruto Senki character linter")
    ap.add_argument("heroes", nargs="*")
    ap.add_argument("--strict", action="store_true")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--no-allowlist", action="store_true")
    a = ap.parse_args()
    raise SystemExit(run(a.heroes or None, a.strict, a.json, use_allowlist=not a.no_allowlist))
