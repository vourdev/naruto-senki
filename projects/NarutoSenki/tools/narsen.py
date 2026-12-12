#!/usr/bin/env python3
"""
NARSEN Developer CLI: Asset synchronization, integrity validation,
texture pack/shard tooling, and build automation for Naruto Senki.
"""

import sys
import os
import shutil
import hashlib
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
TOOLS_DIR = PROJECT_ROOT / "tools"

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
    # Every Resources PNG ships as <name>.pvr.ccz (PVR v3 RGBA8888, premultiplied; tools/pvr_ccz.py).
    # The engine maps "<name>.png" requests to it (CCFileUtils::fullPathForFilename), so sources,
    # plists, Lua and C++ keep using ".png". NARSEN_KEEP_PNG=1 ships plain PNGs instead.
    convert_png = os.environ.get("NARSEN_KEEP_PNG") != "1"
    pvr_jobs = []

    # Sync Resources
    for src_path in RESOURCES_DIR.rglob("*"):
        if src_path.is_file() and not should_ignore_file(src_path):
            rel = src_path.relative_to(RESOURCES_DIR)
            dst_path = ASSETS_DIR / rel
            dst_path.parent.mkdir(parents=True, exist_ok=True)
            if convert_png and src_path.suffix.lower() == ".png":
                pvr_path = dst_path.with_name(dst_path.name[:-4] + ".pvr.ccz")
                if dst_path.exists():
                    dst_path.unlink()
                if not pvr_path.exists() or src_path.stat().st_mtime > pvr_path.stat().st_mtime:
                    pvr_jobs.append((src_path, pvr_path))
                continue
            if not dst_path.exists() or src_path.stat().st_mtime > dst_path.stat().st_mtime:
                shutil.copy2(src_path, dst_path)
                copied_files += 1
                total_bytes += src_path.stat().st_size
    if pvr_jobs:
        import pvr_ccz
        print(f"[NARSEN] Converting {len(pvr_jobs)} PNG -> .pvr.ccz ...")
        failed = [(src, res) for src, res in pvr_ccz.convert_many(pvr_jobs) if isinstance(res, str)]
        for src, res in failed:
            print(f"[NARSEN_ERR] pvr.ccz conversion failed: {src}: {res}")
        if failed:
            return 1
        copied_files += len(pvr_jobs)
        total_bytes += sum(src.stat().st_size for src, _ in pvr_jobs)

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
            if not src_path.exists() and dst_path.name.endswith(".pvr.ccz"):
                png_src = src_path.with_name(src_path.name[:-len(".pvr.ccz")] + ".png")
                if png_src.exists() and convert_png:
                    src_path = png_src
            elif dst_path.suffix.lower() == ".png" and convert_png:
                src_path = Path("/nonexistent")  # PNG shipped as .pvr.ccz: drop stale plain copies
        if not src_path.exists():
            dst_path.unlink()
            removed_files += 1
    for d in sorted((p for p in ASSETS_DIR.rglob("*") if p.is_dir()), key=lambda p: len(p.parts), reverse=True):
        if not any(d.iterdir()):
            d.rmdir()

    print(f"[NARSEN] Sync complete: {copied_files} files updated ({total_bytes / (1024*1024):.2f} MB), "
          f"{removed_files} stale files removed.")
    return 0


