"""Power-curve check for the added heroes (Resources/Unit/Ninja/<Hero>/<Hero>.xml).

Damage per cast = attackValue x setAttackBox count of the action, plus the hits of the summons /
bullets it spawns (Mon/ and Projectile/ XML, their attack action). It is the most a skill can deal
to one target when every hit lands, which is enough to compare heroes with each other.

Skills 1-3 are normalised to the stock cooldowns (10/15/25 s): a skill on a shorter cooldown has
to hit softer. Ougis (skill04/05) are gated by chakra, not by their cd, so they are compared raw.

Stock heroes (Naruto, Sasuke, Itachi, Gaara, Tobi ...) set the baseline. The added heroes follow
the curve that matches how many forms they have:
  one form      strong early, weak late  : skills 1-3 above stock, ougi 2 below stock
  two forms     strong early to mid      : base a bit above stock, second form peaks mid
  three forms   weak early, strong late  : base/second form are stock, the last form is the strongest

Run:  python3 tools/balance.py            (from projects/NarutoSenki) prints the table
"""
import os
import sys
import xml.etree.ElementTree as ET

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Resources", "Unit")

SKILLS = ("skill01", "skill02", "skill03", "skill04", "skill05")
STOCK_CD = {"skill01": 10.0, "skill02": 15.0, "skill03": 25.0}
# median damage per cast of the stock heroes that hit directly (see module doc)
STOCK = {"skill01": 1300, "skill02": 1800, "skill03": 2400, "skill04": 3300, "skill05": 8800}

