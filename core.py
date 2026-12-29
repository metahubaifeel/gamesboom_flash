"""Launch contracts. No frontend paths, shell evaluation or global input setup here."""
import contextlib
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import time

HERE = Path(__file__).resolve().parent
BUTTONS = ('east', 'west', 'north', 'd-pad-up', 'd-pad-down', 'd-pad-left', 'd-pad-right')
KEYS = {'space': 32, 'return': 13, 'up': 38, 'down': 40, 'left': 37, 'right': 39,
        **{c: ord(c.upper()) for c in 'abcdefghijklmnopqrstuvwxyz'}}
DEFAULT = dict(zip(BUTTONS, ('space', 'x', 'z', 'up', 'down', 'left', 'right')))
MODES = ('off', 'hold', 'toggle')


def read_json(path):
    with path.open(encoding='utf8') as f:
        return json.load(f)


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=str(path.parent), delete=False, mode='w', encoding='utf8') as f:
        temp = Path(f.name)
        try:
            json.dump(value, f, indent=2, ensure_ascii=False); f.flush(); os.fsync(f.fileno())
            f.close(); temp.replace(path)
        finally:
            if temp.exists(): temp.unlink()


def get_adapter(name, base=HERE):
    available = {p.stem: p for p in (base / 'adapters').glob('*.json')}
    if name not in available: raise ValueError('Unknown adapter: ' + name)
    spec = read_json(available[name]); spec['base'] = base
    for key in ('state', 'library', 'player', 'multi'):
        if key in spec: spec[key] = Path(os.environ.get('JJF_' + key.upper()) or base / spec[key]).expanduser().resolve()
    return spec


def game_path(root, rel):
    file = (root / rel).resolve(strict=True)
    file.relative_to(root.resolve())
    if file.suffix.lower() != '.swf' or not file.is_file(): raise ValueError('Not a local SWF')
    with file.open('rb') as f: header = f.read(8)
    if len(header) != 8 or header[:3] not in (b'FWS', b'CWS', b'ZWS'): raise ValueError('Not an SWF header')
    return file


def game_dir(spec, movie):
    rel = movie.relative_to(spec['library']).as_posix()
    # Identity is stable across card mount points. The state root is per library.
    return spec['state'] / 'games' / hashlib.sha256(rel.encode('utf8')).hexdigest()


def profile(data):
    if not isinstance(data, dict) or set(data) != {'schema','bindings','turbo'} or data['schema'] != 1:
        raise ValueError('Unknown profile format')
    bindings, turbo = data['bindings'], data['turbo']
    if not isinstance(bindings, dict) or set(bindings) != set(BUTTONS) or any(v not in KEYS for v in bindings.values()):
        raise ValueError('Unsupported binding')
    if not isinstance(turbo, dict) or set(turbo) != set(BUTTONS[:3]) or any(v not in MODES for v in turbo.values()):
        raise ValueError('Unsupported turbo mode')
    return data


def load_profile(folder):
    path = folder / 'profile.json'
    return profile(read_json(path)) if path.exists() else {'schema':1, 'bindings':DEFAULT.copy(), 'turbo':dict.fromkeys(BUTTONS[:3], 'off')}


def sha(path):
    h = hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(1<<20), b''): h.update(chunk)
    return h.hexdigest()


def binary(spec, multi=False):
    key = 'multi' if multi and spec['backend']=='classic' else 'player'
    path = spec[key]
    if not path.is_file() or not os.access(str(path), os.X_OK): raise ValueError('Player unavailable: ' + str(path))
    expected = spec.get('multi_digest' if key=='multi' else 'digest')
    if expected and sha(path) != expected: raise ValueError('Unrecognized player build; existing installation left alone')
    return path


@contextlib.contextmanager
def session_lock(folder):
    # Hold kernel lock, not a PID sentinel that would strand players after a crash.
    folder.mkdir(parents=True, exist_ok=True)
    with (folder / 'session.lock').open('a+b') as f:
        try:
            if os.name == 'nt':
                import msvcrt
                f.seek(0)
                if f.read(1)!=b'\0': f.write(b'\0'); f.flush()
                f.seek(0)
                if f.read(1)!=b'\0': f.write(b'\0'); f.flush()
                f.seek(0); msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
            else:
                import fcntl
                fcntl.flock(f, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except OSError as exc: raise ValueError('Game already running or filesystem cannot lock') from exc
        yield


@contextlib.contextmanager
def prepare(spec, rel):
    movie = game_path(spec['library'], rel)
    folder = game_dir(spec, movie)
    backend = spec['backend']; multi = movie.parent != spec['library']
    player = binary(spec, multi)
    p = load_profile(folder); env = os.environ.copy()
    with session_lock(folder), tempfile.TemporaryDirectory(prefix='jjf-') as tmp:
        from saves import recover
        recover(folder)
        work = Path(tmp); saves = folder / 'saves'; saves.mkdir(exist_ok=True)
        from backends import BACKENDS
        if backend not in BACKENDS: raise ValueError('Unimplemented backend: '+backend)
        cmd = BACKENDS[backend](spec, movie, player, folder, work, p, env)
        yield cmd, work, env, folder


def play(spec, rel, stop_requested=lambda: False):
    with prepare(spec, rel) as (cmd, work, env, folder):
        # Log only return status, not player output, full paths, saves or game data.
        proc = subprocess.Popen(cmd, cwd=str(work), env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        stopped = False
        try:
            while proc.poll() is None:
                if stop_requested(): stopped=True; break
                time.sleep(.03)
        finally:
            if proc.poll() is None:
                proc.terminate()
                try: proc.wait(timeout=4)
                except subprocess.TimeoutExpired: proc.kill(); proc.wait()
        write_json(folder/'last-run.json', {'returncode':proc.returncode,'exit_requested':stopped})
        if proc.returncode and not stopped: raise ValueError('Player exited: %d' % proc.returncode)
