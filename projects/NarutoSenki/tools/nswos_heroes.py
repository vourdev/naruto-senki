"""Per-hero select art (diamond button, team icon, full-body preview).

Heroes with ported 1.0.2 art (tools/nswos_hero_map.json) use it directly. For the others the
diamond/team icons are built from the hero's Kenshin `_half` art inside the UI frames:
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


def _find_workspace(start: Path) -> Path:
    for p in (start, *start.parents):
        if (p / "raw_assets").is_dir():
            return p
    return start


WORKSPACE = _find_workspace(PROJECT_ROOT.parent.parent.parent)
N1_UI = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Standalone_PNG" / "UI"
N1_SLICED = WORKSPACE / "raw_assets" / "nswos_1.0.2_extracted" / "Sliced_Sprites" / "UI"

HERO_MAP: dict[str, str] = json.loads((TOOLS_DIR / "nswos_hero_map.json").read_text(encoding="utf-8"))

# avatar point (eyes centre) and the place it lands on in the 176px diamond
AVATAR_EYES = (53.5, 34.0)
DIAMOND_EYES = (88.0, 84.0)
DIAMOND_SCALE = 1.6  # diamond px per avatar px (matches the face size of the stock diamonds)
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
    "Yamato": (106.0, 58.0, 1.38),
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
    """A Kenshin UI frame: loose file first (it overrides atlas frames in game), then atlases."""
    for d in loose_dirs:
        p = RESOURCES / d / f"{frame}.png"
        if p.exists():
            return Image.open(p).convert("RGBA")
    for sheet in ("Select.plist", "UI.plist", "Record.plist", "Report.plist", "Result.plist"):
        if not (RESOURCES / sheet).exists():
            continue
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
    """(empty diamond frame, mask of the area a face is drawn in) for 'SelectButton'/'TeamSelect'."""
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


@lru_cache(maxsize=1)
def _diamond_glass_layers() -> tuple[Image.Image, Image.Image, "np.ndarray"]:
    """(gloss, frame band, None alpha) measured from the official SelectButton set.

    Official diamonds draw a white glass dome over the upper portrait and keep the thin frame
    bevel on top of the art. The dome is the 3rd-percentile brightness of all official
    diamonds (dark-haired heroes reveal it), the bevel is where no official portrait reaches."""
    none = Image.open(N1_UI / "SelectButton" / "None.png").convert("RGBA")
    rgb = none.convert("RGB")
    lum, cover = [], []
    for p in sorted((N1_UI / "SelectButton").glob("*.png")):
        if p.name == "None.png":
            continue
        im = Image.open(p).convert("RGB").resize(none.size)
        lum.append(np.asarray(im, dtype=float).mean(-1) / 255)
        cover.append(np.asarray(ImageChops.difference(im, rgb).convert("L")) > 18)
    floor = np.percentile(np.stack(lum), 3, axis=0)
    cnt = np.mean(np.stack(cover), axis=0)
    _, mask = _interior("SelectButton")
    inner = np.asarray(mask.filter(ImageFilter.MinFilter(9)).filter(ImageFilter.GaussianBlur(2)), dtype=float) / 255
    yy = np.mgrid[0:none.height, 0:none.width][0]
    g = np.clip(floor - 0.05, 0, 1) * inner * np.clip((92 - yy) / 30, 0, 1)
    g = np.asarray(Image.fromarray((g * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3)), dtype=float) / 255
    gloss = Image.fromarray((np.dstack([np.ones(g.shape + (3,)), g]) * 255).astype(np.uint8), "RGBA")
    na = np.asarray(none)[..., 3]
    band = ((cnt < 0.03) & (na > 0)).astype(np.uint8) * 255
    band = np.asarray(Image.fromarray(band).filter(ImageFilter.GaussianBlur(0.7)), dtype=float) / 255
    frame = np.asarray(none, dtype=float).copy()
    frame[..., 3] *= band
    return gloss, Image.fromarray(frame.astype(np.uint8), "RGBA"), na


def diamond_glass(im: Image.Image) -> Image.Image:
    """Finish a 176px custom diamond like the official ones: clip to the frame, glass dome, bevel on top."""
    gloss, frame, na = _diamond_glass_layers()
    im = im.convert("RGBA")
    if im.size != frame.size:
        im = im.resize(frame.size, Image.Resampling.LANCZOS)
    a = np.asarray(im).copy()
    a[..., 3] = np.minimum(a[..., 3], na)
    out = Image.fromarray(a, "RGBA")
    out.alpha_composite(gloss)
    out.alpha_composite(frame)
    return out


USER_HEROES = WORKSPACE / "raw_assets" / "branding" / "heroes"
USER_FACE_REFS = WORKSPACE / "raw_assets" / "branding" / "face_refs"


def nswos_art(hero: str, kind: str) -> Path | None:
    name = HERO_MAP.get(hero)
    if name:
        for base in (N1_UI / kind, N1_SLICED / kind / "out"):
            for cand in (f"{name}.png", f"{name}_head.png", f"{name}.png_head.png"):
                p = base / cand
                if p.exists():
                    return p
    # user-made full-body art (same framing as HeroHalf) for heroes without ported art
    user = USER_HEROES / f"{hero}.png"
    if kind == "HeroHalf" and user.exists():
        return user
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


# HUD head (HeroHead canvas 748x206, aligned with the HUD panel art)
HEAD_CANVAS = (748, 206)
HEAD_EYES = (118.0, 98.0)  # measured on the stock Naruto_head
HEAD_SCALE = 1.5           # canvas px per avatar px


# forms without any UI art of their own use the head of their base character
FORM_BASE = {"SageNaruto": "Naruto", "RikudoNaruto": "Naruto", "SageJiraiya": "Jiraiya",
             "RockLee": "Lee", "DanzoAwakened": "Danzo", "HokageMinato": "MinatoHokage",
             "SasukeImmortal": "ImmortalSasuke",
             "NarutoRikudo": "RikudoNaruto", "JiraiyaSage": "SageJiraiya",
             "SakonUkon": "Sakon&Ukon"}


@lru_cache(maxsize=1)
def load_user_faces() -> dict[str, tuple[float, float, float, str]]:
    p = TOOLS_DIR / "user_hero_faces.json"
    if not p.exists():
        return {}
    raw = json.loads(p.read_text(encoding="utf-8"))
    out: dict[str, tuple[float, float, float, str]] = {}
    for k, v in raw.items():
        src = str(v[3]) if len(v) >= 4 else "heroes"
        out[k] = (float(v[0]), float(v[1]), float(v[2]), src)
    return out


def user_hero_face(hero: str) -> tuple[Image.Image, tuple[float, float, float, float]] | None:
    faces = load_user_faces()
    if hero not in faces:
        return None
    ex, ey, s, src = faces[hero]
    # Strict source binding: never mix coordinates measured on heroes/ with face_refs/ (or vice versa)
    base_dir = USER_FACE_REFS if src == "face_refs" else USER_HEROES
    p = base_dir / f"{hero}.png"
    if not p.exists():
        return None
    im = Image.open(p).convert("RGBA")
    if im.getbbox():
        im = im.crop(im.getbbox())
    return im, (ex, ey, s, 1.0)


def _clip_head_protrusions(hero: str, img: Image.Image) -> Image.Image:
    """Trim weapon tips above the head for tight HUD/slain portraits while leaving full-body art intact."""
    if hero != "Suigetsu":
        return img
    arr = np.asarray(img.convert("RGBA")).copy()
    arr[:138, :166, 3] = 0
    return Image.fromarray(arr, "RGBA")


HEAD_TUNE = {
    "LeeBruceLee": (1.14, 0, -24),
    "RockLeeBruceLee": (1.14, 0, -24),
}


def head_canvas(hero: str) -> Image.Image | None:
    if hero in FORM_BASE and nswos_art(hero, "HeroHead") is None and user_hero_face(hero) is None and bs_frame(f"{hero}_half", ("Select",)) is None:
        return head_canvas(FORM_BASE[hero])
    """HeroHead art when the hero has one, else the face of the user/Kenshin half portrait
    cut out into the same canvas region (fading out towards the HP bars)."""
    p = nswos_art(hero, "HeroHead")
    if p is not None:
        return Image.open(p).convert("RGBA")
    user_res = user_hero_face(hero)
    if user_res is not None:
        half, face = user_res
        half = _clip_head_protrusions(hero, half)
    else:
        half = bs_frame(f"{hero}_half", ("Select",))
        if half is None:
            return sprite_head_canvas(hero)
        face = locate_face(hero, half) if hero not in FORM_BASE else locate_face(FORM_BASE[hero], half)
        if face is None:
            return sprite_head_canvas(hero)
    zm, hdx, hdy = HEAD_TUNE.get(hero, (1.0, 0, 0))
    k = HEAD_SCALE * zm / face[2]
    art = half.resize((max(1, round(half.width * k)), max(1, round(half.height * k))), Image.Resampling.LANCZOS)
    canvas = Image.new("RGBA", HEAD_CANVAS, (0, 0, 0, 0))
    canvas.paste(art, (round(HEAD_EYES[0] + hdx - face[0] * k), round(HEAD_EYES[1] + hdy - face[1] * k)), art)
    # keep the head area only, fading out at the bottom and towards the bars
    mask = Image.new("L", HEAD_CANVAS, 0)
    px = mask.load()
    for y in range(0, 182):
        fy = 1.0 if y < 140 else max(0.0, 1 - (y - 140) / 42)
        for x in range(8, 262):
            fx_l = 1.0 if x >= 24 else max(0.0, (x - 8) / 16.0)
            fx_r = 1.0 if x < 222 else max(0.0, 1 - (x - 222) / 40)
            px[x, y] = int(255 * fy * fx_l * fx_r)
    alpha = ImageChops.multiply(canvas.getchannel("A"), mask)
    canvas.putalpha(alpha)
    return canvas


def _sprite_head_crop(unit: str) -> Image.Image | None:
    """Extract upper head/face crop from a unit's Idle sprite when no portrait exists."""
    import import_lib
    for fld in ("Ninja", "Kuchiyose", "Kugutsu"):
        plist = PROJECT_ROOT / "Resources" / "Unit" / fld / unit / f"{unit}.plist"
        if not plist.exists():
            continue
        try:
            sh = import_lib.read_sheet(plist)
        except Exception:
            continue
        k = next((x for x in sorted(sh) if "idle" in x.lower() and sh[x].img is not None), None)
        if k is None:
            k = next((x for x in sorted(sh) if sh[x].img is not None), None)
        if k is not None:
            img = sh[k].img.convert("RGBA")
            w, h = img.size
            if w > 0 and h > 0:
                crop_h = max(12, min(h, round(max(w * 0.95, h * 0.34))))
                return img.crop((0, 0, w, crop_h))
    return None


