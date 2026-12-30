# Gamesboom Flash · gamesboom_flash

**0.2.0-alpha.6** · [中文](README.md) · [Compatibility](compat/results.json) · [Acceptance](docs/acceptance.md) · [Licenses](THIRD_PARTY.md)

Put local `.swf` files in the card's `flash/` folder and open them from the **top-level Flash system** in EmulationStation. Press **FN / Guide** during play for the Gamesboom overlay. No Ports entry and no manual theme/language editing.

## Features

- **24-row remapping** (A/B/X/Y, L1/R1, L2/R2, L3/R3, Select/Start, D-pad and both sticks), 1–3 keyboard/mouse actions per row, per-key hold/toggle turbo, pointer source selection.
- **Single arrow cursor**: `arrowcursor.so` forces SDL's native single-layer arrow and replaces the old crosshair bitmap + GL overlay (no double crosshair).
- **Stick/pointer calibration**: live axes/buttons, deadzone 5–50%, response curve 0.5–2.5× with graph, click target counter.
- **Brightness & volume**: backlight discovery plus a volume row/bar via fixed amixer controls; pressing physical volume keys shows a 1.6s in-game volume bar (waits briefly for the system volume service to avoid double-stepping).
- **Save backups/restore**, **per-game isolation**, **reliable FN/Select+Start exit**, **cleaner immediate UI** (no left accent stripe, no duplicate hints, no fade/slide animation).
- **Automatic Epic theme + Chinese + original Flash hero artwork**: on first card launch, user-owned ES settings are backed up and set to `R36S-theme-epic` / `zh-CN`; `flash` theme folder/poster is added. With passwordless `sudo -n`, the ES flash fullname and boot-art service are installed too.
- **Boot art rotation**: 30 640×480 24-bit BMPs included; `rotate-boot-logo.sh` cycles `/boot/logo.bmp` for the next U-Boot boot (state in `.boot-index`).
- **Stability**: Ruffle gets `MALLOC_ARENA_MAX=2`; every game logs to `gamesboom_flash-data/games/<id>/session.log`. Old `jijibao-flash-data` is migrated automatically. Opening-map freeze still needs real-device log confirmation (not claimed fixed).

## Install

- **ArkOS / ArkOS4Clone (R36S/RK3326)**: release `gamesboom_flash-0.2.0-alpha.6-arkos4clone.zip` (arkos archive identical). Requires the stock top-level Flash system, installed Ruffle Handheld `native_v020/ruffle-native.aarch64`, Python 3.7+, SDL2, SDL2_ttf and a system CJK font. Extract `gamesboom_flash/` into the EASYROMS root; prepared cards just reboot and open the top-level Flash category. On a plain ArkOS card run `gamesboom_flash/install-arkos.sh` once (backs up `/usr/local/bin/flash.sh`). Put SWFs in `flash/`; multifile games in their own folder.
- **ROCKNIX (R36S/RK3326)**: release `gamesboom_flash-0.2.0-alpha.6-rocknix-r36s.zip`; extract under `/storage/roms/` and run `install-rocknix.sh` once. Wayland/Sway environment is preserved; ROCKNIX hardware, boot service and mixer remain candidate.
- **Desktop Linux/Windows/macOS**: retained optional Ruffle Desktop frontend; Linux offscreen probe tested, Windows/macOS portable entries not executed. No in-game overlay there.

## Data & removal

State lives in `<ROMROOT>/gamesboom_flash-data/` (profile, storage, snapshots, session.log). Exit via FN menu or Select+Start (signals only the launched PID). Remove `gamesboom_flash/` and optionally its data folder; restore `.orig` wrapper and `.gamesboom.bak` settings if needed; disable the boot service with `systemctl disable gamesboom-boot-art.service`. No SWF/BIOS/save/font/Ruffle binary is bundled. See `compat/results.json` for separately recorded old-base hardware launch evidence and new build checks.

## Performance

See [docs/performance.md](docs/performance.md): persistent 512 MB zram + 512 MB swap, allocator trimming, Cortex-A35 `-O3` builds, and Arm profiling tools entry point.

## User manual

Chinese installation and usage manual with screenshots: [docs/manual/manual.md](docs/manual/manual.md) (PDF/HTML under `docs/manual/`).
