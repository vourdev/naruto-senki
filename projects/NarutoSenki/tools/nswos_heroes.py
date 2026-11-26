"""Per-hero NSWOS select art (diamond button, team icon, full-body preview).

Heroes with NSWOS 1.0.2 art (tools/nswos_hero_map.json) use it directly. For the others the
diamond/team icons are built from the hero's BlackSoul `_half` art inside the NSWOS frames:
the face is located by matching the eyes/nose patch of the hero's HUD avatar (same artwork,
standardised framing: eyes at y~34, face centre x~53.5) against the half portrait.
Faces that cannot be matched reliably get a manual entry in FACE_OVERRIDES.
"""

from __future__ import annotations

import json
import re
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageChops, ImageFilter

TOOLS_DIR = Path(__file__).resolve().parent
PROJECT_ROOT = TOOLS_DIR.parent
RESOURCES = PROJECT_ROOT / "Resources"
WORKSPACE = PROJECT_ROOT.parent.parent.parent
N1_UI = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Standalone_PNG" / "UI"
N1_SLICED = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Sliced_Sprites" / "UI"

HERO_MAP: dict[str, str] = json.loads((TOOLS_DIR / "nswos_hero_map.json").read_text(encoding="utf-8"))

# avatar point (eyes centre) and the place it lands on in the 176px NSWOS diamond
AVATAR_EYES = (53.5, 34.0)
DIAMOND_EYES = (88.0, 84.0)
DIAMOND_SCALE = 1.6  # diamond px per avatar px (matches the face size of NSWOS diamonds)
TEAM_EYES = (66.5, 62.0)
TEAM_SCALE = 1.25

# hero -> (eye_x, eye_y, half px per avatar px) in the half portrait, when matching fails
FACE_OVERRIDES: dict[str, tuple[float, float, float]] = {
    # measured by eye on a 20px grid of each _half (the avatar art differs from the half art)
    "Asuma": (44, 56, 1.0), "Jiraiya": (93, 77, 1.25), "Orochimaru": (64, 52, 0.92),
    "Kisame": (54, 92, 0.94), "Juzo": (56, 92, 1.1), "Chiyo": (89, 41, 1.07),
    "Suigetsu": (55, 47, 0.81), "Jugo": (63, 88, 1.05), "Shisui": (95, 72, 1.27),
    "Zabuza": (88, 99, 1.0), "Jirobo": (110, 71, 1.33), "Kidomaru": (150, 57, 1.17),
    "Sakon&Ukon": (94, 59, 1.23), "Genma": (88, 65, 1.0), "Ibiki": (74, 62, 1.05),
    "Dankato": (85, 58, 1.2), "Cee": (92, 68, 1.05), "Ao": (73, 76, 1.28),
    "Kushimaru": (150, 82, 1.0), "Menma": (110, 62, 1.2),
    "MinatoHokage": (70, 82, 0.95), "Zetsu": (133, 152, 0.95),
}


def _full(fr) -> Image.Image:
    c = Image.new("RGBA", (int(fr.src_w), int(fr.src_h)), (0, 0, 0, 0))
    if fr.img is not None:
        c.alpha_composite(fr.img.convert("RGBA"), (int(round(fr.place_x)), int(round(fr.place_y))))
    return c


@lru_cache(maxsize=None)
def _sheet(name: str):
    import sys
    sys.path.insert(0, str(TOOLS_DIR))
    import import_lib
    return import_lib.read_sheet(RESOURCES / name)


def bs_frame(frame: str, loose_dirs: tuple[str, ...]) -> Image.Image | None:
    """A BlackSoul UI frame: loose file first (it overrides atlas frames in game), then atlases."""
    for d in loose_dirs:
        p = RESOURCES / d / f"{frame}.png"
        if p.exists():
            return Image.open(p).convert("RGBA")
    for sheet in ("Select.plist", "UI.plist", "Record.plist", "Record2.plist", "Report.plist", "Result.plist"):
        frames = _sheet(sheet)
        if frame in frames:
            return _full(frames[frame])
    return None


