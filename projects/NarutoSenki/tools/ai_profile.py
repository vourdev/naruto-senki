#!/usr/bin/env python3
"""Generate Classes/Data/AiProfiles.h — the per-skill data the shared COM/AUTO AI reads.

The hand-written XML data is enough for a human player but not for the AI: a skill's
`attackRangeX` is the swing box, not the distance its projectile/ summoned Mon travels, so
`GenericShinobi` used to walk into melee before firing a screen-wide skill, treated a damaging
buff as a support cast at 220 px, and had no idea which skill launches, pulls, stuns, heals,
gives invulnerability or opens a stance.

For every hero (and every transform form — they are separate units) and every skill 1-5 this tool
writes one row:

  reach  = max(|attackRangeX|, 32 + the distance its Projectile travels, the Mon's box reach),
           clamped to 480 (the arena is ~480 px per screen); this is the distance the AI stands at.
  flags  = Utility (no damage anywhere in the skill's Mon/Projectile closure), GapCloser
           (teleport / dash commands), Pull / Launch / Stun (hit reactions), Invuln, Heal,
           Stance17 / Stance18 (setBuff with a *Buff type), Summon (setClone/setSpawn/Summon),
           BuffWithDamage, AoE (>= 128 px box, or a wide Projectile/Mon),
           Transform (setTransform anywhere in the skill). A skill is treated as ranged by the AI
           when its reach is >= 150 px; there is no separate flag for it.

Run from projects/NarutoSenki:
    python3 tools/ai_profile.py            # rewrite Classes/Data/AiProfiles.h
    python3 tools/ai_profile.py --check    # exit 1 when the header is stale (used by the tests)
"""
from __future__ import annotations

import os
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
UNITS = PROJECT / "Resources" / "Unit"
NINJA = UNITS / "Ninja"
CLASSES = PROJECT / "Classes" / "Core"
OUT = PROJECT / "Classes" / "Data" / "AiProfiles.h"

SKILL_ACTIONS = ("skill01", "skill02", "skill03", "skill04", "skill05")
HIT_LAUNCH = {"f_hit", "f2_hit", "fb_hit", "bf_hit"}
HIT_PULL = {"ab_hit", "s_hit"}
HIT_STUN = {"ts_hit", "ct_hit", "ct2_hit", "sl_hit", "hg_hit"}

FLAGS = [
    ("kDamage", "has any damage (own hitbox or Mon/Projectile)"),
    ("kUtility", "no damage and not a summon/stance/heal/transform"),
    ("kGapCloser", "setTransport / findTarget (teleport or dash)"),
    ("kPull", "pull hit box (ab_hit/s_hit)"),
    ("kLaunch", "launch hit box (f_hit/f2_hit/...)"),
    ("kStun", "stun hit box (ts_hit/ct_hit/...)"),
    ("kInvuln", "setCommand setInvincible"),
    ("kHeal", "setHeal / addHP / hBuff / GroupHeal"),
    ("kStance17", "setBuff 17 with a *Buff skill"),
    ("kStance18", "setBuff 18 with a *Buff skill"),
    ("kSummon", "setClone / setSpawn / Summon"),
    ("kBuffWithDamage", "*Buff skill that still deals damage"),
    ("kAoE", "wide box (>= 128 px) or a wide spawned entity"),
    ("kTransform", "setTransform anywhere in the skill"),
]
FLAG_BIT = {name: 1 << i for i, (name, _) in enumerate(FLAGS)}


def _num(value) -> float:
    try:
        return float(value)
    except (TypeError, ValueError):
        return 0.0


def load(kind: str, name: str):
    """Heroes live in Unit/Ninja/<Name>/<Name>.xml, Mon/Projectile are flat (Unit/Mon/<Name>.xml)."""
    for path in (UNITS / kind / name / f"{name}.xml", UNITS / kind / f"{name}.xml"):
        try:
            return ET.parse(path).getroot()
        except (OSError, ET.ParseError):
            continue
    return None