def sprite_head_canvas(unit: str) -> Image.Image | None:
    """Build a 748x206 HUD head canvas from sprite or summon owner."""
    import narsen_lint as L
    head = _sprite_head_crop(unit)
    if head is None:
        if unit in FORM_BASE:
            return head_canvas(FORM_BASE[unit])
        if head is None:
            owners = L.extras_owner_map().get(unit, [])
            for o in owners:
                hc = head_canvas(o)
                if hc is not None:
                    return hc
            return None
    canvas = Image.new("RGBA", HEAD_CANVAS, (0, 0, 0, 0))
    scale = min(132 / head.width, 132 / head.height)
    rw, rh = max(1, round(head.width * scale)), max(1, round(head.height * scale))
    rs = head.resize((rw, rh), Image.Resampling.NEAREST if head.width <= 36 else Image.Resampling.LANCZOS)
    canvas.paste(rs, (round(HEAD_EYES[0] - rw * 0.5), round(HEAD_EYES[1] - rh * 0.5)), rs)
    mask = Image.new("L", HEAD_CANVAS, 0)
    px = mask.load()
    for y in range(0, 182):
        fy = 1.0 if y < 140 else max(0.0, 1 - (y - 140) / 42)
        for x in range(8, 262):
            fx_l = 1.0 if x >= 24 else max(0.0, (x - 8) / 16.0)
            fx_r = 1.0 if x < 222 else max(0.0, 1 - (x - 222) / 40)
            px[x, y] = int(255 * fy * fx_l * fx_r)
    alpha = ImageChops.multiply(canvas.getchannel("A"), mask)
    canvas.putalpha(alpha)
    return canvas


