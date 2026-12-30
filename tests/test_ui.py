"""Headless UI regression: real render paths must run and emit PNG pages."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import unittest
from zipfile import ZipFile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT))
import ui_kit as K
from tools.pack import package


def png_size(path):
    data=Path(path).read_bytes()[:24]
    if data[:8]!=b'\x89PNG\r\n\x1a\n': raise AssertionError('not PNG: '+str(path))
    return struct.unpack('>II',data[16:24])


class UITests(unittest.TestCase):
    def test_design_tokens_and_components_exist(self):
        self.assertEqual(K.BG,(8,11,16))
        self.assertEqual(K.ACCENT,(94,231,195))
        for name in ('SURFACE','SURFACE2','STROKE','SELECT','TEXT','TEXT2','MUTED','WARN','DANGER','DANGER_BG'):
            self.assertTrue(hasattr(K,name),name)
        for fn in ('panel','focus_panel','pill','keycap','button','footer','header','heading','status_line','icon','wrap','progress','dial','dialog','scrim'):
            self.assertTrue(callable(getattr(K,fn)),fn)
        self.assertTrue((ROOT/'overlay/ui-kit.h').is_file())
        self.assertTrue((ROOT/'theme/ui/icons/keyboard.png').is_file())

    def test_launcher_ui_renders_all_pages_zh_en_640_and_1024(self):
        env=dict(os.environ,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy')
        with tempfile.TemporaryDirectory() as tmp:
            for lang,size in (('zh','640x480'),('en','640x480'),('zh','1024x768')):
                out=Path(tmp)/(lang+'-'+size); out.mkdir()
                subprocess.run([sys.executable,str(ROOT/'handheld.py'),'arkos4clone','--screenshots',str(out),'--size',size,'--lang',lang],
                               check=True,env=env,timeout=40)
                names={p.name for p in out.glob('*.png')}
                for page in ('home','library','game-detail','controls','controller-test','restore-list',
                             'restore-confirm','exit-confirm','before-launch','loading','error'):
                    p=out/(page+'-'+lang+'.png')
                    self.assertIn(p.name,names)
                    expected=(640,480) if size=='640x480' else (1024,768)
                    self.assertEqual(png_size(p),expected)
            en=Path(tmp)/'en-640x480'
            # Structural sanity: text switched to English (rendered image must be non-empty).
            self.assertGreater((en/'home-en.png').stat().st_size,10000)
            zh=Path(tmp)/'zh-640x480'
            self.assertNotEqual((en/'home-en.png').read_bytes(),(zh/'home-zh.png').read_bytes())

    def test_desktop_ui_compiles(self):
        subprocess.run([sys.executable,'-m','py_compile',str(ROOT/'desktop.pyw')],check=True)
        # ui_kit and theme icons must ship in desktop packages; source ships the SDL launcher too.
        with tempfile.TemporaryDirectory() as tmp:
            with ZipFile(package('linux',Path(tmp))) as z:
                names=set(z.namelist())
                self.assertIn('gamesboom_flash/ui_kit.py',names)
                self.assertIn('gamesboom_flash/theme/ui/icons/keyboard.png',names)
            with ZipFile(package('source',Path(tmp))) as z:
                names=set(z.namelist())
                self.assertIn('gamesboom_flash/handheld.py',names)
                self.assertIn('gamesboom_flash/screen.py',names)
                self.assertIn('gamesboom_flash/overlay/ui-kit.h',names)


if __name__=='__main__':
    unittest.main()
