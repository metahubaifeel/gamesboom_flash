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

    def test_spacing_and_line_height_tokens(self):
        self.assertEqual((K.S4,K.S8,K.S12,K.S16,K.S24,K.S32),(4,8,12,16,24,32))
        self.assertTrue(1.4 <= K.LINE_BODY <= 1.6)
        theme=(ROOT/'overlay/menu-theme.h').read_text()
        for token in ('UI_SPACE_4','UI_SPACE_8','UI_SPACE_12','UI_SPACE_16','UI_SPACE_24','UI_SPACE_32'):
            self.assertIn(token,theme)
        self.assertIn('static int th(TTF_Font *f)',theme)
        self.assertNotIn('tw(f,"Ag")',(ROOT/'overlay/ui-kit.h').read_text())

    def test_cursor_assets_have_1x_2x_and_exact_hotspot(self):
        import re
        text=(ROOT/'overlay/cursor-assets.h').read_text()
        def rows(name):
            block=re.search(r'const char \*const '+name+r'\[\] = \{(.*?)\};',text,re.S).group(1)
            return re.findall(r'"([.#X]+)"',block)
        one=rows('CURSOR_1X'); two=rows('CURSOR_2X')
        self.assertEqual((len(one),len(one[0])),(18,12))
        self.assertEqual((len(two),len(two[0])),(36,24))
        # Row 0 col 0 is the outer outline; white tip is cell (1,1) at 1x / (2,2) at 2x.
        self.assertEqual(one[0][0],'#')
        self.assertEqual(one[1][1],'X')
        self.assertEqual(two[0][0],'#')
        self.assertEqual(two[2][2],'X')
        src=(ROOT/'overlay/arrowcursor.c').read_text()
        self.assertIn('cursor_scale_for',src)
        self.assertIn('CURSOR_HOTSPOT * s',src)
        self.assertIn('lroundf(cur_x * sx)',src)

    def test_handwritten_svg_icon_spec(self):
        import xml.etree.ElementTree as ET
        p=ROOT/'theme/ui/icons/gamesboom-mark.svg'
        raw=p.read_text()
        self.assertEqual(len(raw.strip().splitlines()),1)
        self.assertNotIn('<image',raw)
        self.assertNotIn('base64',raw)
        self.assertNotIn('data:',raw)
        root=ET.fromstring(raw)
        self.assertEqual(root.attrib.get('viewBox'),'0 0 24 24')
        self.assertEqual(root.attrib.get('stroke'),'currentColor')
        self.assertEqual(root.attrib.get('stroke-linecap'),'round')
        self.assertEqual(root.attrib.get('stroke-linejoin'),'round')
        sw=float(root.attrib.get('stroke-width'))
        self.assertTrue(1.5 <= sw <= 2.0)
        self.assertEqual(root.attrib.get('fill'),'none')
        tags={el.tag.split('}')[-1] for el in root}
        self.assertTrue(tags <= {'rect','path'}, tags)

    def test_motion_tokens_curves_and_reduced_motion(self):
        import importlib, inspect, os
        import motion as M
        self.assertEqual((M.DURATION_FAST,M.DURATION_NORMAL,M.DURATION_SLOW),(0.15,0.25,0.40))
        self.assertEqual(M.STAGGER,0.03)
        for fn in (M.ease_standard,M.ease_emphasized,M.ease_out_quint,M.ease_out_expo):
            self.assertEqual(fn(0.0),0.0,fn.__name__)
            self.assertEqual(fn(1.0),1.0,fn.__name__)
            self.assertLessEqual(fn(0.25),fn(0.5),fn.__name__)
            self.assertLessEqual(fn(0.5),fn(0.75),fn.__name__)
        self.assertGreater(M.ease_out_quint(0.25),0.5)
        self.assertAlmostEqual(M.spring(0.0),0.0,places=3)
        self.assertAlmostEqual(M.spring(1.0),1.0,places=3)
        # Reduced motion disables transitions without changing layout code.
        old=os.environ.get('GAMESBOOM_REDUCED_MOTION')
        try:
            os.environ['GAMESBOOM_REDUCED_MOTION']='1'
            self.assertTrue(M.reduced_motion())
            self.assertFalse(M.Motion().enabled)
            os.environ.pop('GAMESBOOM_REDUCED_MOTION',None)
            self.assertFalse(M.reduced_motion())
            self.assertTrue(M.Motion().enabled)
        finally:
            if old is None: os.environ.pop('GAMESBOOM_REDUCED_MOTION',None)
            else: os.environ['GAMESBOOM_REDUCED_MOTION']=old
        # Shared tokens remain, but the handheld overlay no longer blocks
        # event polling inside a whole-page fade/zoom loop.
        mt=(ROOT/'overlay/motion.h').read_text()
        for token in ('MOTION_FAST_MS 150','MOTION_NORMAL_MS 250','MOTION_SLOW_MS 400',
                      'MOTION_STAGGER_MS 30','motion_reduced','motion_cubic_bezier','motion_spring'):
            self.assertIn(token,mt)
        qm=(ROOT/'overlay/quick-menu.c').read_text()
        for hook in ('"motion.h"','console_frame_due','paint_page_only'):
            self.assertIn(hook,qm)
        self.assertNotIn('ui_blit_frame',qm)
        self.assertNotIn('SDL_Delay(16)',qm)
        console=(ROOT/'overlay/console-ui.h').read_text()
        for hook in ('CONSOLE_FOCUS_MS 110','motion_reduced()','console_motion.from_y','console_motion.active=false'):
            self.assertIn(hook,console)
        # Component API exposes interactive states.
        self.assertIn('pressed',inspect.signature(K.focus_panel).parameters)
        self.assertIn('disabled',inspect.signature(K.focus_panel).parameters)
        self.assertIn('loading',inspect.signature(K.focus_panel).parameters)
        for state in ('focused','disabled','pressed','loading','hover'):
            self.assertIn(state,inspect.signature(K.button).parameters)

    def test_locales_cover_both_languages_and_fallback(self):
        import json, re, tempfile
        import i18n
        zh=json.loads((ROOT/'locales/zh-CN.json').read_text(encoding='utf8'))
        en=json.loads((ROOT/'locales/en-US.json').read_text(encoding='utf8'))
        self.assertGreater(len(zh),300)
        self.assertEqual(set(zh),set(en))
        for key in zh:
            self.assertRegex(key,r'^[a-z][a-z0-9_]*\.[a-z0-9_]+$')
            self.assertTrue(zh[key] and en[key],key)
        self.assertEqual(i18n.translate('zh-CN','home.game_library'),'游戏库')
        self.assertNotEqual(i18n.translate('en-US','home.game_library'),'游戏库')
        # Unknown language falls back to en-US; missing key returns the key.
        self.assertEqual(i18n.translate('fr-FR','home.game_library'),i18n.translate('en-US','home.game_library'))
        self.assertEqual(i18n.translate('en-US','missing.key'),'missing.key')
        # Persistence equivalent of localStorage.
        with tempfile.TemporaryDirectory() as tmp:
            pref=Path(tmp)/'ui-language.json'
            i18n.write_preference(pref,'en')
            self.assertEqual(i18n.read_preference(pref,'zh-CN'),'en-US')
        # Runtime Python UI files must not have hard-coded two-argument t() pairs.
        for name in ('handheld.py','desktop.pyw'):
            src=(ROOT/name).read_text(encoding='utf8')
            self.assertNotRegex(src,r"\.t\([^\n]*['\"][^'\"]*[\u4e00-\u9fff][^'\"]*['\"]\s*,\s*['\"]")
        # Generated overlay header matches locale JSON and contains overlay keys.
        gen=subprocess.run([sys.executable,str(ROOT/'tools/gen_locales.py')],check=True)
        header=(ROOT/'overlay/locales.generated.h').read_text(encoding='utf8')
        for key in ('overlay.controls','overlay.home_mouse_pointer','overlay.mouse_pointer'):
            self.assertIn('"'+key+'"',header)
        self.assertNotIn('TR("', (ROOT/'overlay/quick-menu.c').read_text(encoding='utf8'))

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