def cmd_check(args) -> int:
    """Strict character integrity check (see narsen_lint.py)."""
    import narsen_lint
    hero = getattr(args, "hero", None)
    heroes = None if (getattr(args, "all", False) or hero in (None, "--all")) else [hero]
    if heroes:
        match = []
        for sub in ("Ninja", "Guardian", "Kuchiyose", "Kugutsu"):
            dsub = RESOURCES_DIR / "Unit" / sub
            if dsub.is_dir():
                match = [d.name for d in dsub.iterdir() if d.is_dir() and d.name.lower() == hero.lower()]
                if match:
                    break
        if not match:
            print(f"[NARSEN_ERR] Unit '{hero}' not found under {RESOURCES_DIR / 'Unit'}")
            return 1
        heroes = match
    # AiProfiles.h is generated from the unit XML: a kit change must never pass a check stale.
    if not getattr(args, "json", False):
        import ai_profile
        fresh = ai_profile.OUT.exists() and ai_profile.OUT.read_text(encoding="utf-8") == ai_profile.render()
        if not fresh:
            print("[NARSEN_ERR] Classes/Data/AiProfiles.h is stale; run python3 tools/ai_profile.py")
            return 1
    return narsen_lint.run(heroes, strict=getattr(args, "strict", False), as_json=getattr(args, "json", False),
                           use_allowlist=not getattr(args, "no_allowlist", False),
                           quiet_warnings=getattr(args, "errors_only", False))


def cmd_build(args) -> int:
    """Build Android APK (Debug or Release)."""
    # Integrity gate: never ship data the engine will crash or blink on.
    if not getattr(args, "skip_check", False):
        import narsen_lint
        print("[NARSEN] Running integrity check (errors only)...")
        if narsen_lint.run(None, quiet_warnings=True) != 0:
            print("[NARSEN_ERR] Integrity check failed; fix errors or pass --skip-check deliberately.")
            return 1
    # Always sync assets first
    rc = cmd_sync(args)
    if rc:
        return rc

    build_type = "Release" if getattr(args, "release", False) else "Debug"
    task_name = f"assemble{build_type}"

    print(f"[NARSEN] Starting {task_name}...")
    env = os.environ.copy()
    if "JAVA_HOME" not in env:
        jdks = sorted(Path("/opt/homebrew/Cellar/openjdk@11").glob("*/libexec/openjdk.jdk/Contents/Home"))
        if jdks:
            env["JAVA_HOME"] = str(jdks[-1])

    cmd = ["./gradlew", task_name]
    proc = subprocess.run(cmd, cwd=STUDIO_DIR, env=env)
    if proc.returncode != 0:
        print(f"[NARSEN_ERR] Gradle {task_name} failed with exit code {proc.returncode}")
        return proc.returncode

    out_folder = APK_DIR / build_type.lower()
    apk_files = list(out_folder.glob("*.apk")) if out_folder.exists() else []
    if not apk_files:
        print(f"[NARSEN_ERR] Gradle finished but no APK found in {out_folder}")
        return 1
    apk = max(apk_files, key=lambda p: p.stat().st_mtime)
    size_mb = apk.stat().st_size / (1024 * 1024)
    digest = hashlib.sha256()
    with apk.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1024 * 1024), b""):
            digest.update(chunk)
    print(f"[NARSEN] Build successful: {apk.name} ({size_mb:.2f} MB)")
    print(f"[NARSEN] Path: {apk}")
    print(f"[NARSEN] SHA-256: {digest.hexdigest()}")
    return 0


def _adb(args) -> list[str]:
    serial = getattr(args, "serial", None)
    return ["adb", "-s", serial] if serial else ["adb"]


def cmd_install(args) -> int:
    """Install the built APK via adb."""
    build_type = "release" if getattr(args, "release", False) else "debug"
    out_folder = APK_DIR / build_type
    apk_files = list(out_folder.glob("*.apk")) if out_folder.exists() else []
    if not apk_files:
        print(f"[NARSEN_ERR] No APK found in {out_folder}. Run build first.")
        return 1

    apk = max(apk_files, key=lambda p: p.stat().st_mtime)
    print(f"[NARSEN] Installing {apk.name} via adb...")
    proc = subprocess.run(_adb(args) + ["install", "-r", str(apk)])
    return proc.returncode


