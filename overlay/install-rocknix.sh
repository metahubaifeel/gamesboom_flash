#!/bin/bash
# ROCKNIX installation for Gamesboom Flash.
# Supports both an online device (/storage) and an offline mounted STORAGE
# partition (pass ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE or as first arg).
# ROCKNIX exposes /storage/roms as a bind mount of /storage/games-internal/roms;
# writing only to the underlay /storage/roms on an offline card makes files
# disappear on boot. This script targets games-internal/roms when present.
set -eu
STORAGE=${ROCKNIX_STORAGE_ROOT:-}
if [ -n "${1:-}" ] && [ -d "$1/.config" ]; then
  STORAGE=$1
  shift || true
fi
if [ -z "$STORAGE" ]; then STORAGE=/storage; fi
ROOT=${1:-${ROCKNIX_ROM_ROOT:-$STORAGE/roms}}
if [ -d "$STORAGE/games-internal/roms" ]; then
  ROOT="$STORAGE/games-internal/roms"
fi
SRC=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
mkdir -p "$ROOT/gamesboom_flash" "$ROOT/ports" "$ROOT/flash"
cp -a "$SRC/." "$ROOT/gamesboom_flash/"
# Seed the Ruffle Handheld runtime only when the card has none; never replace
# a user's working installed runtime or profiles.
if [ -d "$SRC/vendor/rocknix/rufflehandheld" ] && [ ! -x "$ROOT/ports/rufflehandheld/runtime/core/native_v020/ruffle-native.aarch64" ]; then
  mkdir -p "$ROOT/ports"
  cp -a "$SRC/vendor/rocknix/rufflehandheld" "$ROOT/ports/rufflehandheld"
  if [ -f "$SRC/vendor/rocknix/Ruffle Handheld.sh" ]; then
    cp -f "$SRC/vendor/rocknix/Ruffle Handheld.sh" "$ROOT/ports/Ruffle Handheld.sh"
    chmod 755 "$ROOT/ports/Ruffle Handheld.sh"
  fi
fi
CFG=${JJF_ES_CFG:-$STORAGE/.config/emulationstation/es_systems.cfg}
if [ -z "${JJF_ES_CFG:-}" ] && [ ! -e "$CFG" ]; then
  if [ -f /usr/config/emulationstation/es_systems.cfg ]; then
    mkdir -p "$(dirname "$CFG")"
    cp -a /usr/config/emulationstation/es_systems.cfg "$CFG"
  elif [ -f /etc/emulationstation/es_systems.cfg ]; then
    CFG=/etc/emulationstation/es_systems.cfg
  fi
fi
# 512MB compressed zram swap (faster than SD swap on 1GB units).
if [ "$(id -u)" = 0 ] && [ -d "$STORAGE/.config" ]; then
  mkdir -p "$STORAGE/.config/system.d/multi-user.target.wants"
  cat > "$STORAGE/.config/system.d/gamesboom-zram.service" <<'UNIT'
[Unit]
Description=Gamesboom 512MB zram swap for low-memory handhelds
After=local-fs.target
Before=gamesboom-swap.service essway.service
[Service]
Type=oneshot
ExecStart=/bin/sh -c "modprobe zram 2>/dev/null || true; if [ -e /dev/zram0 ]; then echo lz4 > /sys/block/zram0/comp_algorithm 2>/dev/null || echo lzo > /sys/block/zram0/comp_algorithm; [ \"$(cat /sys/block/zram0/disksize 2>/dev/null)\" = 0 ] && echo 536870912 > /sys/block/zram0/disksize; mkswap /dev/zram0 >/dev/null 2>&1 || true; swapon -p 100 /dev/zram0 2>/dev/null || true; fi; echo 100 > /proc/sys/vm/swappiness"
RemainAfterExit=yes
[Install]
WantedBy=multi-user.target
UNIT
  ln -sfn ../gamesboom-zram.service "$STORAGE/.config/system.d/multi-user.target.wants/gamesboom-zram.service"
fi
# Refresh gamelist and flatten new multi-SWF folders before ES starts.
if [ "$(id -u)" = 0 ] && [ -d "$STORAGE/.config" ]; then
  mkdir -p "$STORAGE/.config/system.d/multi-user.target.wants"
  cat > "$STORAGE/.config/system.d/gamesboom-sync.service" <<'UNIT'
