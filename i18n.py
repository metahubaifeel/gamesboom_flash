"""Locale loader with namespace.key lookup, persistent preference and fallback.

Locale files live in locales/<lang>.json as flat "namespace.key" maps.
Fallback order: exact locale -> base language -> en-US -> key itself.
The desktop/handheld equivalent of localStorage is a small JSON preference
file written beside the existing per-installation state.
"""
import json
import os
from pathlib import Path

HERE = Path(__file__).resolve().parent
LOCALES_DIR = HERE / "locales"
DEFAULT_LANG = "en-US"
SUPPORTED = ("zh-CN", "en-US")

_CACHE = {}


def normalize_lang(lang):
    if not lang:
        return None
    value = str(lang).strip().replace("_", "-").lower()
    if value.startswith("zh"):
        return "zh-CN"
    if value.startswith("en"):
        return "en-US"
    return None


def available_languages():
    out = []
    if LOCALES_DIR.is_dir():
        out = sorted(p.stem for p in LOCALES_DIR.glob("*.json") if p.stem != "schema")
    return out or list(SUPPORTED)


def load_catalog(lang):
    lang = normalize_lang(lang) or DEFAULT_LANG
    if lang not in _CACHE:
        path = LOCALES_DIR / (lang + ".json")
        try:
            _CACHE[lang] = json.loads(path.read_text(encoding="utf8"))
        except (OSError, ValueError):
            _CACHE[lang] = {}
    return _CACHE[lang]


def clear_cache():
    _CACHE.clear()


def translate(lang, key, **fmt):
    """Look up namespace.key with locale fallback; never raises on missing keys."""
    chains = []
    norm = normalize_lang(lang)
    if norm:
        chains.append(norm)
        base = norm.split("-")[0]
        if base == "zh":
            chains.append("zh-CN")
        elif base == "en":
            chains.append("en-US")
    if DEFAULT_LANG not in chains:
        chains.append(DEFAULT_LANG)
    for code in chains:
        catalog = load_catalog(code)
        if key in catalog and isinstance(catalog[key], str):
            text = catalog[key]
            if fmt:
                try:
                    text = text.format(**fmt)
                except (KeyError, ValueError, IndexError):
                    pass
            return text
    return key


def has_key(lang, key):
    return translate(lang, key) != key or key in load_catalog(lang)


def read_preference(path, default="zh-CN"):
    """Equivalent of localStorage.getItem for the selected language."""
    try:
        data = json.loads(Path(path).read_text(encoding="utf8"))
        lang = normalize_lang(data.get("lang") or data.get("language"))
        if lang:
            return lang
    except (OSError, ValueError, TypeError):
        pass
    return normalize_lang(default) or DEFAULT_LANG


def write_preference(path, lang):
    lang = normalize_lang(lang)
    if not lang:
        return
    path = Path(path)
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_name(path.name + ".tmp")
        tmp.write_text(json.dumps({"lang": lang}, ensure_ascii=False, indent=2), encoding="utf8")
        os.replace(tmp, path)
    except OSError:
        pass
