#!/usr/bin/env python3
import argparse
import html
import plistlib
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET
from collections import defaultdict
from copy import deepcopy
from dataclasses import dataclass, field
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

PROJECT = Path(__file__).resolve().parent.parent
RES = PROJECT / "Resources"
BASE = PROJECT.parents[2]
EXT = BASE / "raw_assets" / "nswos_2.01_extracted"
APK = EXT / "_raw_assets"
SLICED = EXT / "Sliced_Sprites"
SCRATCH = BASE / "scratch"

sys.path.insert(0, str(Path(__file__).resolve().parent))
from extract_sprites import decode_pvr_ccz  # noqa: E402
from make_hero_ui import build_rpf  # noqa: E402

HEROES = [
    "Cee", "Hayate", "Iruka", "Darui", "Ao", "Mizuki", "Aoba", "Chojuro",
    "Kushimaru", "Omoi", "Raido", "Motoi", "Ibiki",
]
SOURCE_HERO = {hero: hero for hero in HEROES}
SOURCE_HERO["Darui"] = "Kawaki"

BASE_ACTIONS = [
    "Idle", "Walk", "Hurt", "AirHurt", "KnockDown", "Float", "Dead", "nAttack",
]
HERO_ACTIONS = BASE_ACTIONS + [f"skill{index:02d}" for index in range(1, 6)]
ACTION_LOOKUP = {name.lower(): name for name in BASE_ACTIONS}
ENTITY_RENAMES = {"Kage2": "IbikiKage2"}
SOURCE_ENTITY = {target: source for source, target in ENTITY_RENAMES.items()}
ENTITY_KINDS = {
    "FakeMizuki": "Mon",
    "MizukiSRK": "Projectile",
    "Kara": "Projectile",
    "Kara1": "Projectile",
    "HirameKarai": "Projectile",
    "Nuibari": "Projectile",
    "Kirikagure": "Projectile",
    "RaidoSRK": "Projectile",
    "Owl1": "Mon",
    "Owl": "Mon",
    "KunaiTrap": "Mon",
    "LightningFX": "Mon",
    "LightningEXE": "Projectile",
    "Lightning": "Mon",
    "IbikiKage2": "Mon",
    "IronMaiden": "Mon",
    "ChainEffect": "Mon",
}
IMMEDIATE_MONSTERS = {
    "FakeMizuki", "LightningFX", "Lightning", "IbikiKage2",
    "IronMaiden", "ChainEffect", "KunaiTrap", "Owl1",
}

SOUND_MAP = {
    "Audio/Cee/Cee_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Cee/Effect/Skill02Effect.ogg": "Audio/Cee/Effect/Effect/Skill02Effect.ogg",
    "Audio/Cee/Effect/lightning_effect1.ogg": "Audio/Cee/Effect/Effect/lightning_effect1.ogg",
    "Audio/Hayate/Effect/combo2.ogg": "Audio/Effect/combo2.ogg",
    "Audio/Hayate/Effect/kong.ogg": "Audio/Effect/kong.ogg",
    "Audio/Hayate/Hayate_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Chojuro/Chojuro_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Chojuro/Chojuro_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Darui/Darui_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Darui/Darui_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Mizuk/Effect/slash1.ogg": "Audio/Mizuki/Effect/slash1.ogg",
    "Audio/Mizuki/Mizuki_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Mizuki/Mizuki_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Aoba/Aoba_NAttack.ogg": "Audio/Effect/combo1.ogg",
    "Audio/Aoba/Aoba_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Aoba/Aoba_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Effect/nbr_effect.ogg": "Audio/Kushimaru/nbr_effect.ogg",
    "Audio/Effect/susano.ogg": "Audio/Effect/susano1.ogg",
    "Audio/Motoi/Dth.ogg": "Audio/Motoi/Dth.mp3",
    "Audio/Motoi/Motoi_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Deidara/Skil02FX.ogg": "Audio/Motoi/Skil02FX.ogg",
    "Audio/Omoi/NAttack_01.ogg": "Audio/Omoi/Nattack_01.wav",
    "Audio/Omoi/OmoiSmoke.ogg": "Audio/Omoi/OmoiSmoke.wav",
    "Audio/Raido/Raido_combo.ogg": "Audio/Effect/combo1.ogg",
    "Audio/Raido/Raido_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Raido/Raido_skill1.ogg": "Audio/Effect/slash1.ogg",
    "Audio/Raido/Raido_skill4.ogg": "Audio/Effect/ougis.ogg",
    "Audio/Kushimaru/Kushimaru_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Kushimaru/Kushimaru_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Ibiki/Ibiki_dead.ogg": "Audio/Effect/poof.ogg",
    "Audio/Ibiki/Ibiki_hurt.ogg": "Audio/Effect/damage_o.ogg",
    "Audio/Ibiki/Ibiki_skill03.ogg": "Audio/Ibiki/Skill03.ogg",
}

SKILL_HELP = {
    "Cee": [
        "Dash through enemies with rapid lightning sword strikes.",
        "Unleash a close-range multi-hit sword combo.",
        "Dash forward with a heavy lightning attack.",
        "Strike repeatedly around you with lightning.",
        "Teleport to a target and unleash an invincible finishing combo.",
    ],
    "Hayate": [
        "Dash forward with a quick three-hit sword rush.",
        "Chain repeated sword strikes in front.",
        "Perform a rapid spinning sword barrage.",
        "Teleport beside a target for an invincible multi-hit rush.",
        "Unleash an invincible finishing sword barrage.",
    ],
    "Iruka": [
        "Buff nearby allies with Iruka's support technique.",
        "Throw a shuriken and follow with close-range hits.",
        "Unleash a rapid series of wide sword strikes.",
        "Chain sword strikes into a powerful close-range combo.",
        "Become invincible and unleash a heavy multi-hit finish.",
    ],
    "Darui": [
        "Chain lightning sword and water-style hits.",
        "Drive lightning through enemies in a repeated assault.",
        "Slash widely with a lightning-charged sword combo.",
        "Dash into a heavy lightning sword barrage.",
        "Become invincible and unleash a powerful lightning finish.",
    ],
    "Ao": [
        "Grant a nearby ally a defensive buff.",
        "Strike repeatedly with lightning-enhanced close attacks.",
        "Move through enemies with a rapid lightning combo.",
        "Unleash a wide lightning barrage.",
        "Become invincible and release a massive lightning finish.",
    ],
    "Mizuki": [
        "Fire a large wind-style projectile forward.",
        "Charge forward with repeated close-range strikes.",
        "Unleash a heavy wind dragon attack.",
        "Become invincible and chain brutal close-range hits.",
        "Teleport to a target and summon an attacking double.",
    ],
    "Aoba": [
        "Throw kunai and follow with a close-range strike.",
        "Perform a rapid close-range paper-bomb combo.",
        "Launch two explosive projectiles in quick succession.",
        "Become invincible and strike with kunai and paper bombs.",
        "Launch explosive projectiles, then chain close-range hits.",
    ],
    "Chojuro": [
        "Buff an ally and restore health.",
        "Deliver five rapid sword strikes.",
        "Chain wide sword strikes around you.",
        "Unleash a charged spinning sword barrage.",
        "Teleport to a target for a heavy sword and projectile finish.",
    ],
    "Kushimaru": [
        "Strike three times with wire-bound sword attacks.",
        "Become briefly invincible and slash enemies.",
        "Deliver a heavy water-style sword strike.",
        "Fire a wire projectile and apply a binding debuff.",
        "Become invincible and unleash a rapid sword finish.",
    ],
    "Omoi": [
        "Dash forward with a repeated sword combo.",
        "Chain rapid sword strikes while changing direction.",
        "Press enemies with a quick multi-hit sword rush.",
        "Teleport beside a target for an invincible combo.",
        "Unleash a long invincible sword barrage after a smoke blur.",
    ],
    "Raido": [
        "Fire a cutting projectile and strike nearby enemies.",
        "Deliver three heavy close-range sword hits.",
        "Chain sword strikes into a crushing finish.",
        "Unleash a wide repeated sword barrage.",
        "Become invincible and perform a powerful finishing rush.",
    ],
    "Motoi": [
        "Summon an owl companion and grant a buff.",
        "Summon an owl to attack nearby enemies.",
        "Set a moving kunai trap that damages enemies.",
        "Become invincible and deliver a close-range sword combo.",
        "Call repeated lightning strikes around enemies.",
    ],
    "Ibiki": [
        "Apply a powerful debuff to a nearby enemy.",
        "Become invincible and drag enemies into repeated hits.",
        "Summon an interrogation clone to attack a target.",
        "Trap an enemy inside the iron maiden.",
        "Bind a target with chains and summon a crushing attack.",
    ],
}