# factor on STOCK per skill: (skill01-03, skill04, skill05)
CURVES = {
    "one_form": (1.25, 1.0, 0.8),
    "two_form_base": (1.15, 1.1, 0.8),
    "two_form_final": (1.4, 1.25, 1.1),
    "three_form_base": (1.0, 1.0, 1.0),
    "three_form_mid": (1.0, 1.0, 1.0),
    "three_form_final": (1.7, 1.7, 1.4),
}
HEROES = {
    # Naruto revamp: NarutoKuramaLink -> FinalNaruto -> NarutoRikudou
    "NarutoKuramaLink": "three_form_base", "FinalNaruto": "three_form_mid", "NarutoRikudou": "three_form_final",
    # Skins of the Naruto card: alternate one-form kits.
    "NarutoSage": "one_form", "NarutoKCM": "one_form",
    # one form: strong early, weak late
    "Kurenai": "one_form", "Anko": "one_form", "Ay": "one_form",
    "Kabuto": "two_form_base", "KabutoSageMode": "two_form_final",       # Kabuto -> KabutoSageMode
    "Mei": "one_form", "Onoki": "one_form", "YugitoEdo": "one_form", "Yagura": "one_form",
    "Toneri": "one_form", "HanJinchuriki": "one_form",
    "ObitoRikudou": "two_form_base", "ObitoZetsu": "two_form_final",       # ObitoRikudou -> ObitoZetsu
    "Deidara": "one_form",
    "Itachi": "one_form",
    "Isshiki": "one_form",
    # V4 kit replacements (Kakashi War, Kakuzu Edo Tensei; Kabuto Snake Cloak is listed above)
    "Kakashi": "one_form",
    "Kakuzu": "one_form",
    # V5 kit replacements (Isshiki is listed above)
    "Shisui": "one_form",
    "Suigetsu": "one_form",
    "TobiExtermination": "one_form",
    "Hizashi": "one_form",
    "Delta": "one_form",
    "Eida": "one_form",
    "Mamushi": "one_form",
    "Namida": "one_form",
    "Hiruko": "one_form",
    "ShinjuRyu": "one_form",
    "JinpachiMunashi": "one_form",
    "MenmaUnmasked": "two_form_final",
    "LeeBruceLee": "two_form_base", "RockLeeBruceLee": "two_form_final",
    "Hinata": "one_form",
    "Kiba": "one_form",
    # V7 Pain batch: Tendo replaces the old Pain kit, Nagato Edo Tensei is its own hero and the
    # three Paths are stand-alone one-form heroes (there is no Pain -> Nagato transform any more).
    "Pain": "two_form_base", "PainBreakArmor": "two_form_final", "Nagato": "one_form",
    "PainChikusudo": "one_form", "PainNingendo": "one_form", "NagatoKid": "one_form",
    "PainShurado": "one_form",
    # V8 sprite pack batch (Konan's kit was replaced by the "Konan Akatsuki" pack in the same batch)
    "Fugaku": "one_form", "Gengetsu": "one_form", "KinkakuGinkaku": "one_form",
    "KashinKoji": "one_form",
    # V9 sprite pack batch + ported Neji & Karin kit replacements
    "RikudoSennin": "one_form", "UzumakiAshina": "one_form", "UzumakiMito": "one_form",
    "Neji": "one_form", "Karin": "one_form",
    "Sarada": "two_form_base", "SaradaAdult": "two_form_final", "Kushina": "one_form", "Pakura": "one_form", "Hanzo": "one_form",
    "Deepa": "one_form", "Inojin": "one_form", "Jura": "one_form", "Shibai": "one_form",
    "Tsubaki": "one_form", "Urashiki": "one_form", "Code": "one_form",
    # Muu: imported from the kugutsu pack (Cee slot replaced)
    "Muu": "one_form",
    # restored from git (replaced earlier by Muu, Code and NagatoKid)
    "Cee": "one_form", "Mizuki": "one_form", "Aoba": "one_form", "Raido": "one_form", "Motoi": "one_form", "PainRoninSamurai": "one_form", "TobiramaRoninSamurai": "one_form",
    "Rin": "one_form", "Raikage3": "one_form", "Rasa": "one_form", "ObitoWar": "one_form",
    "ObitoUnmask": "two_form_final",   # ObitoWar -> ObitoUnmask (base tetap di kurva lamanya)
    "Haku": "one_form",
    "MetalLee": "one_form", "SumireKakei": "one_form",
    # two forms: strong early to mid
    "Hashirama": "two_form_base", "SageHashirama": "two_form_final",
    "Jiraiya": "two_form_base", "SageJiraiya": "two_form_final",
    # three forms: MadaraEMS -> MadaraUchiha (Rebirth) -> MadaraSixPaths
    "MadaraEMS": "three_form_base", "MadaraUchiha": "three_form_mid", "MadaraSixPaths": "three_form_final",
    # ImmortalSasuke -> SasukeRinnegan (2-form chain)
    "ImmortalSasuke": "two_form_base",
    "SasukeRinnegan": "two_form_final",
    "Kankuro": "one_form",
    # one form V2 replacements & RoshiEdo
    "Hiruzen": "one_form",
    "Tobirama": "one_form",
    "RoshiEdo": "one_form",
    "Yamato": "one_form",
    "Mangetsu": "one_form",
    "Hamura": "one_form",
    "NarutoHokage": "two_form_base", "NarutoBaryon": "two_form_final",
    "Momoshiki": "two_form_base", "MomoshikiImmortal": "two_form_final",
    # ShindenSasuke (adult Sasuke pack, ougi 2 = fire rain)
    "ShindenSasuke": "one_form",
    # base Boruto left the roster: Borushiki (base) -> BorutoTBV (final)
    "Borushiki": "two_form_base", "BorutoTBV": "two_form_final",
    "KonohamaruAdult": "one_form",
    # V6 Boruto-era packages
    "Kawaki": "two_form_base", "KawakiAdult": "two_form_final",
    "Mitsuki": "two_form_base", "MitsukiTBV": "two_form_final",
    "OugaYatsume": "one_form",
    "Matsuri": "one_form",
    "KillerBee": "one_form",
    "Tenten": "one_form",
    "Kisame": "one_form",
    "Akatsuchi": "one_form",
    "HimawariTBV": "one_form",
    # three forms: weak early, strong late (first two forms are stock)
    "MinatoEdoKcm": "three_form_final",       # Minato -> MinatoHokage -> MinatoEdoKcm
}
# Frozen list (2026-11-25): original-game baseline heroes and older imports that were never put on
# a curve. DO NOT ADD to it: every NEW hero or form must go into HEROES (tests enforce it).
NOT_ON_CURVE = frozenset([
    "Ao", "Ashura", "Asuma", "Chiyo", "Choji", "Chojuro", "Dankato", "Danzo",
    "DanzoAwakened", "Darui", "Fu", "Fuu", "Gaara", "Genma", "Guy", "Hagoromo", "Hayate",
    "Hidan", "Ibiki", "Ino", "Iruka", "Izuna",
    "Jirobo", "Jugo", "Juzo", "Kaguya",
    "Kidomaru", "Kimimaro", "Konan", "Kushimaru", "Lee", "Menma", "Mifune",
    "MinatoHokage", "Naruto", "Omoi", "Orochimaru",
    "RikudoNaruto", "RockLee", "SageNaruto", "Sai", "Sakon&Ukon",
    "Sakura", "Sasori", "Shikamaru", "Shino", "Tayuya", "Temari",
    "Torune", "Tsunade", "Utakata", "Zabuza", "Zetsu"
])

# Cooldown bounds (seconds) for skills 1-3 of curve heroes; ougis are chakra-gated (cd 1).
CD_BOUNDS = {"skill01": (8, 20), "skill02": (10, 25), "skill03": (15, 40)}

