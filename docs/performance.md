# Performance notes (RK3326 / Cortex-A35)

Reference tool landscape: https://www.arm.com/zh-cn/products/development-tools (Arm Performance Studio / Streamline, DS-5 legacy, Arm Compiler). For this project the useful workflow is: measure on the exact R36S (914–940 MB RAM, quad Cortex-A35, eMMC) with `/proc/<pid>/status`, `/proc/swaps`, `dmesg` OOM lines, time-to-first-frame and CPU frequency/governor before/after; use Streamline or Linux `perf` when cycle-level profiling is needed.

Changes already in the runtime:

- **OOM / stutter**: ES (~120–220 MB) + Ruffle (300–800 MB while loading a 32 MB SWF) exceeded 918 MB RAM with zero swap. Card now has persistent 512 MB zram (lzo, priority 100) + 512 MB `/swapfile` (priority 10), `rc.local`/`fstab` entries, and `vm.swappiness=80`. This stopped dmesg OOM SIGKILLs during Kingdom Rush loading.
- **Allocator**: Ruffle child runs with `MALLOC_ARENA_MAX=2`, `MALLOC_TRIM_THRESHOLD_=131072`, `MALLOC_MMAP_THRESHOLD_=131072` to reduce arena fragmentation and retained heap on a single-process game.
- **Compiler**: `overlay/build-quick-menu.sh` builds for `-mcpu=cortex-a35 -O3` with section GC and strips unneeded symbols. `arrowcursor.so` is tiny and only imports libdl.
- **Less work per frame**: one native SDL arrow cursor (no second GLES crosshair overlay), no menu fade/slide animation, no periodic thumbnail or image decoding when the FN menu is closed, one cached profile parse, and 30 fps max redraw only while the calibration page is open.
- **Model/device tuning**: ArkOS already wraps each game with `sudo perfmax …; sudo perfnorm`; avoid extra background work during play. Further headroom (not yet automated) is to run the game in a detached systemd unit, stop ES while playing, and restart it on exit, freeing roughly another 100–220 MB.

Do not equate a matching glibc version or host benchmark with real-device performance; keep measurements on the target panel and record the exact workload.