MAX_DIM = 2048
PAD = 2
AUDIO_EXT = {".ogg", ".mp3", ".wav"}


def log(message):
    print(message)


def load_plist(path):
    raw = path.read_bytes()
    if path.name == "Ibiki_Skill.plist":
        raw = raw.replace(
            b"<key>ChainEffect_Move_04</key>\n            <dict>\n                <string>",
            b"<key>ChainEffect_Move_04</key>\n            <dict>\n                <key>frame</key>\n                <string>",
        )
    try:
        return plistlib.loads(raw)
    except Exception:
        return plistlib.loads(raw.lstrip(b"\xef\xbb\xbf \t\r\n"))


def read_xml(path):
    text = path.read_text(encoding="utf-8-sig")
    text = re.sub(r"(?m)^[ \t]*//[^\n]*\n", "", text)
    return ET.fromstring(text)


def escape_bare_ampersands(text):
    return re.sub(r"&(?!(?:amp|lt|gt|quot|apos|#\d+|#x[0-9A-Fa-f]+);)", "&amp;", text)


def parse_audio_list(text):
    return ET.fromstring(escape_bare_ampersands(text))


def parse_rect(value):
    numbers = [int(float(number)) for number in re.findall(r"-?\d+(?:\.\d+)?", str(value))]
    if len(numbers) < 4:
        raise ValueError(f"Invalid frame rectangle: {value}")
    return numbers[:4]


def parse_size(value):
    numbers = [int(float(number)) for number in re.findall(r"-?\d+(?:\.\d+)?", str(value))]
    if len(numbers) < 2:
        raise ValueError(f"Invalid texture size: {value}")
    return numbers[:2]


def frame_refs(root):
    return {
        (element.text or "").strip().removesuffix(".png")
        for element in root.iter()
        if element.tag in {"f", "frameName"} and element.text
    }


def entity_refs(root):
    refs = []
    for element in root.iter("e"):
        event_type = element.get("type")
        name = (element.text or "").strip()
        if event_type in {"setMon", "setMon2"}:
            refs.append(("Mon", name))
        elif event_type == "setBullet":
            refs.append(("Projectile", name))
    return refs


def sound_refs(root):
    return [
        (element.text or "").strip().replace("\\", "/")
        for element in root.iter("e")
        if element.get("type") in {"setSound", "setDSound"} and element.text
    ]


def normalize_common(root):
    for element in root.iter():
        if element.get("type") == "setMon2":
            element.set("type", "setMon")
        text = (element.text or "").strip()
        if text == "setInvicible":
            element.text = "setInvincible"
        elif text == "reInvicible":
            element.text = "reInvincible"
        elif element.tag in {"f", "frameName"}:
            element.text = text.removesuffix(".png")
        elif element.get("type") in {"setMon", "setBullet"}:
            element.text = ENTITY_RENAMES.get(text, text)


def trim_actions(root, expected, allow_skills):
    actions = root.findall("action")
    kept = []
    for action in actions:
        raw_name = action.get("name", "")
        lower_name = raw_name.lower()
        canonical = ACTION_LOOKUP.get(lower_name)
        if canonical is None and allow_skills and re.fullmatch(r"skill0[1-5]", lower_name):
            canonical = lower_name
        if canonical is None:
            root.remove(action)
            continue
        action.set("name", canonical)
        kept.append(action)
    names = [action.get("name") for action in kept]
    if names != expected:
        raise ValueError(f"Unexpected action layout: {names}")
    normalize_common(root)


def action_frame(root, name):
    action = root.find(f"action[@name='{name}']")
    if action is None:
        raise ValueError(f"Missing action {name}")
    frame = action.find("frame")
    if frame is None:
        raise ValueError(f"Missing frame in action {name}")
    return frame


def take_commands(frame, names):
    taken = []
    for child in list(frame):
        if child.tag == "e" and child.get("type") == "setCommand" and (child.text or "").strip() in names:
            taken.append(deepcopy(child))
            frame.remove(child)
    return taken


def remove_events(frame, event_type, value=None):
    for child in list(frame):
        if child.tag != "e" or child.get("type") != event_type:
            continue
        if value is not None and (child.text or "").strip() != value:
            continue
        frame.remove(child)


def repair_entity(root, target):
    if target == "FakeMizuki":
        commands = take_commands(action_frame(root, "Walk"), {"findTarget", "setTransport"})
        if [event.text for event in commands] != ["findTarget", "setTransport"]:
            raise ValueError("FakeMizuki teleport commands changed")
        attack = action_frame(root, "nAttack")
        for index, event in enumerate(commands):
            attack.insert(index, event)
    elif target in {"Lightning", "LightningFX"}:
        commands = take_commands(action_frame(root, "Idle"), {"findTarget", "setTransport"})
        if [event.text for event in commands[:2]] != ["findTarget", "setTransport"]:
            raise ValueError(f"{target} teleport commands changed")
        attack = action_frame(root, "nAttack")
        attack.insert(0, deepcopy(commands[1]))
        attack.insert(0, deepcopy(commands[0]))
        remove_events(action_frame(root, "Idle"), "setDetonation")
        remove_events(action_frame(root, "Walk"), "setDetonation")
    elif target == "KunaiTrap":
        remove_events(action_frame(root, "Idle"), "setCommand", "setDead")
        attack = action_frame(root, "nAttack")
        for child in list(attack):
            attack.remove(child)
        for child in action_frame(root, "Dead"):
            attack.append(deepcopy(child))
        ET.SubElement(attack, "e", {"type": "setDetonation"}).text = "0"
    elif target == "Owl1":
        remove_events(action_frame(root, "Idle"), "setDetonation")
    elif target == "MizukiSRK":
        attack = action_frame(root, "nAttack")
        smoke = next((child for child in attack if child.tag == "e" and child.get("type") == "setSkillEffect" and child.text == "smk"), None)
        detonation = next((child for child in attack if child.tag == "e" and child.get("type") == "setDetonation"), None)
        if smoke is None or detonation is None:
            raise ValueError("MizukiSRK smoke/detonation order changed")
        attack.remove(smoke)
        attack.insert(list(attack).index(detonation), smoke)
    elif target == "LightningEXE":
        remove_events(action_frame(root, "nAttack"), "setCommand", "reTransport")