# Summons spawned with setClone (walking Kuchiyose units): hero -> unit XML under Unit/.
# CharacterBase::setClone copies the master's nAttack value onto the clone, so their damage =
# clone nAttack hits x master nAttack value x swings during the clone time (one swing per
# SWING_INTERVAL s). setClone 0 = the summon stays until it is killed: counted over the skill's cd.
# setMonAttack N (Kiba-style rider skills) adds the clone's skill0N damage (its own attackValue).
CLONE_SUMMONS = {
    "OugaYatsume": "Kuchiyose/OugaYatsumeDog/OugaYatsumeDog.xml",
    "Muu": "Ninja/Muu/Muu.xml",
}
# Heroes whose createClone() picks the summon by the casting skill slot (_currentActionSlot), see
# Classes/Core/Shinobi/PainChikusudo.hpp: hero -> {skill: unit XML}. Counted like CLONE_SUMMONS.
SLOT_CLONE_SUMMONS = {"PainChikusudo": {
    "skill01": "Kuchiyose/PainBanteng/PainBanteng.xml",
    "skill02": "Kuchiyose/PainBadak/PainBadak.xml",
    "skill04": "Kuchiyose/PainKadal/PainKadal.xml",
    "skill05": "Kuchiyose/PainKepiting/PainKepiting.xml",
}, "SumireKakei": {
    "skill03": "Kuchiyose/SumireKakeiNue/SumireKakeiNue.xml",
}}
# `setSpawn <Unit>,<s>` (CharacterBase::setSpawnHero) copies the master's nAttack value like setClone:
# the unit's nAttack hits x master nAttack value x swings during <s> (0 = until killed: the skill's cd).
SPAWN_FOLDERS = ("Kuchiyose", "Ninja", "Kugutsu", "Guardian")
# Beast-mode stance (cBuff 18 of a rider hero, see Classes/Core/Shinobi/OugaYatsume.hpp): for
# attackRangeY s the hero's nAttack plays `nattack` and the summon's `summon_nattack`, every hit with
# the master's nAttack value + a bonus (hero: the stance skill's attackValue, summon: its
# `summon_bonus` action's attackValue). Damage = swings during the stance x both nAttacks.
BEAST_MODE = {"OugaYatsume": {"skill": "skill03", "nattack": "skill09",
                              "summon_nattack": "skill12", "summon_bonus": "skill02"}}
# Buff-transform ougis (skill05 cBuff, chakra-gated): damage = full skill12 swings during attackRangeY s
# (not the surplus: an ougi is not a trade against normal attacks). Their swing still obeys
# STANCE_MIN_RATIO and STANCE_SWING_CAP.
# Heroes with a 4-button HUD (skill05 unused/hidden; skill03 carries their main special).
FOUR_SKILL_HEROES = frozenset(["NagatoKid"])
BUFF_TRANSFORM_ATTACK = {"Hamura": "skill12",
                         "NarutoKuramaLink": "skill12", "Deepa": "skill12",
                         "Shisui": "skill12", "MitsukiTBV": "skill12"}
SWING_INTERVAL = 1.5
# Stance skills (cBuff 17/18) whose class changeAction() swaps nAttack for skillSPC3Array (skill12,
# SPC2 = skill11) and sets a new nAttack value for attackRangeY s. value_from: "xml" = the swing
# action's attackValue (getSpcAttackValue3), "add" = nAttack attackValue + the swing action's attackValue.
# A stance swing replaces a normal nAttack swing, so the skill is worth only the SURPLUS over the
# normal swing at level 1: (stance swing - nAttack swing) x swings, plus the special casts. A swing
# action that fires setActionResume ends the stance on its first swing (one swing, whatever attackRangeY).
STANCE_NATTACK = {
    "ImmortalSasuke": {"skill": "skill03", "swing_action": "skill12", "value_from": "xml"},  # Sasuke.hpp
    "Suigetsu": {"skill": "skill03", "swing_action": "skill12", "value_from": "xml"},     # Suigetsu.hpp _waterAttack
    # Zetsu.hpp. skill03 attackRangeY is 0 in XML (counted as 1 swing); the cap test covers it.
    "Zetsu": {"skill": "skill03", "swing_action": "skill12", "value_from": "xml"},
    "Jugo": {"skill": "skill03", "swing_action": "skill12", "value_from": "xml"},   # Jugo.hpp
    "Juzo": {"skill": "skill05", "swing_action": "skill12", "value_from": "xml"},   # Juzo.hpp
    "Naruto": {"skill": "skill05", "swing_action": "skill12", "value_from": "xml"},  # changeAction_Naruto
    "RikudoNaruto": {"skill": "skill05", "swing_action": "skill12", "value_from": "xml"},  # changeAction_RikudoNaruto
    "Choji": {"skill": "skill05", "swing_action": "skill12", "value_from": "add"},   # Choji.hpp: nAttack + skill12
    # NarutoKuramaLink.hpp beginRikudouStance: S1/S2 play skill10/skill11 during the stance (no nAttack swap).
    "NarutoRikudou": {"skill": "skill03", "swing_action": None},
    "Tsunade": {"skill": "skill05", "swing_action": "skill12", "value_from": "add"},  # Tsunade.hpp
}
# Stance special actions: skillNN cast in place of a normal skill during the stance (attack boxes
# counted per cast). Default for every STANCE_NATTACK hero; override with a "specials" key.
STANCE_SPECIALS = {"skill10": "skill01", "skill11": "skill02"}
STANCE_SWING_CAP = 975    # 15% of SELECTABLE_MAX_HP per stance swing
STANCE_MIN_RATIO = 1.2    # a stance swing hits >= 1.2x the level-1 nAttack swing it replaces
SELECTABLE_MAX_HP = 6500  # stock tops out at 6500 (Naruto); transforms keep the HP of the base form
TOLERANCE = 0.25          # within +-25% of the curve target
UTILITY_FRAC = 0.35       # a skill dealing less than this share of its target is a buff/control skill
# Multi-hit entities repeat setAttackBox (Shurik1 hits 8x), but one target only meets the
# overlapping hitbox a couple of times: count at most this many hits per cast for these names.
MULTI_HIT_CAP = {"Shurik1": 2, "Shurik2": 2}


