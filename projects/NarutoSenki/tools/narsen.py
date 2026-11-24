#!/usr/bin/env python3
"""
NARSEN Developer CLI: Asset synchronization, integrity validation,
texture pack/shard tooling, and build automation for Naruto Senki.
"""

import sys
import os
import shutil
import argparse
import plistlib
import subprocess
import xml.etree.ElementTree as ET
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
WORKSPACE_ROOT = PROJECT_ROOT.parent.parent
RESOURCES_DIR = PROJECT_ROOT / "Resources"
LUA_DIR = PROJECT_ROOT / "lua"
ASSETS_DIR = PROJECT_ROOT / "proj.android-studio" / "app" / "assets"
STUDIO_DIR = PROJECT_ROOT / "proj.android-studio"
APK_DIR = STUDIO_DIR / "app" / "build" / "outputs" / "apk"

IGNORE_EXTENSIONS = {".ds_store", ".tmp", ".bak", ".swp"}
IGNORE_NAMES = {".ds_store", "thumbs.db", ".git", ".gitignore"}


def should_ignore_file(path: Path) -> bool:
    name_lower = path.name.lower()
    if name_lower in IGNORE_NAMES:
        return True
    if path.suffix.lower() in IGNORE_EXTENSIONS:
        return True
    if name_lower.startswith("._") or name_lower.startswith(".~"):
        return True
    if ".backup." in name_lower or ".orig." in name_lower:
        return True
    return False


