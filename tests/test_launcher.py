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

    def test_archive_determinism_and_manifest(self):
        for target in ("arkos", "arkos4clone", "rocknix-r36s", "linux", "windows", "macos", "source"):
            a = package(target, self.tmp / "a")
            b = package(target, self.tmp / "b")
            self.assertEqual(a.read_bytes(), b.read_bytes(), target)
            with ZipFile(a) as z:
                self.assertIsNone(z.testzip())
                names = set(z.namelist())
                manifest = json.loads(z.read("jijibao-flash/BUILD.json"))
                self.assertFalse(manifest["emulator_included"])
                self.assertEqual(set(manifest["files"]) | {"jijibao-flash/BUILD.json"}, names)
                for name, digest in manifest["files"].items():
                    self.assertEqual(hashlib.sha256(z.read(name)).hexdigest(), digest, name)
                self.assertFalse(any(n.lower().endswith((".swf", ".sol", ".sav")) for n in names), target)
                if target in ("arkos", "arkos4clone", "rocknix-r36s"):
                    self.assertIn("jijibao-flash/quick-menu.so", names)
                    self.assertIn("jijibao-flash/launch.py", names)
                    self.assertFalse(any(n.startswith("ports/") for n in names), "no Ports entry in top-level Flash package")
                    installer = "install-rocknix.sh" if target == "rocknix-r36s" else "install-arkos.sh"
                    self.assertIn("jijibao-flash/" + installer, names)
                if target == "source":
                    self.assertIn("jijibao-flash/overlay/quick-menu.c", names)
                    self.assertIn("jijibao-flash/prebuilt/quick-menu.so", names)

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

    def test_arkos_uninstall_preserves_other_card_files(self):
        archive = package("arkos4clone", self.tmp / "dist")
        card = self.tmp / "EASYROMS"
        (card / "flash").mkdir(parents=True)
        (card / "flash" / "my.swf").write_bytes(probe())
        (card / "ports").mkdir()
        (card / "ports" / "other.sh").write_text("#!/bin/sh\n")
        with ZipFile(archive) as z:
            z.extractall(card)
        self.assertTrue((card / "jijibao-flash/quick-menu.so").is_file())
        shutil.rmtree(card / "jijibao-flash")
        self.assertEqual((card / "flash" / "my.swf").read_bytes(), probe())
        self.assertEqual((card / "ports" / "other.sh").read_text(), "#!/bin/sh\n")


if __name__ == "__main__":
    unittest.main()
