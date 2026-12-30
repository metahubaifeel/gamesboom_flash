# Gamesboom Flash · gamesboom_flash

**0.2.0-alpha.6** · [English](README.en.md) · [兼容记录](compat/results.json) · [验收表](docs/acceptance.md) · [适配器](docs/adapter.md) · [许可](THIRD_PARTY.md) · [性能笔记](docs/performance.md) · [安装与使用手册](docs/manual/manual.md)

把本地 `.swf` 放进卡的 `flash/` 文件夹，在 EmulationStation 的**顶层 Flash 分类**里选中游戏。游戏中按 **FN / Guide 键**打开 Gamesboom 覆盖菜单。不再使用 Ports 入口，也不再要求手动编辑主题或语言。

## 本版完成

### 游戏内 FN 菜单

- **完整 24 行映射**：A/B/X/Y、L1/R1、L2/R2、L3/R3、Select/Start、十字键四向、左右摇杆八向；每行可发 1–3 个键盘键或鼠标左/右键，支持默认恢复、清空和每游戏草稿保存。
- **单键连发**：普通 / 按住连发 / 点按开关连发，可多键同时；打开 FN 菜单停止正在运行的连发。
- **鼠标指针来源**：无 / 左摇杆 / 右摇杆 / 十字键；占用组只移动指针。
- **单箭头鼠标**：新的 `arrowcursor.so` 只保留 SDL 原生的单层箭头光标，移除了旧 crosshair 位图和 GL 叠加层，解决“两个十字准星”和准星不是箭头的问题。
- **摇杆与指针测试页**：实时左右轴值、全部按键、死区 5–50%、响应曲线 0.5–2.5x、曲线图、移动十字光标点击靶心计数；保存后对游戏生效。
- **屏幕亮度**：自动发现 `/sys/class/backlight` 设备，首页左右即时调整。
- **音量**：首页提供音量条与百分比，左右每步 5%；游戏内按物理音量键时，除了调用 `amixer`，还会在画面底部显示音量条 1.6 秒（先等待系统服务处理，避免重复加减）。`amixer` 控台顺序为 Master/Playback/Speaker/PCM/Headphone/Digital；找不到时显示不可用。
- **进度备份/还原**：整树校验备份；还原二次确认、先备份当前进度、下次启动应用；不是即时存档。
- **可靠退出**：FN 菜单退出或 Select+Start；只向当前 Ruffle 子进程发信号。
- **界面重做**：去掉列表左侧装饰色条、删掉重复说明和无用图标、取消淡入滑动动画；行内只保留名称和值/操作，异常状态才高亮，底部固定最短按键提示。

### 主题、中文与开机图

- 启动器首次在 ArkOS/ArkOS4Clone 卡上运行时会自动做用户级设置（无须手动进菜单）：
  - 给已安装的 `R36S-theme-epic` 添加 `flash` 系统主题页、`_art/posters/flash.jpg` 海报（GAMESBOOM / FLASH）和控制器图标；
  - 把 `es_settings.cfg` 写成 `ThemeSet=R36S-theme-epic`、`Language=zh-CN`；保留其他配置并生成 `.gamesboom.bak` 备份。
- 若系统允许 `sudo -n`（ArkOS 默认通常允许），还会自动把 ES 的 `flash` 系统显示名改为 `Gamesboom Flash`，并安装开机图轮换服务。
- 压缩包带 **30 张 640×480 24-bit BMP** 开机图（21 张 TreeOS 风格 + 9 张新系列），安装为 `/roms/gamesboom_flash/boot/`，由 `rotate-boot-logo.sh` 在每次启动时轮换 `/boot/logo.bmp` 供下一次 U-Boot 显示；索引存于 `.boot-index`。不轮换时的 ArkOS 单张 `logo.bmp` 问题一并解决。
- 没有管理员权限时，主题与中文仍写入当前用户拥有的 ES 配置；只有系统级 `es_systems.cfg`/开机服务需要 `sudo`，不会阻塞游戏启动。

### 稳定性

