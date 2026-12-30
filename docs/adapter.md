# Device adapter contract (0.2)

The handheld product uses three layers: a top-level ES `flash` system selects one local SWF; `launch.py` resolves the device player, profile and state directories; `quick-menu.so` owns in-game input/menu/pointer on top of the player's `SDL_PollEvent`. No Ports script is required for the handheld package.

## Paths and targets

- ArkOS/ArkOS4Clone ROM root `/roms`; ROCKNIX `/storage/roms`. `launch.py` resolves the SWF only inside `ROMROOT/flash`; path traversal and non-SWF files are rejected.
- Per-game identity is SHA-256 of the stored relative path. State is `<ROMROOT>/gamesboom_flash-data/games/<id>/` with `profile`, `storage`, `snapshots`, `session.log`. Locks are kernel advisory locks held for the session.
- The native Ruffle Handheld player is discovered under `ports/rufflehandheld/runtime/core/...` or `gamesboom_flash/player`; `JJF_PLAYER`, `JJF_CURSORFIX`, `JJF_STATE`, `JJF_GAME_CONTROLLER_CONFIG` and `JJF_SDL_VIDEODRIVER` are explicit test/service overrides.
- ArkOS uses KMSDRM; ROCKNIX under Sway keeps `WAYLAND_DISPLAY` and selects Wayland. Controllers are mapped in a session-local `SDL_GAMECONTROLLERCONFIG` row (GO-Super Gamepad known layout; paddle2/paddle3 represent L2/R2). No host controller configuration is modified.
- A new system/frontend should add an installer that backs up and atomically edits only its own scoped `flash` system, plus an evidence record in `compat/results.json`. New player ABIs need tests and an explained contract; do not claim support from a file copy alone.

## Input, menu and exit

The overlay intercepts SDL controller events, turns mapped physical buttons into keyboard/mouse events for the Flash player, and draws the FN/Guide menu on the current GL window without grabbing DRM. It uses 24 binding rows (10 digital buttons, Select/Start, D-pad and stick directions), up to three actions per row, per-key hold/toggle turbo, radial deadzone/response curve, pointer source selection and brightness discovery. A a single native arrow cursor (`arrowcursor.so`) is used; no gptokeyb or crosshair GL overlay runs. `flash-quit-watch` is read-only on evdev and signals only the launched PID on Select+Start. Save backups are file copies, not emulator save states.