def _ncc(image: np.ndarray, tmpl: np.ndarray) -> np.ndarray:
    """Normalised cross-correlation map (valid positions) via FFT + integral images."""
    ih, iw = image.shape
    th, tw = tmpl.shape
    t = tmpl - tmpl.mean()
    tn = np.sqrt((t * t).sum()) + 1e-6
    fh, fw = ih + th, iw + tw
    num = np.fft.irfft2(np.fft.rfft2(image, (fh, fw)) * np.fft.rfft2(t[::-1, ::-1], (fh, fw)), (fh, fw))
    num = num[th - 1:ih, tw - 1:iw]
    s = np.pad(image, ((1, 0), (1, 0))).cumsum(0).cumsum(1)
    s2 = np.pad(image * image, ((1, 0), (1, 0))).cumsum(0).cumsum(1)
    def win(a):
        return a[th:, tw:] - a[:-th, tw:] - a[th:, :-tw] + a[:-th, :-tw]
    n = th * tw
    var = win(s2) - win(s) ** 2 / n
    return num / (np.sqrt(np.maximum(var, 1e-6)) * tn)


def locate_face(hero: str, half: Image.Image) -> tuple[float, float, float, float] | None:
    """(eye_x, eye_y, half px per avatar px, score) of the avatar's face inside the half portrait."""
    if hero in FACE_OVERRIDES:
        x, y, s = FACE_OVERRIDES[hero]
        return x, y, s, 1.0
    avatar = bs_frame(f"{hero}_avatar", ("UI",))
    if avatar is None:
        return None
    patch_box = (31, 22, 77, 52)  # eyes + nose inside the avatar
    patch = avatar.crop(patch_box)
    bg = Image.new("RGBA", half.size, (128, 128, 128, 255))
    bg.alpha_composite(half)
    img = np.asarray(bg.convert("L"), dtype=np.float64)
    best = None
    for s in np.arange(0.55, 1.9, 0.05):
        tw, th = round(patch.width * s), round(patch.height * s)
        if tw >= img.shape[1] or th >= img.shape[0] or tw < 8:
            continue
        pb = Image.new("RGBA", (tw, th), (128, 128, 128, 255))
        pb.alpha_composite(patch.resize((tw, th), Image.Resampling.LANCZOS))
        tm = np.asarray(pb.convert("L"), dtype=np.float64)
        score = _ncc(img, tm)
        y, x = np.unravel_index(np.argmax(score), score.shape)
        if best is None or score[y, x] > best[3]:
            ex = x + (AVATAR_EYES[0] - patch_box[0]) * s
            ey = y + (AVATAR_EYES[1] - patch_box[1]) * s
            best = (float(ex), float(ey), float(s), float(score[y, x]))
    return best


@lru_cache(maxsize=None)
def _interior(kind: str) -> tuple[Image.Image, Image.Image]:
    """(empty NSWOS frame, mask of the area a face is drawn in) for 'SelectButton'/'TeamSelect'."""
    none = Image.open(N1_UI / kind / "None.png").convert("RGBA")
    mask = Image.new("L", none.size, 0)
    for h in ("Naruto", "Sakura", "Kakashi", "Gaara", "Itachi", "Hinata", "Kaguya", "Hashirama", "Madara", "Deidara"):
        p = N1_UI / kind / f"{h}.png"
        if p.exists():
            im = Image.open(p).convert("RGB").resize(none.size)
            d = ImageChops.difference(im, none.convert("RGB")).convert("L").point(lambda v: 255 if v > 18 else 0)
            mask = ImageChops.lighter(mask, d)
    mask = mask.filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5))
    # Fill any interior holes (where all reference heroes happened to match None.png)
    from collections import deque
    arr = np.asarray(mask, dtype=np.uint8)
    h, w = arr.shape
    ext = np.zeros((h, w), dtype=bool)
    q = deque([(0, 0)])
    ext[0, 0] = True
    while q:
        y, x = q.popleft()
        for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
            if 0 <= ny < h and 0 <= nx < w and not ext[ny, nx] and arr[ny, nx] < 128:
                ext[ny, nx] = True
                q.append((ny, nx))
    mask = Image.fromarray(np.where(ext, 0, 255).astype(np.uint8), "L")
    return none, mask


