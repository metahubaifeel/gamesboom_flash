#!/usr/bin/env python3
"""Generate overlay/locales.generated.h from locales/*.json."""
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]

def escape(s):
    return json.dumps(str(s), ensure_ascii=False)[1:-1]

def main():
    zh = json.loads((ROOT / "locales/zh-CN.json").read_text(encoding="utf8"))
    en = json.loads((ROOT / "locales/en-US.json").read_text(encoding="utf8"))
    lines = [
        "/* Generated from locales/zh-CN.json and locales/en-US.json by tools/gen_locales.py. Do not edit by hand. */",
        "#ifndef GAMESBOOM_LOCALES_GENERATED_H",
        "#define GAMESBOOM_LOCALES_GENERATED_H",
        "typedef struct { const char *key, *zh, *en; } I18nEntry;",
        "static const I18nEntry i18n_entries[] = {",
    ]
    for key in sorted(zh):
        lines.append('    {"%s", "%s", "%s"},' % (escape(key), escape(zh[key]), escape(en.get(key, zh[key]))))
    lines += [
        "};",
        "static const char *I18N(const char *key){",
        "    for(size_t i=0;i<sizeof(i18n_entries)/sizeof(i18n_entries[0]);i++)",
        "        if(!strcmp(i18n_entries[i].key,key))return ui_en?i18n_entries[i].en:i18n_entries[i].zh;",
        "    return key;",
        "}",
        "#endif",
    ]
    (ROOT / "overlay/locales.generated.h").write_text("\n".join(lines) + "\n", encoding="utf8")

if __name__ == "__main__":
    main()
