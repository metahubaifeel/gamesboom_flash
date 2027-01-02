import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / "tests"))
from probe import probe  # noqa: E402
from tools.pack import package  # noqa: E402


class Fixture(unittest.TestCase):
    def setUp(self):
        t = tempfile.TemporaryDirectory()
        self.addCleanup(t.cleanup)
        self.tmp = Path(t.name)
        self.roms = self.tmp / "roms"
        (self.roms / "flash").mkdir(parents=True)
        self.movie = self.roms / "flash" / "probe.swf"
        self.movie.write_bytes(probe())
        self.noop = self.tmp / "noop.so"
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("C compiler needed for no-op preload fixture")
        src = self.tmp / "noop.c"
        src.write_text("void jjf_noop(void) {}\n")
        subprocess.check_call([cc, "-shared", "-fPIC", str(src), "-o", str(self.noop)])
        self.state = self.tmp / "state"
        self.env = os.environ.copy()
        self.env.update({
            "JJF_PLAYER": "/bin/true", "JJF_QUICK_MENU": str(self.noop),
            "JJF_ROM_ROOT": str(self.roms), "JJF_STATE": str(self.state),
            "JJF_SDL_VIDEODRIVER": "dummy", "JJF_SDL_AUDIODRIVER": "dummy",
        })

    def run_launch(self, swf, env=None):
        return subprocess.run(
            [sys.executable, str(ROOT / "overlay/launch.py"), "--rom-root", str(self.roms), str(swf)],
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=env or self.env, timeout=20)

    def test_profile_compiler_emits_all_24_rows_and_config(self):
        out = self.tmp / "native.profile"
        ron = self.tmp / "config.ron"
        with out.open("wb") as f:
            subprocess.run([sys.executable, str(ROOT / "overlay/compile-face-profile.py"),
                            "--free-keys", str(ROOT / "overlay/default.profile"), str(ron)],
                           stdout=f, check=True)
        vals = dict(line.split("=", 1) for line in out.read_text().splitlines())
        expected = {"south","east","west","north","left_trigger","r1_vk","l2_vk","r2_vk","l3_vk","r3_vk",
                    "select_tap","start_tap","pad_up_vk","pad_down_vk","pad_left_vk","pad_right_vk",
                    "stick_up_vk","stick_down_vk","stick_left_vk","stick_right_vk",
                    "right_stick_up_vk","right_stick_down_vk","right_stick_left_vk","right_stick_right_vk"}
        self.assertTrue(expected <= set(vals))
        self.assertEqual(vals["pointer_mode"], "2")
        self.assertEqual(vals["l2_vk"], "241")
        self.assertEqual(vals["r2_vk"], "242")
        self.assertIn('"dpad-up": 38', ron.read_text())
        # Combined action from the in-game menu (uses Python-3.7-safe dict merge)
        prof = self.tmp / "combo.profile"
        prof.write_text("south=74+mouse_left\npointer_source=right_stick\n")
        with out.open("wb") as f:
            subprocess.run([sys.executable, str(ROOT / "overlay/compile-face-profile.py"),
                            "--free-keys", str(prof), str(ron)], stdout=f, check=True)
        vals = dict(line.split("=", 1) for line in out.read_text().splitlines())
        self.assertEqual(vals["south"], str(74 | (241 << 8)))

    def test_bvs_preset_is_seeded_only_when_profile_missing(self):
        bvs = self.roms / "flash" / "死神VS火影2.6.swf"
        bvs.write_bytes(probe())
        r = self.run_launch(bvs)
        self.assertEqual(r.returncode, 0, r.stderr)
        rel = bvs.relative_to(self.roms / "flash").as_posix()
        game = self.state / "games" / hashlib.sha256(rel.encode()).hexdigest()
        profile = game / "profile"
        text = profile.read_text()
        self.assertIn("pad_up_vk=38+87", text)
        self.assertIn("pad_down_vk=40+83", text)
        profile.write_text(text.replace("pad_up_vk=38+87", "pad_up_vk=38"))
        r2 = self.run_launch(bvs)
        self.assertEqual(r2.returncode, 0, r2.stderr)
        self.assertIn("pad_up_vk=38\n", profile.read_text())

    def test_sync_gamelist_selects_multi_swf_entry(self):
        flash = self.roms / "flash"
        (flash / "造梦西游").mkdir()
        (flash / "造梦西游" / "aaa_helper.swf").write_bytes(probe())
        (flash / "造梦西游" / "0_L4399Main_gamefile-offine-mod.swf").write_bytes(probe())
        (flash / "造梦西游" / "xcmFlashConfig.json").write_text('{"core":"0_L4399Main_gamefile-offine-mod.swf"}\n')
        (flash / "死神vs火影vs造梦西游").mkdir()
        (flash / "死神vs火影vs造梦西游" / "4399.swf").write_bytes(probe())
        (flash / "死神vs火影vs造梦西游" / "A4399dv_base_main.swf").write_bytes(probe())
        (flash / "死神vs火影vs造梦西游" / "用Animate打开我开始玩.swf").write_bytes(probe())
        subprocess.run([sys.executable, str(ROOT / "overlay/sync_gamelist.py"), str(self.roms)], check=True)
        import xml.etree.ElementTree as ET
        root = ET.parse(flash / "gamelist.xml").getroot()
        paths = {g.findtext("path") for g in root.findall("game")}
        self.assertIn("./造梦西游.swf", paths)
        self.assertIn("./死神vs火影vs造梦西游.swf", paths)
        self.assertNotIn("./造梦西游/aaa_helper.swf", paths)
        self.assertNotIn("./死神vs火影vs造梦西游/4399.swf", paths)
        self.assertTrue((flash / "造梦西游.swf").is_file())
        self.assertTrue((self.roms / "flash_data/造梦西游/xcmFlashConfig.json").is_file())
        self.assertFalse((flash / "造梦西游").exists())
        self.assertTrue((self.roms / "flash_data/死神vs火影vs造梦西游/用Animate打开我开始玩.swf").is_file())

    def test_launch_finds_flash_data_asset_dir_for_flat_entry(self):
        flash = self.roms / "flash"
        (flash / "bundle.swf").write_bytes(probe())
        assets = self.roms / "flash_data/bundle"
        assets.mkdir(parents=True)
        (assets / "resource.swf").write_bytes(probe())
        r = self.run_launch(flash / "bundle.swf")
        self.assertEqual(r.returncode, 0, r.stderr)
        rel = "bundle.swf"
        game = self.state / "games" / hashlib.sha256(rel.encode()).hexdigest()
        log = (game / "session.log").read_text()
        self.assertIn("multi=yes", log)

    def test_launch_creates_isolated_state_and_applies_pending_restore(self):
        r = self.run_launch(self.movie)
        self.assertEqual(r.returncode, 0, r.stderr)
        rel = self.movie.relative_to(self.roms / "flash").as_posix()
        game = self.state / "games" / hashlib.sha256(rel.encode()).hexdigest()
        self.assertTrue((game / "profile").is_file())
        self.assertTrue((game / "storage").is_dir())
        self.assertTrue((game / "session.log").is_file())
        # A per-game profile edit is preserved across launches.
        p = (game / "profile").read_text()
        (game / "profile").write_text(p.replace("pointer_source=right_stick", "pointer_source=none"))
        r2 = self.run_launch(self.movie)
        self.assertEqual(r2.returncode, 0, r2.stderr)
        self.assertIn("pointer_source=none", (game / "profile").read_text())
        # Second game gets a different state namespace.
        (self.roms / "flash" / "第二游戏.swf").write_bytes(probe())
        r3 = self.run_launch(self.roms / "flash" / "第二游戏.swf")
        self.assertEqual(r3.returncode, 0, r3.stderr)
        self.assertEqual(len(list((self.state / "games").iterdir())), 2)

    def test_launch_rejects_outside_reserved_and_bad_header(self):
        outside = self.tmp / "outside.swf"
        outside.write_bytes(probe())
        r = self.run_launch(outside)
        self.assertEqual(r.returncode, 2)
        self.assertIn(b"inside", r.stderr)
        bad = self.roms / "flash" / "bad.swf"
        bad.write_bytes(b"not-flash")
        self.assertEqual(self.run_launch(bad).returncode, 2)
        bundle = self.roms / "flash" / "bundle"
        bundle.mkdir()
        (bundle / "main.swf").write_bytes(probe())
        (bundle / "storage").write_bytes(b"reserved")
        r = self.run_launch(bundle / "main.swf")
        self.assertEqual(r.returncode, 2)
        self.assertIn(b"Reserved", r.stderr)

    def test_rocknix_offline_installer_uses_device_rom_paths(self):
        storage = self.tmp / "STORAGE"
        cfg = storage / ".config/emulationstation/es_systems.cfg"
        cfg.parent.mkdir(parents=True)
        (storage / "games-internal/roms").mkdir(parents=True)
        cfg.write_text("<systemList>\n<system><name>nes</name></system>\n</systemList>\n")
        package_root = self.tmp / "pkg"
        shutil.copytree(ROOT / "overlay", package_root)
        shutil.copy2(ROOT / "prebuilt/quick-menu.so", package_root / "quick-menu.so")
        env = dict(os.environ, ROCKNIX_STORAGE_ROOT=str(storage))
        subprocess.run(["bash", str(package_root / "install-rocknix.sh")],
                       env=env, check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
        text = cfg.read_text()
        self.assertIn("<path>/storage/roms/flash/</path>", text)
        self.assertIn("--rom-root /storage/roms", text)
        self.assertNotIn(str(storage), text)
        self.assertTrue((storage / "games-internal/roms/gamesboom_flash/quick-menu.so").is_file())

    def test_archive_determinism_and_manifest(self):
        for target in ("arkos", "arkos4clone", "rocknix-r36s", "linux", "windows", "macos", "source"):
            a = package(target, self.tmp / "a")
            b = package(target, self.tmp / "b")
            self.assertEqual(a.read_bytes(), b.read_bytes(), target)
            with ZipFile(a) as z:
                self.assertIsNone(z.testzip())
                names = set(z.namelist())
                manifest = json.loads(z.read("gamesboom_flash/BUILD.json"))
                self.assertFalse(manifest["emulator_included"])
                self.assertEqual(set(manifest["files"]) | {"gamesboom_flash/BUILD.json"}, names)
                for name, digest in manifest["files"].items():
                    self.assertEqual(hashlib.sha256(z.read(name)).hexdigest(), digest, name)
                self.assertFalse(any(n.lower().endswith((".swf", ".sol", ".sav")) for n in names), target)
                if target in ("arkos", "arkos4clone", "rocknix-r36s"):
                    self.assertIn("gamesboom_flash/quick-menu.so", names)
                    self.assertIn("gamesboom_flash/arrowcursor.so", names)
                    self.assertIn("gamesboom_flash/launch.py", names)
                    self.assertIn("gamesboom_flash/presets/bvs26.profile", names)
                    self.assertIn("gamesboom_flash/theme/epic/flash/theme.xml", names)
                    self.assertIn("gamesboom_flash/boot/boot-01.bmp", names)
                    self.assertFalse(any(n.startswith("ports/") for n in names), "no Ports entry in top-level Flash package")
                    installer = "install-rocknix.sh" if target == "rocknix-r36s" else "install-arkos.sh"
                    self.assertIn("gamesboom_flash/" + installer, names)
                    self.assertIn("gamesboom_flash/player/ruffle-native-keys", names)
                    self.assertIn("gamesboom_flash/player/ruffle-native-turbo", names)
                    self.assertIn("gamesboom_flash/player/LICENSE.Ruffle-Handheld.txt", names)
                    if target == "rocknix-r36s":
                        self.assertIn("gamesboom_flash/vendor/rocknix/rufflehandheld/runtime/core/native_v020/ruffle-native.aarch64", names)
                        self.assertIn("gamesboom_flash/vendor/rocknix/Ruffle Handheld.sh", names)
                if target == "source":
                    self.assertIn("gamesboom_flash/overlay/quick-menu.c", names)
                    self.assertIn("gamesboom_flash/overlay/arrowcursor.c", names)
                    self.assertIn("gamesboom_flash/prebuilt/quick-menu.so", names)
                    self.assertIn("gamesboom_flash/prebuilt/arrowcursor.so", names)
                    self.assertIn("gamesboom_flash/player/ruffle-native-keys", names)
                    self.assertIn("gamesboom_flash/player/ruffle-native-turbo", names)
                    self.assertIn("gamesboom_flash/native/fast_forward.rs", names)

    def test_fast_forward_capability_only_for_turbo_player(self):
        for binary, enabled in (("ruffle-native-turbo", True), ("ruffle-native-keys", False)):
            player = self.tmp / binary
            player.write_text("#!/bin/sh\nenv | grep -E '^GAMESBOOM_(TURBO|RESUME_CLOCK|TURBO_FILE)='\nexit 0\n")
            player.chmod(0o755)
            env = dict(self.env)
            env.pop("JJF_PLAYER", None); env["GAMESBOOM_PLAYER"] = str(player)
            r = self.run_launch(self.movie, env=env)
            self.assertEqual(r.returncode, 0, r.stderr)
            log = next((self.state / "games").glob("*/session.log")).read_text()
            self.assertEqual("GAMESBOOM_TURBO=1" in log, enabled, log)
            self.assertEqual("GAMESBOOM_TURBO_FILE=" in log, enabled, log)
            self.assertIn("GAMESBOOM_RESUME_CLOCK=1", log)

    def test_prebuilt_overlay_abi_and_version_ceiling(self):
        so = ROOT / "prebuilt/quick-menu.so"
        out = subprocess.check_output(["readelf", "-h", str(so)], text=True)
        self.assertIn("AArch64", out)
        versions = set()
        vt = subprocess.check_output(["readelf", "-V", str(so)], text=True)
        import re
        versions = set(re.findall(r"GLIBC_(\d+)\.(\d+)", vt))
        self.assertTrue(versions)
        self.assertTrue(all((int(a), int(b)) <= (2, 30) for a, b in versions), versions)
        dyn = subprocess.check_output(["readelf", "--dyn-syms", "-W", str(so)], text=True)
        self.assertNotIn("__isoc23_", dyn)
        for name in ("player/ruffle-native-turbo", "player/ruffle-native-keys"):
            player = ROOT / name
            self.assertIn("AArch64", subprocess.check_output(["readelf", "-h", str(player)], text=True))
            pv = re.findall(r"GLIBC_(\d+)\.(\d+)", subprocess.check_output(["readelf", "-V", str(player)], text=True))
            self.assertTrue(pv and all((int(a), int(b)) <= (2, 30) for a, b in pv), pv)
        arrow = ROOT / "prebuilt/arrowcursor.so"
        ah = subprocess.check_output(["readelf", "-h", str(arrow)], text=True)
        self.assertIn("AArch64", ah)
        av = subprocess.check_output(["readelf", "-V", str(arrow)], text=True)
        versions = set(re.findall(r"GLIBC_(\d+)\.(\d+)", av))
        self.assertTrue(all((int(a), int(b)) <= (2, 30) for a, b in versions), versions)

    def test_branding_sets_epic_and_chinese_without_manual_edit(self):
        theme = self.tmp / "themes/R36S-theme-epic"
        (theme / "_art/controllers").mkdir(parents=True)
        (theme / "_art/controllers/pc.png").write_bytes(b"pcart")
        settings = self.tmp / "es_settings.cfg"
        settings.write_text('<?xml version="1.0"?>\n<string name="ThemeSet" value="es-theme-nes-box" />\n')
        env = dict(self.env)
        env.update({"GAMESBOOM_BRANDING": "1", "GAMESBOOM_THEME_DIR": str(theme),
                    "GAMESBOOM_ES_SETTINGS": str(settings)})
        r = self.run_launch(self.movie, env=env)
        self.assertEqual(r.returncode, 0, r.stderr)
        text = settings.read_text()
        self.assertIn('name="ThemeSet" value="R36S-theme-epic"', text)
        self.assertIn('name="Language" value="zh-CN"', text)
        self.assertTrue((theme / "flash/theme.xml").is_file())
        self.assertTrue((theme / "_art/posters/flash.jpg").is_file())
        self.assertEqual((theme / "_art/controllers/flash.png").read_bytes(), (ROOT / "theme/epic/controller.png").read_bytes())
        self.assertTrue((self.tmp / "es_settings.cfg.gamesboom.bak").is_file())

    def test_boot_logo_rotates_in_order(self):
        root = self.tmp / "card"
        (root / "gamesboom_flash/boot").mkdir(parents=True)
        (root / "gamesboom_flash/boot/boot-01.bmp").write_bytes(b"one")
        (root / "gamesboom_flash/boot/boot-02.bmp").write_bytes(b"two")
        bootdir = self.tmp / "boot"
        bootdir.mkdir()
        (bootdir / "logo.bmp").write_bytes(b"old")
        env = dict(self.env)
        env.update({"GAMESBOOM_ROM_ROOT": str(root), "GAMESBOOM_BOOTDIR": str(bootdir)})
        subprocess.run(["bash", str(ROOT / "overlay/rotate-boot-logo.sh")], env=env, check=True)
        self.assertEqual((bootdir / "logo.bmp").read_bytes(), b"one")
        subprocess.run(["bash", str(ROOT / "overlay/rotate-boot-logo.sh")], env=env, check=True)
        self.assertEqual((bootdir / "logo.bmp").read_bytes(), b"two")
        subprocess.run(["bash", str(ROOT / "overlay/rotate-boot-logo.sh")], env=env, check=True)
        self.assertEqual((bootdir / "logo.bmp").read_bytes(), b"one")

    def test_arkos_uninstall_preserves_other_card_files(self):
        archive = package("arkos4clone", self.tmp / "dist")
        card = self.tmp / "EASYROMS"
        (card / "flash").mkdir(parents=True)
        (card / "flash" / "my.swf").write_bytes(probe())
        (card / "ports").mkdir()
        (card / "ports" / "other.sh").write_text("#!/bin/sh\n")
        with ZipFile(archive) as z:
            z.extractall(card)
        self.assertTrue((card / "gamesboom_flash/quick-menu.so").is_file())
        shutil.rmtree(card / "gamesboom_flash")
        self.assertEqual((card / "flash" / "my.swf").read_bytes(), probe())
        self.assertEqual((card / "ports" / "other.sh").read_text(), "#!/bin/sh\n")


if __name__ == "__main__":
    unittest.main()