def battle_units() -> list[str]:
    """Every unit that can be the player's hero in battle: roster + skins + transform forms + paths."""
    import narsen_lint as L
    units = roster()
    for skin in L.skin_heroes_lua():
        if skin not in units:
            units.append(skin)
    src = (PROJECT_ROOT / "Classes" / "Data" / "CharacterRegistry.h").read_text(encoding="utf-8")
    for form in re.findall(r'return\s+(?:HeroEnum::|")([A-Za-z0-9&]+)', src):
        if form not in units:
            units.append(form)
    for extra in ("AnimalPath", "AsuraPath", "NarakaPath"):
        if extra not in units:
            units.append(extra)
    return units


def reachable_all_units() -> list[str]:
    import narsen_lint as L
    units = list(battle_units())
    for u in sorted(L.reachable_units()):
        if u not in units:
            units.append(u)
    return units


SLAIN_ALIAS_MAP = {
    "HokageMinato": "MinatoHokage",
    "SasukeImmortal": "ImmortalSasuke",
    "NarutoRikudo": "RikudoNaruto",
    "JiraiyaSage": "SageJiraiya",
}


def _slain_circle_mask(sz: int = 144) -> Image.Image:
    """Alpha circle matching KillBanner/rp_ring inner-to-outer band so no corner pixels leak."""
    rp_mask = PROJECT_ROOT / "Resources" / "UI" / "KillBanner" / "rp_mask.png"
    if rp_mask.exists():
        m = Image.open(rp_mask).convert("RGBA").getchannel("A")
        if m.size == (138, 138):
            return m.crop((3, 3, 135, 135)).resize((sz, sz), Image.Resampling.LANCZOS)
        return m.resize((sz, sz), Image.Resampling.LANCZOS)
    from PIL import ImageDraw
    mask = Image.new("L", (sz * 2, sz * 2), 0)
    pad = round(sz * 2 * (7.0 / 144.0))
    ImageDraw.Draw(mask).ellipse((pad, pad, sz * 2 - pad, sz * 2 - pad), fill=255)
    return mask.resize((sz, sz), Image.Resampling.LANCZOS)


