#!/bin/bash
# Root half of Gamesboom card setup: fullname/theme/boot art service.
# Safe to run more than once; backs up ES config before changing it.
set -eu
ROOT=${1:-/roms}
HERE=${2:-$ROOT/gamesboom_flash}
THEME="$ROOT/themes/R36S-theme-epic"
if [ -d "$THEME" ] && [ -d "$HERE/theme/epic" ]; then
    mkdir -p "$THEME/flash" "$THEME/_art/posters" "$THEME/_art/controllers"
    cp -f "$HERE/theme/epic/flash/theme.xml" "$THEME/flash/theme.xml"
    cp -f "$HERE/theme/epic/poster.jpg" "$THEME/_art/posters/flash.jpg"
    if [ -f "$THEME/_art/controllers/pc.png" ]; then cp -f "$THEME/_art/controllers/pc.png" "$THEME/_art/controllers/flash.png"; fi
fi
# ES settings (user config) — use Python to preserve unrelated keys.
SETTINGS=${GAMESBOOM_ES_SETTINGS:-/home/ark/.emulationstation/es_settings.cfg}
if [ -f "$SETTINGS" ]; then
    [ -f "$SETTINGS.gamesboom.bak" ] || cp -a "$SETTINGS" "$SETTINGS.gamesboom.bak"
    python3 - "$SETTINGS" <<'PY'
import re,sys,os,tempfile
p=sys.argv[1];s=open(p,encoding='utf8').read()
def put(s,name,val):
    pat=r'<string name="'+re.escape(name)+r'" value="[^"]*" />'
    line='<string name="'+name+'" value="'+val+'" />'
    if re.search(pat,s): return re.sub(pat,line,s)
    return s.rstrip('\n')+'\n'+line+'\n'
s=put(s,'ThemeSet','R36S-theme-epic');s=put(s,'Language','zh-CN')
dir=os.path.dirname(p);fd,tmp=tempfile.mkstemp(dir=dir,prefix='.es_settings.')
with os.fdopen(fd,'w',encoding='utf8') as f:f.write(s)
try:os.chmod(tmp,0o644)
except OSError:pass
os.replace(tmp,p)
PY
fi
# ES systems: only modify the flash system's fullname/theme; preserve all else.
CFG=${GAMESBOOM_ES_SYSTEMS:-/etc/emulationstation/es_systems.cfg}
if [ -f "$CFG" ]; then
    [ -f "$CFG.gamesboom.bak" ] || cp -a "$CFG" "$CFG.gamesboom.bak"
    python3 - "$CFG" <<'PY'
import re,sys,os,tempfile
p=sys.argv[1];s=open(p,encoding='utf8').read()
def fix(m):
    block=m.group(0)
    block=re.sub(r'<fullname>[^<]*</fullname>','<fullname>Gamesboom Flash</fullname>',block,count=1)
    if '<fullname>' not in block: block=block.replace('</name>','</name>\n\t\t<fullname>Gamesboom Flash</fullname>',1)
    block=re.sub(r'<theme>[^<]*</theme>','<theme>flash</theme>',block,count=1)
    return block
s2=re.sub(r'<system>\s*<name>flash\s*</name>.*?</system>',fix,s,flags=re.S)
if s2!=s:
    dir=os.path.dirname(p);fd,tmp=tempfile.mkstemp(dir=dir,prefix='.es_systems.')
    with os.fdopen(fd,'w',encoding='utf8') as f:f.write(s2)
    try:os.chmod(tmp,0o644)
    except OSError:pass
    os.replace(tmp,p)
PY
fi
# ArkOS/ArkOS4Clone boot logo rotation: hook ExecStartPre into the existing
# emulationstation.service (no new enable symlink needed; directory is writable).
if [ "$ROOT" = "/roms" ] && [ -d "$HERE/boot" ]; then
    chmod 755 "$HERE/rotate-boot-logo.sh" 2>/dev/null || true
    ES_SVC=/etc/systemd/system/emulationstation.service
    if [ -f "$ES_SVC" ] && ! grep -q 'gamesboom_flash/rotate-boot-logo.sh' "$ES_SVC"; then
        [ -f "$ES_SVC.gamesboom.bak" ] || cp -a "$ES_SVC" "$ES_SVC.gamesboom.bak"
        python3 - "$ES_SVC" "$ROOT" <<'ARKSVC'
import os,sys,tempfile
p,root=sys.argv[1],sys.argv[2]
s=open(p,encoding='utf8').read()
line='ExecStartPre=+/bin/bash '+root+'/gamesboom_flash/rotate-boot-logo.sh'
if line not in s:
    if '[Service]' in s: s=s.replace('[Service]','[Service]\n'+line,1)
    else: s=s.replace('[Install]','[Service]\n'+line+'\n\n[Install]',1)
    fd,tmp=tempfile.mkstemp(dir=os.path.dirname(p),prefix='.emulationstation.')
    with os.fdopen(fd,'w',encoding='utf8') as f:f.write(s)
    try: os.chmod(tmp,0o644)
    except OSError: pass
    os.replace(tmp,p)
ARKSVC
    fi
    if [ -w /boot/logo.bmp ]; then "$HERE/rotate-boot-logo.sh" || true; fi
fi
exit 0
