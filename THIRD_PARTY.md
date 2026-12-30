# Licenses and distribution boundary

MIT covers this repository's original launcher, overlay menu, adapters, tests and documentation. The overlay sources in `overlay/` (quick-menu.c, free-keys.h, session-mouse.h, menu-stick.h, menu-theme.h, keyboard-grid.h, system-taps.h and the profile/save helpers) are from the author's earlier Jijibao/NGP Flash work and are contributed here under MIT. The optional host turbo module and build helpers use public SDL2 ABI/headers; SDL2 (zlib), SDL2_ttf, FreeType, Cairo, Tk, Python and system fonts are host dependencies, not bundled.

* Ruffle Desktop: https://github.com/ruffle-rs/ruffle — MIT OR Apache-2.0 for upstream project code. Users supply a trusted platform build. No Ruffle binary or logo is distributed here.
* Ruffle Handheld: https://github.com/SilverPsychoo/Ruffle-Handheld — the inspected v0.8.36-rc4 package labels its own wrapper MIT and attributes Ruffle / ruffle4consoles to their authors. The portable package **references** an installed native player; it does not bundle or relicense that executable, upstream launch scripts, firmware, BIOS, fonts or PortMaster helpers. `libruffle_cursorfix` is used only from an installed player runtime when present.
* SWFs, neighbouring assets and player saves remain their owners' material. No games or recordings are included in releases or tests; tests generate a minimal original, silent geometry probe in a temporary directory.
* Jijibao Flash is an independent launcher, not an official Ruffle, RetroArch or PPSSPP project.