def cmd_sync(args) -> int:
    """Synchronize Resources and lua directories to Android assets."""
    print("[NARSEN] Synchronizing assets to Android assets folder...")
    ASSETS_DIR.mkdir(parents=True, exist_ok=True)

    copied_files = 0
    total_bytes = 0

    # Sync Resources
    for src_path in RESOURCES_DIR.rglob("*"):
        if src_path.is_file() and not should_ignore_file(src_path):
            rel = src_path.relative_to(RESOURCES_DIR)
            dst_path = ASSETS_DIR / rel
            dst_path.parent.mkdir(parents=True, exist_ok=True)
            if not dst_path.exists() or src_path.stat().st_mtime > dst_path.stat().st_mtime:
                shutil.copy2(src_path, dst_path)
                copied_files += 1
                total_bytes += src_path.stat().st_size

    # Sync lua
    dst_lua = ASSETS_DIR / "lua"
    for src_path in LUA_DIR.rglob("*"):
        if src_path.is_file() and not should_ignore_file(src_path):
            rel = src_path.relative_to(LUA_DIR)
            dst_path = dst_lua / rel
            dst_path.parent.mkdir(parents=True, exist_ok=True)
            if not dst_path.exists() or src_path.stat().st_mtime > dst_path.stat().st_mtime:
                shutil.copy2(src_path, dst_path)
                copied_files += 1
                total_bytes += src_path.stat().st_size

    # Remove stale .DS_Store files in assets
    for stale in ASSETS_DIR.rglob(".DS_Store"):
        stale.unlink(missing_ok=True)

    # Mirror deletions: assets/ is a copy of Resources/ (+ lua/ under assets/lua). Files removed or
    # renamed in the source must disappear here too, otherwise LoadLayer still finds them by name
    # (it probes {Hero}_2..N.plist / {Hero}_Skill2.plist) and loads outdated sheets into the APK.
    removed_files = 0
    for dst_path in ASSETS_DIR.rglob("*"):
        if not dst_path.is_file():
            continue
        rel = dst_path.relative_to(ASSETS_DIR)
        if rel.parts and rel.parts[0] == "lua":
            src_path = LUA_DIR / Path(*rel.parts[1:])
        else:
            src_path = RESOURCES_DIR / rel
        if not src_path.exists():
            dst_path.unlink()
            removed_files += 1
    for d in sorted((p for p in ASSETS_DIR.rglob("*") if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
        if not any(d.iterdir()):
            d.rmdir()

    print(f"[NARSEN] Sync complete: {copied_files} files updated ({total_bytes / (1024*1024):.2f} MB), "
          f"{removed_files} stale files removed.")
    return 0


def load_plist_frames(plist_path: Path) -> dict:
    """Load frames dictionary from a cocos2d plist."""
    if not plist_path.exists():
        return {}
    try:
        import io
        content = plist_path.read_bytes()
        if b"<?xml" not in content[:60]:
            content = b'<?xml version="1.0" encoding="UTF-8"?>\n<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n' + content
        data = plistlib.load(io.BytesIO(content))
        return data.get("frames", {})
    except Exception as e:
        print(f"[NARSEN_ERR] Failed reading plist {plist_path}: {e}")
        return {}


def parse_rect(s: str):
    """Parse Cocos2d rect format: {{x,y},{w,h}}."""
    try:
        clean = s.replace("{", "").replace("}", "")
        parts = [float(p.strip()) for p in clean.split(",") if p.strip()]
        if len(parts) == 4:
            return parts[0], parts[1], parts[2], parts[3]
    except Exception:
        pass
    return 0, 0, 0, 0


def parse_size(s: str):
    """Parse Cocos2d size format: {w,h}."""
    try:
        clean = s.replace("{", "").replace("}", "")
        parts = [float(p.strip()) for p in clean.split(",") if p.strip()]
        if len(parts) == 2:
            return parts[0], parts[1]
    except Exception:
        pass
    return 0, 0


# Atlases LoadLayer keeps resident together with a character: base <-> transform forms.
# Mirrors LoadLayer::perloadCharIMG()/toggleCharSheets() so shared frames (a form borrowing
# its base's frames, e.g. RockLee.xml -> Lee_*, Minato -> MinatoHokage_*) are not reported as missing.
HERO_ATLAS_DEPS = {
    # base -> forms preloaded alongside it
    "Jiraiya": ["SageJiraiya", "JiraiyaSage"],
    "Lee": ["RockLee"],
    "Naruto": ["SageNaruto", "NarutoSage", "RikudoNaruto", "NarutoRikudo"],
    "Pain": ["AnimalPath", "AsuraPath", "NarakaPath", "Nagato"],
    "Sasuke": ["ImmortalSasuke", "SasukeImmortal", "SasukeRinnegan"],
    "Minato": ["MinatoHokage", "MinatoEdoKcm"],
    "MinatoHokage": ["Minato", "MinatoEdoKcm"],
    "Hashirama": ["SageHashirama"],
    "Tobi": ["ObitoUnmask"],
    "MadaraUchiha": ["MadaraSixPaths"],
    # form -> base it is loaded together with
    "RockLee": ["Lee"],
    "SageJiraiya": ["Jiraiya"],
    "JiraiyaSage": ["Jiraiya"],
    "SageNaruto": ["Naruto"],
    "NarutoSage": ["Naruto"],
    "RikudoNaruto": ["Naruto"],
    "NarutoRikudo": ["Naruto"],
    "ImmortalSasuke": ["Sasuke"],
    "SasukeImmortal": ["Sasuke"],
    "SasukeRinnegan": ["Sasuke"],
    "SageHashirama": ["Hashirama"],
    "ObitoUnmask": ["Tobi"],
    "MadaraSixPaths": ["MadaraUchiha"],
    "Nagato": ["Pain"],
    "MinatoEdoKcm": ["Minato", "MinatoHokage"],
}

BUFF_EFFECT_FRAMES = {
    "hBuff": ("hBuff_Effect_", 3),
    "sBuff": ("sBuff_Effect_", 10),
    "hsBuff": ("hsBuff_Effect_", 12),
    "tBuff": ("tBuff_Effect_", 12),
    "dcBuff": ("dcBuff_Effect_", 10),
    "jdBuff": ("jdBuff_Effect_", 8),
    "bmBuff": ("bmBuff_Effect_", 8),
}

_GLOBAL_FRAME_INDEX = None


def global_frame_index(ninja_dir: Path) -> dict:
    """Frame name -> count across every ninja plist, for diagnosing cross-atlas references."""
    global _GLOBAL_FRAME_INDEX
    if _GLOBAL_FRAME_INDEX is not None:
        return _GLOBAL_FRAME_INDEX
    idx = {}
    for pl in ninja_dir.glob("*/*.plist"):
        if ".backup." in pl.name:
            continue
        for name in load_plist_frames(pl):
            idx[name] = idx.get(name, 0) + 1
    _GLOBAL_FRAME_INDEX = idx
    return idx


def cmd_check(args) -> int:
    """Validate character XML syntax, sprite sheet frames, and texture bounds."""
    target_hero = getattr(args, "hero", None)
    if target_hero == "--all":
        target_hero = None
    ninja_dir = RESOURCES_DIR / "Unit" / "Ninja"
    if not ninja_dir.exists():
        print(f"[NARSEN_ERR] Directory not found: {ninja_dir}")
        return 1

    hero_dirs = [d for d in ninja_dir.iterdir() if d.is_dir()]
    if target_hero:
        hero_dirs = [d for d in hero_dirs if d.name.lower() == target_hero.lower()]
        if not hero_dirs:
            print(f"[NARSEN_ERR] Hero '{target_hero}' not found in {ninja_dir}")
            return 1

    total_heroes = len(hero_dirs)
    errors_count = 0
    warnings_count = 0

    print(f"[NARSEN] Checking asset integrity for {total_heroes} hero(es)...")

    for hdir in sorted(hero_dirs, key=lambda p: p.name):
        hname = hdir.name
        xml_path = hdir / f"{hname}.xml"
        if not xml_path.exists():
            continue

        # 1. Parse XML
        try:
            tree = ET.parse(xml_path)
            root = tree.getroot()
        except ET.ParseError as pe:
            print(f"[NARSEN_ERR] [{hname}] XML syntax error in {xml_path.name} (line {pe.position[0]}): {pe}")
            errors_count += 1
            continue

        # 2. Collect referenced frames and sounds
        referenced_frames = []
        referenced_sounds = []
        required_buff_frames = []
        for action in root.findall("action"):
            attack_type = action.findtext("data/p[@type='attackType']", default="").strip()
            buff_effect = BUFF_EFFECT_FRAMES.get(attack_type)
            if buff_effect and action.find(".//e[@type='setBuff']") is not None:
                prefix, frame_count = buff_effect
                required_buff_frames.extend(f"{prefix}{index:02d}" for index in range(1, frame_count + 1))
            for frame_tag in action.findall("frame"):
                for f in frame_tag.findall("f"):
                    if f.text:
                        referenced_frames.append(f.text.strip())
                for s in frame_tag.findall("setSound"):
                    if s.text:
                        referenced_sounds.append(s.text.strip())

        # 3. Load plists for this hero plus the atlases of characters LoadLayer keeps
        #    resident with it (so shared transform-form frames are not flagged as missing).
        available_frames = {}
        plist_files = [p for p in hdir.glob("*.plist") if ".backup." not in p.name]
        for pl in plist_files:
            available_frames.update(load_plist_frames(pl))
        for dep in HERO_ATLAS_DEPS.get(hname, ()):
            dep_dir = ninja_dir / dep
            if not dep_dir.is_dir():
                continue
            for pl in dep_dir.glob("*.plist"):
                if ".backup." not in pl.name:
                    available_frames.update(load_plist_frames(pl))

        # 4. Verify frame existence
        missing_frames = []
        for rf in referenced_frames:
            rf_clean = rf
            if rf_clean not in available_frames:
                if not rf_clean.endswith(".png") and (rf_clean + ".png") in available_frames:
                    continue
                elif rf_clean.endswith(".png") and rf_clean[:-4] in available_frames:
                    continue
                missing_frames.append(rf_clean)

        if missing_frames:
            index = global_frame_index(ninja_dir)
            shared = [rf for rf in sorted(set(missing_frames)) if rf in index]
            truly_missing = [rf for rf in sorted(set(missing_frames)) if rf not in index]
            if truly_missing:
                print(f"[NARSEN_ERR] [{hname}] Missing {len(truly_missing)} frame(s) in plist: {truly_missing[:5]}{'...' if len(truly_missing) > 5 else ''}")
                errors_count += len(truly_missing)
            if shared:
                print(f"[NARSEN_WARN] [{hname}] {len(shared)} frame(s) provided by another character's atlas (verify load order): {shared[:5]}{'...' if len(shared) > 5 else ''}")
                warnings_count += len(shared)

        # Buff animations dereference every frame, so another hero's atlas cannot satisfy them.
        missing_buff_frames = sorted({
            frame for frame in required_buff_frames
            if frame not in available_frames and frame + ".png" not in available_frames
        })
        if missing_buff_frames:
            print(f"[NARSEN_ERR] [{hname}] Missing {len(missing_buff_frames)} buff-effect frame(s) in loaded atlases: {missing_buff_frames[:5]}{'...' if len(missing_buff_frames) > 5 else ''}")
            errors_count += len(missing_buff_frames)

        # 5. Check texture sheet dimensions (<= 2048x2048)
        for pl in plist_files:
            png_path = pl.with_suffix(".png")
            if png_path.exists():
                try:
                    from PIL import Image
                    with Image.open(png_path) as im:
                        w, h = im.size
                        if w > 2048 or h > 2048:
                            print(f"[NARSEN_ERR] [{hname}] Texture sheet exceeds 2048x2048: {png_path.name} is {w}x{h} (crashes mobile GPU)")
                            errors_count += 1
                except ImportError:
                    pass

        # 6. Verify sounds exist
        for s in referenced_sounds:
            audio_path = RESOURCES_DIR / s
            if not audio_path.exists():
                print(f"[NARSEN_WARN] [{hname}] Referenced sound not found: {s}")
                warnings_count += 1

        # 7. Check UI portraits against standard specifications (GEMINI.md & official v1.27_beta4)
        ui_specs = [
            ("avatar", RESOURCES_DIR / "UI" / f"{hname}_avatar.png", [(100, 88)]),
            ("CutIn", RESOURCES_DIR / "Ougis" / f"{hname}_CutIn.png", [(200, 200), (226, 236)]),
            ("Record full", RESOURCES_DIR / "Record" / f"{hname}_full.png", [(232, 205), (234, 229)]),
            ("select card", RESOURCES_DIR / "Select" / f"{hname}_select.png", [(35, 65)]),
            ("small icon", RESOURCES_DIR / "Result" / f"{hname}_small.png", [(32, 26)]),
            ("rp icon", RESOURCES_DIR / "Report" / f"{hname}_rp.png", [(34, 34)]),
        ]
        try:
            from PIL import Image
            for label, asset_path, valid_dims in ui_specs:
                if asset_path.exists():
                    with Image.open(asset_path) as im:
                        if im.size not in valid_dims:
                            dims_str = " or ".join(f"{d[0]}x{d[1]}" for d in valid_dims)
                            print(f"[NARSEN_ERR] [{hname}] {label} dimension mismatch: {asset_path.name} is {im.size[0]}x{im.size[1]}, expected {dims_str}")
                            errors_count += 1
            # Half portrait: Height standard ~180-260px, width dynamic (>=130px) to allow uncut arms/orbs
            half_path = RESOURCES_DIR / "Select" / f"{hname}_half.png"
            if half_path.exists():
                with Image.open(half_path) as im:
                    if im.size[1] < 180 or im.size[1] > 270 or im.size[0] < 120:
                        print(f"[NARSEN_ERR] [{hname}] half portrait dimension mismatch: {half_path.name} is {im.size[0]}x{im.size[1]}, expected height ~180-260 and width >= 120")
                        errors_count += 1
            font_path = RESOURCES_DIR / "Select" / f"{hname}_font.png"
            if font_path.exists():
                with Image.open(font_path) as im:
                    if im.size[1] not in (58, 63) or im.size[0] < 140:
                        print(f"[NARSEN_ERR] [{hname}] font label dimension mismatch: {font_path.name} is {im.size[0]}x{im.size[1]}, expected height=58 or 63 and width>=140")
                        errors_count += 1
        except ImportError:
            pass

    if errors_count == 0:
        print(f"[NARSEN] Integrity check passed with 0 errors ({warnings_count} warnings).")
        return 0
    else:
        print(f"[NARSEN] Integrity check finished: {errors_count} error(s), {warnings_count} warning(s).")
        return 1


def cmd_build(args) -> int:
    """Build Android APK (Debug or Release)."""
    # Always sync assets first
    cmd_sync(args)

    build_type = "Release" if getattr(args, "release", False) else "Debug"
    task_name = f"assemble{build_type}"

    print(f"[NARSEN] Starting {task_name}...")
    env = os.environ.copy()
    default_jdk = "/opt/homebrew/Cellar/openjdk@11/11.0.33.1/libexec/openjdk.jdk/Contents/Home"
    if "JAVA_HOME" not in env and os.path.exists(default_jdk):
        env["JAVA_HOME"] = default_jdk

    cmd = ["./gradlew", task_name]
    proc = subprocess.run(cmd, cwd=STUDIO_DIR, env=env)
    if proc.returncode != 0:
        print(f"[NARSEN_ERR] Gradle {task_name} failed with exit code {proc.returncode}")
        return proc.returncode

    out_folder = APK_DIR / build_type.lower()
    apk_files = list(out_folder.glob("*.apk")) if out_folder.exists() else []
    if apk_files:
        apk = apk_files[0]
        size_mb = apk.stat().st_size / (1024 * 1024)
        print(f"[NARSEN] Build successful: {apk.name} ({size_mb:.2f} MB)")
        print(f"[NARSEN] Path: {apk}")
    return 0


def cmd_install(args) -> int:
    """Install the built APK via adb."""
    build_type = "release" if getattr(args, "release", False) else "debug"
    out_folder = APK_DIR / build_type
    apk_files = list(out_folder.glob("*.apk")) if out_folder.exists() else []
    if not apk_files:
        print(f"[NARSEN_ERR] No APK found in {out_folder}. Run build first.")
        return 1

    apk = apk_files[0]
    print(f"[NARSEN] Installing {apk.name} via adb...")
    proc = subprocess.run(["adb", "install", "-r", str(apk)])
    return proc.returncode


def cmd_test(args) -> int:
    """Launch the game and monitor logcat for errors."""
    pkg = "com.blacksoul.narutosenki"
    activity = f"{pkg}/.NarutoSenki"

    print(f"[NARSEN] Launching {activity}...")
    subprocess.run(["adb", "shell", "am", "force-stop", pkg])
    subprocess.run(["adb", "shell", "am", "start", "-n", activity])

    print("[NARSEN] Monitoring logcat (Ctrl+C to stop)...")
    log_cmd = ["adb", "logcat", "-v", "time", "-s", "cocos2d-x:V", "NARSEN_ERR:E", "NARSEN_WARN:W"]
    try:
        subprocess.run(log_cmd)
    except KeyboardInterrupt:
        print("\n[NARSEN] Logcat stopped.")
    return 0


def cmd_clean(args) -> int:
    """Clean temporary and build files."""
    print("[NARSEN] Cleaning build artifacts and .DS_Store files...")
    for ds in WORKSPACE_ROOT.rglob(".DS_Store"):
        ds.unlink(missing_ok=True)
    subprocess.run(["./gradlew", "clean"], cwd=STUDIO_DIR)
    print("[NARSEN] Clean completed.")
    return 0


def cmd_pack_sprites(args) -> int:
    """Shard or repack an oversized sprite sheet to <= 2048x2048 sheets."""
    try:
        from PIL import Image
    except ImportError:
        print("[NARSEN_ERR] Pillow (PIL) is required for pack-sprites. Please install Pillow.")
        return 1

    plist_path = Path(args.plist).resolve()
    if not plist_path.exists():
        print(f"[NARSEN_ERR] Plist file not found: {plist_path}")
        return 1

    png_path = plist_path.with_suffix(".png")
    if not png_path.exists():
        print(f"[NARSEN_ERR] Image file not found: {png_path}")
        return 1

    max_dim = getattr(args, "max_dim", 2048)
    pad = 2

    print(f"[NARSEN] Analyzing sprite sheet {png_path.name}...")
    with Image.open(png_path) as orig_img:
        orig_w, orig_h = orig_img.size
        print(f"[NARSEN] Original image dimensions: {orig_w}x{orig_h}")
        if orig_w <= max_dim and orig_h <= max_dim and not getattr(args, "force", False):
            print(f"[NARSEN] Sheet is already within {max_dim}x{max_dim}. No sharding needed.")
            return 0

        with open(plist_path, "rb") as f:
            plist_data = plistlib.load(f)

        frames = plist_data.get("frames", {})
        if not frames:
            print("[NARSEN_ERR] No frames found in plist.")
            return 1

        cropped_frames = []
        for fname, fdata in frames.items():
            fstr = fdata.get("frame") or fdata.get("textureRect") or ""
            clean = fstr.replace("{", "").replace("}", "")
            parts = [int(float(p.strip())) for p in clean.split(",") if p.strip()]
            if len(parts) != 4:
                continue
            fx, fy, fw, fh = parts
            is_rotated = bool(fdata.get("rotated") or fdata.get("textureRotated"))
            if is_rotated:
                # In TexturePacker format 2/3, rotated sprites occupy (fh, fw) on the sheet rotated 90 deg CW
                cropped = orig_img.crop((fx, fy, fx + fh, fy + fw)).rotate(90, expand=True)
            else:
                cropped = orig_img.crop((fx, fy, fx + fw, fy + fh))
            cropped_frames.append((fname, fw, fh, fdata, cropped))

        # Sort by height descending for shelf packing
        cropped_frames.sort(key=lambda x: x[2], reverse=True)

        bins = []
        cur_bin = []
        cur_x = pad
        cur_y = pad
        row_h = 0

        for fname, fw, fh, fdata, cimg in cropped_frames:
            if cur_x + fw + pad > max_dim:
                cur_x = pad
                cur_y += row_h + pad
                row_h = 0
            if cur_y + fh + pad > max_dim:
                bins.append(cur_bin)
                cur_bin = []
                cur_x = pad
                cur_y = pad
                row_h = 0
            cur_bin.append((fname, cur_x, cur_y, fw, fh, fdata, cimg))
            cur_x += fw + pad
            row_h = max(row_h, fh)

        if cur_bin:
            bins.append(cur_bin)

        print(f"[NARSEN] Splitting into {len(bins)} sheet(s) of max {max_dim}x{max_dim}...")

        backup_png = png_path.with_name(png_path.stem + ".backup.png")
        backup_plist = plist_path.with_name(plist_path.stem + ".backup.plist")
        if not backup_png.exists():
            shutil.copy2(png_path, backup_png)
        if not backup_plist.exists():
            shutil.copy2(plist_path, backup_plist)

        stem = plist_path.stem
        parent_dir = plist_path.parent

        for idx, bin_frames in enumerate(bins):
            suffix = "" if idx == 0 else f"_{idx + 1}"
            out_png = parent_dir / f"{stem}{suffix}.png"
            out_plist = parent_dir / f"{stem}{suffix}.plist"

            # Trim the sheet to the area actually used by this bin (a full max_dim x max_dim canvas
            # costs 16 MB of VRAM per shard on device even when mostly empty).
            sheet_w = min(max_dim, max(px + fw for _, px, _, fw, _, _, _ in bin_frames) + pad)
            sheet_h = min(max_dim, max(py + fh for _, _, py, _, fh, _, _ in bin_frames) + pad)
            sheet_img = Image.new("RGBA", (sheet_w, sheet_h), (0, 0, 0, 0))
            out_frames = {}

            for fname, px, py, fw, fh, fdata, cimg in bin_frames:
                sheet_img.paste(cimg, (px, py))
                new_data = dict(fdata)
                if "textureRect" in new_data:
                    new_data["textureRect"] = f"{{{{{px},{py}}},{{{fw},{fh}}}}}"
                    new_data["textureRotated"] = False
                else:
                    new_data["frame"] = f"{{{{{px},{py}}},{{{fw},{fh}}}}}"
                    new_data["rotated"] = False
                out_frames[fname] = new_data

            sheet_img.save(out_png, "PNG")

            out_plist_data = {
                "frames": out_frames,
                "metadata": {
                    "format": plist_data.get("metadata", {}).get("format", 2),
                    "realTextureFileName": out_png.name,
                    "size": f"{{{sheet_w},{sheet_h}}}",
                    "textureFileName": out_png.name,
                },
            }
            with open(out_plist, "wb") as f:
                plistlib.dump(out_plist_data, f)

            print(f"[NARSEN] Wrote sheet {out_png.name} with {len(out_frames)} frames.")

    print("[NARSEN] Sharding completed successfully.")
    return 0


def cmd_extract_sprites(args) -> int:
    """Extract and slice sprites from an APK or .plist file."""
    extractor_script = Path(__file__).resolve().parent / "extract_sprites.py"
    if not extractor_script.is_file():
        print(f"[NARSEN_ERR] Script extract_sprites.py not found at {extractor_script}")
        return 1

    cmd = [sys.executable, str(extractor_script), args.input, "-o", args.output]
    if args.ninja:
        cmd.extend(["-n", args.ninja])

    res = subprocess.run(cmd)
    return res.returncode


def cmd_make_hero_ui(args) -> int:
    """Generate standardized Blacksoul hero UI assets from input artwork."""
    ui_script = Path(__file__).resolve().parent / "make_hero_ui.py"
    if not ui_script.is_file():
        print(f"[NARSEN_ERR] Script make_hero_ui.py not found at {ui_script}")
        return 1

    cmd = [sys.executable, str(ui_script), "--hero", args.hero, "--main", args.main, "--out", args.out]
    if args.cutin:
        cmd.extend(["--cutin", args.cutin])
    if args.record:
        cmd.extend(["--record", args.record])
    if args.headshot:
        cmd.extend(["--headshot", args.headshot])
    if args.skills:
        cmd.extend(["--skills", *args.skills])
    if args.face:
        cmd.extend(["--face", args.face])
    if args.no_font:
        cmd.append("--no-font")
    if args.preview:
        cmd.extend(["--preview", args.preview])

    res = subprocess.run(cmd)
    return res.returncode


def main():
    parser = argparse.ArgumentParser(prog="narsen", description="NARSEN Developer CLI")
    subparsers = parser.add_subparsers(dest="command", help="Command to run")

    # sync
    subparsers.add_parser("sync", help="Sync Resources and lua to Android assets")

    # check
    check_parser = subparsers.add_parser("check", help="Check character assets and XML integrity")
    check_parser.add_argument("hero", nargs="?", default=None, help="Hero name or omit for all")
    check_parser.add_argument("--all", action="store_true", help="Check all heroes")

    # build
    build_parser = subparsers.add_parser("build", help="Build Android APK")
    build_parser.add_argument("--release", action="store_true", help="Build release APK")
    build_parser.add_argument("--debug", action="store_true", help="Build debug APK (default)")

    # install
    install_parser = subparsers.add_parser("install", help="Install APK via adb")
    install_parser.add_argument("--release", action="store_true", help="Install release APK")
    install_parser.add_argument("--debug", action="store_true", help="Install debug APK (default)")

    # test
    test_parser = subparsers.add_parser("test", help="Launch game and monitor logs")
    test_parser.add_argument("hero", nargs="?", help="Hero name to test")

    # clean
    subparsers.add_parser("clean", help="Clean build outputs and temporary files")

    # pack-sprites
    pack_parser = subparsers.add_parser("pack-sprites", help="Shard or repack oversized sprite sheets")
    pack_parser.add_argument("plist", help="Path to .plist file")
    pack_parser.add_argument("--max-dim", type=int, default=2048, help="Maximum texture dimension (default 2048)")
    pack_parser.add_argument("--force", action="store_true", help="Force repacking even if within limits")

    # extract-sprites
    extract_parser = subparsers.add_parser("extract-sprites", help="Extract and slice sprites from APK or .plist")
    extract_parser.add_argument("input", help="Path to APK file, assets directory, or single .plist file")
    extract_parser.add_argument("-o", "--output", default="extracted_sprites", help="Output directory for sliced frames")
    extract_parser.add_argument("-n", "--ninja", default=None, help="Filter by character name (e.g. Obito, Guy)")

    # make-hero-ui
    ui_parser = subparsers.add_parser("make-hero-ui", help="Generate standardized hero UI PNGs and skill icons")
    ui_parser.add_argument("--hero", required=True, help="Exact character prefix (e.g. Onoki, Naruto)")
    ui_parser.add_argument("--main", required=True, help="Main portrait image path (PNG/JPG)")
    ui_parser.add_argument("--cutin", default=None, help="CutIn portrait path (optional)")
    ui_parser.add_argument("--record", default=None, help="Record pose path (optional)")
    ui_parser.add_argument("--headshot", default=None, help="Front-facing headshot for avatar/card (optional)")
    ui_parser.add_argument("--skills", nargs="+", default=[], help="1 skill strip or 5 individual icon paths")
    ui_parser.add_argument("--face", default=None, help="Optional face override x,y,w,h")
    ui_parser.add_argument(
        "--out",
        default=str(Path(__file__).resolve().parent.parent / "Resources"),
        help="Output Resources directory (default: repo Resources/)",
    )
    ui_parser.add_argument("--no-font", action="store_true", help="Skip generating Select/<Hero>_font.png")
    ui_parser.add_argument("--preview", default=None, help="Save visual inspection contact sheet PNG")

    args = parser.parse_args()
    if not args.command:
        parser.print_help()
        return 0

    commands = {
        "sync": cmd_sync,
        "check": cmd_check,
        "build": cmd_build,
        "install": cmd_install,
        "test": cmd_test,
        "clean": cmd_clean,
        "pack-sprites": cmd_pack_sprites,
        "extract-sprites": cmd_extract_sprites,
        "make-hero-ui": cmd_make_hero_ui,
    }

    cmd_fn = commands.get(args.command)
    if cmd_fn:
        return cmd_fn(args)
    else:
        parser.print_help()
        return 1


if __name__ == "__main__":
    sys.exit(main())