def _load(path):
    try:
        return ET.parse(path).getroot()
    except (OSError, ET.ParseError):
        return None


def _actions(root):
    out = {}
    for a in root.iter("action"):
        # Like KTools::readXMLToArray: every child that is not <frame> is the data block
        # (original XMLs use <data>, some legacy ones <date>).
        d = next((c for c in a if c.tag != "frame"), None)
        p = {x.get("type"): x.text for x in d} if d is not None else {}
        out[a.get("name")] = (p, [(e.get("type"), (e.text or "").strip()) for e in a.iter("e")])
    return out


def _num(x):
    try:
        return float(x)
    except (TypeError, ValueError):
        return 0.0


def summon_damage(name, depth=0):
    for path in (os.path.join(ROOT, "Mon", name + ".xml"), os.path.join(ROOT, "Projectile", name + ".xml")):
        root = _load(path)
        if root is None:
            continue
        best = 0.0
        for act, (p, ev) in _actions(root).items():
            if "attack" not in act.lower() and act.lower() != "skill01":
                continue
            v = _num(p.get("attackValue"))
            hits = sum(1 for t, _ in ev if t == "setAttackBox")
            dmg = v * min(hits, MULTI_HIT_CAP.get(name, hits))
            if depth < 1:
                dmg += sum(summon_damage(x, depth + 1) for t, x in ev if t in ("setMon", "setBullet"))
            best = max(best, dmg)
        return best
    return 0.0


def _hits(ev):
    return sum(1 for t, _ in ev if t == "setAttackBox")


def _clone_actions(hero, skill=None):
    rel = SLOT_CLONE_SUMMONS.get(hero, {}).get(skill) or CLONE_SUMMONS.get(hero)
    root = _load(os.path.join(ROOT, rel)) if rel else None
    return _actions(root) if root is not None else None


def clone_damage(hero, clone_time, nattack_value, skill_cd, skill=None):
    acts = _clone_actions(hero, skill)
    if acts is None:
        return 0.0
    window = clone_time if clone_time > 0 else skill_cd
    if window <= 0:
        return 0.0
    _, ev = acts.get("nAttack", ({}, []))
    return nattack_value * _hits(ev) * max(1, int(window / SWING_INTERVAL))


def spawn_damage(spec, nattack_value, skill_cd):
    unit, _, secs = spec.partition(",")
    unit = unit.strip()
    root = next((r for r in (_load(os.path.join(ROOT, f, unit, unit + ".xml")) for f in SPAWN_FOLDERS)
                 if r is not None), None)
    if root is None:
        return 0.0
    stay = _num(secs)
    window = stay if stay > 0 else skill_cd
    if window <= 0:
        return 0.0
    _, ev = _actions(root).get("nAttack", ({}, []))
    return nattack_value * _hits(ev) * max(1, int(window / SWING_INTERVAL))


def mon_attack_damage(hero, skill_num):
    """setMonAttack N: the clone plays its skill0N (attackValue x hits + its own summons)."""
    acts = _clone_actions(hero)
    if acts is None:
        return 0.0
    p, ev = acts.get(f"skill{int(skill_num):02d}", ({}, []))
    dmg = _num(p.get("attackValue")) * _hits(ev)
    return dmg + sum(summon_damage(x) for t, x in ev if t in ("setMon", "setBullet", "setDMon"))


