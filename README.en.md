# Gamesboom Flash · gamesboom_flash

[![Release](https://img.shields.io/github/v/release/metahubaifeel/gamesboom_flash?include_prereleases&label=release)](https://github.com/metahubaifeel/gamesboom_flash/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-5ee7c3)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-R36S%20%7C%20Windows%20%7C%20macOS%20%7C%20Linux-5ee7c3)](#installation)
[![i18n](https://img.shields.io/badge/i18n-zh--CN%20%7C%20en--US-5ee7c3)](docs/i18n.md)

[简体中文](README.md) | English

**One launcher for local Flash (SWF) games on R36S handhelds and Windows / macOS / Linux desktops.**  
No flashing, no global input remapping, no bundled games; one project provides the top-level handheld Flash entry, the in-game FN menu and the desktop launcher.

[Download 0.4.0-alpha.6](https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.6) · [Illustrated manual PDF](https://github.com/metahubaifeel/gamesboom_flash/releases/download/v0.4.0-alpha.6/manual.pdf) · [Web manual](docs/manual/index.html) · [Compatibility records](compat/results.json) · [UI design notes](docs/ui.md) · [i18n notes](docs/i18n.md)

## Project scope

- Handheld: launches from the top-level EmulationStation **Gamesboom Flash** system; **FN / Guide** opens a console-style in-game menu for controls, turbo, mouse pointer, stick deadzone/curve, brightness, volume, file backups and reliable exit.
- Desktop: pure standard-library Tk launcher; auto-detects Ruffle Desktop, manages the game library, per-game bindings/turbo and file backups.
- It never changes global input mappings and never bundles SWF/ROM files, saves, BIOS or fonts; Handheld packages include the licensed keyboard-capable `player/ruffle-native-keys` (see [player notes](docs/arkos4clone-player.md)).

## Current status and real evidence

Current version: **0.4.0-alpha.6** (pre-release, ROCKNIX FN font/mapping, swap and multi-SWF fixes). Agents start with [`AGENT.md`](AGENT.md). Evidence levels are kept separate; unverified hardware paths are not marked as passing.

| Area | Current status | Evidence |
|---|---|---|
| Top-level ES Flash entry on handheld | Verified on device: boots straight into **Gamesboom Flash**; theme poster, OpenMoji keyboard/mouse/gamepad art and 9-game list visible | Device screenshot `docs/images/es-flash.png` |
| In-game FN menu UI (0.4.0) | Design tokens, reusable components, page motion and zh/en locales; built and deployed to the ArkOS4Clone test device; session.log confirms new `quick-menu.so` and 1x cursor load | Actual renders, host tests, device load log; **physical gamepad feel still needs user confirmation** |
| “Resume game” returning to ES crash | Root cause found: menu exit closed a second font after `TTF_Quit()`, causing `player exit=-11` SIGSEGV; close order fixed and documented | Device `session.log` + code fix; waiting for device confirmation |
| Launcher UI (`handheld.py` / SDL+Cairo) | Redesigned: home, library, detail/actions, controls/turbo, controller test, backups/restore, pre-launch check, loading, error, exit confirm, English/Chinese switch | Real renders from the same runtime code at 640×480 and 1024×768 |
| Desktop launcher UI (`desktop.pyw` / Tk) | Redesigned: home, library, detail, controls/turbo, restore confirm, pre-launch prompt, loading, error prompt | Actual Tk window captures under Xvfb; Python compile check |
| Ruffle Desktop player | Core invocation unchanged; earlier Linux Xvfb smoke test confirmed real Ruffle rendering | `tests/desktop_smoke.py` (needs local Ruffle) |
| All-device stability | Not claimed; some targets only have build/host-render evidence | See `compat/results.json` |

## Installation

| Your system | Package | Requirements | How to start |
|---|---|---|---|
| **Windows 10/11** | `gamesboom_flash-*-windows.zip` from [the 0.4.0-alpha.3 release](https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.3) | Python 3 (tick Add python.exe to PATH) + official [Ruffle Desktop](https://ruffle.rs/#downloads) | Extract → double-click **`Launch.cmd`** → choose library → open details → play |
| **macOS** | `gamesboom_flash-*-macos.zip` | Python 3 + Ruffle Desktop | Extract → double-click **`Launch.command`** (right-click Open if blocked on first run) |
| **Linux** | `gamesboom_flash-*-linux.zip` | `python3-tk` (Ubuntu/Debian: `sudo apt install python3-tk`) + Ruffle Desktop | Extract → run **`Launch.sh`** |
| **R36S · ArkOS4Clone / ArkOS** | `gamesboom_flash-*-arkos4clone.zip` or `-arkos.zip` | Existing Ruffle Handheld directory on card (package now includes `player/ruffle-native-keys`) | Power off, remove card, extract `gamesboom_flash/` into the **EASYROMS root**; on a plain ArkOS card run `gamesboom_flash/install-arkos.sh` once; boot and open **Gamesboom Flash** |
| **R36S · ROCKNIX** | `gamesboom_flash-*-rocknix-r36s.zip` | No preinstalled player required (bundled Ruffle Handheld runtime + patched player) | Follow [ROCKNIX notes](docs/rocknix-card.md): for offline cards run `ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE bash gamesboom_flash/install-rocknix.sh`; do not write only the underlying `/storage/roms` |
| Android / iOS / other handhelds | Not provided | — | Not adapted; contribute via [adapter notes](docs/adapter.md) |

First desktop run: install Python 3 and Ruffle Desktop, extract and start the launcher. Ruffle is auto-detected from common paths; if not found, select it from the **Ruffle Player** card on Home. Open **Game Library**, choose your SWF folder, inspect the selected game and controls, then start through the pre-launch check. Closing the Ruffle window returns to the launcher. The desktop build has no handheld FN overlay.

### Adding games: drag & drop / SSH

**Single-file and multi-file rule:** put a single `game.swf` directly in `EASYROMS/flash/`. For a multi-file game, keep its original folder under `EASYROMS/flash/` and keep the main SWF and all resources together (for example `LegoFighter/main.swf`). Do not use `storage`, `config.ron` or `movie.swf` as game folder/filename.

**Option A · Download on a PC and drag:** download the `.swf` (extract multi-file packs first) → power off and insert the card via a reader → open `EASYROMS\flash` → drag a single file into the root or drag the **whole folder** for a multi-file game → eject safely → boot the handheld. `sync-gamelist.sh` refreshes the list automatically on boot.

<img src="docs/images/add-games-drag-drop.png" width="640" alt="Drag downloaded SWF files or an entire game folder into the EASYROMS/flash folder on the card">

**Option B · SSH upload or download on the handheld:** connect the handheld and PC to the same Wi-Fi and enable ArkOS SSH / Remote Services. The default user is `ark`; change the password with `passwd` after receiving the card.

```sh
# Upload from PC (single file / whole folder)
scp "game.swf" ark@<handheld-ip>:/roms/flash/
scp -r "MultiFileGame" ark@<handheld-ip>:/roms/flash/

# Or log in and download SWF/zip directly; validates and refreshes gamelist
ssh ark@<handheld-ip>
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.swf"
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.zip" --name "My Game"
```

`add_game.py` checks the SWF header, refuses to overwrite existing files, rejects zip path traversal and refreshes `gamelist.xml`. You can also run `/roms/gamesboom_flash/sync-gamelist.sh` and restart EmulationStation manually.

## Supported devices

| Target | Status | Notes |
|---|---|---|
| R36S · ArkOS4Clone 20261008 | On-device ES Flash entry, theme and game list verified; 0.4.0 UI, motion and 1x cursor deployed and confirmed loaded | Main development target; RK3326, 1GB RAM, zram + swap configured |
| R36S · ArkOS | Adapter and installer provided; not verified to the same hardware level | Requires existing Ruffle Handheld player |
| R36S · ROCKNIX | Adapter and installer provided; Sway/Wayland environment preserved | New UI not verified on this card in this round |
| Windows 10/11 desktop | UI and Python compile checks pass; Ruffle Desktop path auto-detection | Real Windows Ruffle playback not run in this change |
| macOS desktop | Shares `desktop.pyw`; not run on real macOS | Requires Python 3 + Ruffle Desktop |
| Linux desktop | UI rendered under Xvfb; Ruffle Desktop smoke-test workflow retained | Requires `python3-tk` |
| Android / iOS / other handhelds | Not supported | Needs new frontend/player adapter; see issue templates |

## Real device and UI screenshots

All screenshots below come from **actual running code**: in-game menu pages from the current `quick-menu.c` software renderer, launcher pages from `handheld.py` SDL/Cairo rendering, desktop pages from a real Tk window under Xvfb. They are not design mockups or composites.

### Real device

<p>
<img src="docs/images/es-flash.png" width="48%" alt="R36S EmulationStation top-level Gamesboom Flash with 9 games available">
<img src="docs/images/real-game.png" width="48%" alt="Kingdom Rush running on a real R36S">
</p>

### Before and after: in-game FN menu

<img src="docs/images/ui-before-after.png" width="100%" alt="Old in-game menu before redesign next to the 0.3.0 OLED console-style UI">

### In-game FN menu (640×480; scales to 1024×768; Chinese and English)

<p>
<img src="docs/images/ui-overlay-home-zh.png" width="48%" alt="In-game menu home: left navigation and right details">
<img src="docs/images/ui-overlay-controls-zh.png" width="48%" alt="Controls page">
<img src="docs/images/ui-overlay-pointer-zh.png" width="48%" alt="Mouse pointer source page">
<img src="docs/images/ui-overlay-pointer-en.png" width="48%" alt="Mouse pointer source page in English">
<img src="docs/images/ui-overlay-stick-test-zh.png" width="48%" alt="Stick and controller test page">
<img src="docs/images/ui-overlay-key-picker-zh.png" width="48%" alt="Keyboard key picker page">
<img src="docs/images/ui-overlay-restore-confirm-zh.png" width="48%" alt="Restore confirmation dialog">
<img src="docs/images/ui-overlay-home-en.png" width="48%" alt="In-game menu in English">
<img src="docs/images/ui-overlay-home-1024.png" width="48%" alt="In-game menu scaled to 1024×768">
</p>

### Launcher UI (SDL/Cairo, 640×480 and 1024×768)

<p>
<img src="docs/images/ui-launcher-home-zh.png" width="48%" alt="Launcher home">
<img src="docs/images/ui-launcher-library-zh.png" width="48%" alt="Game library list">
<img src="docs/images/ui-launcher-game-zh.png" width="48%" alt="Game details and actions">
<img src="docs/images/ui-launcher-controls-zh.png" width="48%" alt="Controls and turbo settings">
<img src="docs/images/ui-launcher-controller-test-zh.png" width="48%" alt="Controller test page">
<img src="docs/images/ui-launcher-before-launch-zh.png" width="48%" alt="Before-launch check">
<img src="docs/images/ui-launcher-restore-confirm-zh.png" width="48%" alt="Restore confirmation dialog">
<img src="docs/images/ui-launcher-error-zh.png" width="48%" alt="Error dialog">
<img src="docs/images/ui-launcher-home-en.png" width="48%" alt="Launcher home in English">
<img src="docs/images/ui-launcher-controls-en.png" width="48%" alt="Launcher controls and turbo in English">
<img src="docs/images/ui-launcher-home-1024.png" width="48%" alt="Launcher at 1024×768">
</p>

### Desktop launcher (Windows / macOS / Linux, 1024×768)

<p>
<img src="docs/images/ui-desktop-home-zh.png" width="48%" alt="Desktop launcher home">
<img src="docs/images/ui-desktop-library-zh.png" width="48%" alt="Desktop game library">
<img src="docs/images/ui-desktop-game-zh.png" width="48%" alt="Desktop game details">
<img src="docs/images/ui-desktop-controls-zh.png" width="48%" alt="Desktop controls and turbo">
<img src="docs/images/ui-desktop-before-launch-zh.png" width="48%" alt="Desktop before-launch check">
<img src="docs/images/ui-desktop-restore-confirm-zh.png" width="48%" alt="Desktop restore confirmation">
</p>

## Button guide

### In-game FN menu on handheld

- Press **FN / Guide** in game to open the menu; **D-pad / left stick** moves; **A** confirms; **B** goes back or resumes; **FN** closes back to the game.
- Hold **Select + Start** (R36S key codes 704/705) for about 0.7 s to exit the game and return to EmulationStation.
- Home: Controls, Stick & Pointer Test, Mouse Pointer, Brightness (Left/Right), Volume (Left/Right ±5%), Back Up Saves, Restore Saves, Language (English / Chinese), Save Settings, Resume Game, Quit Game. Quit defaults to Cancel; dangerous actions use red confirmation.
- **Controls**: 24 rows (A/B/X/Y, L1/R1, L2/R2, L3/R3, Select/Start, D-pad and left/right stick directions). **A** opens the visual key/action picker; each control can combine 1–3 keyboard keys or mouse left/right buttons. **Y** cycles turbo (off → hold → latch), **X** restores defaults; choose **Save Settings** on Home to persist this game's profile.
- **Mouse Pointer**: none / left stick / right stick / D-pad; one native arrow cursor.
- **Stick & Pointer Test**: live left/right axis values and buttons; D-pad Left/Right adjusts deadzone (5–50%), Up/Down adjusts curve (0.50–2.50×); move the pointer to the target and click Mouse L to count hits.
- **Backup / Restore**: copies and verifies the whole save tree; restore backs up current saves first and applies on the next launch; it is not a save state.
- **Volume / Brightness**: hardware volume keys show an eased bottom volume bar; brightness applies immediately.
- Changes are stored per game when you choose **Save Settings** on Home; saves and profiles are isolated per game.

### Desktop launcher

- Keyboard: arrows move, **Enter / Space** confirms, **Esc / Backspace** goes back; mouse clicks cards, lists and buttons. Destructive dialogs default to Cancel; exiting asks for confirmation.
- In game, the mouse uses the system cursor; closing the Ruffle window returns to the launcher.

## Compatibility

Full per-item records and evidence levels are in [compat/results.json](compat/results.json). `build-only` means code builds/compiles, `offscreen` means host rendering/tests pass, and `hardware` means accepted on a physical device. Items without `hardware` evidence are not called stable. The Ruffle Handheld native `native_v020` and multi-file builds are pinned by SHA-256; ArkOS/ArkOS4Clone packages additionally include the licensed `player/ruffle-native-keys`, see [player notes](docs/arkos4clone-player.md).

Test commands:

```sh
python3 tools/validate.py
SDL_VIDEODRIVER=dummy python3 -m unittest discover -s tests -v
# Render overlay screenshots (host SDL2/SDL2_ttf and Noto CJK required)
cc -std=gnu11 -O2 -Ioverlay overlay/test-menu-pages.c ... -o /tmp/test-menu-pages
/tmp/test-menu-pages 640 /tmp/out
```

## Contributing

Contributions for device adapters, compatibility records, translations and UI/interaction fixes are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) and use the issue/PR templates:

- Never submit games, ROMs, saves, BIOS or fonts; only licensed handheld compatibility players under `player/` with checksum and provenance.
- Add device support only through `adapters/` and `compat/results.json`, and state the environment, commands and evidence level in the PR.
- New UI must reuse `overlay/ui-kit.h` (handheld overlay) or `ui_kit.py` (Python launcher) tokens and components instead of inventing another colour/radius/spacing set.

## License

MIT, see [LICENSE](LICENSE). Third-party assets and boundaries are listed in [THIRD_PARTY.md](THIRD_PARTY.md): OpenMoji icons are CC BY-SA 4.0; the Epic theme follows its original licence. This project is not an official Ruffle, RetroArch, PPSSPP or EmulationStation project.
