#!/bin/bash
# Optional one-time installation for an existing ArkOS/ArkOS4Clone card.
# Existing game folders, saves and per-game profiles are never overwritten.
set -eu
ROOT=${1:-/roms}
SRC=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
DEST="$ROOT/gamesboom_flash"
mkdir -p "$DEST"
if [ "$SRC" != "$DEST" ]; then
  cp -a "$SRC/." "$DEST/"
fi
if [ "$ROOT" != "/storage/roms" ]; then
  TMP=$(mktemp)
  cat >"$TMP" <<EOF
#!/bin/bash
exec python3 "$ROOT/gamesboom_flash/launch.py" --rom-root "$ROOT" "\$1"
EOF
  chmod 755 "$TMP"
  if [ -w /usr/local/bin/flash.sh ]; then
    [ -f /usr/local/bin/flash.sh.orig ] || cp -a /usr/local/bin/flash.sh /usr/local/bin/flash.sh.orig
    cp "$TMP" /usr/local/bin/flash.sh
  else
    echo "Installed launcher files. To make ES Flash use it, run once:"
    echo "  sudo cp /usr/local/bin/flash.sh /usr/local/bin/flash.sh.orig 2>/dev/null || true"
    echo "  sudo install -m755 $TMP /usr/local/bin/flash.sh"
  fi
  rm -f "$TMP"
fi