# Per-hero zoom multiplier for user-art select diamonds (framed_face): < 1 shows more of the
# head when the calibrated face is larger than the official Naruto/Madara diamonds.
DIAMOND_TUNE = {
    "NarutoSage": 0.75,
    "NarutoKCM": 0.75,
}


# Per-hero (zoom multiplier, dx, dy) on top of the official slain framing, for art whose
# calibrated face size/position differs from the ImmortalSasuke/Madara badges.
SLAIN_TUNE = {
    "Tayuya": (0.9, -40, 40), "Kushimaru": (0.9, -25, 20), "Suigetsu": (0.72, 0, 2),
    "SaradaAdult": (0.78, 0, 2), "Hizashi": (0.80, -4, 4),
    "Eida": (0.78, 0, 2), "Mamushi": (0.82, 0, 4), "Namida": (0.76, 0, 2), "Toneri": (0.82, 0, 4),
    "Sarada": (0.7, 0, 0), "Inojin": (0.65, 0, 0), "Darui": (0.75, 0, 10), "Ibiki": (0.65, 0, 6),
    "Ao": (0.8, 0, 0), "Hashirama": (0.85, 0, 0), "KinkakuGinkaku": (0.85, -25, 0),
    "Chojuro": (0.75, -15, 0), "SasukeRinnegan": (0.85, 0, 0),
    "DanzoAwakened": (0.56, 0, 4), "KawakiAdult": (0.50, 12, 2), "Kawaki": (0.75, 0, 0),
    "Hidan": (0.85, 0, 0), "Jura": (0.8, 0, 0), "Danzo": (0.78, 8, 4), "Muu": (0.85, 0, 0),
    "NarutoBaryon": (0.8, 0, 0), "NarutoHokage": (0.75, 0, 0), "PainShurado": (0.8, 0, 0),
    "Torune": (0.8, 0, 0), "Zabuza": (0.85, 0, 0), "Genma": (0.75, 0, 0), "MinatoEdoKcm": (0.8, 0, 0),
    "Chiyo": (0.85, 0, 0), "Zetsu": (1.02, 0, -2), "Nagato": (0.72, -12, 8), "NagatoKid": (0.70, 2, 2),
    "Shisui": (0.90, -10, 4), "Pain": (0.78, -16, -6), "MomoshikiImmortal": (0.80, -12, 6),
    "Cee": (0.7, 0, 4), "Mizuki": (0.7, 0, 4), "Aoba": (0.7, 0, 4), "Raido": (0.7, 0, 4),
    "Motoi": (0.7, 0, 4), "PainRoninSamurai": (0.7, 0, 4), "TobiramaRoninSamurai": (0.80, 0, 4), "Rin": (0.83, 0, 0),
    "HimawariTBV": (0.80, 0, 2), "Pakura": (0.83, 0, 2), "MenmaUnmasked": (0.70, 0, 4),
    "Asuma": (0.94, 0, 0), "ShindenSasuke": (0.88, 0, 0), "KabutoSageMode": (0.86, 0, 2),
    "Hiruko": (0.88, 0, 2), "ShinjuRyu": (0.72, 0, 4),
    "JinpachiMunashi": (0.85, 0, 2),
    "NarutoSage": (0.75, 0, 0),
    "NarutoKCM": (0.75, 0, 0),
}