def framed_face(kind: str, half: Image.Image, face: tuple[float, float, float, float]) -> Image.Image:
    none, mask = _interior(kind)
    target_eyes, per_avatar = (DIAMOND_EYES, DIAMOND_SCALE) if kind == "SelectButton" else (TEAM_EYES, TEAM_SCALE)
    k = per_avatar / face[2]  # frame px per half px
    art = half.resize((max(1, round(half.width * k)), max(1, round(half.height * k))), Image.Resampling.LANCZOS)
    layer = Image.new("RGBA", none.size, (0, 0, 0, 0))
    layer.alpha_composite(art, (round(target_eyes[0] - face[0] * k), round(target_eyes[1] - face[1] * k))) \
        if False else layer.paste(art, (round(target_eyes[0] - face[0] * k), round(target_eyes[1] - face[1] * k)), art)
    out = none.copy()
    out.alpha_composite(Image.composite(layer, Image.new("RGBA", none.size, (0, 0, 0, 0)), mask))
    return out


USER_HEROES = WORKSPACE / "raw_assets" / "branding" / "heroes"
USER_FACE_REFS = WORKSPACE / "raw_assets" / "branding" / "face_refs"


def nswos_art(hero: str, kind: str) -> Path | None:
    # user-made full-body art (same framing as NSWOS HeroHalf) for heroes NSWOS does not have
    user = USER_HEROES / f"{hero}.png"
    if kind == "HeroHalf" and user.exists():
        return user
    name = HERO_MAP.get(hero)
    if not name:
        return None
    for base in (N1_UI / kind, N1_SLICED / kind / "out"):
        for cand in (f"{name}.png", f"{name}_head.png", f"{name}.png_head.png"):
            p = base / cand
            if p.exists():
                return p
    return None


def roster() -> list[str]:
    """Selectable heroes in select-screen order (lua/class/basic.lua CharactersLayout)."""
    src = (PROJECT_ROOT / "lua" / "class" / "basic.lua").read_text(encoding="utf-8")
    block = src[src.index("CharactersLayout"):]
    block = block[:block.index("\n}") + 2]
    names = []
    for n in re.findall(r"'([A-Za-z0-9&]+)'", block):
        if n not in names and n != "None":
            names.append(n)
    return names


# HUD head (NSWOS HeroHead canvas 748x206, aligned with the HUD panel art)
HEAD_CANVAS = (748, 206)
HEAD_EYES = (118.0, 98.0)  # measured on NSWOS Naruto_head
HEAD_SCALE = 1.5           # canvas px per avatar px


# forms without any UI art of their own use the head of their base character
FORM_BASE = {"SageNaruto": "Naruto", "RikudoNaruto": "Naruto", "SageJiraiya": "Jiraiya",
             "RockLee": "Lee", "DanzoAwakened": "Danzo"}


@lru_cache(maxsize=1)
def load_user_faces() -> dict[str, tuple[float, float, float]]:
    p = TOOLS_DIR / "user_hero_faces.json"
    if not p.exists():
        return {}
    raw = json.loads(p.read_text(encoding="utf-8"))
    return {k: (float(v[0]), float(v[1]), float(v[2])) for k, v in raw.items()}


def user_hero_face(hero: str) -> tuple[Image.Image, tuple[float, float, float, float]] | None:
    face_ref = USER_FACE_REFS / f"{hero}.png"
    p = face_ref if face_ref.exists() else USER_HEROES / f"{hero}.png"
    if not p.exists():
        return None
    faces = load_user_faces()
    if hero not in faces:
        return None
    im = Image.open(p).convert("RGBA")
    if im.getbbox():
        im = im.crop(im.getbbox())
    ex, ey, s = faces[hero]
    return im, (ex, ey, s, 1.0)


