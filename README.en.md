# Jijibao Flash

**0.2.0-alpha.1** · [中文](README.md) · [Compatibility](compat/results.json) · [Acceptance](docs/acceptance.md) · [Licenses](THIRD_PARTY.md)

Put local `.swf` games in the card's `flash/` folder, open them from the **top-level Flash system** in EmulationStation, and press **FN / Guide** while playing to open the Jijibao settings overlay. There is no Ports entry and no command line needed to add games.

## In-game FN menu

- **Full remapping**: 24 rows — 10 controller buttons (A/B/X/Y, L1/R1, L2/R2, L3/R3), Select/Start, D-pad four ways, both sticks eight ways. Each physical control can emit 1–3 keyboard keys or mouse left/right; clear or restore defaults.
- **Per-key turbo**: select a binding row and press Y to cycle normal → hold/toggle turbo. Each key repeats its own action; multiple keys can run together; opening the FN menu stops active pulses.
- **Pointer source**: off / left stick / right stick / D-pad. The occupied group only moves the pointer and does not also send its direction keys.
- **Stick calibration and click test**: live left/right axes, D-pad and button indicators, adjustable radial deadzone (5–50%) and response curve (0.5–2.5×) with a curve graph, plus a pointer target that counts configured mouse-left clicks. Save on the home page to apply to this game.
- **Single pointer layer**: no gptokeyb virtual mouse is started; the overlay pointer and `libruffle_cursorfix` provide one cursor layer.
- **Brightness**: discovers `/sys/class/backlight`, adjustable with left/right on the home page while playing.
- **Progress backups/restores**: verified whole-tree save copies per game; restore is confirmed, backs up current saves first and applies before the next launch. This is not a save state.
- **Reliable exit**: menu exit, or Select+Start signalled only to the current Ruffle child; ES returns when it exits.
- **Per-game isolation**: controls, turbo, pointer, deadzone/curve and saves do not leak between games; game files are never modified.

## Systems and installation

### ArkOS / ArkOS4Clone (R36S / RK3326)

Release: `jijibao-flash-0.2.0-alpha.1-arkos4clone.zip` (the `arkos` archive is equivalent).

Requires the stock top-level Flash system, an installed Ruffle Handheld v0.8.36-rc4 native player (`native_v020/ruffle-native.aarch64`, not redistributed here), Python 3.7+, SDL2, SDL2_ttf and a CJK font (ArkOS includes Noto/Droid fonts; no font is bundled). For a prepared card with `flash.sh` already pointing at Jijibao Flash: power off, extract `jijibao-flash/` into the `EASYROMS` root, and put local SWF files in `flash/` (multifile titles in their own subfolder). Reboot and select the game in the top-level **Flash** category. On an unprepared ArkOS card run `jijibao-flash/install-arkos.sh` once (backs up `/usr/local/bin/flash.sh` as `.orig` and points it to this launcher). Other ES systems, games, saves and themes are untouched.

### ROCKNIX (R36S / RK3326)

Release: `jijibao-flash-0.2.0-alpha.1-rocknix-r36s.zip`. Extract `jijibao-flash/` under `/storage/roms/` and run `jijibao-flash/install-rocknix.sh` once; it backs up `es_systems.cfg` and adds the scoped top-level `Flash` system only if absent. `launch.py` keeps the Sway/Wayland environment when running from `/storage/roms`. Same native Ruffle Handheld, Python 3.7+, SDL2/SDL2_ttf and font prerequisites. Games go in `/storage/roms/flash/`.

### Desktop Linux / Windows / macOS

The desktop archive remains the optional Ruffle Desktop frontend: choose a local library and Ruffle executable, review bindings before play, close the player window to exit, and stop unresponsive players. The Linux package was checked under Xvfb with real Ruffle Desktop 0.6.0-stable rendering an original silent probe; Windows/macOS packages are portable entries that have not been run on those systems. Desktop has no FN overlay, turbo or calibration.

## Data, exit and removal

Card data lives in `jijibao-flash-data/` at the ROM root: one directory per game keyed by relative path hash, with `profile`, `storage/`, `snapshots/` and `session.log`. Legacy Ruffle Handheld saves are not migrated automatically; moving/renaming a game changes its ID. Exit via FN menu → Exit game or Select+Start; the read-only watcher signals only the launched player PID. To uninstall, quit the game, remove `jijibao-flash/`; keep or back up and remove `jijibao-flash-data/` separately. Restore `.orig` if the one-time ArkOS wrapper install changed `/usr/local/bin/flash.sh`.

## Boundaries

No SWF, BIOS, save, font, Ruffle binary or commercial game is included. The new FN overlay has not yet completed physical R36S acceptance on this machine; see `compat/results.json` for separately labelled old-base hardware evidence and new build checks. Controllers with a different GUID may need `JJF_GAME_CONTROLLER_CONFIG` overrides. ROCKNIX Wayland on hardware and other CFWs are not yet claimed as certified.
