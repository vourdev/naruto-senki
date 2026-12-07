#!/usr/bin/env python3
"""Summarize COM AI skill usage from adb logcat (smoke-test companion for docs/plans/2026-12-06-com-ai-upgrade.md).

Reads live adb logcat or saved log files and reports, per hero:
  - how many times each skill (1-5, ougi 1/2) was cast and for which reason
    (`[NARSEN_AI] <Hero> uses skillN (reason)`, or the older reason-less line from
    CharacterBase::attack), the longest gap between casts (COM idle suspicion),
  - heroes that appear in the log but never attack (kawarimi, tower avoidance and follow-up
    traces count as activity, not as casts),
  - every NARSEN_ERR / crash line, with a non-zero exit status so a smoke test fails loudly.

Usage (from projects/NarutoSenki):
    python3 tools/ai_coverage.py --adb --clear --seconds 180     # one-command smoke test
    python3 tools/ai_coverage.py --adb -s <serial>               # stream until Ctrl+C
    adb logcat -d > /tmp/smoke.log && python3 tools/ai_coverage.py /tmp/smoke.log
    python3 tools/ai_coverage.py --roster /tmp/smoke.log         # also list roster heroes not exercised

Exit status: 0 = no error line; 1 = NARSEN_ERR/crash found (or, with --strict, a hero that never
cast); 2 = usage/environment problem.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import time
from collections import Counter, defaultdict
from pathlib import Path

PROJECT = Path(__file__).resolve().parent.parent
SKILL_SLOTS = {
    "skill1": 1,
    "skill2": 2,
    "skill3": 3,
    "skill4": 4,
    "skill5": 5,
    "ougi1": 4,
    "ougi2": 5,
    "nattack": 0,
}
SLOT_LABEL = {0: "nA", 1: "S1", 2: "S2", 3: "S3", 4: "S4", 5: "S5"}

CAST_RE = re.compile(
    r"\[NARSEN_AI\]\s+(?P<hero>.+?)\s+uses\s+(?P<skill>skill[1-5]|ougi[12]|nAttack)\b"
    r"(?:\s*\((?P<reason>[^)]*)\))?",
)
# Gear/kawarimi traces use a different shape ("uses Gear06 [kawarimi:...]") and are not skill casts.
GEAR_RE = re.compile(r"\[NARSEN_AI\]\s+(?P<hero>.+?)\s+uses\s+Gear\d")
# Non-cast traces ("avoids/retreats ... [tower-avoid]", "follow-up skill dmg=... [followup]")
# prove the hero is alive and reacting; they must not be reported as "never cast a skill".
ACTIVITY_RE = re.compile(r"\[NARSEN_AI\]\s+(?P<hero>.+?)\s+(?:avoids|retreats|follow-?up)\b")
TIME_RE = re.compile(r"^(?P<mo>\d{2})-(?P<d>\d{2})\s+(?P<h>\d{2}):(?P<mi>\d{2}):(?P<s>\d{2})\.(?P<ms>\d{3})")
ERROR_RE = re.compile(r"\[?NARSEN_ERR\]?\s*(?P<msg>.*)")
CRASH_MARKERS = ("FATAL EXCEPTION", "SIGSEGV", "LUA ERROR", "AndroidRuntime: FATAL")


def _seconds(line: str) -> float | None:
    m = TIME_RE.match(line)
    if not m:
        return None
    return (int(m["h"]) * 3600 + int(m["mi"]) * 60 + int(m["s"])) + int(m["ms"]) / 1000.0


def _hero_name(raw: str) -> str:
    return raw.strip().rstrip(":").strip()


def summarize(lines) -> dict:
    """Pure aggregation over log lines; the CLI only adds I/O around this."""
    casts = defaultdict(Counter)          # hero -> slot -> count
    reasons = defaultdict(Counter)        # hero -> reason -> count
    shown = Counter()                     # hero -> any NARSEN_AI line (cast or gear)
    first = {}
    last = {}
    errors = []
    crash = []
    total = 0

    for line in lines:
        line = line.rstrip("\n")
        if not line:
            continue
        total += 1
        ts = _seconds(line)

        err = ERROR_RE.search(line)
        if err and "NARSEN_ERR" in line:
            errors.append(err["msg"].strip() or line.strip())

        if any(marker in line for marker in CRASH_MARKERS):
            crash.append(line.strip())

        gear = GEAR_RE.search(line)
        if gear:
            shown[_hero_name(gear["hero"])] += 1
            continue

        activity = ACTIVITY_RE.search(line)
        if activity:
            shown[_hero_name(activity["hero"])] += 1
            continue

        cast = CAST_RE.search(line)
        if not cast:
            continue
        hero = _hero_name(cast["hero"])
        slot = SKILL_SLOTS[cast["skill"].lower()]
        casts[hero][slot] += 1
        reasons[hero][cast["reason"] or "unlabelled"] += 1
        shown[hero] += 1
        if ts is not None:
            first.setdefault(hero, ts)
            last[hero] = ts

    heroes = {}
    for hero in sorted(shown):
        slots = casts[hero]
        gap = None
        if hero in first and hero in last and shown[hero] > 1:
            span = last[hero] - first[hero]
            n = sum(slots.values())
            if n > 1:
                # average spacing is a better idle signal than total span / casts
                gap = round(span / (n - 1), 1)
        heroes[hero] = {
            "casts": sum(slots.values()),
            "slots": {SLOT_LABEL[s]: slots.get(s, 0) for s in range(6)},
            "reasons": dict(reasons[hero]),
            "avg_gap_s": gap,
        }

    seen_no_cast = sorted(h for h, n in shown.items() if sum(casts[h].values()) == 0)
    return {
        "lines": total,
        "casts": sum(sum(c.values()) for c in casts.values()),
        "heroes": heroes,
        "seen_no_cast": seen_no_cast,
        "errors": errors,
        "crashes": crash,
    }


def format_text(result: dict, roster_missing: list[str] | None = None) -> str:
    out = []
    out.append(f"lines: {result['lines']} | casts: {result['casts']} | heroes: {len(result['heroes'])}"
               f" | NARSEN_ERR: {len(result['errors'])} | crashes: {len(result['crashes'])}")
    out.append("")
    out.append(f"{'hero':<20}{'casts':>6}{'S1':>4}{'S2':>4}{'S3':>4}{'S4':>4}{'S5':>4}{'nA':>4}  {'avg gap':>8}  reasons")
    for hero, data in result["heroes"].items():
        slots = data["slots"]
        gap = "-" if data["avg_gap_s"] is None else f"{data['avg_gap_s']:.1f}s"
        reasons = ", ".join(f"{k}:{v}" for k, v in sorted(data["reasons"].items()))
        out.append(f"{hero:<20}{data['casts']:>6}{slots['S1']:>4}{slots['S2']:>4}{slots['S3']:>4}"
                   f"{slots['S4']:>4}{slots['S5']:>4}{slots['nA']:>4}  {gap:>8}  {reasons}")
    if result["seen_no_cast"]:
        out.append("")
        out.append("seen but never cast a skill: " + ", ".join(result["seen_no_cast"]))
    if roster_missing:
        out.append("")
        out.append(f"roster heroes not exercised ({len(roster_missing)}): " + ", ".join(roster_missing))
    if result["errors"]:
        out.append("")
        out.append(f"NARSEN_ERR ({len(result['errors'])}):")
        for msg in result["errors"][:20]:
            out.append("  " + msg)
        if len(result["errors"]) > 20:
            out.append(f"  ... {len(result['errors']) - 20} more")
    if result["crashes"]:
        out.append("")
        out.append(f"crash markers ({len(result['crashes'])}):")
        for line in result["crashes"][:5]:
            out.append("  " + line)
    return "\n".join(out)


def roster_heroes() -> list[str]:
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import narsen_lint  # noqa: E402  (project tool, only needed for --roster)

    return sorted(h for h in narsen_lint.select_heroes_lua() if h != "None")


def _read_adb(args) -> list[str]:
    adb = shutil.which("adb")
    if adb is None:
        raise SystemExit("[AI_COVERAGE] adb not found in PATH")
    cmd = [adb]
    if args.serial:
        cmd += ["-s", args.serial]
    devices = subprocess.run(cmd + ["devices"], capture_output=True, text=True).stdout
    attached = [l.split()[0] for l in devices.splitlines()[1:] if l.strip().endswith("device")]
    if args.serial and args.serial not in attached:
        print(f"[AI_COVERAGE] device {args.serial} not attached (adb devices: {attached or 'none'})",
              file=sys.stderr)
        raise SystemExit(2)
    if not attached:
        print("[AI_COVERAGE] no adb device attached; enable USB/wireless debugging first",
              file=sys.stderr)
        raise SystemExit(2)
    if args.clear:
        subprocess.run(cmd + ["logcat", "-c"], check=False)
    proc = subprocess.Popen(cmd + ["logcat", "-v", "time"], stdout=subprocess.PIPE,
                            text=True, errors="replace")
    lines = []
    deadline = time.time() + args.seconds if args.seconds else None
    try:
        for line in proc.stdout:
            lines.append(line)
            if deadline and time.time() >= deadline:
                break
    except KeyboardInterrupt:
        pass
    finally:
        proc.terminate()
    return lines


def _read_paths(paths: list[str]) -> list[str]:
    if not paths:
        return sys.stdin.readlines()
    lines = []
    for raw in paths:
        if raw == "-":
            lines.extend(sys.stdin.readlines())
        else:
            lines.extend(Path(raw).read_text(encoding="utf-8", errors="replace").splitlines(keepends=True))
    return lines


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(prog="ai_coverage.py", description=__doc__.splitlines()[0])
    ap.add_argument("paths", nargs="*", help="log files to read ('-' for stdin); default: adb logcat")
    ap.add_argument("--adb", "-a", action="store_true", help="stream `adb logcat -v time`")
    ap.add_argument("-s", "--serial", default=None, help="adb device serial (with --adb)")
    ap.add_argument("--clear", action="store_true", help="clear logcat before streaming (with --adb)")
    ap.add_argument("--seconds", type=int, default=0, help="stop streaming after N seconds (0 = Ctrl+C)")
    ap.add_argument("--roster", action="store_true", help="also list selectable heroes with no cast")
    ap.add_argument("--json", action="store_true", help="machine-readable output")
    ap.add_argument("--strict", action="store_true", help="fail when a hero that appears never casts")
    args = ap.parse_args(argv)

    if args.adb and args.paths:
        ap.error("choose either --adb or log files, not both")
    if args.adb:
        lines = _read_adb(args)
    elif args.paths:
        lines = _read_paths(args.paths)
    elif not sys.stdin.isatty():
        lines = _read_paths([])
    else:
        ap.error("no input: pass log files, '-' for stdin, or --adb to stream logcat")

    result = summarize(lines)
    missing = None
    if args.roster:
        missing = [h for h in roster_heroes() if h not in result["heroes"]]

    if args.json:
        payload = dict(result)
        if missing is not None:
            payload["roster_missing"] = missing
        print(json.dumps(payload, indent=2, ensure_ascii=False))
    else:
        print(format_text(result, missing))

    if result["errors"] or result["crashes"]:
        return 1
    if args.strict and result["seen_no_cast"]:
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
