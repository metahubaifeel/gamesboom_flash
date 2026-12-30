#!/bin/sh
set -eu
cd "$(dirname "$0")/gamesboom_flash"
export PYTHONDONTWRITEBYTECODE=1
status="${JJF_STATE:-../../gamesboom_flash-data}/launcher-error.txt"
mkdir -p "$(dirname "$status")"
if python3 handheld.py arkos4clone 2>"$status"; then rm -f "$status"; else exit 1; fi