[Unit]
Description=Gamesboom Flash gamelist/multi-SWF sync
After=local-fs.target
Before=essway.service
[Service]
Type=oneshot
Environment=GAMESBOOM_ROM_ROOT=/storage/roms
ExecStart=/bin/bash /storage/roms/gamesboom_flash/sync-gamelist.sh
[Install]
WantedBy=multi-user.target
UNIT
  ln -sfn ../gamesboom-sync.service "$STORAGE/.config/system.d/multi-user.target.wants/gamesboom-sync.service"
fi
# 1GB RK3326 ROCKNIX units need swap for Ruffle; the stock image has none.
if [ "$(id -u)" = 0 ] && [ -d "$STORAGE/.config" ]; then
  SWAPFILE="$STORAGE/swapfile"
  if [ ! -f "$SWAPFILE" ]; then
    fallocate -l "${ROCKNIX_SWAP_MB:-2048}M" "$SWAPFILE" 2>/dev/null || dd if=/dev/zero of="$SWAPFILE" bs=1M count="${ROCKNIX_SWAP_MB:-2048}" status=none
    chmod 600 "$SWAPFILE"
    mkswap "$SWAPFILE" >/dev/null 2>&1 || true
  fi
  mkdir -p "$STORAGE/.config/system.d/multi-user.target.wants"
  cat > "$STORAGE/.config/system.d/gamesboom-swap.service" <<'UNIT'
[Unit]
Description=Gamesboom 2GB swapfile for 1GB handheld
After=local-fs.target
Before=essway.service
[Service]
Type=oneshot
ExecStart=/bin/sh -c "test -f /storage/swapfile || fallocate -l 2G /storage/swapfile; chmod 600 /storage/swapfile; mkswap /storage/swapfile >/dev/null; swapon -p 10 /storage/swapfile; echo 80 > /proc/sys/vm/swappiness"
RemainAfterExit=yes
[Install]
WantedBy=multi-user.target
UNIT
  ln -sfn ../gamesboom-swap.service "$STORAGE/.config/system.d/multi-user.target.wants/gamesboom-swap.service"
  if [ "$STORAGE" = "/storage" ]; then
    systemctl daemon-reload 2>/dev/null || true
    systemctl start gamesboom-swap.service 2>/dev/null || true
  fi
fi
if [ ! -e "$CFG" ]; then
  echo "Installed files to $ROOT/gamesboom_flash. ES systems config not found; add the flash system manually." >&2
  exit 1
fi
BACKUP="${CFG}.before-gamesboom_flash"
[ -e "$BACKUP" ] || cp -L "$CFG" "$BACKUP"
# Replace a read-only symlink with a writable copy when needed.
if [ -L "$CFG" ]; then
  DATA=$(cat "$CFG")
  rm -f "$CFG"
  printf '%s' "$DATA" > "$CFG"
fi
if grep -q '<name>flash</name>' "$CFG"; then
  python3 "$ROOT/gamesboom_flash/sync_gamelist.py" "$ROOT" 2>/dev/null || true
  chmod 644 "$ROOT/flash/gamelist.xml" 2>/dev/null || true
  echo "Flash system already present in $CFG; files updated."
  exit 0
fi
TMP=$(mktemp)
awk -v cmd="python3 $ROOT/gamesboom_flash/launch.py --rom-root $ROOT %ROM%" -v root="$ROOT" '
  /<\/systemList>/ && !done {
    print "\t<system>";
    print "\t\t<name>flash</name>";
    print "\t\t<fullname>Gamesboom Flash</fullname>";
    print "\t\t<path>" root "/flash/</path>";
    print "\t\t<extension>.swf .SWF</extension>";
    print "\t\t<command>" cmd "</command>";
    print "\t\t<platform>flash</platform>";
    print "\t\t<theme>flash</theme>";
    print "\t\t<manufacturer>flash</manufacturer>";
    print "\t\t<release>1996</release>";
    print "\t</system>";
    done=1
  }
  {print}
' "$CFG" > "$TMP"
if [ -w "$CFG" ]; then cp "$TMP" "$CFG"; else sudo cp "$TMP" "$CFG"; fi
rm -f "$TMP"
python3 "$ROOT/gamesboom_flash/sync_gamelist.py" "$ROOT" 2>/dev/null || true
chmod 644 "$ROOT/flash/gamelist.xml" 2>/dev/null || true
echo "Added top-level Flash system to $CFG (backup: $BACKUP)."
