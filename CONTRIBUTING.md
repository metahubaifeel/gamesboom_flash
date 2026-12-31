# Contributing / 贡献

Start in this repository only. No ROM collections, user profiles, firmware images or credentials are needed; the only bundled third-party executable is the documented, licensed ArkOS player under `player/`. Requirements: Python 3.7+ on devices; use Python 3.10+ on a Linux build host, SDL2 development headers/runtime, Cairo and a C compiler. Cross packaging needs an AArch64 Linux compiler. Code and docs contributed here use the MIT license; do not submit third-party code without notices/provenance.

From the repository root, on a Linux development machine:

    python3 tools/validate.py
    python3 tools/validate.py
    python3 -m unittest discover -s tests -v
    python3 tools/pack.py --out dist/a
    python3 tools/pack.py --out dist/b
    diff -qr dist/a dist/b

Set SDL_INCLUDE if your headers are not under /usr/include/SDL2. Turbo imports only public SDL2 symbols, not glibc; that is not sufficient evidence that the player/display/input work. The real optional renderer test takes your own Ruffle executable, Xvfb, xdotool and ImageMagick:

    xvfb-run -a env LIBGL_ALWAYS_SOFTWARE=1 python3 tests/desktop_smoke.py /path/to/ruffle

To test a desktop from source: python3 desktop.pyw. Never test against real player saves or overwrite an existing port. Use an empty data directory (JJF_STATE) and an original SWF. Unit tests generate their own silent probe. Do not run GUI tests with a real card selected.

## How to contribute

1. Same backend, new path or OS: follow [the adapter contract](docs/adapter.md). For a new display/input/exit ABI, add code and host contract tests, not a platform check in core.
2. Evidence only: submit the compatibility issue template, then a small change to compat/results.json. Include actual runtime hash/version and what failed. No report may say passed based on a build, offscreen frame or compatibility with a different card.
3. Run the checks above. Explain expected rollback, save namespace and which tests weren't possible. UI/language changes should show the 640×480 and 1024×768 cases without game assets.
4. The CI workflow template lives in ci/check.yml; enabling it in GitHub Actions needs a token with workflow permission. Maintainers review source, notices, reproducible package bytes and external user reports. A tag names a launcher release; CI attaches build artifacts only after checks. It does not publish a stable release or deploy anything automatically. Before public release review the archive list and manifests, never publish a parent workspace.

可只提交测试记录或设备配置。请写明测试机型、系统镜像版本、前端、播放器版本、游戏类型、操作和失败点。不要上传 SWF、密钥、存档、完整日志。发布包的 ZIP 可在相同源码与相同输入 ELF 下逐字节复建；跨不同编译器的 ELF 不保证相同。

## Overlay runtime build

`overlay/quick-menu.c` is portable C; build the AArch64 ArkOS/ROCKNIX overlay with an ArkOS sysroot:

    overlay/build-quick-menu.sh /path/to/arkos-root prebuilt/quick-menu.so aarch64-linux-gnu-gcc /path/to/SDL2/include

This links against target SDL2/SDL2_ttf/libdl/libm/libpthread/libc and refuses any requirement newer than GLIBC_2.30. `prebuilt/quick-menu.so` is built from the same source. To test the visual pages on a host with SDL2/SDL2_ttf, compile `overlay/test-menu-pages.c` and pass an output directory.
