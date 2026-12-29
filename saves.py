"""Offline file backups, not emulator save states. Never prune backups silently."""
import json
import os
from pathlib import Path
import shutil
import tempfile
import uuid
from core import session_lock, sha, write_json


def inventory(root):
    if not root.is_dir() or root.is_symlink(): raise ValueError('Not a save directory')
    result={}
    for p in root.rglob('*'):
        if p.is_symlink() or not (p.is_dir() or p.is_file()): raise ValueError('Non-regular save data')
        if p.is_file(): result[p.relative_to(root).as_posix()]=sha(p)
    return result


def snapshots(folder):
    return sorted((p for p in (folder/'backups').glob('backup-*') if p.is_dir() and (p/'manifest.json').is_file()),key=lambda p:p.stat().st_mtime_ns,reverse=True)


def _backup(folder):
    source=folder/'saves'; expected=inventory(source)
    root=folder/'backups'; root.mkdir(exist_ok=True); dest=root/('backup-'+uuid.uuid4().hex)
    with tempfile.TemporaryDirectory(dir=str(root)) as tmp:
        pending=Path(tmp)/'new';pending.mkdir();shutil.copytree(source,pending/'data')
        if inventory(pending/'data')!=expected: raise ValueError('Backup verification failed')
        write_json(pending/'manifest.json',expected); pending.rename(dest)
    return dest


def backup(folder):
    with session_lock(folder):
        recover(folder)
        return _backup(folder)


def recover(folder):
    # Interrupted between the two directory renames: restore pre-restore tree.
    old=folder/'.before-restore'; saves=folder/'saves'
    if old.exists():
        if not saves.exists(): old.rename(saves)
        else: shutil.rmtree(old)  # a verified persistent backup was made before the swap


def restore(folder, chosen):
    with session_lock(folder):
        recover(folder)
        if chosen not in snapshots(folder): raise ValueError('Unknown backup')
        expected=json.loads((chosen/'manifest.json').read_text())
        if inventory(chosen/'data')!=expected: raise ValueError('Damaged backup; current saves untouched')
        with tempfile.TemporaryDirectory(dir=str(folder)) as tmp:
            new=Path(tmp)/'replacement'; shutil.copytree(chosen/'data',new)
            if inventory(new)!=expected: raise ValueError('Restore verification failed')
            if (folder/'saves').exists():
                _backup(folder); (folder/'saves').rename(folder/'.before-restore')
            try: new.rename(folder/'saves')
            finally: recover(folder)