def rename_frames(root, mapping):
    for element in root.iter():
        if element.tag not in {"f", "frameName"} or not element.text:
            continue
        old = element.text.strip().removesuffix(".png")
        if old not in mapping:
            raise ValueError(f"Unmapped frame reference: {old}")
        element.text = mapping[old]


def find_case_insensitive(base, relative):
    direct = base / relative
    if direct.is_file():
        return direct, relative
    index = {}
    root = base / "Audio" if (base / "Audio").is_dir() else base
    for path in root.rglob("*"):
        if path.is_file():
            index[path.relative_to(base).as_posix().lower()] = path
    found = index.get(relative.lower())
    if found is None:
        return None, None
    return found, found.relative_to(base).as_posix()


@dataclass
class Atlas:
    path: Path
    data: dict
    image: Image.Image | None = None


@dataclass
class PackedFrame:
    name: str
    width: int
    height: int
    data: dict
    image: Image.Image


@dataclass
class EntityPlan:
    source_name: str
    target_name: str
    kind: str
    source_path: Path
    root: ET.Element
    owners: set = field(default_factory=set)


class BatchImport:
    def __init__(self):
        self.hero_roots = {}
        self.entities = {}
        self.atlases = []
        self.frame_index = defaultdict(list)
        self.image_cache = {}
        self.hero_frames = {hero: {"main": [], "skill": []} for hero in HEROES}
        self.entity_frames = {name: [] for name in ENTITY_KINDS}
        self.frame_owners = {}
        self.audio_copies = {}
        self.audio_normalization = {}
        self.audio_codec_cache = {}
        self.audio_entries = set()
        self.ui_assets = {}

    def prepare_units(self):
        for hero in HEROES:
            source = SOURCE_HERO[hero]
            path = APK / "Unit" / "Ninja" / source / f"{source}.xml"
            root = read_xml(path)
            trim_actions(root, HERO_ACTIONS, True)
            if hero == "Darui":
                attack_type = root.find("action[@name='Idle']/data/p[@type='attackType']")
                if attack_type is None or attack_type.text != "Kawaki":
                    raise ValueError("Darui source identity changed")
                attack_type.text = "Darui"
            self.hero_roots[hero] = root

        queue = []
        for hero, root in self.hero_roots.items():
            for kind, name in entity_refs(root):
                queue.append((kind, name, hero))

        while queue:
            kind, source_name, owner = queue.pop(0)
            target_name = ENTITY_RENAMES.get(source_name, source_name)
            if target_name not in ENTITY_KINDS or ENTITY_KINDS[target_name] != kind:
                raise ValueError(f"Unexpected entity dependency: {kind}/{source_name}")
            if target_name in self.entities:
                self.entities[target_name].owners.add(owner)
                continue
            original_name = SOURCE_ENTITY.get(target_name, source_name)
            source_path = APK / "Unit" / kind / f"{original_name}.xml"
            if not source_path.is_file():
                raise FileNotFoundError(source_path)
            root = read_xml(source_path)
            trim_actions(root, BASE_ACTIONS, False)
            repair_entity(root, target_name)
            plan = EntityPlan(original_name, target_name, kind, source_path, root, {owner})
            self.entities[target_name] = plan
            for child_kind, child_name in entity_refs(root):
                queue.append((child_kind, child_name, owner))

        if set(self.entities) != set(ENTITY_KINDS):
            missing = sorted(set(ENTITY_KINDS) - set(self.entities))
            raise ValueError(f"Missing transitive entities: {missing}")
        multi_owner = {name: sorted(plan.owners) for name, plan in self.entities.items() if len(plan.owners) > 1}
        if multi_owner:
            raise ValueError(f"Entity frame namespacing requires one owner: {multi_owner}")

    def load_atlases(self):
        for path in sorted((APK / "Unit" / "Ninja").rglob("*.plist")):
            atlas = Atlas(path, load_plist(path))
            self.atlases.append(atlas)
            for key in atlas.data.get("frames", {}):
                self.frame_index[key].append(atlas)
                if key.lower().endswith(".png"):
                    self.frame_index[key[:-4]].append(atlas)

    def atlas_image(self, atlas):
        if atlas.image is not None:
            return atlas.image
        metadata = atlas.data.get("metadata", {})
        names = []
        for key in ("realTextureFileName", "textureFileName"):
            if metadata.get(key):
                names.append(Path(metadata[key]).name)
        names.extend([f"{atlas.path.stem}.png", f"{atlas.path.stem}.pvr.ccz", f"{atlas.path.stem}.ccz", f"{atlas.path.stem}.pvr"])
        candidates = []
        for name in names:
            candidates.append(atlas.path.parent / name)
            candidates.append(APK / "Unit" / "Ninja" / name)
        for candidate in candidates:
            if not candidate.is_file():
                continue
            try:
                atlas.image = Image.open(candidate).convert("RGBA")
                return atlas.image
            except Exception:
                pass
            try:
                atlas.image = decode_pvr_ccz(candidate)
                if atlas.image is not None:
                    return atlas.image
            except Exception:
                pass
        raise FileNotFoundError(f"Unable to decode atlas image for {atlas.path}")

    def choose_atlas(self, name, candidates):
        if not candidates:
            raise ValueError(f"Frame not found in source atlases: {name}")
        return min(candidates, key=lambda atlas: atlas.path.as_posix())

    def crop_frame(self, atlas, source_name, output_name):
        image = self.atlas_image(atlas)
        info = atlas.data["frames"][source_name]
        x, y, width, height = parse_rect(info["frame"])
        rotated = bool(info.get("rotated") or info.get("textureRotated"))
        if width == 0 or height == 0:
            crop = Image.new("RGBA", (1, 1), (0, 0, 0, 0))
            width = height = 0
        else:
            if width > MAX_DIM or height > MAX_DIM:
                raise ValueError(f"Frame {source_name} exceeds {MAX_DIM}px: {width}x{height}")
            atlas_width, atlas_height = (height, width) if rotated else (width, height)
            if x < 0 or y < 0 or x + atlas_width > image.width or y + atlas_height > image.height:
                raise ValueError(
                    f"Frame {source_name} is outside {atlas.path.name}: "
                    f"rect={x},{y},{width},{height}, atlas={image.size}"
                )
            crop = image.crop((x, y, x + atlas_width, y + atlas_height))
            if rotated:
                crop = crop.transpose(Image.Transpose.ROTATE_90)
        data = dict(info)
        data.pop("aliases", None)
        return PackedFrame(output_name, width, height, data, crop)

    def register_frame(self, frame, owner):
        if frame.name in self.frame_owners:
            raise ValueError(f"Duplicate output frame {frame.name}: {self.frame_owners[frame.name]} and {owner}")
        self.frame_owners[frame.name] = owner

    def existing_frame_index(self):
        index = set()
        for path in (RES / "Unit" / "Ninja").glob("*/*.plist"):
            if path.parent.name in HEROES or ".backup." in path.name:
                continue
            try:
                index.update(load_plist(path).get("frames", {}))
            except Exception:
                continue
        return index

    def build_frames(self):
        self.load_atlases()
        existing = self.existing_frame_index()
        for hero in HEROES:
            source = SOURCE_HERO[hero]
            source_dir = APK / "Unit" / "Ninja" / source
            mapping = {}
            for old_name in sorted(frame_refs(self.hero_roots[hero])):
                candidates = [
                    atlas for atlas in self.frame_index[old_name]
                    if atlas.path.parent == source_dir
                ]
                if not candidates:
                    raise ValueError(f"{hero}: active frame {old_name} missing from source package")

                def rank(atlas):
                    stem = atlas.path.stem.lower()
                    if stem == source.lower():
                        return 0
                    if stem.endswith("_skill"):
                        return 1
                    return 2

                atlas = min(candidates, key=lambda atlas: (rank(atlas), atlas.path.as_posix()))
                actual_name = old_name
                if actual_name not in atlas.data.get("frames", {}):
                    actual_name = old_name + ".png"
                if hero == "Darui":
                    new_name = old_name.replace("Kawaki_", "Darui_", 1)
                else:
                    new_name = old_name
                if not new_name.startswith(hero + "_"):
                    new_name = f"{hero}_{new_name}"
                if new_name in existing:
                    raise ValueError(f"{hero}: output frame collides with project: {new_name}")
                if new_name in mapping.values():
                    raise ValueError(f"{hero}: frame rename collision: {new_name}")
                mapping[old_name] = new_name
                frame = self.crop_frame(atlas, actual_name, new_name)
                family = "skill" if atlas.path.stem.lower().endswith("_skill") else "main"
                self.hero_frames[hero][family].append(frame)
                self.register_frame(frame, hero)
            rename_frames(self.hero_roots[hero], mapping)
            total = sum(len(frames) for frames in self.hero_frames[hero].values())
            log(f"  [FRAMES] {hero}: {total} active frames")

        for target_name, plan in sorted(self.entities.items()):
            owner = next(iter(plan.owners))
            source_dir = APK / "Unit" / "Ninja" / SOURCE_HERO[owner]
            mapping = {}
            for old_name in sorted(frame_refs(plan.root)):
                candidates = list(self.frame_index[old_name])
                if not candidates:
                    raise ValueError(f"{target_name}: active frame {old_name} missing")

                def rank(atlas):
                    if atlas.path.parent == source_dir:
                        return 0
                    if atlas.path.stem.lower() == plan.source_name.lower():
                        return 1
                    return 2

                atlas = min(candidates, key=lambda atlas: (rank(atlas), atlas.path.as_posix()))
                actual_name = old_name if old_name in atlas.data.get("frames", {}) else old_name + ".png"
                new_name = f"{target_name}_{old_name}"
                if new_name in existing:
                    raise ValueError(f"{target_name}: output frame collides with project: {new_name}")
                if new_name in mapping.values():
                    raise ValueError(f"{target_name}: frame rename collision: {new_name}")
                mapping[old_name] = new_name
                frame = self.crop_frame(atlas, actual_name, new_name)
                self.entity_frames[target_name].append(frame)
                self.register_frame(frame, owner)
            rename_frames(plan.root, mapping)
            log(f"  [FRAMES] {target_name}: {len(mapping)} active frames -> {owner}_Skill2")

    def is_vorbis(self, path):
        key = str(path)
        if key not in self.audio_codec_cache:
            result = subprocess.run([
                "ffprobe", "-v", "error", "-show_entries", "stream=codec_name,codec_type",
                "-of", "default=nw=1:nk=1", str(path),
            ], capture_output=True, text=True)
            self.audio_codec_cache[key] = result.returncode == 0 and result.stdout.splitlines() == ["vorbis", "audio"]
        return self.audio_codec_cache[key]

    def resolve_audio(self, reference, owner):
        original = reference.replace("\\", "/").strip()
        mapped = SOUND_MAP.get(original, original)
        if not Path(mapped).suffix:
            found, actual = find_case_insensitive(APK, mapped)
            if found is None:
                raise FileNotFoundError(f"Extensionless audio not found: {mapped}")
            mapped = actual
        if mapped.startswith("Audio/Kawaki/"):
            mapped = mapped.replace("Audio/Kawaki/", "Audio/Darui/", 1)

        target_candidates = [mapped]
        if Path(mapped).suffix.lower() != ".ogg":
            target_candidates.append(str(Path(mapped).with_suffix(".ogg")))
        for candidate in target_candidates:
            target, actual_target = find_case_insensitive(RES, candidate)
            if target is not None:
                return actual_target, None if self.is_vorbis(target) else target

        source_candidates = [mapped]
        if mapped.startswith("Audio/Darui/"):
            source_candidates.append(mapped.replace("Audio/Darui/", "Audio/Kawaki/", 1))
        source_candidates.append(original)
        for candidate in source_candidates:
            source, _ = find_case_insensitive(APK, candidate)
            if source is not None:
                return mapped, source
        raise FileNotFoundError(f"Audio reference not found in source or project: {original}")

    def plan_audio(self):
        for hero, root in self.hero_roots.items():
            for element in root.iter("e"):
                if element.get("type") not in {"setSound", "setDSound"} or not element.text:
                    continue
                target, source = self.resolve_audio(element.text, hero)
                element.text = target
                self.audio_entries.add((hero, target))
                if source is not None:
                    previous = self.audio_copies.setdefault(target, source)
                    if previous != source:
                        raise ValueError(f"Conflicting audio sources for {target}")
        for target_name, plan in self.entities.items():
            owner = next(iter(plan.owners))
            for element in plan.root.iter("e"):
                if element.get("type") not in {"setSound", "setDSound"} or not element.text:
                    continue
                target, source = self.resolve_audio(element.text, owner)
                element.text = target
                self.audio_entries.add((owner, target))
                if source is not None:
                    previous = self.audio_copies.setdefault(target, source)
                    if previous != source:
                        raise ValueError(f"Conflicting audio sources for {target}")

        for hero in HEROES:
            for group, filename in (
                ("Intro", f"{hero}.ogg"),
                ("Ougis", f"{hero}_ougis.ogg"),
            ):
                reference = f"Audio/{group}/{filename}"
                target_path, target = find_case_insensitive(RES, reference)
                if target_path is None:
                    source, _ = find_case_insensitive(APK, reference)
                    if source is None:
                        continue
                    target = reference
                else:
                    source = None
                self.audio_entries.add((group, target))
                if source is not None:
                    previous = self.audio_copies.setdefault(target, source)
                    if previous != source:
                        raise ValueError(f"Conflicting audio sources for {target}")

        self.audio_entries |= {
            ("Effect", reference)
            for _, reference in self.audio_entries
            if reference.startswith("Audio/Effect/")
        }

        final_sources = {}
        for old_target, source in sorted(self.audio_copies.items()):
            final_target = old_target if Path(old_target).suffix.lower() == ".ogg" else str(Path(old_target).with_suffix(".ogg"))
            previous = final_sources.setdefault(final_target, source)
            if previous != source:
                raise ValueError(f"Audio normalization collision: {final_target}")
            self.audio_normalization[old_target] = final_target
        self.audio_copies = final_sources

        for root in list(self.hero_roots.values()) + [plan.root for plan in self.entities.values()]:
            for element in root.iter("e"):
                if element.get("type") in {"setSound", "setDSound"} and element.text:
                    element.text = self.audio_normalization.get(element.text.strip(), element.text.strip())
        self.audio_entries = {
            (group, self.audio_normalization.get(path, path))
            for group, path in self.audio_entries
        }
        conversions = sum(source.read_bytes()[:4] != b"OggS" for source in self.audio_copies.values())
        log(f"  [AUDIO] {len(self.audio_copies)} files to import, {conversions} require conversion")

    def audit_ui_sources(self):
        for hero in HEROES:
            source = SOURCE_HERO[hero]
            select = SLICED / "Select"
            ui = SLICED / "UI"
            required = [
                (select / f"{source}_select.png", (35, 65)),
                (select / f"{source}_half.png", None),
                (select / f"{source}_font.png", None),
                (ui / f"{source}_avator.png", None),
                (SLICED / "Record" / f"{source}_full.png", None),
                (SLICED / "Result" / f"{source}_small.png", (32, 26)),
                (SLICED / "Report" / f"{source}_chiyan.png", (34, 34)),
            ]
            required.extend((ui / f"{source}_skill{index}.png", (44, 44)) for index in range(1, 6))
            for path, expected in required:
                if not path.is_file():
                    raise FileNotFoundError(path)
                with Image.open(path) as image:
                    if expected is not None and image.size != expected:
                        raise ValueError(f"{path}: expected {expected}, got {image.size}")
            cutin = SLICED / "Ougis2" / f"{source}_CutIn.png"
            log(f"  [UI] {hero}: complete, CutIn={'source' if cutin.is_file() else 'Record fallback'}")

    def audit_roster(self):
        basic = (PROJECT / "lua" / "class" / "basic.lua").read_text(encoding="utf-8")
        basic = re.sub(r"--\[\[.*?\]\]", "", basic, flags=re.S)
        basic = re.sub(r"--[^\n]*", "", basic)
        match = re.search(r"ns\.CharactersLayout\s*=\s*\{(.*?)\n\}", basic, re.S)
        if not match:
            raise ValueError("CharactersLayout not found")
        tokens = re.findall(r"'([^']+)'|(_None)\b", match.group(1))
        layout = [first or "None" for first, second in tokens]
        if len(layout) != 96:
            raise ValueError(f"Expected 96 selection slots, got {len(layout)}")
        if any(hero in layout[:72] for hero in HEROES):
            raise ValueError("Batch-2 hero duplicated on pages 1-3")
        if layout[72:] != HEROES + ["None"] * 11:
            raise ValueError(f"Page 4 roster mismatch: {layout[72:]}")
        select_layer = (PROJECT / "lua" / "ui" / "SelectLayer.lua").read_text(encoding="utf-8")
        if not re.search(r"self\.pageNum\s*=\s*4\b", select_layer):
            raise ValueError("SelectLayer pageNum is not 4")
        if "self.pageNum * 24" not in select_layer:
            raise ValueError("SelectLayer does not iterate all four pages")

        checks = [
            (PROJECT / "Classes" / "Enums" / "HeroEnum.h", lambda text, hero: f"mk_const({hero});" in text),
            (PROJECT / "Classes" / "Core" / "Provider.hpp", lambda text, hero: f'is("{hero}")' in text and "new GenericShinobi()" in text),
            (PROJECT / "Classes" / "Data" / "CharacterRegistry.h", lambda text, hero: f'{{"{hero}", true}}' in text),
            (PROJECT / "Classes" / "Data" / "UnitDefines.h", lambda text, hero: f"HeroEnum::{hero}," in text),
            (PROJECT / "lua" / "utils" / "utils.lua", lambda text, hero: f"'{hero}'" in text),
        ]
        for path, predicate in checks:
            text = path.read_text(encoding="utf-8")
            for hero in HEROES:
                if not predicate(text, hero):
                    raise ValueError(f"{path}: missing registration for {hero}")
        log("  [ROSTER] Page 4 has exactly 13 heroes and 11 empty slots; registrations are present")

    def audit_static(self):
        self.audit_roster()
        self.audit_ui_sources()
        log(f"  [AUDIT] {len(HEROES)} heroes, {len(self.entities)} entities/projectiles, {len(self.frame_owners)} unique frames")

    def pack(self, frames, out_dir, stem):
        pattern = re.compile(rf"{re.escape(stem)}(?:_\d+)?\.(?:plist|png)")
        for old in out_dir.iterdir():
            if pattern.fullmatch(old.name):
                old.unlink()
        zero = [frame for frame in frames if frame.width == 0]
        solid = sorted((frame for frame in frames if frame.width > 0), key=lambda frame: frame.height, reverse=True)
        bins = []
        current = []
        x, y, row_height = PAD, PAD, 0
        for frame in solid:
            if x + frame.width + PAD > MAX_DIM:
                x, y, row_height = PAD, y + row_height + PAD, 0
            if y + frame.height + PAD > MAX_DIM:
                bins.append(current)
                current = []
                x, y, row_height = PAD, PAD, 0
            current.append((frame, x, y))
            x += frame.width + PAD
            row_height = max(row_height, frame.height)
        if current or not bins:
            bins.append(current)

        for index, bin_frames in enumerate(bins):
            suffix = "" if index == 0 else f"_{index + 1}"
            width = min(MAX_DIM, max((x + frame.width for frame, x, _ in bin_frames), default=0) + PAD)
            height = min(MAX_DIM, max((y + frame.height for frame, _, y in bin_frames), default=0) + PAD)
            sheet = Image.new("RGBA", (max(1, width), max(1, height)), (0, 0, 0, 0))
            output_frames = {}
            for frame, px, py in bin_frames:
                sheet.paste(frame.image, (px, py))
                data = dict(frame.data)
                data["frame"] = f"{{{{{px},{py}}},{{{frame.width},{frame.height}}}}}"
                data["rotated"] = False
                data.pop("textureRotated", None)
                output_frames[frame.name] = data
            if index == 0:
                for frame in zero:
                    data = dict(frame.data)
                    data["frame"] = "{{0,0},{0,0}}"
                    data["rotated"] = False
                    data.pop("textureRotated", None)
                    output_frames[frame.name] = data
            png_path = out_dir / f"{stem}{suffix}.png"
            plist_path = out_dir / f"{stem}{suffix}.plist"
            sheet.save(png_path, "PNG")
            with plist_path.open("wb") as handle:
                plistlib.dump({
                    "frames": output_frames,
                    "metadata": {
                        "format": 2,
                        "size": f"{{{sheet.width},{sheet.height}}}",
                        "textureFileName": png_path.name,
                        "realTextureFileName": png_path.name,
                    },
                }, handle)
            log(f"  [PACK] {plist_path.relative_to(RES)} frames={len(output_frames)} {sheet.width}x{sheet.height}")

    def write_xml(self, root, path):
        ET.indent(root, space="  ")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(ET.tostring(root, encoding="utf-8", xml_declaration=True) + b"\n")
        log(f"  [XML] {path.relative_to(RES)}")

    def write_sprites_and_xml(self):
        for hero in HEROES:
            hero_dir = RES / "Unit" / "Ninja" / hero
            hero_dir.mkdir(parents=True, exist_ok=True)
            self.pack(self.hero_frames[hero]["main"], hero_dir, hero)
            if self.hero_frames[hero]["skill"]:
                self.pack(self.hero_frames[hero]["skill"], hero_dir, f"{hero}_Skill")
            entity_frames = []
            for target_name, plan in self.entities.items():
                if hero in plan.owners:
                    entity_frames.extend(self.entity_frames[target_name])
            if entity_frames:
                self.pack(entity_frames, hero_dir, f"{hero}_Skill2")
            self.write_xml(self.hero_roots[hero], hero_dir / f"{hero}.xml")
        for target_name, plan in sorted(self.entities.items()):
            self.write_xml(plan.root, RES / "Unit" / plan.kind / f"{target_name}.xml")

    def write_audio(self):
        for relative, source in sorted(self.audio_copies.items()):
            target = RES / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            temporary = target.with_name(f".{target.stem}.__batch2__.ogg")
            try:
                if source.read_bytes()[:4] == b"OggS":
                    temporary.write_bytes(source.read_bytes())
                else:
                    subprocess.run([
                        "ffmpeg", "-y", "-loglevel", "error", "-i", str(source),
                        "-map", "0:a:0", "-vn", "-ac", "2", "-q:a", "3",
                        "-c:a", "vorbis", "-strict", "-2", str(temporary),
                    ], check=True)
                temporary.replace(target)
            finally:
                temporary.unlink(missing_ok=True)
            log(f"  [AUDIO] {relative}")

        list_path = RES / "Audio" / "list.xml"
        original_text = list_path.read_text(encoding="utf-8")
        text = escape_bare_ampersands(original_text)
        for old, new in self.audio_normalization.items():
            if old == new:
                continue
            text = text.replace(old, new).replace(old.replace("/", "\\"), new.replace("/", "\\"))
        existing = {
            (path.get("src"), (path.text or "").strip().replace("\\", "/"))
            for path in parse_audio_list(text).iter("path")
        }
        lines = []
        for group, relative in sorted(self.audio_entries):
            key = (group, relative)
            if key in existing:
                continue
            lines.append(f'\t<path src="{html.escape(group, quote=True)}">{html.escape(relative.replace("/", chr(92)))}</path>')
            existing.add(key)
        if lines:
            text = text.replace("</file>", "\n".join(lines) + "\n</file>")
        if lines or text != original_text:
            list_path.write_text(text, encoding="utf-8")
            log(f"  [AUDIO] list.xml +{len(lines)} entries")
        parse_audio_list(list_path.read_text(encoding="utf-8"))

    @staticmethod
    def trim(image):
        bounds = image.getbbox()
        return image.crop(bounds) if bounds else image

    @staticmethod
    def fit(image, width, height, align="center"):
        scale = min(width / image.width, height / image.height)
        new_width = max(1, round(image.width * scale))
        new_height = max(1, round(image.height * scale))
        resized = image.resize((new_width, new_height), Image.LANCZOS)
        canvas = Image.new("RGBA", (width, height), (0, 0, 0, 0))
        x = (width - new_width) // 2 if align == "center" else width - new_width
        canvas.paste(resized, (x, (height - new_height) // 2))
        return canvas

    def norm_font(self, image):
        width = max(1, round(image.width * (58 / image.height)))
        resized = image.resize((width, 58), Image.LANCZOS)
        canvas = Image.new("RGBA", (max(140, width), 58), (0, 0, 0, 0))
        canvas.paste(resized, ((canvas.width - width) // 2, 0))
        return canvas

    def norm_half(self, image):
        if image.height >= 180:
            return image
        scale = 196 / image.height
        return image.resize((round(image.width * scale), 196), Image.LANCZOS)

    def build_skill_help(self, hero):
        font = ImageFont.truetype("/System/Library/Fonts/Supplemental/Arial.ttf", 13)
        measure = ImageDraw.Draw(Image.new("RGBA", (1, 1)))
        for index, description in enumerate(SKILL_HELP[hero], 1):
            lines = []
            line = ""
            for word in description.split():
                candidate = f"{line} {word}".strip()
                if line and measure.textbbox((0, 0), candidate, font=font)[2] > 404:
                    lines.append(line)
                    line = word
                else:
                    line = candidate
            lines.append(line)
            if len(lines) > 2:
                raise ValueError(f"Skill help text is too long: {hero} skill {index}")
            panel = Image.new("RGBA", (420, 32), (38, 65, 49, 255))
            draw = ImageDraw.Draw(panel)
            y = (32 - 14 * len(lines)) // 2
            for line in lines:
                draw.text((8, y), line, font=font, fill=(255, 255, 255, 255), stroke_width=1, stroke_fill=(0, 0, 0, 255))
                y += 14
            panel.save(RES / "Record" / f"{hero}_label{index}.png", "PNG")

    def write_ui(self):
        for hero in HEROES:
            source = SOURCE_HERO[hero]
            select = SLICED / "Select"
            ui = SLICED / "UI"
            record_source = SLICED / "Record" / f"{source}_full.png"
            cutin_source = SLICED / "Ougis2" / f"{source}_CutIn.png"
            if not cutin_source.is_file():
                cutin_source = record_source
            outputs = {}

            def open_image(path):
                return Image.open(path).convert("RGBA")

            def save(label, image, path):
                path.parent.mkdir(parents=True, exist_ok=True)
                image.save(path, "PNG")
                outputs[label] = image
                log(f"  [UI] {path.relative_to(RES)} {image.width}x{image.height}")

            save("select", open_image(select / f"{source}_select.png"), RES / "Select" / f"{hero}_select.png")
            save("half", self.norm_half(open_image(select / f"{source}_half.png")), RES / "Select" / f"{hero}_half.png")
            save("font", self.norm_font(open_image(select / f"{source}_font.png")), RES / "Select" / f"{hero}_font.png")
            save("avatar", self.fit(self.trim(open_image(ui / f"{source}_avator.png")), 100, 88), RES / "UI" / f"{hero}_avatar.png")
            record = self.fit(open_image(record_source), 232, 205, "right")
            save("record", record, RES / "Record" / f"{hero}_full.png")
            save("cutin", self.fit(open_image(cutin_source), 200, 200), RES / "Ougis" / f"{hero}_CutIn.png")
            save("small", open_image(SLICED / "Result" / f"{source}_small.png"), RES / "Result" / f"{hero}_small.png")
            save("rp", open_image(SLICED / "Report" / f"{source}_chiyan.png"), RES / "Report" / f"{hero}_rp.png")
            for index in range(1, 6):
                save(f"skill{index}", open_image(ui / f"{source}_skill{index}.png"), RES / "UI" / f"{hero}_skill{index}.png")
            save("rpf", build_rpf(hero), RES / "Report" / f"{hero}_rpf.png")
            self.build_skill_help(hero)
            self.ui_assets[hero] = outputs
        self.write_contact_sheet()

    def write_contact_sheet(self):
        columns = 4
        cell_width, cell_height = 340, 560
        rows = (len(HEROES) + columns - 1) // columns
        sheet = Image.new("RGBA", (columns * cell_width, rows * cell_height), (28, 31, 38, 255))
        draw = ImageDraw.Draw(sheet)
        font = ImageFont.truetype("/System/Library/Fonts/Supplemental/Arial.ttf", 14)
        for index, hero in enumerate(HEROES):
            assets = self.ui_assets[hero]
            ox = (index % columns) * cell_width
            oy = (index // columns) * cell_height
            draw.text((ox + 10, oy + 8), hero, font=font, fill=(240, 230, 210, 255))
            half = assets["half"].copy()
            half.thumbnail((110, 220), Image.LANCZOS)
            sheet.paste(half, (ox + 10, oy + 40), half)
            select = assets["select"].resize((70, 130), Image.NEAREST)
            sheet.paste(select, (ox + 130, oy + 40), select)
            sheet.paste(assets["avatar"], (ox + 230, oy + 40), assets["avatar"])
            font_banner = assets["font"].copy()
            font_banner.thumbnail((190, 58), Image.LANCZOS)
            sheet.paste(font_banner, (ox + 140, oy + 200), font_banner)
            for skill_index in range(1, 6):
                skill = assets[f"skill{skill_index}"]
                sheet.paste(skill, (ox + 80 + (skill_index - 1) * 46, oy + 275), skill)
            sheet.paste(assets["cutin"], (ox + 10, oy + 335), assets["cutin"])
            record = assets["record"].resize((130, 115), Image.LANCZOS)
            sheet.paste(record, (ox + 200, oy + 380), record)
            sheet.paste(assets["small"], (ox + 220, oy + 510), assets["small"])
            sheet.paste(assets["rp"], (ox + 270, oy + 506), assets["rp"])
        path = SCRATCH / "batch2_ui_contact_sheet.png"
        path.parent.mkdir(parents=True, exist_ok=True)
        sheet.save(path, "PNG")
        log(f"  [UI] Contact sheet: {path}")

    def apply(self):
        self.write_sprites_and_xml()
        self.write_audio()
        self.write_ui()
        log("Batch-2 import applied.")


def available_frames(hero):
    frames = {}
    for path in (RES / "Unit" / "Ninja" / hero).glob("*.plist"):
        if ".backup." in path.name:
            continue
        for name in load_plist(path).get("frames", {}):
            if name in frames:
                raise ValueError(f"Duplicate frame in {hero}: {name}")
            frames[name] = path
    return frames


def validate_outputs():
    errors = []
    all_batch_frames = {}
    audio_list = parse_audio_list((RES / "Audio" / "list.xml").read_text(encoding="utf-8"))
    registered = {
        (path.get("src"), (path.text or "").strip().replace("\\", "/"))
        for path in audio_list.iter("path")
    }
    entity_owners = {}
    entity_roots = {}
    for target_name, kind in ENTITY_KINDS.items():
        path = RES / "Unit" / kind / f"{target_name}.xml"
        if not path.is_file():
            errors.append(f"Missing entity XML: {path}")
            continue
        root = ET.parse(path).getroot()
        entity_roots[target_name] = root
        names = [action.get("name") for action in root.findall("action")]
        if names != BASE_ACTIONS:
            errors.append(f"{target_name}: invalid actions {names}")
        for hero in HEROES:
            hero_root_path = RES / "Unit" / "Ninja" / hero / f"{hero}.xml"
            if not hero_root_path.is_file():
                continue
            hero_root = ET.parse(hero_root_path).getroot()
            if target_name in {name for _, name in entity_refs(hero_root)}:
                entity_owners.setdefault(target_name, set()).add(hero)
        for entity_kind, name in entity_refs(root):
            if name not in ENTITY_KINDS:
                errors.append(f"{target_name}: unresolved entity {entity_kind}/{name}")

    dependencies = {
        name: {child for _, child in entity_refs(root) if child in ENTITY_KINDS}
        for name, root in entity_roots.items()
    }
    changed = True
    while changed:
        changed = False
        for parent, children in dependencies.items():
            for child in children:
                new_owners = entity_owners.get(parent, set()) - entity_owners.get(child, set())
                if new_owners:
                    entity_owners.setdefault(child, set()).update(new_owners)
                    changed = True
    for target_name in ENTITY_KINDS:
        owners = entity_owners.get(target_name, set())
        if len(owners) != 1:
            errors.append(f"{target_name}: expected one frame owner, got {sorted(owners)}")

    for hero in HEROES:
        hero_dir = RES / "Unit" / "Ninja" / hero
        xml_path = hero_dir / f"{hero}.xml"
        if not xml_path.is_file():
            errors.append(f"Missing hero XML: {xml_path}")
            continue
        root = ET.parse(xml_path).getroot()
        names = [action.get("name") for action in root.findall("action")]
        if names != HERO_ACTIONS:
            errors.append(f"{hero}: invalid actions {names}")
        try:
            frames = available_frames(hero)
        except ValueError as error:
            errors.append(str(error))
            continue
        for name in sorted(frame_refs(root)):
            if name not in frames:
                errors.append(f"{hero}: missing frame {name}")
        for name, path in frames.items():
            if name in all_batch_frames:
                errors.append(f"Cross-hero frame collision: {name} ({all_batch_frames[name]} and {hero})")
            all_batch_frames[name] = hero
        for reference in sound_refs(root):
            path = RES / reference
            if not path.is_file():
                errors.append(f"{hero}: missing audio {reference}")
            elif (hero, reference) not in registered:
                errors.append(f"{hero}: audio not registered for preload {reference}")
        for kind, name in entity_refs(root):
            if name not in ENTITY_KINDS:
                errors.append(f"{hero}: unresolved entity {kind}/{name}")

        ui_specs = [
            (RES / "Select" / f"{hero}_select.png", {(35, 65)}),
            (RES / "Select" / f"{hero}_font.png", None),
            (RES / "UI" / f"{hero}_avatar.png", {(100, 88)}),
            (RES / "Ougis" / f"{hero}_CutIn.png", {(200, 200)}),
            (RES / "Record" / f"{hero}_full.png", {(232, 205)}),
            (RES / "Result" / f"{hero}_small.png", {(32, 26)}),
            (RES / "Report" / f"{hero}_rp.png", {(34, 34)}),
        ]
        ui_specs.extend((RES / "UI" / f"{hero}_skill{index}.png", {(44, 44)}) for index in range(1, 6))
        ui_specs.extend((RES / "Record" / f"{hero}_label{index}.png", {(420, 32)}) for index in range(1, 6))
        for path, expected in ui_specs:
            if not path.is_file():
                errors.append(f"{hero}: missing UI {path}")
                continue
            with Image.open(path) as image:
                if expected is not None and image.size not in expected:
                    errors.append(f"{hero}: bad UI dimensions {path.name}={image.size}")
        half_path = RES / "Select" / f"{hero}_half.png"
        if half_path.is_file():
            with Image.open(half_path) as image:
                if not (180 <= image.height <= 260 and image.width >= 120):
                    errors.append(f"{hero}: bad half dimensions {image.size}")
        font_path = RES / "Select" / f"{hero}_font.png"
        if font_path.is_file():
            with Image.open(font_path) as image:
                if image.height != 58 or image.width < 140:
                    errors.append(f"{hero}: bad font dimensions {image.size}")
        if not (RES / "Report" / f"{hero}_rpf.png").is_file():
            errors.append(f"{hero}: missing RPF banner")

    existing_frames = set()
    for path in (RES / "Unit" / "Ninja").glob("*/*.plist"):
        if path.parent.name in HEROES or ".backup." in path.name:
            continue
        try:
            existing_frames.update(load_plist(path).get("frames", {}))
        except Exception:
            continue
    for name in sorted(set(all_batch_frames) & existing_frames):
        errors.append(f"Output frame collides with existing project: {name}")

    for hero in HEROES:
        for path in (RES / "Unit" / "Ninja" / hero).glob("*.plist"):
            data = load_plist(path)
            png_path = path.with_suffix(".png")
            if not png_path.is_file():
                errors.append(f"Missing texture: {png_path}")
                continue
            with Image.open(png_path) as image:
                if image.width > MAX_DIM or image.height > MAX_DIM:
                    errors.append(f"Oversized texture: {path.name}={image.size}")
                if tuple(parse_size(data.get("metadata", {}).get("size", ""))) != image.size:
                    errors.append(f"Texture metadata mismatch: {path.name}")
                for name, info in data.get("frames", {}).items():
                    x, y, width, height = parse_rect(info["frame"])
                    if width == 0 or height == 0:
                        continue
                    rotated = bool(info.get("rotated") or info.get("textureRotated"))
                    atlas_width, atlas_height = (height, width) if rotated else (width, height)
                    if x < 0 or y < 0 or x + atlas_width > image.width or y + atlas_height > image.height:
                        errors.append(f"Out-of-bounds frame: {path.name}:{name}")

    for target_name, owners in entity_owners.items():
        kind = ENTITY_KINDS[target_name]
        root = ET.parse(RES / "Unit" / kind / f"{target_name}.xml").getroot()
        for owner in owners:
            frames = available_frames(owner)
            for name in sorted(frame_refs(root)):
                if name not in frames:
                    errors.append(f"{target_name}: frame {name} missing from {owner}")
            for reference in sound_refs(root):
                if not (RES / reference).is_file():
                    errors.append(f"{target_name}: missing audio {reference}")
                elif (owner, reference) not in registered:
                    errors.append(f"{target_name}: audio not registered for {owner}: {reference}")

    audio_files = set()
    for hero in HEROES:
        root = ET.parse(RES / "Unit" / "Ninja" / hero / f"{hero}.xml").getroot()
        audio_files.update(sound_refs(root))
    for target_name, owners in entity_owners.items():
        root = ET.parse(RES / "Unit" / ENTITY_KINDS[target_name] / f"{target_name}.xml").getroot()
        audio_files.update(sound_refs(root))
    for reference in sorted(audio_files):
        path = RES / reference
        if not path.is_file():
            continue
        result = subprocess.run([
            "ffprobe", "-v", "error", "-show_entries", "stream=codec_name,codec_type",
            "-of", "default=nw=1:nk=1", str(path),
        ], capture_output=True, text=True)
        if result.returncode != 0 or result.stdout.splitlines() != ["vorbis", "audio"]:
            errors.append(f"Audio is not valid Ogg Vorbis: {reference}")

    batch = BatchImport()
    batch.prepare_units()
    batch.plan_audio()
    for group, reference in batch.audio_entries:
        if (group, reference) not in registered:
            errors.append(f"Missing Audio/list.xml entry: {group}: {reference}")
        if not (RES / reference).is_file():
            errors.append(f"Missing planned audio: {reference}")
        if reference in batch.audio_copies and (RES / reference).read_bytes()[:4] != b"OggS":
            errors.append(f"Imported audio is not Ogg Vorbis: {reference}")
    batch.audit_roster()

    darui_root = ET.parse(RES / "Unit" / "Ninja" / "Darui" / "Darui.xml").getroot()
    if darui_root.findtext("action[@name='Idle']/data/p[@type='attackType']") != "Darui":
        errors.append("Darui Idle attackType is not canonical")
    if any(child.get("type") == "setDetonation" for child in action_frame(entity_roots["Owl1"], "Idle")):
        errors.append("Owl1 Idle still detonates before its attack")
    mizuki_events = [child.get("type") for child in action_frame(entity_roots["MizukiSRK"], "nAttack") if child.tag == "e"]
    if "setSkillEffect" not in mizuki_events or "setDetonation" not in mizuki_events or mizuki_events.index("setSkillEffect") > mizuki_events.index("setDetonation"):
        errors.append("MizukiSRK smoke still runs after detonation")
    if any(child.get("type") == "setCommand" and child.text == "reTransport" for child in action_frame(entity_roots["LightningEXE"], "nAttack")):
        errors.append("LightningEXE still resets its target height")

    cpp = (PROJECT / "Classes" / "CharacterBase.cpp").read_text(encoding="utf-8")
    for name in sorted(IMMEDIATE_MONSTERS):
        if f'monName == "{name}"' not in cpp:
            errors.append(f"Missing immediate-attack runtime branch: {name}")

    if errors:
        for error in errors:
            print(f"[ERR] {error}")
        raise ValueError(f"Validation failed with {len(errors)} error(s)")
    log(f"  [VALIDATE] {len(HEROES)} heroes, {len(ENTITY_KINDS)} entities, {len(all_batch_frames)} unique frames, {len(audio_files)} audio references")


def main():
    parser = argparse.ArgumentParser(description="Audit, import, and validate the NSWOS 2.01 batch-2 heroes")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--audit", action="store_true")
    mode.add_argument("--apply", action="store_true")
    mode.add_argument("--validate", action="store_true")
    args = parser.parse_args()

    try:
        if not EXT.exists() and not args.validate:
            print(f"[INFO] Source directory {EXT} not found. Batch-2 heroes have already been imported into Resources/.")
            return 0
        if args.validate:
            validate_outputs()
            log("Batch-2 validation passed.")
            return 0
        batch = BatchImport()
        batch.prepare_units()
        batch.build_frames()
        batch.plan_audio()
        batch.audit_static()
        if args.apply:
            batch.apply()
        else:
            log("Batch-2 audit passed; no files were written.")
        return 0
    except Exception as error:
        print(f"[ERR] {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
