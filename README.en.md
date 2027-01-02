<p align="center">
  <img src="docs/images/gamesboom-banner.png" alt="Gamesboom Flash — Flash games, back in your pocket" width="100%">
</p>

<p align="center">
  <a href="https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.22"><img alt="Release" src="https://img.shields.io/badge/release-0.4.0--alpha.22-deea7e"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-68756c"></a>
  <a href="compat/results.json"><img alt="Compatibility" src="https://img.shields.io/badge/compatibility-alpha%20testers%20wanted-deea7e"></a>
  <a href="https://github.com/metahubaifeel/gamesboom_flash/issues"><img alt="Issues" src="https://img.shields.io/badge/issues-welcome-68756c"></a>
</p>

<p align="center">
  <a href="README.md">简体中文</a> · <strong>English</strong>
</p>

**Gamesboom Flash** is a **Flash (SWF) game launcher for open-source handhelds**. It does not reimplement Flash and does not rewrite your global controller map: it connects Ruffle Handheld, EmulationStation, and per-game profiles so the SWF games you already legally own have a proper home on your handheld.

> No games, ROMs, saves, or BIOS are bundled. This is an **alpha**: bring a device and a symptom, and we can fix it together.

## What it changes

- **One entry per game**: multi-SWF folders become a single selectable entry, with all resources and saves kept in one place.
- **Per-game controls**: 24 physical controls, each able to send 1–3 keyboard or mouse actions; the default **A = J + left mouse**, with hold/latch turbo modes.
- **Mouse-driven Flash on a gamepad**: left stick, right stick, or D-pad can drive the pointer, with deadzone, response curve, and 50–300% pointer speed.
- **In-game FN console**: press **FN / Guide** without leaving the game. The home view is grouped into **Game / Controls / Device**; the focused row expands and the right pane previews controls, save files, or the value being adjusted.
- **2× / 4× fast-forward (experimental)**: FN → Device cycles game speed, mutes audio and shows a corner arrow badge; resets to 1× each launch and is neither a skip nor a save state. The new player also defaults to 2× MSAA and sleeps when no new frame is due.
- **Backups, not guesswork**: save-folder backups are copied with checksums; restore confirms first and applies before the next launch. It is not a save-state.

## Screens

<p align="center">
  <img src="docs/images/rocknix-131-fn-home.png" width="48%" alt="ROCKNIX device capture: FN menu Game group">
  <img src="docs/images/rocknix-131-fn-controls.png" width="48%" alt="ROCKNIX device capture: Controls with live binding preview">
  <img src="docs/images/rocknix-131-fn-keyboard.png" width="48%" alt="ROCKNIX device capture: keyboard binding editor with J and left mouse selected">
  <img src="docs/images/rocknix-131-fn-pointer.png" width="48%" alt="ROCKNIX device capture: pointer source and speed">
</p>
<p align="center"><sub>Real ROCKNIX / R36S compositor captures at 640×480, driven with synthetic gamepad input.</sub></p>

<p align="center">
  <img src="docs/images/overlay-console-zh.png" width="72%" alt="Host-rendered overlay pages: Game / Controls / Device, bindings and keyboard editor">
</p>
<p align="center"><sub>Host SDL renders of four pages at 640×480.</sub></p>

## Support status

| Target | Status | Notes |
|---|---|---|
| **R36S · ROCKNIX** (RK3326) | Alpha, usable for testers | FN overlay, group switching, keyboard editor, three-action binding and pointer speed exercised on ROCKNIX 20261201 / 640×480. Physical feel and full game compatibility still need reports |
| **R36S · ArkOS4Clone** (RK3326) | Alpha, usable for testers | Earlier device checks and packaging exist; current console UI needs more hardware regression |
| **R36S · ArkOS** (RK3326) | Experimental | Installer is provided; needs an existing Ruffle Handheld runtime on the card |
| **RK3562 devices such as NGP45HT** | Experimental | An existing dArkOS launcher path has been exercised; there is no unified installer ZIP yet. Device adapters welcome |
| **Windows / macOS / Linux desktop** | Usable | Pure Python Tk launcher with official Ruffle Desktop |
| Other handhelds | Unsupported | Start with [the adapter contract](docs/adapter.md) |