def beast_mode_damage(hero, acts, skill, nattack_value):
    cfg = BEAST_MODE.get(hero)
    if not cfg or cfg["skill"] != skill:
        return 0.0
    p, _ = acts[skill]
    stay_s = _num(p.get("attackRangeY"))
    swings = max(1, int(stay_s / SWING_INTERVAL)) if stay_s > 0 else 0
    per_swing = _hits(acts.get(cfg["nattack"], ({}, []))[1]) * (nattack_value + _num(p.get("attackValue")))
    sacts = _clone_actions(hero) or {}
    if sacts:
        bonus = _num(sacts.get(cfg["summon_bonus"], ({}, []))[0].get("attackValue"))
        per_swing += _hits(sacts.get(cfg["summon_nattack"], ({}, []))[1]) * (nattack_value + bonus)
    return per_swing * swings


SKILL_UP_BUFFS = ("sBuff", "rsBuff", "hsBuff", "dcBuff")


def skill_up_damage(acts, skill):
    """CharacterBase::setBuff sBuff/rsBuff/hsBuff/dcBuff adds the setBuff value to every own hit of
    skills 1-3 for attackRangeY s: count it on the casting skill, as the other skills' hits during the
    buff (each cast at least once, more when its cd fits the buff time)."""
    p, ev = acts[skill]
    if p.get("attackType") not in SKILL_UP_BUFFS:
        return 0.0
    bonus = sum(_num(x) for t, x in ev if t == "setBuff")
    stay_s = _num(p.get("attackRangeY"))
    extra = 0.0
    for k in ("skill01", "skill02", "skill03"):
        if k == skill:
            continue
        kp, kev = acts[k]
        cd = float(int(_num(kp.get("cd"))))
        casts = max(1, int(stay_s / cd)) if cd > 0 else 1
        extra += bonus * _hits(kev) * casts
    return extra


def extra_damage(hero, acts, skill):
    """Damage a skill deals through the hero's summon / stance / skill buff (not its own hits)."""
    p, ev = acts[skill]
    nattack_value = _num(acts["nAttack"][0].get("attackValue"))
    cd = float(int(_num(p.get("cd"))))
    dmg = sum(clone_damage(hero, _num(x), nattack_value, cd, skill) for t, x in ev if t == "setClone")
    dmg += sum(spawn_damage(x, nattack_value, cd) for t, x in ev if t == "setSpawn")
    dmg += sum(mon_attack_damage(hero, _num(x)) for t, x in ev if t == "setMonAttack")
    return dmg + beast_mode_damage(hero, acts, skill, nattack_value) + skill_up_damage(acts, skill)


def _hero_root(hero):
    return _load(os.path.join(ROOT, "Ninja", hero, hero + ".xml"))


def stance_swing(hero, form_root=None):
    """(nAttack value during the stance, attack boxes of one swing) for a STANCE_NATTACK or
    BUFF_TRANSFORM_ATTACK hero."""
    root = form_root if form_root is not None else _hero_root(hero)
    acts = _actions(root) if root is not None else {}
    cfg = STANCE_NATTACK.get(hero)
    if cfg is None:
        if hero not in BUFF_TRANSFORM_ATTACK:
            return 0.0, 0
        cfg = {"swing_action": BUFF_TRANSFORM_ATTACK[hero], "value_from": "xml"}
    if not cfg.get("swing_action"):
        return 0.0, 0
    sp, sev = acts.get(cfg["swing_action"], ({}, []))
    src = cfg["value_from"]
    if src == "add":
        value = _num(acts.get("nAttack", ({}, []))[0].get("attackValue")) + _num(sp.get("attackValue"))
    else:
        value = _num(sp.get("attackValue"))
    return value, _hits(sev)


def normal_swing(hero, form_root=None):
    """One normal nAttack swing at level 1: nAttack attackValue x its attack boxes."""
    root = form_root if form_root is not None else _hero_root(hero)
    if root is None:
        return 0.0
    p, ev = _actions(root).get("nAttack", ({}, []))
    return _num(p.get("attackValue")) * _hits(ev)


def _swing_action(hero):
    cfg = STANCE_NATTACK.get(hero)
    if cfg is not None:
        return cfg.get("swing_action")
    return BUFF_TRANSFORM_ATTACK.get(hero)


def stance_swings(hero, dur, form_root=None):
    """Swings a stance lasting `dur` s gets: one per SWING_INTERVAL, or exactly one when the swing
    action fires setActionResume (the class ends the stance on that swing)."""
    root = form_root if form_root is not None else _hero_root(hero)
    action = _swing_action(hero)
    if root is not None and action:
        _, ev = _actions(root).get(action, ({}, []))
        if any(t == "setActionResume" for t, _ in ev):
            return 1
    return max(1, int(dur / SWING_INTERVAL))


