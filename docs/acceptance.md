# Acceptance / 真机验收

Every combination starts as candidate/partial. Record launcher version, package SHA-256, device/panel, exact image, frontend, player/renderer/version/hash and input device. External-install means a person other than the maintainer followed the distributed README without a shell or flash.

| Check | Required evidence |
|---|---|
| Install | Prepared card / fresh install; existing entries, games, saves and settings preserved; reboot finds top-level Flash, not a Ports entry. |
| FN/Guide overlay | In gameplay press FN/Guide; menu opens over game; B/A/directions navigate; close resumes same game. Check 640x480 and 1024x768 for clipping. |
| Input mapping | Remap 10 controls, Select/Start, D-pad and both stick directions; verify each in game after relaunch. Test 1–3 actions, mouse left/right and reset defaults. |
| Turbo / pointer | Verify hold and toggle per-key turbo stops on menu/exit; move pointer from each source; no double cursor; click target counts in calibration and clicks land in game. |
| Calibration | Adjust deadzone/curve, save, verify response graph and play feel; confirm values persist per game. |
| Brightness / saves | Adjust brightness live; make a save, exit, relaunch and reload; backup, change, restore with cancel and confirm; corrupt backup refused. |
| Exit / failure / removal | Menu exit, Select+Start (only own PID), missing player, missing gamepad, uninstall leaving original launcher/games/saves. ROCKNIX: Wayland/Sway display and ES return. |

Only reviewed exact combinations with external install and no missing checks become passed. Keep the old-base hardware result separate from the new quick-menu overlay.
