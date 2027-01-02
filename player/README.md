# Patched handheld player for ArkOS / ArkOS4Clone

`ruffle-native-keys` is an AArch64 build of the Ruffle-derived handheld native
player with SDL keyboard events forwarded to the Flash movie. The stock
Ruffle Handheld `native_v020/ruffle-native.aarch64` drops synthesized SDL
keyboard events, which breaks games such as 死神VS火影2.6 when
`quick-menu.so` maps the physical D-pad/ABXY to keyboard input.

## Fast-forward build (preferred)

`ruffle-native-turbo` adds menu-controlled 2×/4× fast-forward, mutes the
DAC while keeping the mixer consuming, resets the clock after the FN menu,
sleeps when no frame is presented, and defaults the renderer to 2× MSAA.
The launcher prefers it over `ruffle-native-keys` and passes the private
session fast-forward file path. See `docs/fast-forward.md` for evidence and
limitations (isolated ROCKNIX trial; other cards still need real-device tests).

- Target path on card: `/roms/gamesboom_flash/player/ruffle-native-turbo`
- SHA-256: `2f427aa5ee0d38801cf7c735604ab8770ce5ae9d069d84d7a39db09a10c4c056`
- Maximum GLIBC symbol: `GLIBC_2.30`
- Source for the session control parser: `native/fast_forward.rs`

## Earlier keyboard-only build

`ruffle-native-keys` remains bundled as a fallback (no fast-forward):

- Target path on card: `/roms/gamesboom_flash/player/ruffle-native-keys`
- SHA-256: `895b103bdbb88a4715972b5863634a78980ed1af52e8aef496adafc11526dffb`
- Maximum GLIBC symbol: `GLIBC_2.30`
- Upstream components: Ruffle (MIT OR Apache-2.0) and
  [ruffle4consoles](https://github.com/Fancy2209/ruffle4consoles) /
  Ruffle Handheld (MIT); license notice is in
  `LICENSE.Ruffle-Handheld.txt`.
- Packaging: included only in `arkos` / `arkos4clone` overlay ZIPs and source
  ZIP; the `rocknix-r36s` package keeps the card's own Ruffle Handheld core.

The launcher prefers this file when present and logs
`player=ruffle-native-keys`; otherwise it falls back to the stock card player.
