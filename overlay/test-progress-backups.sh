#!/bin/bash
# Isolated progress-BACKUP UI regression. This does NOT test VM save states.
# Requires SDL2 headers/runtime, SDL_ttf runtime, C compiler, python3 and an
# offscreen GLES-capable SDL/Mesa. Never starts Ruffle or takes the display.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
qa=$(mktemp -d)
if [[ ${KEEP_QA:-0} != 1 ]]; then trap 'rm -rf "$qa"' EXIT; fi
read -r -a sdl_cflags <<< "${SDL2_CFLAGS:-$(sdl2-config --cflags)}"
read -r -a sdl_libs <<< "${SDL2_LIBS:-$(sdl2-config --libs)}"
read -r -a ttf_libs <<< "${SDL2_TTF_LIBS:--l:libSDL2_ttf-2.0.so.0}"
flags=(-Wall -Wextra -Werror -O2 "${sdl_cflags[@]}")
libs=("${sdl_libs[@]}" "${ttf_libs[@]}" -ldl -lm)
"${CC:-cc}" "${flags[@]}" -DNGP_FREE_KEYS -DNGP_SESSION_MOUSE -shared -fPIC \
    "$here/quick-menu.c" -o "$qa/quick-menu.so" "${libs[@]}"
for test in test-progress-backup-confirm test-progress-backup-menu test-restore-render test-menu-pages; do
    "${CC:-cc}" "${flags[@]}" "$here/$test.c" -o "$qa/$test" "${libs[@]}"
done
"$qa/test-progress-backup-confirm"
for width in 640 1024; do
    mkdir "$qa/pages-$width"
    "$qa/test-menu-pages" "$width" "$qa/pages-$width"
    for rows in 2 8; do
        scratch=$(mktemp -d "$qa/render.XXXXXX")
        QDIR="$scratch" SNAP_ROWS="$rows" "$qa/test-restore-render" "$width" "$qa/picker-$width-$rows.bmp"
    done
done
scratch=$(mktemp -d "$qa/modal.XXXXXX")
python3 - "$scratch" <<'PY'
import json
import sys
from pathlib import Path
state = Path(sys.argv[1])
for name, created in [('20261126-203548-older', '2026-11-26T20:35:48+0800'),
                      ('20261126-203550-newer', '2026-11-26T20:35:50+0800')]:
    snap = state / 'snapshots' / name
    snap.mkdir(parents=True)
    (snap / 'manifest.json').write_text(json.dumps({'format': 1, 'files': [], 'created': created}))
PY
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy FLASH_SAVES="$here/../shared/flash-saves.py" \
    "$qa/test-progress-backup-menu" "$scratch"
echo "PASS: progress backup UI only; no original games or live saves used"
if [[ ${KEEP_QA:-0} == 1 ]]; then printf 'QA_DIR=%s\n' "$qa"; fi