See [`compat/results.json`](compat/results.json) for evidence and gaps. **Alpha is not a stability promise**; host renders and build-only checks are not device validation.

## Install

### 1. Pick a package

Open the [v0.4.0-alpha.22 release](https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.22):

| System | Archive |
|---|---|
| R36S · ROCKNIX | `gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip` |
| R36S · ArkOS4Clone | `gamesboom_flash-0.4.0-alpha.22-arkos4clone.zip` |
| R36S · ArkOS | `gamesboom_flash-0.4.0-alpha.22-arkos.zip` |
| Desktop Linux / Windows / macOS | `gamesboom_flash-0.4.0-alpha.22-linux.zip` / `-windows.zip` / `-macos.zip` |
| Source and manifests | `gamesboom_flash-0.4.0-alpha.22-source.zip`, `SHA256SUMS` |

### 2. ROCKNIX (R36S)

On the handheld:

```sh
unzip gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip -d /tmp/gbf
sudo bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sudo systemctl restart essway.service
```

Offline card installation, the `/storage/roms` bind-mount pitfall, and swap notes are in [ROCKNIX notes](docs/rocknix-card.md).

### 3. ArkOS4Clone / ArkOS (R36S)

Power off, remove the card, and extract `gamesboom_flash/` into the **EASYROMS root**, then boot. On a plain ArkOS card, run once:

```sh
sudo bash /roms/gamesboom_flash/install-arkos.sh /roms
sudo systemctl restart emulationstation
```

The player, presets, and FN font fallbacks are included. See [player notes](docs/arkos4clone-player.md).

### 4. Desktop

Extract the archive, install Python 3 and official [Ruffle Desktop](https://ruffle.rs/#downloads), then double-click or run:

- Windows: `Launch.cmd`
- macOS: `Launch.command` (right-click → Open if blocked on first launch)
- Linux: `Launch.sh` (needs `python3-tk`)

### Let an agent install it

Give an agent the repository URL and [`AGENT.md`](AGENT.md). It should identify the system first and choose the matching archive. **Do not apply R36S scripts to an RK3562 or other device.**

## Add your own games

| Kind | Where to put it |
|---|---|
| Single `.swf` | `<ROM>/flash/` (ROCKNIX: `/storage/roms/flash/`) |
| Multi-SWF / asset folder | Drop the **whole folder** into `<ROM>/flash/`; sync turns it into one entry |

Keep relative paths intact; do not use reserved names (`storage`, `config.ron`, `movie.swf`) and do not use symlinks. See [multi-SWF notes](docs/multi-swf.md).

## In-game FN menu

- **FN / Guide**: open or close; **B** returns to the game. Hold **Select + Start** for ~0.7 s to quit the current game and return to EmulationStation.
- **Game**: Resume, Back Up Saves, Restore Saves, Quit.
- **Controls**: Controls, Mouse Pointer, Stick & Pointer Test, Save.
- **Device**: Brightness, Volume, Language.
- **L1 / R1** switches groups and remembers focus; **A** activates; **D-pad / left stick** moves within the group.
- **Save Settings** writes the per-game profile only when you choose it. In the binding editor, **A** adds/removes an action, **X** clears the control, **B** finishes.

## Troubleshooting and contributing

- Please attach the last ~40 lines of `gamesboom_flash-data/games/<hash>/session.log`, the device, OS image version, SoC, display size, and input device name. **Never upload save files or game binaries.**
- Read [`CONTRIBUTING.md`](CONTRIBUTING.md) and [`AGENT.md`](AGENT.md). Add adapters under `adapters/` and evidence under `compat/results.json`; do not claim `hardware` without a real run.
- Docs: [manual PDF](docs/manual/manual.pdf) · [multi-SWF](docs/multi-swf.md) · [ROCKNIX card](docs/rocknix-card.md) · [UI notes](docs/ui.md) · [adapter contract](docs/adapter.md).

## License

Original code and docs are **MIT** (see [LICENSE](LICENSE)). Ruffle, `player/ruffle-native-keys`, OpenMoji attribution, and game-rights boundaries are in [THIRD_PARTY.md](THIRD_PARTY.md). This is an independent project, not official Ruffle, RetroArch, PPSSPP, or EmulationStation software.