def head_canvas(hero: str) -> Image.Image | None:
    if hero in FORM_BASE and nswos_art(hero, "HeroHead") is None and user_hero_face(hero) is None and bs_frame(f"{hero}_half", ("Select",)) is None:
        return head_canvas(FORM_BASE[hero])
    """NSWOS HeroHead when the hero has one, else the face of the user/BlackSoul half portrait
    cut out into the same canvas region (fading out towards the HP bars)."""
    p = nswos_art(hero, "HeroHead")
    if p is not None:
        return Image.open(p).convert("RGBA")
    user_res = user_hero_face(hero)
    if user_res is not None:
        half, face = user_res
    else:
        half = bs_frame(f"{hero}_half", ("Select",))
        if half is None:
            return None
        face = locate_face(hero, half) if hero not in FORM_BASE else locate_face(FORM_BASE[hero], half)
        if face is None:
            return None
    k = HEAD_SCALE / face[2]
    art = half.resize((max(1, round(half.width * k)), max(1, round(half.height * k))), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", HEAD_CANVAS, (0, 0, 0, 0))
    canvas.paste(art, (round(HEAD_EYES[0] - face[0] * k), round(HEAD_EYES[1] - face[1] * k)), art)
    # keep the head area only, fading out at the bottom and towards the bars
    mask = Image.new("L", HEAD_CANVAS, 0)
    px = mask.load()
    for y in range(0, 182):
        fy = 1.0 if y < 140 else max(0.0, 1 - (y - 140) / 42)
        for x in range(30, 262):
            fx = 1.0 if x < 222 else max(0.0, 1 - (x - 222) / 40)
            px[x, y] = int(255 * fy * fx)
    alpha = ImageChops.multiply(canvas.getchannel("A"), mask)
    canvas.putalpha(alpha)
    return canvas


def battle_units() -> list[str]:
    """Every unit that can be the player's hero in battle: roster + transform forms."""
    units = roster()
    src = (PROJECT_ROOT / "Classes" / "Data" / "CharacterRegistry.h").read_text(encoding="utf-8")
    for form in re.findall(r'return\s+(?:HeroEnum::|")([A-Za-z0-9&]+)', src):
        if form not in units:
            units.append(form)
    return units


def small_portrait(hero: str) -> Image.Image | None:
    """Uniform 72x72 NSWOS square close-up portrait for GameOver scoreboard rows."""
    from PIL import ImageDraw
    base_hero = FORM_BASE.get(hero, hero)
    sel_img = None
    p = nswos_art(hero, "SelectButton") or nswos_art(base_hero, "SelectButton")
    if p is not None:
        sel_img = Image.open(p).convert("RGBA")
    else:
        user_res = user_hero_face(hero) or (user_hero_face(base_hero) if base_hero != hero else None)
        if user_res is not None:
            sel_img = framed_face("SelectButton", *user_res)
        else:
            half = bs_frame(f"{hero}_half", ("Select",)) or bs_frame(f"{base_hero}_half", ("Select",))
            face = None
            if half is not None:
                face = locate_face(hero, half) or (locate_face(base_hero, half) if base_hero != hero else None)
            if half is not None and face is not None:
                sel_img = framed_face("SelectButton", half, face)

    if sel_img is not None:
        # Clean inscribed square (46, 42, 130, 126) inside the 176x176 diamond free of diagonal bevels
        crop = sel_img.crop((46, 42, 130, 126)).resize((72, 72), Image.Resampling.LANCZOS)
    else:
        av = bs_frame(f"{hero}_small", ("Result",)) or bs_frame(f"{hero}_avatar", ("UI",))
        if av is None:
            return None
        w, h = av.size
        if (w, h) == (100, 88):
            crop = av.crop((20, 4, 86, 70)).resize((72, 72), Image.Resampling.LANCZOS)
        else:
            side = min(w, h)
            crop = av.crop(((w - side) // 2, 0, (w - side) // 2 + side, side)).resize((72, 72), Image.Resampling.LANCZOS)

    out = Image.new("RGBA", (72, 72), (20, 20, 26, 255))
    out.alpha_composite(crop)
    d = ImageDraw.Draw(out)
    d.rectangle((0, 0, 71, 71), outline=(145, 118, 74, 235), width=2)
    d.rectangle((2, 2, 69, 69), outline=(28, 24, 30, 220), width=1)
    return out