def actions(root) -> dict[str, tuple[dict, list[tuple[str, str]]]]:
    out = {}
    for act in root.iter("action"):
        data = next((c for c in act if c.tag != "frame"), None)
        values = {e.get("type"): (e.text or "").strip() for e in data} if data is not None else {}
        events = [(e.get("type"), (e.text or "").strip()) for e in act.iter("e")]
        out[act.get("name")] = (values, events)
    return out


def _custom_setmove(kind: str, name: str) -> float | None:
    """Distance a custom Projectile/Mon class moves itself (setMove(<length>, ...) in C++)."""
    header = CLASSES / kind / f"{name}.hpp"
    if not header.exists():
        return None
    text = header.read_text(encoding="utf-8", errors="ignore")
    moves = re.findall(r"\bsetMove\(\s*(-?\d+(?:\.\d+)?)", text)
    if not moves:
        return None
    return sum(abs(float(m)) for m in moves)


def entity(kind: str, name: str, seen: set[str] | None = None) -> tuple[float, float, float]:
    """(reach, damage, widest_box) of a spawned Mon/Projectile (one level of nesting)."""
    seen = seen or set()
    key = f"{kind}/{name}"
    if key in seen:
        return 0.0, 0.0, 0.0
    seen.add(key)
    root = load(kind, name)
    if root is None:
        return 0.0, 0.0, 0.0
    acts = actions(root)
    data, events = acts.get("nAttack", ({}, []))
    hits = sum(1 for k, _ in events if k == "setAttackBox")
    damage = _num(data.get("attackValue")) * hits
    box = max(abs(_num(data.get("attackRangeX"))), abs(_num(data.get("attackRangeY"))))
    if kind == "Projectile":
        move = sum(abs(_num(v)) for k, v in events if k == "setMove")
        custom = _custom_setmove(kind, name)
        if custom is not None:
            move = custom
        elif not move:
            move = 192.0  # Bullet::onSpawn default (setMove(192, 2.0))
        reach = 32.0 + move
    else:
        reach = box
    for k, v in events:
        if k not in ("setMon", "setBullet", "setDMon") or not v:
            continue
        sub_kind = "Mon" if k != "setBullet" else "Projectile"
        sub_reach, sub_damage, sub_box = entity(sub_kind, v.strip(), seen)
        damage += sub_damage
        box = max(box, sub_box)
        if sub_kind == "Projectile":
            reach = max(reach, sub_reach)
    return reach, damage, box


def skill_profile(data: dict, events: list[tuple[str, str]]) -> tuple[int, int]:
    kind = data.get("attackType", "")
    own_hits = sum(1 for k, _ in events if k == "setAttackBox")
    own_damage = _num(data.get("attackValue")) * own_hits
    boxes = {v for k, v in events if k == "setAttackBox"}
    flags = 0
    spawned_damage = 0.0
    reach = abs(_num(data.get("attackRangeX")))
    wide = reach >= 128
    for k, v in events:
        if k not in ("setMon", "setBullet", "setDMon") or not v:
            continue
        sub_kind = "Projectile" if k == "setBullet" else "Mon"
        sub_reach, sub_damage, sub_box = entity(sub_kind, v.strip())
        spawned_damage += sub_damage
        wide = wide or sub_box >= 128
        if sub_kind == "Projectile":
            reach = max(reach, sub_reach)
    damage = own_damage > 0 or spawned_damage > 0
    buffs = [v for k, v in events if k == "setBuff"]
    commands = {v for k, v in events if k == "setCommand"}
    event_names = {k for k, _ in events}

    if damage:
        flags |= FLAG_BIT["kDamage"]
    if boxes & HIT_LAUNCH:
        flags |= FLAG_BIT["kLaunch"]
    if boxes & HIT_PULL:
        flags |= FLAG_BIT["kPull"]
    if boxes & HIT_STUN:
        flags |= FLAG_BIT["kStun"]
    if "setInvincible" in commands:
        flags |= FLAG_BIT["kInvuln"]
    if "setTransport" in commands or "findTarget" in commands:
        flags |= FLAG_BIT["kGapCloser"]
    if "setHeal" in event_names or "addHP" in event_names or kind in ("hBuff", "GroupHeal", "GroupBuff"):
        flags |= FLAG_BIT["kHeal"]
    if "setTransform" in event_names:
        flags |= FLAG_BIT["kTransform"]
    if "setClone" in event_names or "setSpawn" in event_names or kind == "Summon":
        flags |= FLAG_BIT["kSummon"]
    if kind.endswith("Buff"):
        if "17" in buffs:
            flags |= FLAG_BIT["kStance17"]
        if "18" in buffs:
            flags |= FLAG_BIT["kStance18"]
        if damage:
            flags |= FLAG_BIT["kBuffWithDamage"]
    if wide:
        flags |= FLAG_BIT["kAoE"]
    support = flags & (FLAG_BIT["kSummon"] | FLAG_BIT["kStance17"] | FLAG_BIT["kStance18"]
                       | FLAG_BIT["kHeal"] | FLAG_BIT["kTransform"] | FLAG_BIT["kDamage"])
    if not support:
        flags |= FLAG_BIT["kUtility"]
    reach = int(round(min(480.0, max(0.0, reach))))
    return reach, flags


