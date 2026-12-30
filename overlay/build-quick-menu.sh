#!/bin/bash
# Cross-build quick-menu.so for a glibc-2.30 ARM64 image (ArkOS/ArkOS4Clone).
# Usage: build-quick-menu.sh SYSROOT OUT [CROSS_CC] [SDL_INCLUDE]
set -eu
SYSROOT=${1:?SYSROOT needed for target libc/SDL libs}
OUT=${2:?output path needed}
CROSS=${3:-aarch64-linux-gnu-gcc}
SDL_INC=${4:-/usr/include/SDL2}
SRC=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
STAGE=$(mktemp -d /tmp/jjf-build.XXXXXX)
trap 'rm -rf "$STAGE"' EXIT
"$CROSS" -std=gnu11 -O3 -g0 -mcpu="${GAMESBOOM_CPU:-cortex-a35}" -fPIC -ffunction-sections -fdata-sections -fno-stack-protector \
  -DNGP_FREE_KEYS -DNGP_SESSION_MOUSE -DJJF_STANDARD_SLOTS -I"$SDL_INC" -I"$SRC" \
  -c "$SRC/quick-menu.c" -o "$STAGE/quick-menu.o"
"$CROSS" -shared -nostartfiles -nodefaultlibs -Wl,--build-id=none -Wl,--allow-shlib-undefined \
  -Wl,--sysroot="$SYSROOT" -Wl,--gc-sections "$STAGE/quick-menu.o" \
  "$SYSROOT/usr/lib/aarch64-linux-gnu/libSDL2-2.0.so.0.3200.10" \
  "$SYSROOT/usr/lib/aarch64-linux-gnu/libSDL2_ttf-2.0.so.0.14.1" \
  "$SYSROOT/usr/lib/aarch64-linux-gnu/libdl.so.2" \
  "$SYSROOT/usr/lib/aarch64-linux-gnu/libm.so.6" \
  "$SYSROOT/lib/aarch64-linux-gnu/libpthread.so.0" \
  "$SYSROOT/lib/aarch64-linux-gnu/libc.so.6" -o "$OUT"
# Refuse accidental glibc > 2.30 dependencies.
if readelf -V "$OUT" | grep -o 'GLIBC_[0-9.]*' | sort -Vu | grep -qvE '^GLIBC_2\.(2|3|4|5|6|7|8|9|10|11|12|13|14|15|16|17|18|19|20|21|22|23|24|25|26|27|28|29|30)$'; then
  echo 'quick-menu.so needs a glibc newer than 2.30' >&2; exit 1
fi
