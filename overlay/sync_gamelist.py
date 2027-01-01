#!/usr/bin/env python3
"""Keep ES gamelists in sync with /roms/flash and /roms/gba.

Preserves existing <game> metadata (playcount, name, images) for files that
still exist. Multi-file Flash folders expose only their main SWF so helper
resource SWFs do not clutter the menu. Python 3.7 compatible.
"""
import json
import os
from pathlib import Path
import sys
import tempfile
import re
import xml.etree.ElementTree as ET

ROOT = Path(sys.argv[1] if len(sys.argv) > 1 else "/roms")

def load(path):
    entries = {}
    if path.is_file():
        try:
            root = ET.parse(path).getroot()
            for el in root.findall("game"):
                rel = (el.findtext("path") or "").strip()
                if rel.startswith("./"):
                    rel = rel[2:]
                if rel:
                    entries[rel] = el
        except (ET.ParseError, OSError):
            entries = {}
    return entries

def save(path, entries):
    root = ET.Element("gameList")
    for rel in sorted(entries):
        el = entries[rel]
        p = el.find("path")
        if p is None:
            p = ET.SubElement(el, "path")
        p.text = "./" + rel
        root.append(el)
    data = ('<?xml version="1.0"?>\n' + ET.tostring(root, encoding="unicode")).encode("utf8")
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = None
    try:
        fd, tmp = tempfile.mkstemp(prefix=".gamelist.", dir=str(path.parent))
        with os.fdopen(fd, "wb") as f:
            f.write(data)
        os.replace(tmp, str(path))
    finally:
        if tmp and os.path.exists(tmp):
            try: os.unlink(tmp)
            except OSError: pass

def name_of(el, fallback):
    if el is None:
        return fallback
    n = (el.findtext("name") or "").strip()
    return n or fallback

def flash_main(folder):
    """Choose one entry SWF for a multi-file folder.

    Prefer an explicit xcmFlashConfig.json/game.json core/main entry, then
    conventional names, then '开始玩/开始游戏/play' hints, then a top-level
    SWF. This keeps helper/resource SWFs out of the ES list.
    """
    for cfg_name in ("xcmFlashConfig.json", "game.json", "launch.json"):
        cfg = folder / cfg_name
        if not cfg.is_file():
            continue
        try:
            data = json.loads(cfg.read_text(encoding="utf8", errors="replace"))
        except (OSError, ValueError):
            continue
        if not isinstance(data, dict):
            continue
        for key in ("core", "main", "entry", "swf"):
            rel = data.get(key)
            if not isinstance(rel, str) or not rel:
                continue
            candidate = (folder / rel).resolve()
            try:
                candidate.relative_to(folder.resolve())
            except ValueError:
                continue
            if candidate.is_file() and candidate.suffix.lower() == ".swf":
                return candidate
    swfs = sorted((q for q in folder.rglob("*") if q.is_file() and q.suffix.lower() == ".swf"
                   and not q.name.startswith(".")), key=lambda q: str(q).lower())
    if not swfs:
        return None
    for wanted in ("main.swf", "root.swf", "index.swf", "start.swf", "launch.swf"):
        for q in swfs:
            if q.name.lower() == wanted:
                return q
    top = [q for q in swfs if q.parent == folder]
    for hints in (("开始玩", "开始游戏"), ("start", "play", "index", "launch")):
        for q in top:
            stem = q.stem.lower()
            if any(hint in stem for hint in hints):
                return q
    return top[0] if top else swfs[0]

def sync_flash():
    d = ROOT / "flash"
    if not d.is_dir():
        return
    old = load(d / "gamelist.xml")
    entries = {}
    for p in sorted(d.iterdir(), key=lambda x: x.name.lower()):
        if p.name.startswith("."):
            continue
        if p.is_file() and p.suffix.lower() == ".swf":
            rel, display = p.name, p.stem
        elif p.is_dir():
            main = flash_main(p)
            if not main:
                continue
            rel, display = main.relative_to(d).as_posix(), p.name
        else:
            continue
        el = old.get(rel)
        if el is None:
            el = ET.Element("game")
            ET.SubElement(el, "name").text = display
        elif not (el.findtext("name") or "").strip():
            ET.SubElement(el, "name").text = display
        entries[rel] = el
    save(d / "gamelist.xml", entries)

def pretty_stem(stem):
    if stem.lower() == "super_street_fighter_3_alpha":
        return "Street Fighter Alpha 3"
    if stem.startswith("拳皇EX"):
        return "拳皇EX+ 新血"
    s = re.sub(r"\[[^]]*\]", "", stem)
    s = re.sub(r"\([^)]*\)", "", s)
    return s.strip() or stem

def sync_simple(subdir, exts):
    d = ROOT / subdir
    if not d.is_dir():
        return
    old = load(d / "gamelist.xml")
    entries = {}
    for p in sorted(d.iterdir(), key=lambda x: x.name.lower()):
        if p.name.startswith(".") or not p.is_file() or p.suffix.lower() not in exts:
            continue
        rel = p.name
        el = old.get(rel)
        if el is None:
            el = ET.Element("game")
            ET.SubElement(el, "name").text = pretty_stem(p.stem)
        entries[rel] = el
    save(d / "gamelist.xml", entries)

def main():
    sync_flash()
    sync_simple("gba", {".gba", ".zip", ".7z"})
    sync_simple("gb", {".gb", ".gbc", ".zip", ".7z"})
    sync_simple("gbc", {".gbc", ".gb", ".zip", ".7z"})
    sync_simple("nes", {".nes", ".zip", ".7z"})
    sync_simple("snes", {".sfc", ".smc", ".zip", ".7z"})

if __name__ == "__main__":
    main()
