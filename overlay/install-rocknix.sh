#!/bin/bash
# One-time ROCKNIX installation. Preserves the original ES systems file.
# ES in ROCKNIX runs inside Sway/Wayland; launch.py keeps its Wayland environment.
set -eu
ROOT=${1:-/storage/roms}
SRC=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
mkdir -p "$ROOT/gamesboom_flash"
cp -a "$SRC/." "$ROOT/gamesboom_flash/"
CFG=${JJF_ES_CFG:-/storage/.config/emulationstation/es_systems.cfg}
if [ -z "${JJF_ES_CFG:-}" ] && [ ! -f "$CFG" ]; then
  if [ -f /usr/config/emulationstation/es_systems.cfg ]; then
    mkdir -p "$(dirname "$CFG")"
    cp -a /usr/config/emulationstation/es_systems.cfg "$CFG"
  elif [ -f /etc/emulationstation/es_systems.cfg ]; then
    CFG=/etc/emulationstation/es_systems.cfg
  fi
fi
if [ ! -f "$CFG" ]; then
  echo "Installed files to $ROOT/gamesboom_flash. ES systems config not found; add the flash system manually." >&2
  exit 1
fi
BACKUP="${CFG}.before-gamesboom_flash"
[ -f "$BACKUP" ] || cp -a "$CFG" "$BACKUP"
if grep -q 'name>flash</name>' "$CFG"; then
  echo "Flash system already present in $CFG; files updated."
  exit 0
fi
TMP=$(mktemp)
awk -v cmd="python3 $ROOT/gamesboom_flash/launch.py --rom-root $ROOT %ROM%" -v root="$ROOT" '
  /<\/systemList>/ && !done {
    print "\t<system>";
    print "\t\t<name>flash</name>";
    print "\t\t<fullname>Flash</fullname>";
    print "\t\t<path>" root "/flash/</path>";
    print "\t\t<extension>.swf .SWF</extension>";
    print "\t\t<command>" cmd "</command>";
    print "\t\t<platform>flash</platform>";
    print "\t\t<theme>flash</theme>";
    print "\t</system>";
    done=1
  }
  {print}
' "$CFG" >"$TMP"
if [ -w "$CFG" ]; then cp "$TMP" "$CFG"; else sudo cp "$TMP" "$CFG"; fi
rm -f "$TMP"
echo "Added top-level Flash system to $CFG (backup: $BACKUP)."
