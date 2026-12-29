#!/bin/sh
# Build on Linux or with CC pointing to an aarch64 Linux cross-compiler.
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
: "${SDL_INCLUDE:=/usr/include/SDL2}"
"${CC:-cc}" -std=c99 -O2 -Wall -Wextra -Werror -shared -fPIC -nostdlib -fno-stack-protector -Wl,--build-id=none -I"$SDL_INCLUDE" -o build/turbo.so native/turbo.c
# This module deliberately imports only symbols provided by its host's SDL2.
if nm -u build/turbo.so | awk '{print $NF}' | grep -v '^SDL_'; then exit 1; fi
