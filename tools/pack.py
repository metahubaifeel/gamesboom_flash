"""Build only from the explicit distribution manifest, never by zipping the workspace."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import stat
import zipfile

ROOT=Path(__file__).resolve().parents[1]
TARGETS=tuple(sorted(p.stem for p in (ROOT/'adapters').glob('*.json') if re.fullmatch('[a-z][a-z0-9-]*',p.stem)))
COMMON=('core.py','backends.py','saves.py','README.md','README.en.md','LICENSE','THIRD_PARTY.md','VERSION','compat/results.json')
SHIPPING=('tools/pack.py','tools/validate.py','handheld.py','screen.py','desktop.pyw','entries/desktop.sh','entries/ports.sh','native/turbo.c','native/build.sh')
COMMUNITY=('CONTRIBUTING.md','VERSIONING.md','docs/acceptance.md','docs/adapter.md','.github/ISSUE_TEMPLATE/device.md','.github/ISSUE_TEMPLATE/compatibility.md','.github/pull_request_template.md','ci/check.yml','.gitignore')
TESTS=('tests/probe.py','tests/test_launcher.py','tests/pulse.c','tests/desktop_smoke.py','tests/test_screen.py')


def checked(root, name):
    path=root/name
    if path.resolve()!=path.absolute() or not path.is_file(): raise ValueError('Missing or linked release input: '+name)
    return path.read_bytes()


def package(target,out,module=None):
    version=checked(ROOT,'VERSION').decode().strip()
    if not re.fullmatch(r'[0-9]+.[0-9]+.[0-9]+(?:-[a-z0-9.]+)?',version): raise ValueError('Invalid version')
    files={}; src=lambda n:checked(ROOT,n)
    if target=='source':
        prefix='jijibao-flash/'
        for n in COMMON+SHIPPING+COMMUNITY+TESTS+tuple('adapters/'+t+'.json' for t in TARGETS): files[prefix+n]=src(n)
    else:
        if target not in TARGETS: raise ValueError('Unknown package target')
        spec=json.loads(src('adapters/'+target+'.json')); arm=spec['package']=='ports-arm64';prefix='ports/jijibao-flash/' if arm else 'jijibao-flash/'
        for n in COMMON+('docs/acceptance.md','docs/adapter.md','CONTRIBUTING.md','VERSIONING.md','adapters/'+target+'.json',): files[prefix+n]=src(n)
        if arm:
            b=module.read_bytes() if module else b''
            if len(b)<64 or b[:6]!=b'\x7fELF\x02\x01' or int.from_bytes(b[16:18],'little')!=3 or int.from_bytes(b[18:20],'little')!=183:
                raise ValueError('Build the project AArch64 turbo shared library first')
            files[prefix+'native/turbo.so']=b
            for n in ('handheld.py','screen.py'):files[prefix+n]=src(n)
            files['ports/Jijibao Flash.sh']=src('entries/ports.sh').replace(b'handheld.py arkos4clone',b'handheld.py '+target.encode('ascii'))
        else:
            files[prefix+'desktop.pyw']=src('desktop.pyw')
            if spec['package']!='desktop-pythonw': files[prefix+('Launch.command' if spec['package']=='desktop-command' else 'Launch.sh')]=src('entries/desktop.sh')
    info={'launcher':version,'target':target,'channel':'alpha','emulator_included':False,'files':{n:hashlib.sha256(b).hexdigest() for n,b in sorted(files.items())}}
    files[prefix+'BUILD.json']=(json.dumps(info,sort_keys=True,indent=2)+'\n').encode()
    dest=out/('jijibao-flash-'+version+'-'+target+'.zip');out.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(dest,'w') as z:
        for n,b in sorted(files.items()):
            i=zipfile.ZipInfo(n,(2000,1,1,0,0,0)); i.create_system=3
            i.external_attr=(stat.S_IFREG|(0o755 if n.endswith(('.sh','.command','.so')) else 0o644))<<16
            z.writestr(i,b)  # STORE avoids zlib-version differences; archives are tiny.
    return dest

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--out',type=Path,default=ROOT/'dist');p.add_argument('--module',type=Path,default=ROOT/'build/turbo.so');p.add_argument('targets',nargs='*');a=p.parse_args()
    paths=[package(t,a.out,a.module) for t in a.targets or (*TARGETS,'source')]
    (a.out/'SHA256SUMS').write_text(''.join(hashlib.sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in sorted(paths)))
    for path in paths: print(path.name)
