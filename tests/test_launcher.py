import contextlib
import hashlib
import json
import os
from pathlib import Path
import platform
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT));sys.path.insert(0,str(ROOT/'tools'))
from core import game_path, game_dir, get_adapter, load_profile, play, prepare, profile, session_lock, write_json
from saves import backup, restore, recover, snapshots
from probe import probe
from pack import package

class Fixture(unittest.TestCase):
    def setUp(self):
        t=tempfile.TemporaryDirectory();self.addCleanup(t.cleanup); self.tmp=Path(t.name); os.environ.pop('JJF_STATE',None)
        self.lib=self.tmp/'my library';self.lib.mkdir(); self.movie=self.lib/'a $; 无声.swf';self.movie.write_bytes(probe())
        self.spec=get_adapter('linux');self.spec.update(library=self.lib,player=Path(sys.executable),state=self.tmp/'user data')

    def test_profile_reaches_actual_argv(self):
        d=game_dir(self.spec,self.movie);p=load_profile(d);p['bindings']['east']='q';write_json(d/'profile.json',p)
        with prepare(self.spec,self.movie.name) as (cmd,work,env,state):
            self.assertIn('east=q',cmd);self.assertEqual(cmd[-1],str(self.movie));self.assertEqual(cmd.count('-B'),7)
            self.assertEqual(cmd[cmd.index('--save-directory')+1],str(d/'saves'))
        self.assertFalse(work.exists());self.assertEqual(self.movie.read_bytes(),probe())

    def test_traversal_and_unknown_profile(self):
        outside=self.tmp/'outside.swf';outside.write_bytes(probe());(self.lib/'alias.swf').symlink_to(outside)
        for s in ['../outside.swf','alias.swf']:
            with self.assertRaises(ValueError):game_path(self.lib,s)
        with self.assertRaises(ValueError):profile({'schema':2})
        p=load_profile(self.tmp);p['bindings']['start']='space'
        with self.assertRaises(ValueError):profile(p)

    def test_isolation_and_lock(self):
        a=game_dir(self.spec,self.lib/'first'/'main.swf');b=game_dir(self.spec,self.lib/'second'/'main.swf');self.assertNotEqual(a,b)
        with session_lock(a):
            with self.assertRaises(ValueError),session_lock(a): pass
            with session_lock(b):pass
        with session_lock(a):pass

    def test_backup_integrity_and_restore(self):
        f=self.tmp/'game'; save=f/'saves'/'local';save.parent.mkdir(parents=True);save.write_bytes(b'fixture one')
        a=backup(f);save.write_bytes(b'fixture two');restore(f,a);self.assertEqual(save.read_bytes(),b'fixture one');self.assertEqual(len(snapshots(f)),2)
        (a/'data'/'local').write_bytes(b'bad')
        with self.assertRaises(ValueError):restore(f,a)
        self.assertEqual(save.read_bytes(),b'fixture one')
        save.parent.rename(f/'.before-restore');recover(f);self.assertTrue(save.exists())

    def test_desktop_refuses_turbo(self):
        d=game_dir(self.spec,self.movie);p=load_profile(d);p['turbo']['east']='hold';write_json(d/'profile.json',p)
        with self.assertRaisesRegex(ValueError,'Turbo unavailable'),prepare(self.spec,self.movie.name):pass

    def test_classic_isolated_session(self):
        spec=get_adapter('arkos4clone'); spec.update(library=self.lib,state=self.spec['state'],arch=platform.machine(),multi=Path(sys.executable),multi_digest=hashlib.sha256(Path(sys.executable).read_bytes()).hexdigest())
        bundle=self.lib/'bundle';bundle.mkdir(); m=bundle/'main.swf';m.write_bytes(probe());asset=bundle/'side.txt';asset.write_text('fixture')
        with prepare(spec,'bundle/main.swf') as (cmd,work,env,folder):
            data=work/'ruffle_data';self.assertEqual((data/'movie.swf').resolve(),m);self.assertEqual((data/'side.txt').resolve(),asset);self.assertEqual((data/'storage').resolve(),folder/'saves');self.assertIn('"dpad-up":38',(data/'config.ron').read_text());self.assertNotIn('"select"',(data/'config.ron').read_text())
        (bundle/'storage').mkdir()
        with self.assertRaisesRegex(ValueError,'Reserved'),prepare(spec,'bundle/main.swf'): pass
        spec['multi_digest']='0'*64
        with self.assertRaisesRegex(ValueError,'Unrecognized'),prepare(spec,'bundle/main.swf'):pass

    def test_failure_returns_and_does_not_log_paths(self):
        if os.name!='posix':self.skipTest('POSIX fixture')
        self.spec['player']=Path('/bin/false')
        with self.assertRaisesRegex(ValueError,'Player exited'):play(self.spec,self.movie.name)
        data=(game_dir(self.spec,self.movie)/'last-run.json').read_text();self.assertNotIn(self.movie.name,data);self.assertEqual(json.loads(data)['returncode'],1)

    def test_deterministic_archives(self):
        for target in ['linux','windows','macos','source']:
            a=package(target,self.tmp/'a');b=package(target,self.tmp/'b');self.assertEqual(a.read_bytes(),b.read_bytes())
            with ZipFile(a) as z:
                self.assertIsNone(z.testzip()); manifest=json.loads(z.read('jijibao-flash/BUILD.json'));self.assertFalse(manifest['emulator_included']);self.assertEqual(set(manifest['files'])|{'jijibao-flash/BUILD.json'},set(z.namelist()))
                for name,digest in manifest['files'].items(): self.assertEqual(hashlib.sha256(z.read(name)).hexdigest(),digest)
                self.assertFalse(any(p.lower().endswith(('.swf','.sol','.sav','.exe')) or '/.git/' in p for p in z.namelist()))

    def test_copy_on_card_uninstall_inventory(self):
        module=os.environ.get('JJF_TEST_ARM_MODULE');
        if not module:self.skipTest('supply actual cross-built module to exercise card package')
        archive=package('arkos4clone',self.tmp/'a',Path(module));copy=package('arkos4clone',self.tmp/'b',Path(module));self.assertEqual(archive.read_bytes(),copy.read_bytes());root=self.tmp/'EASYROMS';ports=root/'ports';ports.mkdir(parents=True);old=ports/'Ruffle Handheld.sh';old.write_bytes(b'original');saved=root/'jijibao-flash-data';saved.mkdir();marker=saved/'player-data';marker.write_bytes(b'fixture')
        with ZipFile(archive) as z:
            self.assertTrue(all(n.startswith('ports/jijibao-flash/') or n=='ports/Jijibao Flash.sh' for n in z.namelist()));z.extractall(root)
        self.assertEqual((ports/'Jijibao Flash.sh').read_text().splitlines()[-1],'if python3 handheld.py arkos4clone 2>"$status"; then rm -f "$status"; else exit 1; fi')
        module_bytes=Path(module).read_bytes(); self.assertEqual(module_bytes[:6],b'\x7fELF\x02\x01'); self.assertEqual(int.from_bytes(module_bytes[18:20],'little'),183)
        self.assertEqual((ports/'Jijibao Flash.sh').read_text().splitlines()[-1],'if python3 handheld.py arkos4clone 2>"$status"; then rm -f "$status"; else exit 1; fi')
        module_bytes=Path(module).read_bytes(); self.assertEqual(module_bytes[:6],b'\x7fELF\x02\x01'); self.assertEqual(int.from_bytes(module_bytes[18:20],'little'),183)
        self.assertEqual((ports/'Jijibao Flash.sh').read_text().splitlines()[-1],'if python3 handheld.py arkos4clone 2>"$status"; then rm -f "$status"; else exit 1; fi')
        module_bytes=Path(module).read_bytes(); self.assertEqual(module_bytes[:6],b'\x7fELF\x02\x01'); self.assertEqual(int.from_bytes(module_bytes[18:20],'little'),183)
        self.assertEqual((ports/'Jijibao Flash.sh').read_text().splitlines()[-1],'if python3 handheld.py arkos4clone 2>"$status"; then rm -f "$status"; else exit 1; fi')
        module_bytes=Path(module).read_bytes(); self.assertEqual(module_bytes[:6],b'\x7fELF\x02\x01'); self.assertEqual(int.from_bytes(module_bytes[18:20],'little'),183)
        new=ports/'jijibao-flash';spec=get_adapter('arkos4clone',new);self.assertEqual(spec['library'],root/'flash');self.assertEqual(spec['state'],saved)
        import shutil
        shutil.rmtree(new);(ports/'Jijibao Flash.sh').unlink();self.assertEqual(list(ports.iterdir()),[old]);self.assertEqual(old.read_bytes(),b'original');self.assertEqual(marker.read_bytes(),b'fixture')
