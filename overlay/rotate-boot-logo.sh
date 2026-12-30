#!/bin/bash
# Rotate the ArkOS/ArkOS4Clone U-Boot logo for the NEXT boot.
set -eu
ROOT=${GAMESBOOM_ROM_ROOT:-/roms}
DIR="$ROOT/gamesboom_flash/boot"
STATE="$ROOT/gamesboom_flash/.boot-index"
BOOTDIR=${GAMESBOOM_BOOTDIR:-/boot}
if [ -z "${GAMESBOOM_BOOTDIR:-}" ] && [ ! -f "$BOOTDIR/logo.bmp" ]; then
    for d in /boot /media/*/BOOT /mnt/BOOT; do
        if [ -f "$d/logo.bmp" ]; then BOOTDIR="$d"; break; fi
    done
fi
[ -f "$BOOTDIR/logo.bmp" ] || exit 0
mapfile -t files < <(find "$DIR" -maxdepth 1 -name 'boot-*.bmp' -type f 2>/dev/null | sort)
n=${#files[@]}
[ "$n" -gt 0 ] || exit 0
if [ -f "$STATE" ]; then idx=$(cat "$STATE" 2>/dev/null || echo 0); else idx=$((n-1)); fi
case "$idx" in ''|*[!0-9]*) idx=$((n-1));; esac
idx=$(( (idx + 1) % n ))
cp -f "${files[$idx]}" "$BOOTDIR/logo.bmp.tmp"
sync
mv -f "$BOOTDIR/logo.bmp.tmp" "$BOOTDIR/logo.bmp"
printf '%s\n' "$idx" > "$STATE" 2>/dev/null || true
sync
