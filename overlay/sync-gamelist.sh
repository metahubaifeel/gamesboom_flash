#!/bin/bash
# Refresh ES game lists from the card folders; safe to run before ES starts.
set -eu
ROOT="${GAMESBOOM_ROM_ROOT:-/roms}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
exec python3 "$HERE/sync_gamelist.py" "$ROOT"