def stance_specials(hero, form_root=None):
    """Damage of the special casts (STANCE_SPECIALS) during a STANCE_NATTACK stance."""
    cfg = STANCE_NATTACK.get(hero)
    root = form_root if form_root is not None else _hero_root(hero)
    if cfg is None or root is None:
        return 0.0
    acts = _actions(root)
    dur = _num(acts.get(cfg["skill"], ({}, []))[0].get("attackRangeY"))
    total = 0.0
    for special, replaced in cfg.get("specials", STANCE_SPECIALS).items():
        if special == cfg.get("swing_action") or special not in acts:
            continue
        sp, sev = acts[special]
        hits = _hits(sev)
        if not hits:
            continue
        cd = float(int(_num(acts.get(replaced, ({}, []))[0].get("cd"))))
        casts = max(1, int(dur / cd)) if cd > 0 else 1
        total += _num(sp.get("attackValue")) * hits * casts
    return total


def stance_damage(hero, form_root=None):
    """Value of a STANCE_NATTACK stance skill: the surplus of every stance swing over the normal
    nAttack swing it replaces (level 1) x swings during attackRangeY s, plus the special casts."""
    cfg = STANCE_NATTACK.get(hero)
    root = form_root if form_root is not None else _hero_root(hero)
    if cfg is None or root is None:
        return 0
    p, _ = _actions(root).get(cfg["skill"], ({}, []))
    dur = _num(p.get("attackRangeY"))
    total = stance_specials(hero, root)
    if cfg.get("swing_action"):
        surplus = max(0.0, swing_damage(hero, root) - normal_swing(hero, root))
        total += surplus * stance_swings(hero, dur, root)
    return int(total)


def is_stance_skill(hero, skill):
    """A STANCE_NATTACK skill with a swing action is never a utility skill: its swings replace
    normal attacks and must pay off on the curve."""
    return STANCE_NATTACK.get(hero, {}).get("skill") == skill and swing_damage(hero) > 0


def swing_damage(hero, form_root=None):
    """One stance / buff-transform swing: value x every attack box (each box is a separate hit
    event on its frame, so a target in range takes all of them)."""
    value, boxes = stance_swing(hero, form_root)
    return value * boxes


def hero_stats(hero):
    root = _load(os.path.join(ROOT, "Ninja", hero, hero + ".xml"))
    if root is None:
        raise FileNotFoundError(hero)
    acts = _actions(root)
    stats = {"hp": _num(acts["Idle"][0].get("attackValue"))}
    for k in SKILLS:
        p, ev = acts[k]
        hits = sum(1 for t, _ in ev if t == "setAttackBox")
        dmg = _num(p.get("attackValue")) * hits
        dmg += sum(summon_damage(x) for t, x in ev if t in ("setMon", "setBullet", "setDMon"))
        dmg += extra_damage(hero, acts, k)
        if k == "skill05" and hero in BUFF_TRANSFORM_ATTACK and p.get("attackType") == "cBuff":
            stay_s = _num(p.get("attackRangeY"))
            if stay_s > 0:
                dmg += swing_damage(hero, root) * stance_swings(hero, stay_s, root)
        if STANCE_NATTACK.get(hero, {}).get("skill") == k:
            dmg = max(dmg, stance_damage(hero, root))
        # The engine reads cd with uintValue() (CharacterBase::readData), so "14.5" plays as 14 s.
        stats[k] = {"dmg": dmg, "cd": float(int(_num(p.get("cd"))))}
    return stats


CC_DISCOUNT = 0.85        # a skill that stuns / pulls is worth its control: 85% of the damage
CC_FLAGS = ("kStun", "kPull")   # true lockdown; Launch alone does not qualify


def cc_flags(hero, skill):
    """Stun/Pull flags of a hero skill, read the same way tools/ai_profile.py generates
    AiProfiles.h. Utility skills (no damage) carry no discount."""
    import ai_profile as ap
    acts = ap.actions(ap.load("Ninja", hero))
    if skill not in acts:
        return ()
    _, flags = ap.skill_profile(*acts[skill])
    if flags & ap.FLAG_BIT["kUtility"]:
        return ()
    return tuple(f[1:] for f in CC_FLAGS if flags & ap.FLAG_BIT[f])


def base_target(hero, skill):
    skills, o1, o2 = CURVES[HEROES[hero]]
    factor = {"skill04": o1, "skill05": o2}.get(skill, skills)
    return STOCK[skill] * factor


def target(hero, skill):
    t = base_target(hero, skill)
    return t * CC_DISCOUNT if cc_flags(hero, skill) else t


def effective(stats, skill):
    """Damage per cast at the stock cooldown (skills 1-3); raw damage for ougis."""
    s = stats[skill]
    if skill in STOCK_CD and s["cd"] > 0:
        return s["dmg"] * STOCK_CD[skill] / s["cd"]
    return s["dmg"]


