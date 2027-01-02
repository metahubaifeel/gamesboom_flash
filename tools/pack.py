"""Build release archives from an explicit manifest. Never zip the workspace."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import stat
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OVERLAY_TARGETS = {
    "arkos": "install-arkos.sh",
    "arkos4clone": "install-arkos.sh",
    "rocknix-r36s": "install-rocknix.sh",
}
DESKTOP_TARGETS = ("linux", "windows", "macos")
DOCS = (
    "README.md", "README.en.md", "AGENT.md", "LICENSE", "THIRD_PARTY.md", "VERSION",
    "VERSIONING.md", "CONTRIBUTING.md", "docs/acceptance.md", "docs/adapter.md", "docs/performance.md",
    "compat/results.json", "docs/ui.md", "docs/arkos4clone-player.md", "docs/rocknix-card.md", "docs/multi-swf.md",
)
OVERLAY = (
    "overlay/launch.py", "overlay/compile-face-profile.py", "overlay/flash-saves.py",
    "overlay/flash-quit-watch", "overlay/default.profile", "overlay/es-launch.sh",
    "overlay/build-quick-menu.sh", "overlay/install-arkos.sh", "overlay/install-rocknix.sh",
    "overlay/install-card-extras.sh", "overlay/rotate-boot-logo.sh",
    "overlay/sync_gamelist.py", "overlay/sync-gamelist.sh", "overlay/add_game.py",
    "prebuilt/quick-menu.so", "prebuilt/arrowcursor.so",
    "presets/bvs26.profile",
    "theme/epic/flash/theme.xml", "theme/epic/poster.jpg", "theme/epic/controller.png",
    "theme/ui/icons/gamesboom-mark.svg",
)
ARKOS_PLAYER_FILES = (
    "player/ruffle-native-keys", "player/ruffle-native-turbo", "player/LICENSE.Ruffle-Handheld.txt",
)
PRESERVE_PREFIXES = ("theme/", "presets/", "player/")
DESKTOP_FILES = (
    "core.py", "backends.py", "saves.py", "desktop.pyw", "ui_kit.py", "motion.py", "i18n.py", "entries/desktop.sh",
    "tests/probe.py", "tests/desktop_smoke.py",
)
SOURCE_EXTRA = (
    "overlay/quick-menu.c", "overlay/free-keys.h", "overlay/session-mouse.h",
    "overlay/menu-stick.h", "overlay/menu-theme.h", "overlay/keyboard-grid.h",
    "overlay/console-navigation.h", "overlay/console-ui.h", "overlay/test-console-navigation.c",
    "tests/test_console_navigation.py",
    "overlay/system-taps.h", "overlay/test-menu-pages.c", "overlay/icon-preview.c",
    "overlay/test-pointer.c", "overlay/test-turbo.c", "overlay/test-direction-editor.c",
    "overlay/test-keycap-owners.c", "overlay/test-progress-backups.sh",
    "overlay/arrowcursor.c", "overlay/rotate-boot-logo.sh", "overlay/install-card-extras.sh",
    "overlay/ui-kit.h", "overlay/cursor-assets.h", "overlay/motion.h", "overlay/locales.generated.h",
    "native/fast_forward.rs", "docs/fast-forward.md",
    "ui_kit.py", "handheld.py", "screen.py", "tests/test_ui.py",
    "overlay/sync_gamelist.py", "overlay/sync-gamelist.sh", "overlay/add_game.py",
    "tools/validate.py", "tools/gen_locales.py", "tests/test_launcher.py",
    "tests/test_screen.py", "tests/pulse.c", "native/turbo.c", "native/build.sh",
    "ci/check.yml", "entries/ports.sh", "entries/desktop.cmd", ".github/pull_request_template.md",
)


def checked(name):
    path = ROOT / name
    if path.resolve() != path.absolute() or not path.is_file():
        raise ValueError("Missing or linked release input: " + name)
    return path.read_bytes()


def archive(files, target, out):
    version = checked("VERSION").decode().strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+(?:-[a-z0-9.]+)?", version):
        raise ValueError("Invalid version")
    info = {
        "launcher": version, "target": target, "channel": "alpha",
        "emulator_included": False,
        "files": {n: hashlib.sha256(b).hexdigest() for n, b in sorted(files.items())},
    }
    files = dict(files)
    files["gamesboom_flash/BUILD.json"] = (json.dumps(info, sort_keys=True, indent=2) + "\n").encode()
    out.mkdir(parents=True, exist_ok=True)
    dest = out / ("gamesboom_flash-" + version + "-" + target + ".zip")
    with zipfile.ZipFile(dest, "w") as z:
        for name, data in sorted(files.items()):
            zi = zipfile.ZipInfo(name, (2000, 1, 1, 0, 0, 0))
            zi.create_system = 3
            exe = name.endswith((".sh", ".py", ".so", ".command", ".pyw", "ruffle-native-keys"))
            zi.external_attr = (stat.S_IFREG | (0o755 if exe else 0o644)) << 16
            z.writestr(zi, data)
    return dest


def package(target, out):
    version = checked("VERSION").decode().strip()
    if target in OVERLAY_TARGETS:
        files = {}
        for name in OVERLAY:
            dest = name if name.startswith(PRESERVE_PREFIXES) else Path(name).name
            files["gamesboom_flash/" + dest] = checked(name)
        for name in ARKOS_PLAYER_FILES:
            files["gamesboom_flash/" + name] = checked(name)
        if target == "rocknix-r36s":
            vendor = ROOT / "rocknix"
            for path in sorted(vendor.rglob("*")):
                if path.is_file():
                    rel = path.relative_to(vendor).as_posix()
                    if rel == "Ruffle Handheld.sh":
                        dest = "vendor/rocknix/Ruffle Handheld.sh"
                    else:
                        dest = "vendor/rocknix/" + rel
                    files["gamesboom_flash/" + dest] = path.read_bytes()
        for doc in DOCS:
            files["gamesboom_flash/" + Path(doc).name] = checked(doc)
        files["gamesboom_flash/" + OVERLAY_TARGETS[target]] = checked("overlay/" + OVERLAY_TARGETS[target])
        files["gamesboom_flash/manual.pdf"] = checked("docs/manual/manual.pdf")
        for boot in sorted((ROOT / "boot").glob("boot-*.bmp")):
            files["gamesboom_flash/boot/" + boot.name] = checked("boot/" + boot.name)
        return archive(files, target, out)
    if target in DESKTOP_TARGETS:
        prefix = "gamesboom_flash/"
        files = {}
        for name in DOCS:
            files[prefix + Path(name).name] = checked(name)
        for name in DESKTOP_FILES:
            files[prefix + Path(name).name] = checked(name)
        files[prefix + "adapters/" + target + ".json"] = checked("adapters/" + target + ".json")
        files[prefix + "manual.pdf"] = checked("docs/manual/manual.pdf")
        for icon in sorted((ROOT / "theme/ui/icons").glob("*.png")):
            files[prefix + "theme/ui/icons/" + icon.name] = checked("theme/ui/icons/" + icon.name)
        files[prefix + "theme/ui/icons/gamesboom-mark.svg"] = checked("theme/ui/icons/gamesboom-mark.svg")
        for loc in sorted((ROOT / "locales").glob("*.json")):
            files[prefix + "locales/" + loc.name] = checked("locales/" + loc.name)
        if target == "linux":
            files[prefix + "Launch.sh"] = checked("entries/desktop.sh")
        elif target == "macos":
            files[prefix + "Launch.command"] = checked("entries/desktop.sh")
        elif target == "windows":
            files[prefix + "Launch.cmd"] = checked("entries/desktop.cmd")
        return archive(files, target, out)
    if target == "source":
        files = {}
        names = set(DOCS) | set(OVERLAY) | set(ARKOS_PLAYER_FILES) | set(DESKTOP_FILES) | set(SOURCE_EXTRA)
        names |= {"adapters/" + t + ".json" for t in DESKTOP_TARGETS + ("arkos", "arkos4clone", "rocknix-r36s")}
        for name in sorted(names):
            files["gamesboom_flash/" + name] = checked(name)
        files["gamesboom_flash/manual.pdf"] = checked("docs/manual/manual.pdf")
        for boot in sorted((ROOT / "boot").glob("boot-*.bmp")):
            files["gamesboom_flash/boot/" + boot.name] = checked("boot/" + boot.name)
        for icon in sorted((ROOT / "theme/ui/icons").glob("*.png")):
            files["gamesboom_flash/theme/ui/icons/" + icon.name] = checked("theme/ui/icons/" + icon.name)
        for image in sorted((ROOT / "docs/images").glob("*.png")):
            files["gamesboom_flash/docs/images/" + image.name] = checked("docs/images/" + image.name)
        for manual in ("manual.md", "index.html", "style.css"):
            files["gamesboom_flash/docs/manual/" + manual] = checked("docs/manual/" + manual)
        files["gamesboom_flash/theme/ui/icons/gamesboom-mark.svg"] = checked("theme/ui/icons/gamesboom-mark.svg")
        for loc in sorted((ROOT / "locales").glob("*.json")):
            files["gamesboom_flash/locales/" + loc.name] = checked("locales/" + loc.name)
        return archive(files, target, out)
    raise ValueError("Unknown package target: " + target)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--out", type=Path, default=ROOT / "dist")
    p.add_argument("targets", nargs="*")
    a = p.parse_args()
    targets = a.targets or list(OVERLAY_TARGETS) + list(DESKTOP_TARGETS) + ["source"]
    paths = [package(t, a.out) for t in targets]
    (a.out / "SHA256SUMS").write_text(
        "".join(hashlib.sha256(f.read_bytes()).hexdigest() + "  " + f.name + "\n" for f in sorted(paths)))
    for path in paths:
        print(path.name)
