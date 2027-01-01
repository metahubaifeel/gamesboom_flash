# ROCKNIX R36S 安装说明（特别注意内部 ROM 挂载）

## ROCKNIX 的 `/storage/roms` 不是普通目录

ROCKNIX 启动后会把 `/storage/roms` 绑定挂载到
`/storage/games-internal/roms`。在电脑读卡器上直接往卡里的
`/storage/roms` 写文件，只写到 ext4 根分区的底层目录；开机后会被
`games-internal/roms` 这个 bind mount 遮住，ES 仍然看不到。

**离线准备卡时，文件必须写到 `STORAGE/games-internal/roms/`。**
在线掌机上写入 `/storage/roms/` 则会落在 bind mount 里，是可见的。

## 一键安装/离线写卡

发布包 `gamesboom_flash-0.4.0-alpha.3-rocknix-r36s.zip` 解压后包含：

- `gamesboom_flash/`：最新版启动器、`player/ruffle-native-keys` 补丁播放器、
  `presets/bvs26.profile`、`vendor/rocknix/rufflehandheld/` 运行时
- `install-rocknix.sh`：处理内部 ROM 目录、安装运行时/播放器并添加 ES 顶层
  `Gamesboom Flash` 分类

卡插在电脑上（假设挂载为 `/media/amd/STORAGE`）：

```sh
unzip gamesboom_flash-0.4.0-alpha.3-rocknix-r36s.zip -d /tmp/gbf
ROCKNIX_STORAGE_ROOT=/media/amd/STORAGE \
  bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sync
udisksctl unmount -b /dev/sda2
```

掌机上插卡开机后到 ES 顶层应出现 **Gamesboom Flash**；第一次启动 Flash
游戏前可确认：

```sh
test -x /storage/roms/gamesboom_flash/player/ruffle-native-keys
test -x /storage/roms/ports/rufflehandheld/runtime/core/native_v020/ruffle-native.aarch64
grep -n '<name>flash</name>' /storage/.config/emulationstation/es_systems.cfg
```

如果看不到分类：在掌机 SSH 执行 `systemctl restart essway.service` 重启 ES
前端（不要只重启 `emulationstation` 进程）。

## 已验证与限制

- 已在 ROCKNIX R36S（192.168.100.142）上确认：写入
  `/storage/games-internal/roms` 后，重启 `essway.service`，ES 日志不再报
  `System "flash" path does not exist` 并成功加载 `Gamesboom Flash` 分类。
- ROCKNIX 的 Sway/Wayland 下游戏启动、音量、FN 菜单、补丁播放器兼容性仍需
  在真机游戏中继续验证；`compat/results.json` 的 ROCKNIX 项仍保持 candidate。

## ROCKNIX 内存与 FN 按键补充（2027-01-01）

- 1GB RK3326 的 ROCKNIX 默认没有启用 swap/zram；Sway + ES 本身约占 300MB，Ruffle
  加载大 SWF 时会被全局 OOM killer 杀掉。`install-rocknix.sh` 现在以 root 运行时
  会自动创建 `/storage/swapfile`（默认 2GB）和
  `/storage/.config/system.d/gamesboom-swap.service`，设置 swappiness=80。
- ROCKNIX 的 `r36s_Gamepad` 在系统自带的 `SDL-GameControllerDB` 里缺少
  `guide:b10`，导致 FN/BTN_MODE 不会成为 SDL_GUIDE，quick-menu 无法唤出。启动器
  现在在 `SDL_GAMECONTROLLERCONFIG` 中注入带 `guide:b10` 的 ROCKNIX 映射；
  ArkOS 的 `GO-Super Gamepad` 映射保持不变。

## ROCKNIX FN 字体（2027-01-01 验证）

ROCKNIX 的字体目录是 `/usr/share/fonts/truetype/noto-cjk/NotoSansCJKsc-Regular.otf`，
没有 `/usr/share/fonts/TTF/DejaVuSans.ttf`。旧 `quick-menu.so` 打开菜单时因此报
`Couldn't open /usr/share/fonts/TTF/DejaVuSans.ttf` 并立即关闭。0.4.0-alpha.6 的
`prebuilt/quick-menu.so` 已加入 ROCKNIX 字体回退（Noto CJK sc / DejaVu Condensed /
Liberation Sans），并保留 L2/R2 的 `paddle2:b6,paddle3:b7` 鼠标点击映射。

## ROCKNIX 低内存性能补充

- 1GB ROCKNIX 上《造梦西游》约 291MB / 386 个 SWF，Ruffle 运行时 RSS 约 590MB + CPU 高占用；与 Sway/ES 常驻约 140MB 同抢 1GB，帧率和输入延迟会偏高。
- `install-rocknix.sh` 同时安装 `gamesboom-zram.service`：加载 `zram`、512MB LZ4 压缩内存交换（优先级 100），并设置 `swappiness=100`，优先走内存压缩而不是 SD 卡 swapfile，改善大 SWF 的卡顿。
- 指针速度：FN → 摇杆/指针测试，L1/R1 调整 50%-300%，保存为 profile `#pointer_speed=`。