def slain_portrait(hero: str) -> Image.Image | None:
    """Centered 144x144 circular-masked HasSlain badge portrait (eyes ~42-44% from top)."""
    im = _slain_portrait_raw(hero)
    if im is None:
        return None
    from PIL import ImageChops
    alpha = ImageChops.darker(im.getchannel("A"), _slain_circle_mask(im.width))
    im.putalpha(alpha)
    return im


def _slain_portrait_raw(hero: str) -> Image.Image | None:
    import make_select_diamond as D
    import narsen_lint as L

    hero = SLAIN_ALIAS_MAP.get(hero, hero)
    bg_col = (49, 50, 50, 255)
    sz = 144
    target_eyes = (72.0, 62.0)  # 62/144 = 43.1% from top (middle of 40-45% spec)
    # Official badges (path 2) are the diamond's inner 96px blown up to 144px, so the face is
    # 1.5x diamond size with the eyes at ((88-40)*1.5, (84-44)*1.5). Calibrated custom heroes use the
    # same framing so their badge matches ImmortalSasuke/Madara instead of a small head-and-shoulders.
    off_eyes = ((DIAMOND_EYES[0] - 40) * sz / 96.0, (DIAMOND_EYES[1] - 44) * sz / 96.0)
    tmul, tdx, tdy = SLAIN_TUNE.get(hero, (1.0, 0, 0))
    off_eyes = (off_eyes[0] + tdx, off_eyes[1] + tdy)
    off_k = sz / 96.0 * tmul

    # Form/Edo-specific overrides matching exact in-battle appearance
    special_specs = {
        "Itachi": (WORKSPACE / "raw_assets" / "ninja_storm_connections_extracted" / "Sliced_Sprites" / "Unit" / "Record" / "ItachiEdo_full.png", 218.0, 66.0, 0.92),
        "ETMadara": (PROJECT_ROOT / "Resources" / "Ougis" / "ETMadara_CutIn.png", 106.0, 86.0, 0.98),
        "ObitoWar": (N1_UI / "HeroHalf" / "Tobi.png", 605.0, 204.0, 0.58),
    }
    if hero in special_specs:
        sp_path, ex, ey, k = special_specs[hero]
        if sp_path.exists():
            src = Image.open(sp_path).convert("RGBA")
            rw, rh = max(1, round(src.width * k)), max(1, round(src.height * k))
            rs = src.resize((rw, rh), Image.Resampling.LANCZOS)
            out = Image.new("RGBA", (sz, sz), bg_col)
            out.paste(rs, (round(target_eyes[0] - ex * k), round(target_eyes[1] - ey * k)), rs)
            return out

    # 1. Calibrated m1 diamond eye annotations (skip Suigetsu so slain uses consistent branding art)
    d_faces = D.load_diamond_faces()
    if hero != "Suigetsu" and hero in d_faces:
        src = D.diamond_source(hero)
        if src is not None:
            ex, ey, s = d_faces[hero]
            k = off_k * (DIAMOND_SCALE / s)
            rw, rh = max(1, round(src.width * k)), max(1, round(src.height * k))
            rs = src.resize((rw, rh), Image.Resampling.LANCZOS)
            out = Image.new("RGBA", (sz, sz), bg_col)
            out.paste(rs, (round(off_eyes[0] - ex * k), round(off_eyes[1] - ey * k)), rs)
            return out

    # 2. Official SelectButton (centered face at 88,84): extract inner diamond free of bevel
    sb_path = nswos_art(hero, "SelectButton")
    if sb_path is not None:
        sb = Image.open(sb_path).convert("RGBA")
        # Crop (40, 44, 136, 140) -> 96x96 where y=84 is at (84-44)/96 = 41.7%
        arr = sb.crop((40, 44, 136, 140))
        # Mask out outer diamond frame corners (in original 176x176 coords, |x-88|+|y-88| >= 72)
        px = arr.load()
        for yy in range(96):
            oy = yy + 44
            for xx in range(96):
                ox = xx + 40
                if abs(ox - 88) + abs(oy - 88) >= 72:
                    px[xx, yy] = bg_col
        return arr.resize((sz, sz), Image.Resampling.LANCZOS)

    # 3. User branding hero art with eye calibration
    ures = user_hero_face(hero)
    if ures is not None:
        half, (ex, ey, s, _) = ures
        half = _clip_head_protrusions(hero, half)
        k = off_k * (DIAMOND_SCALE / s)
        rw, rh = max(1, round(half.width * k)), max(1, round(half.height * k))
        rs = half.resize((rw, rh), Image.Resampling.LANCZOS)
        out = Image.new("RGBA", (sz, sz), bg_col)
        out.paste(rs, (round(off_eyes[0] - ex * k), round(off_eyes[1] - ey * k)), rs)
        return out

    # 4. Sprite head crop (Pain paths / summons) or summon owner
    sc = _sprite_head_crop(hero)
    if sc is not None:
        out = Image.new("RGBA", (sz, sz), bg_col)
        s = min(98 / sc.width, 98 / sc.height)
        rw, rh = max(1, round(sc.width * s)), max(1, round(sc.height * s))
        rs = sc.resize((rw, rh), Image.Resampling.NEAREST if sc.width <= 36 else Image.Resampling.LANCZOS)
        out.paste(rs, ((sz - rw) // 2, round(sz * 0.45 - rh * 0.5)), rs)
        return out

    # 5. Legacy _avatar or summon owner fallback
    av = bs_frame(f"{hero}_avatar", ("UI",)) or bs_frame(f"{hero}_rp", ("Report",))
    if av is not None:
        out = Image.new("RGBA", (sz, sz), bg_col)
        s = max(sz / av.width, sz / av.height)
        rw, rh = max(1, round(av.width * s)), max(1, round(av.height * s))
        rs = av.resize((rw, rh), Image.Resampling.LANCZOS)
        out.paste(rs, ((sz - rw) // 2, (sz - rh) // 2), rs)
        return out

    if hero in FORM_BASE:
        return _slain_portrait_raw(FORM_BASE[hero])
    owners = L.extras_owner_map().get(hero, [])
    for o in owners:
        op = _slain_portrait_raw(o)
        if op is not None:
            return op
    return None


def small_portrait(hero: str) -> Image.Image | None:
    """Uniform 72x72 square close-up portrait for GameOver scoreboard rows."""
    from PIL import ImageDraw
    import make_select_diamond as D
    base_hero = FORM_BASE.get(hero, hero)
    sel_img = None
    d_faces = D.load_diamond_faces()
    for candidate in (hero, base_hero):
        if candidate in d_faces:
            sel_img = D.build_diamond(candidate)
            if sel_img is not None:
                break
    if sel_img is None:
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