def cmd_test(args) -> int:
    """Launch the game and monitor logcat for errors."""
    pkg = "com.kenshin.narutosenki"
    activity = f"{pkg}/.NarutoSenki"

    if shutil.which("adb") is None:
        print("[NARSEN_ERR] adb not found in PATH")
        return 1
    adb = _adb(args)
    print(f"[NARSEN] Launching {activity}...")
    subprocess.run(adb + ["shell", "am", "force-stop", pkg])
    subprocess.run(adb + ["logcat", "-c"])
    subprocess.run(adb + ["shell", "am", "start", "-n", activity])

    # Diagnostics go through CCLog ("cocos2d-x debug info" tag) so they survive release builds.
    print("[NARSEN] Monitoring logcat for NARSEN_ERR/NARSEN_WARN/crashes (Ctrl+C to stop)...")
    log_cmd = adb + ["logcat", "-v", "time"]
    try:
        with subprocess.Popen(log_cmd, stdout=subprocess.PIPE, text=True, errors="replace") as proc:
            for line in proc.stdout:
                if any(k in line for k in ("NARSEN_", "FATAL", "SIGSEGV", "AndroidRuntime", "libc    :")):
                    print(line, end="")
    except KeyboardInterrupt:
        print("\n[NARSEN] Logcat stopped.")
    return 0


def cmd_clean(args) -> int:
    """Clean temporary and build files."""
    print("[NARSEN] Cleaning build artifacts and .DS_Store files...")
    for ds in WORKSPACE_ROOT.rglob(".DS_Store"):
        if ".git" not in ds.parts:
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

        # Never clobber sheets that already exist with the shard names we are about to write
        # (e.g. packing Hero.plist must not overwrite a real Hero_2.plist from another pass).
        clobber = [parent_dir / f"{stem}_{i + 1}.plist" for i in range(1, len(bins))
                   if (parent_dir / f"{stem}_{i + 1}.plist").exists()]
        if clobber:
            print(f"[NARSEN_ERR] Refusing to overwrite existing shard(s): {[c.name for c in clobber]}")
            return 1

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
    """Generate standardized Kenshin hero UI assets from input artwork."""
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


def cmd_optimize_assets(args) -> int:
    """Run the PNG/OGG/WAV resource optimizer with its quality guards."""
    script = TOOLS_DIR / "optimize_assets.py"
    if not script.exists():
        print(f"[NARSEN_ERR] Optimizer not found: {script}")
        return 1
    cmd = [sys.executable, str(script)]
    if getattr(args, "dry_run", False):
        cmd.append("--dry-run")
    if getattr(args, "only", None):
        cmd += ["--only", args.only]
    if getattr(args, "jobs", 0):
        cmd += ["--jobs", str(args.jobs)]
    print("[NARSEN] Optimizing resources...")
    return subprocess.call(cmd)


def cmd_import(args) -> int:
    """Transactional character import (see import_lib.py / AGENTS.md §9)."""
    import import_lib
    rc = import_lib.main(args)
    if rc == 0 and not getattr(args, "dry_run", False):
        # Classes/Data/AiProfiles.h is generated from the unit XML; a newly imported kit must be
        # visible to the COM AI without a separate manual step.
        try:
            import ai_profile
            ai_profile.main([])
        except Exception as exc:  # noqa: BLE001 - never fail a successful import on this
            print(f"[NARSEN_WARN] ai_profile regeneration failed: {exc}")
    return rc