- 修复游戏卡死方向的环境问题：默认给 Ruffle 设置 `MALLOC_ARENA_MAX=2` 降低 1GB RK3326 上的分配器竞争；每局写到 `gamesboom_flash-data/games/<id>/session.log`，失败时保留记录。打开地图卡死的根因仍需用真机日志确认，本版不冒充实测通过。
- 状态目录从旧 `jijibao-flash-data` 首次启动时自动迁移到 `gamesboom_flash-data`，保留已有进度与每游戏配置。

## 安装

### ArkOS / ArkOS4Clone（R36S / RK3326）

发布包：`gamesboom_flash-0.2.0-alpha.6-arkos4clone.zip`（`arkos` 内容相同）。

1. 准备卡上已有顶层 Flash 系统、Ruffle Handheld `native_v020/ruffle-native.aarch64` 播放器、Python 3.7+、SDL2、SDL2_ttf 和系统 CJK 字体（ArkOS 自带 Noto/Droid；包内不带字体）。
2. 解压后把 `gamesboom_flash/` 整个拖到 `EASYROMS` 根目录（与 `flash/`、`themes/` 同级）。已准备好的客户卡开机直接进顶层 **Flash** 分类即可。
3. 未登记顶层 Flash 命令的普通 ArkOS 卡，执行一次 `gamesboom_flash/install-arkos.sh`（备份 `/usr/local/bin/flash.sh` 为 `.orig` 并指向本启动器）。本包不覆盖 ES 其他系统、游戏、存档或旧主题。
4. 游戏放 `EASYROMS/flash/`；多文件游戏放独立子文件夹，保留相邻资源，在 ES 选主 SWF。首次进游戏时自动应用 Epic 主题、中文、Flash 海报和开机图服务。之后重启会轮换开机图。

### ROCKNIX（R36S / RK3326）

发布包：`gamesboom_flash-0.2.0-alpha.6-rocknix-r36s.zip`。解压 `gamesboom_flash/` 到 `/storage/roms/`，执行一次 `gamesboom_flash/install-rocknix.sh`；脚本备份现有 `es_systems.cfg` 并只在缺少时加入作用域内的顶层 `Flash` 系统。`launch.py` 检测 `/storage/` 时保留 Sway/Wayland 环境；游戏放 `/storage/roms/flash/`。ROCKNIX 的 Sway 实机、开机图服务与音频主控仍需真机验收，兼容表保持候选。

### 桌面 Linux / Windows / macOS

保留可选 Ruffle Desktop 桌面前端（选择本地 SWF 库与播放器，开始前提示键位，关闭窗口退出）。Linux 包在 Xvfb 用真实 Ruffle Desktop 0.6.0-stable 验证原创探针渲染；Windows/macOS 为未执行的可移植入口。桌面没有游戏内 FN 菜单/校准/连发。

## 数据、退出与卸载

- 掌机数据目录：`<ROMROOT>/gamesboom_flash-data/`；每游戏按相对路径哈希隔离，内含 `profile`、`storage/`、`snapshots/`、`session.log`。
- 退出：FN 菜单 → 退出游戏，或 Select+Start；进程退出后 ES 自动返回。
- 卸载：退出游戏后删除 `gamesboom_flash/`；数据目录按需保留或备份后删除；用 `.orig` 恢复 `/usr/local/bin/flash.sh`（如改过）；`.gamesboom.bak` 可恢复 ES 配置；开机服务可用 `systemctl disable gamesboom-boot-art.service` 停用。
- 不含任何 SWF、BIOS、存档、字体或 Ruffle 二进制；需自备合法内容。不是 Ruffle 官方/RetroArch 核心。新 FN 覆盖层、单箭头、音量 OSD、开机轮换和自动主题的 R36S 实机验收状态见 `compat/results.json`。

## 硬件性能

1GB RK3326 上 ES 与 Ruffle 会同时驻留，卡内已持久化 512MB zram + 512MB swapfile 防 OOM；Ruffle 使用 `MALLOC_ARENA_MAX=2`、trim/mmap 阈值，quick-menu 以 Cortex-A35 `-O3` 构建。详见 [性能笔记](docs/performance.md)（含 Arm 开发工具入口）。
