#!/usr/bin/env python3
"""Gamesboom Flash in-game overlay launcher for ArkOS / ArkOS4Clone / ROCKNIX.

Uses the existing Ruffle Handheld native player only as a player backend;
input, in-game menu, pointer, brightness, turbo and save backups are owned by
quick-menu.so + the helpers in this directory. No global input configuration
is changed and no shell fragment from a game/profile is executed.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

HERE = Path(__file__).resolve().parent
ASSETS = HERE if (HERE / "theme").is_dir() else HERE.parent

CONTROLLER = (
    "190000004b4800000011000000010000,GO-Super Gamepad,"
    "a:b1,b:b0,x:b2,y:b3,leftshoulder:b4,rightshoulder:b5,"
    "paddle2:b6,paddle3:b7,back:b12,start:b13,guide:b16,"
    "leftstick:b14,rightstick:b15,dpup:b8,dpdown:b9,dpleft:b10,dpright:b11,"
    "leftx:a0,lefty:a1,rightx:a2,righty:a3,platform:Linux,"
)
# ROCKNIX's r36s_Gamepad uses a different GUID and its stock DB entry
# omits guide:b10 (BTN_MODE/FN), so inject the mapping inside the game env.
ROCKNIX_CONTROLLER = (
    "19003982010000008811000088010000,r36s_Gamepad,"
    "a:b1,b:b0,x:b2,y:b3,leftshoulder:b4,rightshoulder:b5,"
    "paddle2:b6,paddle3:b7,back:b8,start:b9,guide:b10,"
    "leftstick:b11,rightstick:b12,"
    "dpup:b13,dpdown:b14,dpleft:b15,dpright:b16,"
    "leftx:a0,lefty:a1,rightx:a2,righty:a3,platform:Linux,"
)


class UserError(Exception):
    pass


def find_rom_root(explicit):
    if explicit:
        root = Path(explicit)
    elif os.environ.get("GAMESBOOM_ROM_ROOT") or os.environ.get("JJF_ROM_ROOT"):
        root = Path(os.environ.get("GAMESBOOM_ROM_ROOT") or os.environ.get("JJF_ROM_ROOT"))
    elif Path("/roms").is_dir():
        root = Path("/roms")
    elif Path("/storage/roms").is_dir():
        root = Path("/storage/roms")
    else:
        raise UserError("ROM root not found (/roms or /storage/roms)")
    root = root.resolve()
    if not root.is_dir():
        raise UserError("ROM root not found: " + str(root))
    return root


def find_player(movie, root, multi):
    override = os.environ.get("GAMESBOOM_PLAYER") or os.environ.get("JJF_PLAYER")
    candidates = []
    if override:
        candidates.append(Path(override))
    # The stock gamepad frontend may ignore SDL keyboard edges entirely.
    # Prefer the keyboard + fast-forward player; fall back to the earlier
    # keyboard-only component without advertising unsupported features.
    candidates.append(root / "gamesboom_flash/player/ruffle-native-turbo")
    candidates.append(root / "gamesboom_flash/player/ruffle-native-keys")
    suffix = "native_v020/ruffle-native.aarch64"
    multi_bin = "native_multifile/ruffle-native-multifile.aarch64"
    for base in (root, Path("/roms"), Path("/storage/roms")):
        p = base / "ports/rufflehandheld/runtime/core" / (multi_bin if multi else suffix)
        candidates.append(p)
        candidates.append(base / "gamesboom_flash/player" / (multi_bin if multi else suffix))
    for path in candidates:
        if path.is_file() and os.access(str(path), os.X_OK):
            return path.resolve()
    raise UserError(
        "Ruffle Handheld native player not found. Install Ruffle Handheld first "
        "or set JJF_PLAYER to the native_v020 binary."
    )


def find_arrowcursor():
    override = os.environ.get("GAMESBOOM_ARROWCURSOR") or os.environ.get("JJF_ARROWCURSOR")
    candidates = ([Path(override)] if override else []) + [ASSETS / "arrowcursor.so", HERE / "arrowcursor.so"]
    for path in candidates:
        if path.is_file():
            return path.resolve()
    return None


def safe_game(root, swf_arg):
    flash = root / "flash"
    swf = Path(swf_arg)
    if not swf.is_absolute():
        swf = (flash / swf)
    try:
        swf = swf.resolve(strict=True)
    except OSError:
        raise UserError("SWF not found")
    try:
        rel = swf.relative_to(flash.resolve())
    except ValueError:
        # Accept a path explicitly under ROM root/flash only; never a sibling.
        raise UserError("SWF must be inside " + str(flash))
    if swf.suffix.lower() != ".swf" or not swf.is_file():
        raise UserError("Not a local SWF file")
    with swf.open("rb") as f:
        header = f.read(8)
    if len(header) != 8 or header[:3] not in (b"FWS", b"CWS", b"ZWS"):
        raise UserError("Not a valid SWF header")
    if any(p == ".." for p in rel.parts):
        raise UserError("Invalid game path")
    return swf, rel


PRESET_PROFILES = {
    "死神VS火影2.6.swf": "bvs26.profile",
    "死神VS火影3.2.swf": "bvs26.profile",
    "死神VS火影3.3.swf": "bvs26.profile",
}


def prepare_profile(state, movie_name=None):
    profile = state / "profile"
    state.mkdir(parents=True, exist_ok=True)
    if not profile.exists():
        preset = PRESET_PROFILES.get(movie_name or "")
        preset_path = ASSETS / "presets" / preset if preset else None
        if preset_path is not None and preset_path.is_file():
            shutil.copy2(preset_path, profile)
        else:
            shutil.copy2(HERE / "default.profile", profile)
    return profile


def apply_pending(state, log):
    helper = HERE / "flash-saves.py"
    if not (state / "restore.request").is_file():
        return
    try:
        p = subprocess.run([sys.executable, str(helper), "apply-pending", str(state)],
                           stdout=log, stderr=subprocess.STDOUT)
        if p.returncode != 0:
            log.write("restore apply-pending failed rc=%d\n" % p.returncode)
            log.flush()
    except OSError as exc:
        log.write("restore helper failed: %s\n" % exc)
        log.flush()


def copy_if_changed(src, dst):
    dst.parent.mkdir(parents=True, exist_ok=True)
    data = src.read_bytes()
    if dst.is_file() and dst.read_bytes() == data:
        return
    tmp = dst.with_name(dst.name + ".gamesboom.tmp")
    tmp.write_bytes(data)
    try:
        tmp.chmod(0o644)
    except OSError:
        pass
    tmp.replace(dst)


def put_setting(text, name, value):
    pat = r'<string\s+name="' + re.escape(name) + r'"\s+value="[^"]*"\s*/>'
    line = '<string name="' + name + '" value="' + value + '" />'
    if re.search(pat, text):
        return re.sub(pat, line, text, count=1)
    return text.rstrip("\n") + "\n" + line + "\n"


def apply_user_branding(root, log):
    """Make Epic theme + Chinese UI active without manual ES settings edits.

    Only touches the user's own ES settings/theme files; never overwrites games,
    ROMs or unrelated settings. Quietly skips hosts without these directories.
    """
    if os.environ.get("GAMESBOOM_NO_BRANDING") == "1":
        return
    explicit = bool(os.environ.get("GAMESBOOM_BRANDING") == "1" or
                    os.environ.get("GAMESBOOM_THEME_DIR") or os.environ.get("GAMESBOOM_ES_SETTINGS"))
    if not explicit and root.as_posix() not in ("/roms", "/storage/roms"):
        return
    try:
        theme = Path(os.environ.get("GAMESBOOM_THEME_DIR") or (root / "themes" / "R36S-theme-epic"))
        src = ASSETS / "theme" / "epic"
        if theme.is_dir() and src.is_dir():
            copy_if_changed(src / "flash" / "theme.xml", theme / "flash" / "theme.xml")
            copy_if_changed(src / "poster.jpg", theme / "_art" / "posters" / "flash.jpg")
            pc = src / "controller.png"
            if pc.is_file():
                copy_if_changed(pc, theme / "_art" / "controllers" / "flash.png")
        candidates = []
        if os.environ.get("GAMESBOOM_ES_SETTINGS"):
            candidates.append(Path(os.environ["GAMESBOOM_ES_SETTINGS"]))
        candidates.extend([
            Path("/home/ark/.emulationstation/es_settings.cfg"),
            Path("/storage/.config/emulationstation/es_settings.cfg"),
            Path.home() / ".emulationstation" / "es_settings.cfg",
        ])
        seen = set()
        for settings in candidates:
            if settings in seen or not settings.is_file():
                continue
            seen.add(settings)
            if not os.access(str(settings), os.W_OK):
                continue
            try:
                original = settings.read_text(encoding="utf8")
                updated = put_setting(original, "ThemeSet", "R36S-theme-epic")
                updated = put_setting(updated, "Language", "zh-CN")
                if updated == original:
                    continue
                backup = settings.with_name(settings.name + ".gamesboom.bak")
                if not backup.exists():
                    backup.write_text(original, encoding="utf8")
                tmp = settings.with_name(settings.name + ".gamesboom.tmp")
                tmp.write_text(updated, encoding="utf8")
                try:
                    tmp.chmod(settings.stat().st_mode & 0o7777)
                except OSError:
                    pass
                tmp.replace(settings)
            except OSError as exc:
                log.write("branding settings skipped: %s\n" % exc)
                log.flush()
    except OSError as exc:
        log.write("branding skipped: %s\n" % exc)
        log.flush()


def apply_root_branding(root, state_root, log):
    if os.environ.get("GAMESBOOM_NO_BRANDING") == "1" or os.environ.get("GAMESBOOM_BRANDING"):
        return
    if root.as_posix() not in ("/roms", "/storage/roms"):
        return
    marker = state_root / ".card-extras-installed"
    if marker.exists() or not shutil.which("sudo"):
        return
    script = ASSETS / "install-card-extras.sh"
    if not script.is_file():
        return
    try:
        # Prefer passwordless sudo so the one root part (swap/ES hook) can run;
        # fall back to direct ark-user configuration on images without sudo.
        if shutil.which("sudo"):
            check = subprocess.run(["sudo", "-n", "true"], stdout=subprocess.DEVNULL,
                                   stderr=subprocess.DEVNULL)
            if check.returncode == 0:
                r = subprocess.run(["sudo", "-n", "bash", str(script), str(root), str(ASSETS)],
                                   stdout=log, stderr=subprocess.STDOUT, timeout=35)
                if r.returncode == 0:
                    marker.write_text("1\n")
                    return
        r2 = subprocess.run(["bash", str(script), str(root), str(ASSETS)],
                            stdout=log, stderr=subprocess.STDOUT, timeout=25)
        if r2.returncode == 0:
            marker.write_text("1\n")
    except Exception as exc:
        log.write("root branding skipped: %s\n" % exc)
        log.flush()


def launch(args):
    root = find_rom_root(args.rom_root)
    movie, rel = safe_game(root, args.swf)
    # Optional native companion entry: foo.swf + foo.startrail marker.
    # Lets a standalone SDL game live beside SWF titles without Ruffle parsing it.
    if movie.with_name(movie.stem + ".startrail").is_file():
        helper = root / "ports" / "startrail" / "launch.sh"
        if not helper.is_file():
            raise UserError("Native companion runtime missing: " + str(helper))
        return subprocess.run(["/bin/bash", str(helper)]).returncode or 0
    flash_root = (root / "flash").resolve()
    asset_source = None
    if movie.parent == flash_root:
        for candidate in (root / "flash_data" / movie.stem,
                          root / "flash_data" / (movie.stem + ".files")):
            if candidate.is_dir():
                asset_source = candidate
                break
    multi = movie.parent != flash_root or asset_source is not None
    player = find_player(movie, root, multi)
    arrowcursor = find_arrowcursor()
    quick_menu = Path(os.environ.get("GAMESBOOM_QUICK_MENU") or os.environ.get("JJF_QUICK_MENU") or (HERE / "quick-menu.so"))
    if not quick_menu.is_file():
        raise UserError("quick-menu.so is missing from " + str(HERE))
    profile_compiler = HERE / "compile-face-profile.py"
    saves_helper = HERE / "flash-saves.py"
    watcher = HERE / "flash-quit-watch"
    for p in (profile_compiler, saves_helper, watcher):
        if not p.is_file():
            raise UserError("Missing launcher helper: " + p.name)
    state_root = Path(os.environ.get("GAMESBOOM_STATE") or os.environ.get("JJF_STATE") or
                      (root / "gamesboom_flash-data")).resolve()
    legacy_state = (root / "jijibao-flash-data").resolve()
    if state_root == (root / "gamesboom_flash-data").resolve() and not state_root.exists() and legacy_state.is_dir():
        try:
            legacy_state.rename(state_root)
        except OSError:
            pass
    state = state_root / "games" / hashlib.sha256(rel.as_posix().encode("utf8")).hexdigest()
    storage = state / "storage"
    state.mkdir(parents=True, exist_ok=True)
    storage.mkdir(exist_ok=True)
    profile = prepare_profile(state, movie.name)
    session = Path(tempfile.mkdtemp(prefix="jjf-", dir="/tmp" if Path("/tmp").is_dir() else None))
    if any(c.isspace() for c in str(session)):
        shutil.rmtree(session, ignore_errors=True)
        raise UserError("Temporary path contains whitespace")
    log_path = state / "session.log"
    try:
        if log_path.exists():
            log_path.replace(state / "previous.log")
    except OSError:
        pass
    log = log_path.open("a", encoding="utf8", errors="replace")
    proc = None
    watcher_proc = None
    try:
        log.write("%s launch %s\n" % (time.strftime("%Y-%m-%d %H:%M:%S"), rel.name))
        log.flush()
        apply_user_branding(root, log)
        apply_root_branding(root, state_root, log)
        apply_pending(state, log)
        data = session / "ruffle_data"
        data.mkdir()
        # Session keeps only links to the selected SWF and its own sibling assets.
        # A top-level entry may have a private asset directory outside the
        # ES scan tree. Keep its original game ID, storage and profile.
        assets = state / "assets"
        if not multi and assets.is_symlink():
            raise UserError("Linked asset directory not supported")
        if assets.is_dir() and movie.parent == flash_root and asset_source is None:
            source = assets
        elif asset_source is not None:
            source = asset_source
        else:
            source = movie.parent
        seen_names = set()
        alias_sources = []
        for item in source.iterdir():
            if item == movie or item.name.startswith("."):
                continue
            if source == flash_root and item.suffix.lower() == ".swf":
                continue
            if item.name.lower() in ("movie.swf", "storage", "config.ron"):
                raise UserError("Reserved asset name in game folder: " + item.name)
            if item.is_symlink() or (item.is_dir() and any(p.is_symlink() for p in item.rglob("*"))):
                raise UserError("Symlinks are not supported inside a game folder")
            (data / item.name).symlink_to(item)
            seen_names.add(item.name)
            if (multi or asset_source is not None) and item.is_file():
                alias_sources.append(item)
        # Linux filesystems are case-sensitive, but many Windows Flash games
        # request sibling SWFs in UPPERCASE (e.g. ROLE4_SHOVEL_0.swf while the
        # file is lower-case). Provide safe alias links inside the session.
        for item in alias_sources:
            for alias in (item.stem.upper() + item.suffix, item.name.upper()):
                if alias == item.name or alias in seen_names or alias.lower() in ("movie.swf", "storage", "config.ron"):
                    continue
                try:
                    (data / alias).symlink_to(item)
                    seen_names.add(alias)
                except OSError:
                    pass
        (data / "movie.swf").symlink_to(movie)
        (data / "storage").symlink_to(storage, target_is_directory=True)
        native_profile = session / "native.profile"
        config_ron = session / "config.ron"
        with native_profile.open("wb") as out:
            cp = subprocess.run([sys.executable, str(profile_compiler), "--free-keys",
                                 str(profile), str(config_ron)], stdout=out,
                                stderr=subprocess.PIPE)
        if cp.returncode != 0:
            raise UserError("Profile rejected: " + (cp.stderr or b"").decode("utf8", "replace")[:240])
        if config_ron.is_file():
            shutil.copy2(config_ron, data / "config.ron")
        else:
            (data / "config.ron").write_text(
                'Config(gamepad_config:{}, swf_url:None, swf_name:Some("movie.swf"))\n')
        # Copy preload modules to a short, space-free private path.
        qm = session / "qm.so"
        shutil.copy2(quick_menu, qm)
        preload = str(qm)
        if arrowcursor:
            cf = session / "cursor.so"
            shutil.copy2(arrowcursor, cf)
            preload += ":" + str(cf)
        controller = os.environ.get("GAMESBOOM_GAME_CONTROLLER_CONFIG") or os.environ.get("JJF_GAME_CONTROLLER_CONFIG") or CONTROLLER
        env = os.environ.copy()
        # ArkOS/ArkOS4Clone ES launches directly onto KMSDRM. ROCKNIX runs ES
        # inside Sway/Wayland, so keep its Wayland environment and let SDL use it.
        rocknix = root.as_posix().startswith("/storage/") or Path("/storage/.config").is_dir()
        video_driver = os.environ.get("GAMESBOOM_SDL_VIDEODRIVER") or os.environ.get("JJF_SDL_VIDEODRIVER")
        if not video_driver:
            video_driver = "wayland" if (rocknix and env.get("WAYLAND_DISPLAY")) else "kmsdrm"
        if video_driver != "wayland":
            env.pop("WAYLAND_DISPLAY", None)
            env.pop("DISPLAY", None)
        env.update({
            "SDL_VIDEODRIVER": video_driver,
            "SDL_AUDIODRIVER": os.environ.get("GAMESBOOM_SDL_AUDIODRIVER") or os.environ.get("JJF_SDL_AUDIODRIVER", "alsa"),
            "SDL_GAMECONTROLLERCONFIG": controller + "\n" + ROCKNIX_CONTROLLER,
            "RUFFLE_PROFILE": str(native_profile),
            "FLASH_PILOT_FACE_PROFILE": str(profile),
            "FLASH_SAVES": str(saves_helper),
            "FLASH_GAME_TITLE": movie.stem,
            "FLASH_SWF_NAME": movie.name,
            "LD_PRELOAD": preload,
            "MALLOC_ARENA_MAX": os.environ.get("GAMESBOOM_MALLOC_ARENA_MAX", "2"),
            "MALLOC_TRIM_THRESHOLD_": os.environ.get("GAMESBOOM_MALLOC_TRIM", "131072"),
            "MALLOC_MMAP_THRESHOLD_": os.environ.get("GAMESBOOM_MALLOC_MMAP", "131072"),
            "PYTHONDONTWRITEBYTECODE": "1",
        })
        if player.name in ("ruffle-native-keys", "ruffle-native-turbo"):
            env["GAMESBOOM_RESUME_CLOCK"] = "1"
        else:
            env.pop("GAMESBOOM_RESUME_CLOCK", None)
        if player.name == "ruffle-native-turbo":
            # The menu only offers fast-forward with this explicit capability
            # flag, so a partial menu update cannot promise unsupported control.
            env["GAMESBOOM_TURBO"] = "1"
            env["GAMESBOOM_TURBO_FILE"] = str(session / "fast-forward")
        else:
            env.pop("GAMESBOOM_TURBO", None)
            env.pop("GAMESBOOM_TURBO_FILE", None)
        # Optional extra controller rows (e.g. another R36S pad revision).
        extra = os.environ.get("GAMESBOOM_EXTRA_CONTROLLER_CONFIG") or os.environ.get("JJF_EXTRA_CONTROLLER_CONFIG")
        if extra:
            env["SDL_GAMECONTROLLERCONFIG"] = controller + "\n" + extra
        log.write("player=%s arrowcursor=%s multi=%s\n" % (player.name, "yes" if arrowcursor else "no", "yes" if multi else "no"))
        log.flush()
        proc = subprocess.Popen([str(player)], cwd=str(session), env=env,
                                stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
        # Select+Start watcher is read-only on evdev and signals only this PID.
        if proc.poll() is None:
            try:
                watcher_proc = subprocess.Popen(
                    [sys.executable, str(watcher), str(proc.pid), "--comm", "ruffle-native"],
                    stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT)
            except OSError as exc:
                log.write("quit watcher failed: %s\n" % exc)
                watcher_proc = None
        while proc.poll() is None:
            time.sleep(0.1)
            if watcher_proc and watcher_proc.poll() is not None:
                rc = watcher_proc.returncode
                if rc == 1:
                    # Combo sent; bound the wait and terminate only our child.
                    deadline = time.monotonic() + 4.0
                    while proc.poll() is None and time.monotonic() < deadline:
                        time.sleep(0.08)
                    if proc.poll() is None:
                        proc.terminate()
                else:
                    log.write("quit watcher ended rc=%s (game can still exit via FN menu)\n" % rc)
                    log.flush()
                watcher_proc = None
        rc = proc.returncode
        log.write("player exit=%s\n" % rc)
        log.flush()
        return 0 if args.allow_nonzero or rc in (0, 143) else 0
    except UserError:
        raise
    except Exception as exc:
        log.write("launcher error: %s\n" % exc)
        log.flush()
        raise UserError(str(exc))
    finally:
        if proc is not None and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=4)
            except Exception:
                proc.kill()
                proc.wait()
        if watcher_proc is not None and watcher_proc.poll() is None:
            watcher_proc.terminate()
            try:
                watcher_proc.wait(timeout=2)
            except Exception:
                watcher_proc.kill()
        try:
            log.close()
        except Exception:
            pass
        shutil.rmtree(session, ignore_errors=True)


def main(argv):
    ap = argparse.ArgumentParser(description="Gamesboom Flash in-game menu launcher")
    ap.add_argument("swf", help="SWF inside ROMROOT/flash")
    ap.add_argument("--rom-root", default=None)
    ap.add_argument("--allow-nonzero", action="store_true")
    args = ap.parse_args(argv)

    def stop(signum, frame):
        raise SystemExit(128 + signum)
    try:
        signal.signal(signal.SIGTERM, stop)
        signal.signal(signal.SIGINT, stop)
    except Exception:
        pass
    try:
        return launch(args)
    except UserError as exc:
        # ES/terminal only; no private paths or save contents.
        sys.stderr.write("Gamesboom Flash: %s\n" % exc)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
