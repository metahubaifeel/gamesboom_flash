# Licenses and distribution boundary

MIT covers this repository's original launcher, overlay menu, arrow-cursor shim, installers, tests and original Flash hero artwork/theme XML. Overlay sources in `overlay/` derive from the author's earlier Gamesboom/NGP Flash work and are contributed under MIT. SDL2 (zlib), SDL2_ttf, FreeType, Tk, Python and system fonts are host dependencies and are not bundled.

* Ruffle Desktop: https://github.com/ruffle-rs/ruffle — MIT OR Apache-2.0 upstream. Users supply a trusted build; no Ruffle binary/logo is redistributed here.
* Ruffle Handheld: https://github.com/SilverPsychoo/Ruffle-Handheld — the inspected v0.8.36-rc4 wrapper labels itself MIT and attributes Ruffle / ruffle4consoles to their authors. The package references an installed native player; no upstream executable, firmware, BIOS or PortMaster helper is bundled. The old crosshair `libruffle_cursorfix` is not used by the new launcher.
* Boot art in `boot/` and the Epic theme/modified ES configuration are user/card-local assets; `R36S-theme-epic` is a third-party theme (see its own README/license, CC BY-NC-SA 4.0 as noted by its author). This repository only ships the small `theme/epic/flash/theme.xml` and the user-supplied original Flash hero artwork `poster.jpg`; the installer copies controller art from the user's already-installed theme at runtime. Users are responsible for complying with theme/art licenses.
* SWFs, accompanying assets and player saves remain their owners' material. No games or recordings are included; tests generate a minimal original silent probe in a temporary directory. Gamesboom Flash is an independent launcher, not an official Ruffle/RetroArch/PPSSPP project.

* Flash controller artwork (`theme/epic/controller.png`) composed from OpenMoji color PNGs (keyboard U+2328, mouse U+1F5B1, gamepad U+1F3AE), OpenMoji CC BY-SA 4.0 — https://openmoji.org/ and https://github.com/hfg-gmuend/openmoji. Attribute OpenMoji when redistributing the composed icon.