def check(hero):
    """List of (skill, effective, target) that fall outside the curve."""
    stats = hero_stats(hero)
    bad = []
    for k, (lo, hi) in CD_BOUNDS.items():
        cd = stats[k]["cd"]
        if not lo <= cd <= hi:
            bad.append((k, f"cd {cd:g}", f"{lo}-{hi}"))
    for k in (SKILLS[:4] if hero in FOUR_SKILL_HEROES else SKILLS):
        t = target(hero, k)
        e = effective(stats, k)
        if e < UTILITY_FRAC * t and not is_stance_skill(hero, k):
            continue  # buff / control / heal skill: its value is not damage
        if abs(e - t) > TOLERANCE * t:
            bad.append((k, round(e), round(t)))
    return bad


def _set_param(path, action, param, value):
    import re
    text = open(path, encoding="utf-8").read()
    i = text.index(f'name="{action}"')
    j = text.index("</action>", i)
    seg = text[i:j]
    m = re.search(rf'(<p type="{param}">)\s*[0-9.]+\s*(</p>)', seg)
    if not m:
        return False
    seg = seg[:m.start()] + f"{m.group(1)}{int(round(value))}{m.group(2)}" + seg[m.end():]
    open(path, "w", encoding="utf-8").write(text[:i] + seg + text[j:])
    return True


def _set_attack_value(path, action, value):
    return _set_param(path, action, "attackValue", value)


def swing_bounds(hero, form_root=None):
    """(lowest, highest) allowed damage of one stance / buff-transform swing."""
    return STANCE_MIN_RATIO * normal_swing(hero, form_root), float(STANCE_SWING_CAP)


def _swing_value_for(hero, total, acts):
    """attackValue of the swing action giving a swing closest to `total`, inside swing_bounds."""
    import math
    cfg = STANCE_NATTACK.get(hero) or {"swing_action": BUFF_TRANSFORM_ATTACK.get(hero), "value_from": "xml"}
    boxes = _hits(acts[cfg["swing_action"]][1])
    base = _num(acts["nAttack"][0].get("attackValue")) if cfg.get("value_from") == "add" else 0.0
    lo, hi = swing_bounds(hero)
    total = min(max(total, lo), hi)
    v = round(total / boxes) - base
    v = max(v, math.ceil(lo / boxes) - base)
    return max(1.0, min(v, math.floor(hi / boxes) - base))


def _fit_stance(hero, xml, skill, acts, raw_target, cast_dmg):
    """Fit the stance of `skill` so its value reaches raw_target: STANCE_NATTACK skills count the
    surplus over the normal swing, buff-transform ougis the full swing. When even the
    weakest allowed swing gives too much, the stance is shortened (attackRangeY > 0, <= cd for
    skills 1-3)."""
    import math
    cfg = STANCE_NATTACK.get(hero)
    action = _swing_action(hero)
    p, _ = acts[skill]
    dur = _num(p.get("attackRangeY"))
    swings = stance_swings(hero, dur)
    # hero_stats: a stance skill is worth max(cast, stance); a buff-transform ougi cast + swings
    normal = normal_swing(hero) if cfg is not None else 0.0
    fixed = stance_specials(hero) if cfg is not None else cast_dmg
    want = normal + max(0.0, raw_target - fixed) / swings
    _set_attack_value(xml, action, _swing_value_for(hero, want, acts))
    per_swing = swing_damage(hero) - normal
    if per_swing <= 0 or swings == 1 or skill not in STOCK_CD:
        return
    if fixed + per_swing * swings > (1 + TOLERANCE * 0.5) * raw_target:
        need = max(1, round((raw_target - fixed) / per_swing))
        secs = min(math.ceil(need * SWING_INTERVAL), int(_num(p.get("cd"))) or dur)
        _set_param(xml, skill, "attackRangeY", max(1, secs))


def _fit_clone_time(hero, xml, skill, acts, raw_target):
    """Clone-only skill of a SLOT_CLONE_SUMMONS hero: retune the setClone lifetime (s) so the summon
    swings enough times to reach raw_target, never past the skill's cd (a recast replaces it)."""
    import math
    import re
    summon = _clone_actions(hero, skill) if skill in SLOT_CLONE_SUMMONS.get(hero, {}) else None
    if summon is None:
        return False
    p, ev = acts[skill]
    per_swing = _num(acts["nAttack"][0].get("attackValue")) * _hits(summon.get("nAttack", ({}, []))[1])
    if per_swing <= 0:
        return False
    swings = max(1, round(raw_target / per_swing))
    secs = math.ceil(swings * SWING_INTERVAL)
    cd = int(_num(p.get("cd")))
    if cd > 0:
        secs = min(secs, cd)
    text = open(xml, encoding="utf-8").read()
    i = text.index(f'name="{skill}"')
    j = text.index("</action>", i)
    seg, n = re.subn(r'(<e type="setClone">)\s*[0-9]+\s*(</e>)', rf"\g<1>{secs}\g<2>", text[i:j], count=1)
    if not n:
        return False
    open(xml, "w", encoding="utf-8").write(text[:i] + seg + text[j:])
    return True