def main():
    parser = argparse.ArgumentParser(prog="narsen", description="NARSEN Developer CLI")
    subparsers = parser.add_subparsers(dest="command", help="Command to run")

    # sync
    subparsers.add_parser("sync", help="Sync Resources and lua to Android assets")

    # check
    check_parser = subparsers.add_parser("check", help="Check character assets and XML integrity")
    check_parser.add_argument("hero", nargs="?", default=None, help="Hero name or omit for all")
    check_parser.add_argument("--all", action="store_true", help="Check all heroes")
    check_parser.add_argument("--strict", action="store_true", help="Treat warnings as errors (required for new heroes)")
    check_parser.add_argument("--json", action="store_true", help="Machine-readable output")
    check_parser.add_argument("--errors-only", action="store_true", help="Hide warnings")
    check_parser.add_argument("--no-allowlist", action="store_true", help="Ignore tools/lint_allowlist.toml")

    # build
    build_parser = subparsers.add_parser("build", help="Build Android APK")
    build_parser.add_argument("--release", action="store_true", help="Build release APK")
    build_parser.add_argument("--debug", action="store_true", help="Build debug APK (default)")
    build_parser.add_argument("--skip-check", action="store_true", help="Skip the integrity gate (not recommended)")

    # install
    install_parser = subparsers.add_parser("install", help="Install APK via adb")
    install_parser.add_argument("--release", action="store_true", help="Install release APK")
    install_parser.add_argument("--debug", action="store_true", help="Install debug APK (default)")
    install_parser.add_argument("-s", "--serial", default=None, help="adb device serial")

    # test
    test_parser = subparsers.add_parser("test", help="Launch game and monitor logs")
    test_parser.add_argument("-s", "--serial", default=None, help="adb device serial")

    # clean
    subparsers.add_parser("clean", help="Clean build outputs and temporary files")

    # optimize-assets
    optimize_parser = subparsers.add_parser(
        "optimize-assets",
        help="Optimize PNG/OGG/WAV resources with quality guards",
    )
    optimize_parser.add_argument("--dry-run", action="store_true", help="Report savings without writing files")
    optimize_parser.add_argument("--only", choices=["png", "ogg", "wav"], default=None, help="Limit to one asset type")
    optimize_parser.add_argument("--jobs", type=int, default=0, help="Parallel workers (default: CPU count)")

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

    # import
    imp = subparsers.add_parser("import", help="Import a character package from another project (AGENTS.md §9)")
    imp.add_argument("src", help="Package folder")
    imp.add_argument("--unit", action="append", required=True,
                     help="<xml path inside package>=<NewName>; repeat for transform forms (first = base)")
    imp.add_argument("--slot-map", action="append",
                     help="<NewName>:skill01=@ExistingHero:skill01,skill02=skill01  (graft / move actions)")
    imp.add_argument("--max-actions", action="append", help="<NewName>:13  keep only the first N actions")
    imp.add_argument("--prefer-sheet", action="append",
                     help="<NewName>=<path part>  same-named frames inside the unit come from matching sheets first")
    imp.add_argument("--stats-from", action="append", help="<NewName>:<ExistingHero>  replace cheat stats by slot")
    imp.add_argument("--graft-from", action="append",
                     help="<Hero>=<dir>: read @Hero grafts from a clean unit folder instead of Resources")
    imp.add_argument("--append-event", action="append",
                     help="<Hero>:<action>:<type>=<value>, e.g. SasukeRinnegan:skill05:setTransform=40")
    imp.add_argument("--unit-folder", action="append",
                     help="<NewName>=Kuchiyose  write the unit under Unit/<folder>/ (summons) instead of Ninja")
    imp.add_argument("--base", default=None, help="Audio folder owner (default: first unit)")
    imp.add_argument("--replace", action="store_true", help="Allow replacing an existing unit folder")
    imp.add_argument("--dry-run", action="store_true", help="Import, lint, then roll everything back")
    imp.add_argument("--scratch", default=None, help="Folder for rollback backups")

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
        "optimize-assets": cmd_optimize_assets,
        "pack-sprites": cmd_pack_sprites,
        "extract-sprites": cmd_extract_sprites,
        "make-hero-ui": cmd_make_hero_ui,
        "import": cmd_import,
    }

    cmd_fn = commands.get(args.command)
    if cmd_fn:
        return cmd_fn(args)
    else:
        parser.print_help()
        return 1


if __name__ == "__main__":
    sys.exit(main())