def profiles() -> list[tuple[str, list[tuple[int, int]]]]:
    rows = []
    for folder in sorted(p for p in NINJA.iterdir() if p.is_dir()):
        unit = folder.name
        root = load("Ninja", unit)
        if root is None:
            continue
        acts = actions(root)
        if not all(k in acts for k in SKILL_ACTIONS):
            continue
        rows.append((unit, [skill_profile(*acts[k]) for k in SKILL_ACTIONS]))
    return rows


def render() -> str:
    lines = [
        "// Generated by tools/ai_profile.py. Do not edit by hand.",
        "// Per-skill reach/flags used by Classes/Core/Shinobi/GenericShinobi.hpp (COM + AUTO).",
        "// Regenerate after changing Resources/Unit/Ninja/* or Unit/{Mon,Projectile}/*.",
        "#pragma once",
        "",
        "namespace AiProfiles",
        "{",
        "enum Flags : unsigned int",
        "\t{",
    ]
    for i, (name, doc) in enumerate(FLAGS):
        lines.append(f"\t\t{name} = 1u << {i}, // {doc}")
    lines += [
        "\t};",
        "",
        "\tstruct Skill",
        "\t{",
        "\t\tshort reach;      // px the AI stands at before casting",
        "\t\tunsigned int flags;",
        "\t};",
        "",
        "\tstruct Entry",
        "\t{",
        "\t\tconst char *unit;",
        "\t\tSkill skill[5];   // skill01..skill05",
        "\t};",
        "",
        "\tstatic constexpr Entry kEntries[] = {",
    ]
    for unit, skills in profiles():
        cells = ", ".join(f"{{{reach}, {flags}u}}" for reach, flags in skills)
        lines.append(f'\t\t{{"{unit}", {{{cells}}}}},')
    lines += [
        "\t};",
        "\tstatic constexpr int kEntryCount = sizeof(kEntries) / sizeof(kEntries[0]);",
        "} // namespace AiProfiles",
        "",
    ]
    return "\n".join(lines)


def main(argv: list[str]) -> int:
    text = render()
    if "--check" in argv:
        current = OUT.read_text(encoding="utf-8") if OUT.exists() else ""
        if current != text:
            print(f"[AI_PROFILE] {OUT.relative_to(PROJECT)} is stale; run python3 tools/ai_profile.py")
            return 1
        print(f"[AI_PROFILE] {OUT.relative_to(PROJECT)} is up to date")
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(text, encoding="utf-8")
    print(f"[AI_PROFILE] wrote {OUT.relative_to(PROJECT)} ({len(profiles())} units)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
