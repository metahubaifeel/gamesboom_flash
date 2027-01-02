"""Compile and run the same grouped focus graph used by the SDL menu."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class ConsoleNavigation(unittest.TestCase):
    def test_all_actions_reachable_and_focus_remembered(self):
        cc = shutil.which("cc") or shutil.which("gcc")
        if not cc:
            self.skipTest("C compiler unavailable")
        with tempfile.TemporaryDirectory() as tmp:
            binary = str(Path(tmp) / "console-nav")
            subprocess.run([cc, "-std=c11", "-Wall", "-Wextra", "-Werror",
                            str(ROOT / "overlay/test-console-navigation.c"),
                            "-o", binary], check=True, capture_output=True)
            result = subprocess.run([binary], check=True, capture_output=True, text=True)
            self.assertIn("all 11 actions reachable", result.stdout)
