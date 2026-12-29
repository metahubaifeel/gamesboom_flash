# Acceptance / 真机验收

Every new combination starts as candidate. Record launcher version/package checksum, device/panel, exact image, frontend, player/renderer/version/hash, language and input device. Independent external-install means someone other than the maintainer used the distributed archive and README, **no shell or flashing**. Record pass/fail/not tested separately for each row:

| Check | Steps and evidence required |
|---|---|
| Install | Fresh card with documented dependencies; keep existing entries, settings and saves; extract without overwrite, reboot and find the new entry. |
| Input | Read prelaunch bindings; press each logical control; both sticks return to center; compare each physical action in game, including after rebinding and relaunch. Hold/toggle turbo does not double events or stick after exit. |
| Keyboard, pointer | Use original/authorized key-driven and pointer-driven games, verify visible effect, click position, real sound and display. Count tested scenes, not games listed. |
| Multifile and long run | Choose main SWF in a subfolder. Load adjacent resources, play for at least 30 minutes, record duration, audio, memory symptoms and failures. |
| Progress | Work on a disposable save. Save inside the game, exit, relaunch, reload. Backup, change, restore and verify the old and pre-restore progress. Equal filenames in separate folders must not share saves. |
| Exit and failure | Exit normally, hold the reserved chord, disconnect a removable pad, test a missing runtime and a disposable hung process. Return to launcher and ES; do not signal unrelated processes. Physical power-off is not a passing exit path. |
| Removal | Quit first; remove only namespaced program files. Old launcher, ES config, games and saves match before; document optional deletion of private data separately. |

Promote only reviewed **exact** combinations after all required checks and an external user installation report. Include failures and limits; record partial instead of rounding up. Original NGP results, ArkOS card file checks and Linux virtual framebuffer output are separate evidence classes. Attach only sanitized results, never games or save contents.
