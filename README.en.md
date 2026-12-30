# Gamesboom Flash · gamesboom_flash

Play local Flash (`.swf`) games on **Windows, macOS, Linux** or an **R36S** handheld. No flashing, no system-wide input changes, no bundled games or Ruffle binaries.

[Download latest](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) · [Illustrated manual (PDF)](https://github.com/metahubaifeel/gamesboom_flash/releases/download/v0.2.0-alpha.8/manual.pdf) · [Manual HTML](docs/manual/index.html) · [中文](README.md) · [Performance](docs/performance.md)

![Gamesboom Flash in-game menu](docs/manual/images/menu-home.png)

## 30-second quick start by OS

| Your system | Download | Prerequisites | Start without a terminal |
|---|---|---|---|
| **Windows 10/11** | `gamesboom_flash-windows.zip` | [Python 3](https://www.python.org/downloads/) (Add python.exe to PATH) + [Ruffle Desktop](https://ruffle.rs/#downloads) | Unzip → double-click **`Launch.cmd`** → choose your SWF folder → Play |
| **macOS** | `gamesboom_flash-macos.zip` | Python 3 + Ruffle Desktop | Unzip → double-click **`Launch.command`** (right-click Open if blocked) → choose folder/Ruffle → Play |
| **Linux** | `gamesboom_flash-linux.zip` | `python3-tk` + Ruffle Desktop | Unzip → run **`Launch.sh`** → choose folder/Ruffle → Play |
| **R36S · ArkOS4Clone / ArkOS** | `gamesboom_flash-arkos4clone.zip` | Installed Ruffle Handheld native player | Extract `gamesboom_flash/` into EASYROMS root → open top-level **Gamesboom Flash** on the handheld |
| **R36S · ROCKNIX** | `gamesboom_flash-rocknix-r36s.zip` | Installed Ruffle Handheld native player | Extract under `/storage/roms/`, run `gamesboom_flash/install-rocknix.sh` once |
| Android / iOS / other handhelds | Not yet supported | — | See [adapter contract](docs/adapter.md); contributions welcome |

The desktop launcher auto-detects common Ruffle install paths; otherwise click Player and choose `ruffle.exe` / `Ruffle.app` / `ruffle`. No games are bundled. Use your own legally obtained `.swf` files.

## Flash files: single vs multi-file

- **Single-file Flash**: put `game.swf` directly in `EASYROMS/flash/`.
- **Multi-file Flash**: create a folder under `EASYROMS/flash/` and copy the main SWF plus ALL sibling assets (XML/audio/images/other SWFs) keeping the original structure. In EmulationStation choose the main file (`main.swf` / `root.swf`). Do not copy only the main SWF, split resource folders, use reserved names (`storage`, `config.ron`, `movie.swf`) or symlinks.

Example on the card: single-file `死神VS火影2.6.swf`, `街头霸王II.swf`, `双人旋转赛车.swf`; multi-file `乐高格斗忍者/main.swf` + `AchieveDisplay.swf`. See the manual section 3.1 and `EASYROMS/flash/放游戏说明.txt`.

## Add games: drag & drop or SSH

**Drag & drop:** download the SWF on your PC, power off and remove the card, open `EASYROMS/flash`, drag the single SWF or the whole multi-file folder in, eject safely, boot the handheld. Flash is the first system and the list refreshes on boot.

**SSH:** enable ArkOS SSH/Remote Services, then from PowerShell/terminal:

```sh
scp "game.swf" ark@<handheld-ip>:/roms/flash/
scp -r "multi-file-game-folder" ark@<handheld-ip>:/roms/flash/
```

Or log in and download directly on the handheld:

```sh
ssh ark@<handheld-ip>
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.swf"
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.zip" --name "My Game"
```

Change the default password with `passwd`. Reboot after adding; `sync-gamelist.sh` runs before EmulationStation starts.

## In-game FN menu

Press **FN / Guide** during play: A confirm, B back, FN close. Left list + right detail panel; 24 binding rows, per-key hold/toggle turbo, pointer source (none/left/right/dpad), single native arrow cursor, stick deadzone/curve/click test, continuous brightness and volume sliders (plus in-game volume OSD on hardware volume keys), verified progress backups/restore, per-game settings, reliable exit.

## Repository layout

- `overlay/` — handheld launcher + in-game menu sources/helpers/tests
- `desktop.pyw`, `core.py`, `backends.py` — portable desktop app (Tk)
- `boot/`, `theme/` — boot art and Flash hero theme art
- `docs/manual/` — illustrated manual (Markdown/HTML/PDF)
- `adapters/`, `tests/`, `tools/` — device adapters, reproducible packaging, checks

MIT licensed; see [THIRD_PARTY.md](THIRD_PARTY.md). Not official Ruffle/RetroArch/PPSSPP software.