def fit(hero):
    """Move every out-of-curve skill of `hero` onto its curve target (reported as (skill, before, after)).

    Own hits are retuned through the action's attackValue. When the summons/bullets it spawns carry
    the damage, only summons owned by the hero (name starts with the hero name) are scaled, so shared
    engine entities are never touched. Utility skills (< UTILITY_FRAC of the target) are left alone."""
    changes = []
    xml = os.path.join(ROOT, "Ninja", hero, hero + ".xml")
    acts = _actions(_load(xml))
    stats = hero_stats(hero)
    for k in SKILLS:
        t, e = target(hero, k), effective(stats, k)
        # CC skills must land within 0.80-0.90 of the undiscounted target, so fit them tightly.
        band = 0.04 * base_target(hero, k) if cc_flags(hero, k) else TOLERANCE * t * 0.5
        if (e < UTILITY_FRAC * t and not is_stance_skill(hero, k)) or abs(e - t) <= band:
            continue
        p, ev = acts[k]
        cd = stats[k]["cd"]
        raw_target = t * cd / STOCK_CD[k] if k in STOCK_CD and cd > 0 else t
        hits = sum(1 for typ, _ in ev if typ == "setAttackBox")
        summons = [x for typ, x in ev if typ in ("setMon", "setBullet", "setDMon")]
        summon_dmg = sum(summon_damage(x) for x in summons)
        own_dmg = _num(p.get("attackValue")) * hits
        fixed_dmg = extra_damage(hero, acts, k)   # clone / beast-mode damage: tuned by hand
        buff_transform = k == "skill05" and hero in BUFF_TRANSFORM_ATTACK and p.get("attackType") == "cBuff"
        stance = STANCE_NATTACK.get(hero, {}).get("skill") == k \
            and STANCE_NATTACK[hero].get("swing_action") is not None
        cast_dmg = own_dmg + summon_dmg + fixed_dmg
        if (buff_transform or stance) and swing_damage(hero) > 0 \
                and (buff_transform or stance_damage(hero) >= cast_dmg):
            # the stance / buff-transform swings carry this skill: set the swing value (skill12)
            _fit_stance(hero, xml, k, acts, raw_target, cast_dmg)
            changes.append((k, round(e), round(effective(hero_stats(hero), k))))
            continue
        if fixed_dmg and not hits:
            if _fit_clone_time(hero, xml, k, acts, raw_target):
                changes.append((k, round(e), round(effective(hero_stats(hero), k))))
            continue
        summon_dmg += fixed_dmg
        if hits and own_dmg >= summon_dmg - fixed_dmg:
            new = max(1.0, (raw_target - summon_dmg) / hits)
            _set_attack_value(xml, k, new)
        else:
            owned = [x for x in set(summons) if x.startswith(hero)]
            if not owned or summon_dmg <= 0:
                continue
            factor = max(0.05, (raw_target - own_dmg) / summon_dmg)
            for name in owned:
                for folder in ("Mon", "Projectile"):
                    path = os.path.join(ROOT, folder, name + ".xml")
                    root = _load(path)
                    if root is None:
                        continue
                    for act, (pp, _) in _actions(root).items():
                        if "attack" in act.lower() or act.lower() == "skill01":
                            v = _num(pp.get("attackValue"))
                            if v:
                                _set_attack_value(path, act, v * factor)
        changes.append((k, round(e), round(effective(hero_stats(hero), k))))
    # every stance swing stays between STANCE_MIN_RATIO x the normal swing and the cap
    if _swing_action(hero) and swing_damage(hero) > 0:
        lo, hi = swing_bounds(hero)
        sw = swing_damage(hero)
        if not lo <= sw <= hi:
            acts = _actions(_load(xml))
            _set_attack_value(xml, _swing_action(hero), _swing_value_for(hero, sw, acts))
            changes.append(("swing", round(sw), round(swing_damage(hero))))
    return changes


def main():
    print(f"{'hero':15s} {'curve':17s} {'hp':>5s}  " + "  ".join(f"{k:>17s}" for k in SKILLS))
    for hero, curve in HEROES.items():
        st = hero_stats(hero)
        cells = []
        for k in SKILLS:
            e, t = effective(st, k), target(hero, k)
            flag = " " if e < UTILITY_FRAC * t or abs(e - t) <= TOLERANCE * t else "!"
            cells.append(f"{round(e):6d}/{round(t):5d} cd{st[k]['cd']:<3g}{flag}")
        print(f"{hero:15s} {curve:17s} {int(st['hp']):5d}  " + "  ".join(cells))
    return 0


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "--fit":
        for h in sys.argv[2:]:
            print(h, fit(h), "remaining:", check(h))
        sys.exit(0)
    sys.exit(main())
