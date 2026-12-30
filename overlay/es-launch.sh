#!/bin/bash
# Top-level ES "Flash" system bridge. Never touches ES config, input maps or games.
set -eu
ROOT="${JJF_ROM_ROOT:-}"
SWF=""
args=("$@")
i=0
while [ "$i" -lt "${#args[@]}" ]; do
    arg="${args[$i]}"
    case "$arg" in
        --rom-root) i=$((i+1)); [ "$i" -lt "${#args[@]}" ] && ROOT="${args[$i]}" ;;
        *.swf|*.SWF) SWF="$arg" ;;
    esac
    i=$((i+1))
done
if [ -z "$ROOT" ]; then
    SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" 2>/dev/null && pwd -P)
    # bridge lives at <rom-root>/ports/rufflehandheld/runtime/es-launch.sh on ArkOS
    maybe=$(CDPATH= cd -- "$SCRIPT_DIR/../../.." 2>/dev/null && pwd -P || true)
    if [ -n "$maybe" ] && [ -d "$maybe/gamesboom_flash" ]; then ROOT="$maybe"; fi
fi
if [ -z "$ROOT" ] && [ -d /roms ]; then ROOT=/roms; fi
if [ -z "$ROOT" ] && [ -d /storage/roms ]; then ROOT=/storage/roms; fi
[ -n "$ROOT" ] && [ -d "$ROOT/gamesboom_flash" ] || { echo 'Gamesboom Flash runtime missing' >&2; exit 2; }
[ -n "$SWF" ] && [ -f "$SWF" ] || { echo 'No existing SWF received' >&2; exit 2; }
exec python3 "$ROOT/gamesboom_flash/launch.py" --rom-root "$ROOT" "$SWF"
