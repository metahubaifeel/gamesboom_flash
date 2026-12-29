# Licensing and distribution boundary

MIT covers this repository's original launcher, adapters, tests and documentation. The optional turbo module is built from native/turbo.c and uses the public SDL2 ABI. SDL2 (zlib license), Cairo (LGPL/MPL), Tk and Python are system dependencies; their libraries and fonts are not in our archives.

* Ruffle Desktop: https://github.com/ruffle-rs/ruffle — MIT OR Apache-2.0 for upstream project code. Download a trusted platform build separately; review the notices for that particular binary and its dependencies. No Ruffle binary, logo or source is distributed here.
* Ruffle Handheld: https://github.com/SilverPsychoo/Ruffle-Handheld — the inspected v0.8.36-rc4 package labels its own wrapper MIT; its notices attribute Ruffle / ruffle4consoles to their respective authors. The ArkOS adapter **references** two specific installed executables (digests in the adapter). It does not relicense or bundle those executables, upstream launch scripts, profiles, firmware, BIOS or PortMaster helpers.
* NGP's existing M menu, compatibility builds and private player patches are **not** bundled or relicensed. Its compatibility is not transferred to this launcher.
* SWFs, accompanying assets and player saves remain their owners' material. No games or recordings in releases or test reports. Tests generate a minimal original, silent geometry probe in a temporary directory. RetroArch and PPSSPP are design references only, not sponsors or dependencies.
