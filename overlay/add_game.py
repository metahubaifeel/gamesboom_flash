#!/usr/bin/env python3
"""Add a single SWF (or a zip package of SWFs) to /roms/flash from a URL or local path.

Usage: python3 add_game.py URL_OR_PATH [--name NAME]
Safe: no traversal, atomic download, header check, no overwrite by default.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import urllib.request
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = Path(os.environ.get("GAMESBOOM_ROM_ROOT", "/roms"))
FLASH = ROOT / "flash"

def valid_swf(path):
    with open(path, "rb") as f:
        h = f.read(3)
    return h in (b"FWS", b"CWS", b"ZWS")

def fetch(url, dest):
    if os.path.exists(url):
        shutil.copy2(url, dest)
        return
    curl = shutil.which("curl")
    if curl:
        r = subprocess.run([curl, "-fL", "--retry", "2", "--connect-timeout", "15", "-o", str(dest), url])
        if r.returncode == 0:
            return
        raise SystemExit("download failed: " + url)
    wget = shutil.which("wget")
    if wget:
        r = subprocess.run([wget, "-O", str(dest), url])
        if r.returncode == 0:
            return
        raise SystemExit("download failed: " + url)
    req = urllib.request.Request(url, headers={"User-Agent": "GamesboomFlash/1.0"})
    with urllib.request.urlopen(req, timeout=30) as r, open(dest, "wb") as f:
        shutil.copyfileobj(r, f)

def safe_name(name):
    name = os.path.basename(name.replace("\\", "/")).strip()
    if not name or name in (".", "..") or "/" in name:
        raise SystemExit("invalid name")
    return name

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("source", help="http(s) URL, or a local .swf/.zip path")
    ap.add_argument("--name", default=None, help="display / destination name")
    a = ap.parse_args()
    FLASH.mkdir(parents=True, exist_ok=True)
    src_url = a.source
    base = safe_name(src_url.split("?", 1)[0].rstrip("/"))
    if not base:
        raise SystemExit("invalid source filename")
    is_zip = base.lower().endswith(".zip")
    with tempfile.TemporaryDirectory(prefix=".gbadd-", dir=str(FLASH)) as td:
        td = Path(td); tmp = td / base
        print("Downloading/copying:", src_url)
        fetch(src_url, tmp)
        if is_zip:
            folder_name = a.name or base[:-4]
            folder_name = safe_name(folder_name)
            target = FLASH / folder_name
            if target.exists():
                raise SystemExit("destination already exists: " + str(target))
            tmpdir = td / "unz"
            tmpdir.mkdir()
            try:
                with zipfile.ZipFile(tmp) as z:
                    for info in z.infolist():
                        n = info.filename.replace("\\", "/")
                        if info.is_dir():
                            (tmpdir / n).mkdir(parents=True, exist_ok=True)
                            continue
                        p = (tmpdir / n).resolve()
                        if not str(p).startswith(str(tmpdir.resolve()) + os.sep):
                            raise SystemExit("unsafe zip path: " + n)
                        p.parent.mkdir(parents=True, exist_ok=True)
                        with z.open(info) as s, open(p, "wb") as d:
                            shutil.copyfileobj(s, d)
            except zipfile.BadZipFile:
                raise SystemExit("invalid zip")
            if not any(p.is_file() and p.suffix.lower() == ".swf" for p in tmpdir.rglob("*")):
                raise SystemExit("zip contains no .swf")
            shutil.move(str(tmpdir), str(target))
            print("Added folder:", target)
        else:
            name = a.name or base
            name = safe_name(name)
            if not name.lower().endswith(".swf"):
                name += ".swf"
            if not valid_swf(tmp):
                raise SystemExit("not a Flash SWF (FWS/CWS/ZWS header missing)")
            target = FLASH / name
            if target.exists():
                raise SystemExit("destination already exists: " + str(target))
            shutil.move(str(tmp), str(target))
            print("Added SWF:", target)
    subprocess.run([sys.executable, str(HERE / "sync_gamelist.py"), str(ROOT)], check=True)
    print("Done. Reboot the handheld or restart EmulationStation to refresh the list.")

if __name__ == "__main__":
    main()
