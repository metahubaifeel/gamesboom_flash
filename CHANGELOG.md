# Changelog

All notable changes to Gamesboom Flash are documented here. Versions follow
[Semantic Versioning](https://semver.org/) with pre-release identifiers.

## [0.4.0-alpha.22] - 2027-01-02

### Added

- Session-only 2×/4× fast-forward on the Device tab of the native FN menu,
  with a persistent corner arrow badge while active and audio output muted
  while the mixer keeps consuming. The launcher enables it only for the new
  `player/ruffle-native-turbo`; `ruffle-native-keys` and stock players stay as
  explicit fallbacks without the feature.
- New `ruffle-native-turbo` AArch64 player (GLIBC ≤ 2.30) with keyboard event
  forwarding, menu clock reset (`GBRS`), fast-forward file polling with
  validation, default 2× MSAA and a short 2 ms idle sleep when no frame is
  presented. Source parser and host tests: `native/fast_forward.rs`,
  `overlay/test-menu-pages.c`, `tests/test_launcher.py`.

### Fixed / measured in an isolated trial

- RK3326 ROCKNIX title-screen trial with dummy audio and a virtual controller:
  menu opened, Device → Fast-forward → 2× closed and produced
  `[fast-forward] 2x` / `audio muted` plus the compositor badge. An 8-second
  average CPU window measured 100% on the earlier High build and 59.7% at
  Medium with the idle sleep; not a single-variable benchmark or a combat FPS
  claim.
- A tried 1× MSAA setting rendered a blank frame with a visible cursor on the
  Wayland test unit and is deliberately not offered. Physical controls and
  long sessions on ArkOS4Clone/NGP45HT remain unverified.
- The isolated trial installed the final player/menu/launcher onto the
  ROCKNIX `.131` test card with backups under
  `/storage/.cache/gamesboom-ui-backups/`; existing games, profiles and saves
  were not replaced.

### Documentation

- Added `docs/fast-forward.md`, updated player notes, manual, feature lists
  and the release asset manifest. Promoted the project in `r36s.space`,
  `r36s.store`, `jjb.gamesboom.shop` and `ethanyeang.me` with labelled
  device captures and evidence boundaries.

## [0.4.0-alpha.21] - 2027-01-02

### Changed

- Replaced the decorative alpha.20 menu refresh with a console-style
  interaction redesign: three home groups (Game / Controls / Device), an
  expanding focused row with a contextual preview, and L1/R1 group switching
  that remembers focus. The 11-item flat list is gone.
- Mouse pointer source is now a four-row selector with a stick/D-pad sketch;
  pointer speed remains on the same page. Unified controls list shows all
  three simultaneous actions per control; keyboard editor marks assigned keys
  with fill + check, separate from navigation focus.
- Removed the blocking whole-page fade/zoom compositor. Home focus expansion is
  event-driven, interruptible, and respects reduced motion.

### Fixed

- Default profile now seeds physical A as `J + mouse_left` when
  `NGP_FREE_KEYS` + `NGP_SESSION_MOUSE` are enabled, matching the documented
  default without altering intentional per-game profiles.
- Fixed reading `#pointer_speed=NN` from a saved profile (wrong comment-prefix
  length skipped the setting).
- Made `install-rocknix.sh` write `/storage/roms` paths into ES entries even
  when installing offline from a mounted card, and made the swap service avoid
  re-running `mkswap` on an already active swap file.
- `install-arkos.sh` no longer attempts to copy the installed directory onto
  itself.

### Documentation

- README, README.en, AGENT.md, UI notes, evidence and manual refreshed around
  the console UI; added real ROCKNIX compositor captures and the new manual PDF.
- Release archives now include the verified alpha.21 package set and hashes.

## [0.4.0-alpha.20] - 2027-01-01

### Changed

- Superseded on the handheld overlay by alpha.21; kept here for release history.
- Galaxy-inspired UI/UX refresh (based on Uiverse Galaxy visual language):
  cosmic deep-space background with violet/pink/cyan glow, glassy dark cards,
  violet accent palette, rounded pill footer hints, refreshed brand mark and
  home icon tiles. Re-rendered 640x480 and 1024x768 screenshots; fixed
  `ui_disc` scaling on 1024x768 (NGP45HT).
- Deployed new `quick-menu.so` (`3bb2aa0e...`, GLIBC <= 2.27) to ArkOS
  192.168.100.131 and all five NGP45HT runtime directories; NGP45HT ES active.

## [0.4.0-alpha.19] - 2027-01-01

### Fixed

- Fixed uppercase asset alias creation in `launch.py`: the previous
  case-insensitive `seen_lower` check skipped aliases like
  `ROLE4_SHOVEL_0.swf` because the original lower-case name matched. Now exact
  names are tracked; both `ROLE4_SHOVEL_0.swf` and `ROLE4_EQUIP_0.swf` aliases
  are created for 造梦西游, fixing missing hero/equipment and broken combat on
  ROCKNIX.

## [0.4.0-alpha.18] - 2027-01-01

### Fixed

- Removed `gamesboom-zram.service` from ROCKNIX installer and device:
  zram + swappiness=100 coincided with a full-device black-screen/noise crash;
  ROCKNIX now keeps only the 2GB swapfile with swappiness=80.
- Updated existing ROCKNIX profiles with default `south=74` to
  `south=74+mouse_left` (matching ArkOS and default profile).

## [0.4.0-alpha.17] - 2027-01-01

### Fixed

- Keyboard key picker now uses **A = add/remove key** (toggle, up to 3 keys
  per physical control), **X = clear control**, **B = done**; removed the
  0.4.0 regression where A replaced the whole binding and required Y for
  combos. Footer simplified to `A 添加/移除  X 清空  B 完成`. Existing
  profiles and multi-key bindings are preserved.

## [0.4.0-alpha.16] - 2027-01-01

### Changed

- Removed redundant descriptions/status/help lines across overlay pages:
  home is now a clean 11-row list, bindings panel only shows current control,
  stick/restore/keyboard pages drop explanatory paragraphs, confirmation
  dialogs are compact. Render screenshots rechecked for overlap.
- Pointer speed remains in pointer source page with compact speed bar.

## [0.4.0-alpha.15] - 2027-01-01

### Changed

- Pointer source page cleaned up: removed long explanation lines and status
  text overlap; four source cards + one compact speed bar row (pointer speed,
  progress bar, percentage) and footer `A 选择 / B 返回 / L1/R1 速度 / FN 关闭`.
  Pointer speed control moved here (stick test page no longer duplicates it);
  screenshot re-rendered and checked.

## [0.4.0-alpha.14] - 2027-01-01

### Changed

- Moved pointer-speed control into **FN → 鼠标指针 / 指针来源** page: the four
  source cards now show `指针速度 N%（十字左右 或 L1/R1）`; D-pad left/right or
  L1/R1 adjusts 50%..300% and saving the profile persists `#pointer_speed=NN`.
  Stick test page keeps its deadzone/curve/live click target.

## [0.4.0-alpha.13] - 2027-01-01

### Performance

- Added `gamesboom-zram.service` to ROCKNIX installer: 512MB LZ4 zram swap
  priority 100 + swappiness 100, reducing SD-card swap stalls on 1GB units
  (e.g. 造梦西游 multi-SWF load).
- Documented 造梦西游 memory/CPU baseline and pointer-speed controls in
  `docs/rocknix-card.md`.

## [0.4.0-alpha.12] - 2027-01-01

### Fixed

- Case-insensitive multi-SWF asset aliases in `launch.py`: Windows-authored
  games request sibling files in UPPERCASE (e.g. `ROLE4_SHOVEL_0.swf`) while
  Linux ext4 stores lower-case names (`role4_shovel_0.swf`). Session data now
  gets safe uppercase alias symlinks, fixing missing hero/equipment assets in
  造梦西游 on ROCKNIX.
- Pointer speed is now adjustable in FN → 摇杆/指针测试: **L1 / R1** changes
  pointer speed 50%..300% in 10% steps (shown on page), persisted as
  `#pointer_speed=NN` in the per-game profile; old profiles default to 100%.
  `quick-menu.so` rebuilt (GLIBC <= 2.27).
- `launch.py` remains Python 3.7 compatible and 20 tests pass.

## [0.4.0-alpha.11] - 2027-01-01

### Fixed

- Restored the intended default A binding: `south=74+mouse_left` (J +
  left mouse) in `default.profile` and BvS preset; 0.4.0 UI had regressed it
  to `south=74`. Existing per-game profiles are preserved; in the FN key
  picker A replaces and Y appends a combo action (X removes).

## [0.4.0-alpha.10] - 2027-01-01

### Fixed

- Seed the same arrow+WASD / J-K-U-I preset for 死神VS火影3.2 and 3.3 in
  addition to 2.6; 2.6 on both test cards now uses the complete multi-SWF
  `main.swf` + `fighter/` + `music/` assets in `flash_data/`.
- 造梦西游 flat entry switched from `...offine-mod.swf` (hits Ruffle AVM2
  AIR_3_4 XCMURLLoader error) to the older `...offine-mod2.swf` wrapper.

## [0.4.0-alpha.9] - 2027-01-01

### Fixed

- ROCKNIX installer now installs `gamesboom-sync.service` Before=essway.service
  so dropping a new multi-SWF folder into `flash/` and rebooting/flattening
  happens automatically without a manual `sync_gamelist.py` command.

## [0.4.0-alpha.8] - 2027-01-01

### Fixed

- multi-SWF ES entries: `sync_gamelist.py` now **auto-migrates** folder games
  from `flash/<name>/` to a single flat entry `flash/<name>.swf` (copied entry
  SWF) plus `flash_data/<name>/` (private resource directory outside the ES
  scan tree), preserving playcount/name metadata. Users no longer see a folder
  full of resource SWFs or have to guess which one to click.
- `launch.py` resolves `flash_data/<stem>/` (and legacy state/assets) for flat
  entries and enters multi-file mode; session copies symlink all resources.
- Re-applied migration on ArkOS 192.168.100.131 and ROCKNIX card; ES lists
  造梦西游 / 冒险王·神兵传奇 / 死神vs火影vs造梦西游 as single entries.
- Added 0644 permissions for generated gamelist.xml in sync script.

## [0.4.0-alpha.7] - 2027-01-01

### Fixed

- Offline ROCKNIX installer symlink: `gamesboom-swap.service` want link is
  now relative (`../gamesboom-swap.service`) so it works after the card moves
  from `/media/$USER/STORAGE` back to `/storage`; previously an absolute host
  path broke boot-time swap on the device. Also chmod 0644 generated
  `flash/gamelist.xml` so non-root readers can inspect it.

## [0.4.0-alpha.6] - 2027-01-01

### Fixed

- ROCKNIX `quick-menu.so` font discovery: ROCKNIX has
  `/usr/share/fonts/truetype/noto-cjk/NotoSansCJKsc-Regular.otf` and no
  `/usr/share/fonts/TTF/DejaVuSans.ttf`; FN opened but menu failed with
  "Couldn't open /usr/share/fonts/TTF/DejaVuSans.ttf". Added ROCKNIX CJK and
  Liberation/DejaVu fallbacks and rebuilt `prebuilt/quick-menu.so`
  (GLIBC <= 2.27).
- ROCKNIX mapping now preserves raw `b6`/`b7` as `paddle2`/`paddle3`
  (L2/R2 mouse clicks in quick-menu) in addition to `guide:b10` for FN.
- Added root `AGENT.md` with one-current-release, system-specific install
  steps so future agents can install from the GitHub link without manual
  system edits; ROCKNIX package already bundles runtime + patched player and
  installer handles internal ROMs, swap and ES config.

## [0.4.0-alpha.5] - 2027-01-01

### Fixed

- ROCKNIX FN/Guide mapping: the stock `r36s_Gamepad` SDL DB entry omitted
  `guide:b10` (BTN_MODE), so quick-menu never received SDL_CONTROLLER_BUTTON_GUIDE.
  `launch.py` now injects a ROCKNIX mapping with `guide:b10` while preserving the
  ArkOS mapping.
- `install-rocknix.sh` now creates a persistent 2GB swapfile/systemd service on
  ROCKNIX (1GB RAM); stock ROCKNIX had no swap/zram and was OOM-killing Ruffle
  during large SWF loads. Adds `docs/rocknix-card.md` memory/FN notes.

## [0.4.0-alpha.4] - 2027-01-01

### Fixed

- Multi-SWF folder entry detection: `sync_gamelist.py` now honors
  `xcmFlashConfig.json` / `game.json` / `launch.json` (`core`/`main`/`entry`),
  then conventional names, then `开始玩` / `开始游戏` hints, before falling
  back to top-level SWFs. Prevents resource SWFs such as
  `A4399dv_base_main.swf` or `4399.swf` from becoming the displayed game.
- Added `docs/multi-swf.md` documenting multi-SWF folder layout, entry
  selection, session asset linking and ROCKNIX post-change refresh.
- Verified on ROCKNIX card 192.168.100.142 with 造梦西游, 冒险王·神兵传奇 and
  死神vs火影vs造梦西游 folders; gamelist entries now point to the real entry
  SWFs.

## [0.4.0-alpha.3] - 2027-01-01

### Fixed

- ROCKNIX packaging now includes the keyboard-capable
  `player/ruffle-native-keys` and a vendored Ruffle Handheld runtime under
  `gamesboom_flash/vendor/rocknix/`; fresh ROCKNIX cards can run Flash without
  separately installing Ruffle Handheld.
- `install-rocknix.sh` now targets `/storage/games-internal/roms` when present
  and supports offline mounted `STORAGE` via `ROCKNIX_STORAGE_ROOT`. ROCKNIX
  bind-mounts `/storage/roms` over that directory at boot; writing only to the
  card's underlying `/storage/roms` made Flash files disappear on the device.
- Added `docs/rocknix-card.md` with the internal-ROM mount pitfall, one-command
  offline installation and `essway.service` restart note.

## [0.4.0-alpha.2] - 2027-01-01

### Fixed

- Bundled the ArkOS/ArkOS4Clone keyboard-capable Ruffle Handheld player
  `player/ruffle-native-keys` (SHA-256 `895b103b...`, GLIBC <= 2.30). The
  stock `ruffle-native.aarch64` drops synthesized SDL keyboard events, which
  made D-pad/ABXY input unresponsive in keyboard-only SWFs such as
  死神VS火影2.6 even while the FN overlay worked.
- Added `presets/bvs26.profile` and first-run profile seeding in `launch.py`:
  new installs get arrow+WASD direction keys and J/K/U/I ABXY bindings for
  死神VS火影2.6; existing per-game profiles are never overwritten.
- Added `docs/arkos4clone-player.md` and `player/README.md` documenting the
  root cause, checksum, deployment path and device verification steps.
- Updated third-party notices and release packaging for the bundled player.

## [0.4.0-alpha.1] - 2026-12-31

### Added

- Unified motion system (`motion.py`, `overlay/motion.h`) with 150/250/400 ms
  duration tokens, a 30 ms stagger, cubic-bezier easing (standard, emphasized,
  ease-out-quint, ease-out-expo) and spring parameters.
- Page transitions in the SDL/Cairo launcher and in-game overlay using
  transform + opacity only, plus FLIP-style shared title transitions and
  staggered list/card entrances.
- `GAMESBOOM_REDUCED_MOTION=1` / `FLASH_REDUCED_MOTION=1` reduced-motion mode.
- Flat `locales/zh-CN.json` and `locales/en-US.json` catalogs using
  `namespace.key`; `i18n.py` lookup with base-language and `en-US` fallback,
  persistent language preference, and a C generator (`tools/gen_locales.py`)
  for the in-game overlay.
- Hand-written 24×24 SVG brand mark (`theme/ui/icons/gamesboom-mark.svg`) with
  `currentColor`, round caps/joins and a single compressed path.
- Explicit 1x (12×18) and 2x (24×36) cursor assets with a documented hotspot.

### Fixed

- Cursor was too large on R36S: logical size reduced from 24×36 to 12×18 with
  crisp 2x HiDPI asset selection and exact hotspot alignment via rounding.
- Key-selection frame and keycap/text overlap in launcher and overlay controls:
  consistent 4/8/12/16/24/32 spacing, 1.45 body line-height, real glyph height
  centering, selection borders kept inside their grid cell.
- OVERLAY home key-binding rows now use discrete card surfaces; pointer source
  rows use consistent card states and localized names.

### Changed

- Interactive components expose default / focus-visible / active / disabled /
  loading states; launcher gives short pressed feedback on confirm.
- README screenshots regenerated from current real render paths for overlay,
  launcher and desktop (zh/en, 640×480 and 1024×768).
- Test suite expanded to cover cursor assets/hotspot, SVG icon spec, spacing
  tokens, motion curves/reduced-motion, locale completeness/fallback and
  generated overlay locale output.
