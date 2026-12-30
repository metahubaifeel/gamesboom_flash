# 机机爆 Flash · Jijibao Flash

**0.2.0-alpha.1** · [English](README.en.md) · [兼容记录](compat/results.json) · [验收表](docs/acceptance.md) · [适配器](docs/adapter.md) · [许可](THIRD_PARTY.md)

把 Flash 游戏放进卡的 `flash/` 文件夹，在 EmulationStation 的**顶层 Flash 分类**里选中它，游戏内按 **FN / Guide 键**打开机机爆设置菜单。不再需要 Ports 入口，也不需要命令行加游戏。

## 游戏内 FN 菜单（本版重点）

- **完整按键映射**：10 个手柄键（A/B/X/Y、L1/R1、L2/R2、L3/R3）、Select/Start、十字键四向、左右摇杆八向共 24 行；每个物理键可发 1–3 个键盘键或鼠标左/右键，支持清空和恢复默认。
- **单键连发**：选中按键行按 Y 循环「普通 → 按住连发 → 点按开关连发」；每个键重复自己的动作，可多键同时开启；打开 FN 菜单时自动取消连发。
- **鼠标指针来源**：无 / 左摇杆 / 右摇杆 / 十字键；选中作为指针的方向组只移动指针，不触发方向键。
- **摇杆测试与校准**：实时显示左右摇杆 X/Y、十字键、全部按键；左右调死区（5%–50%），上下调响应曲线（0.5x–2.5x），带响应曲线图；移动指针到靶心并用配置的鼠标左键计数点击测试。设置回首页保存后对该游戏生效。
- **单层光标**：不再启动 gptokeyb 虚拟鼠标；摇杆指针和 `libruffle_cursorfix` 只保留一层光标。
- **屏幕亮度**：自动发现 `/sys/class/backlight` 设备，首页左右即时调整，无需退出游戏。
- **进度备份/还原**：按游戏保存整棵存档目录；还原需二次确认，先备份当前进度，下次启动前应用；不是即时存档。
- **可靠退出**：设置页可退出；Select+Start 只向当前 Ruffle 子进程发信号；退出后自动回 ES。
- **每游戏独立配置**：键位、连发、指针、死区、曲线和存档互不串档；游戏文件不改写。

菜单视觉为深蓝 + 青绿高亮，适合 640×480；提示和按键布局也可在 1024×768 上缩放。

## 支持的系统与安装

### ArkOS / ArkOS4Clone（R36S / RK3326）

发布包：`jijibao-flash-0.2.0-alpha.1-arkos4clone.zip`（`arkos` 包内容相同）。

前提：已有 EmulationStation 的顶层 Flash 系统（ArkOS/ArkOS4Clone 自带），以及 Ruffle Handheld v0.8.36-rc4 原生播放器（`native_v020/ruffle-native.aarch64`，不随包分发）。需要系统 Python 3.7+、SDL2、SDL2_ttf、CJK 字体（ArkOS 自带 Noto/Droid 字体；包内不带字体）。

**一拖即用**（给已经准备好 `flash.sh` 的机机爆卡）：

1. 关机拔卡，在电脑上打开 `EASYROMS` 分区。
2. 把压缩包里的 `jijibao-flash/` 文件夹整个拖到 `EASYROMS` 根目录（与 `flash/`、`ports/` 同级）。
3. 把合法取得的 `.swf` 放到 `EASYROMS/flash/`；多文件游戏放单独子文件夹，保留相邻资源，在 ES 里选主 SWF。
4. 插卡开机，进入顶层 **Flash** 分类选游戏；游戏内按 **FN/Guide** 打开菜单。Esc 或 FN 退出菜单；设置改动回首页选「保存设置」再退出才写入本游戏。

如果是一张尚未准备好的 ArkOS 卡，只需做一次系统登记：把 `jijibao-flash/` 放到 `/roms` 后执行一次 `jijibao-flash/install-arkos.sh`（会把 `/usr/local/bin/flash.sh` 备份为 `.orig` 并指向本启动器）；也可以在制卡阶段把顶层 Flash 命令指向 `python3 /roms/jijibao-flash/launch.py %ROM%`。本包不会覆盖 ES 其他系统、原游戏、存档或主题。

### ROCKNIX（R36S / RK3326）

发布包：`jijibao-flash-0.2.0-alpha.1-rocknix-r36s.zip`。

ROCKNIX 的 ES 运行在 Sway/Wayland 下：把 `jijibao-flash/` 解压到 `/storage/roms/`，执行一次 `jijibao-flash/install-rocknix.sh`；脚本会备份现有 `es_systems.cfg`，仅在缺少时加入顶层 `Flash` 系统，并保留 Wayland 环境启动播放器。游戏放入 `/storage/roms/flash/`。同样依赖已安装的 Ruffle Handheld 原生播放器、Python 3.7+、SDL2/SDL2_ttf 和 CJK 字体。

### 桌面 Linux / Windows / macOS

桌面包保留可选的 Ruffle Desktop 前端：选择自己的 SWF 库和 Ruffle 可执行文件，开始前显示键位，关闭窗口退出，无响应时可停止。Linux 包已在 Xvfb 下用真实 Ruffle Desktop 0.6.0-stable 验证原创无声 SWF 渲染；Windows/macOS 包是可移植入口，未在对应系统执行。桌面版不提供掌机 FN 菜单、连发和校准。

## 数据、退出与卸载

- 掌机数据目录：ROM 根目录的 `jijibao-flash-data/`；每个游戏按相对路径哈希隔离，内含 `profile`、`storage/`、`snapshots/`、`session.log`。不自动迁移旧 Ruffle Handheld 存档；改名/移动游戏会得到新 ID。
- 退出：游戏中按 FN/Guide 打开菜单 → 退出游戏；或 Select+Start（长按组合由只读事件监听器作用于当前玩家 PID）；进程退出后回到 ES。
- 卸载：先退出游戏，删除 `jijibao-flash/`；数据目录按需保留或先备份再删除。准备卡改过 `/usr/local/bin/flash.sh` 的，用备份的 `.orig` 恢复即可。不会删除 `flash/` 游戏、原 Ruffle Handheld、ES 其他内容。
- 排错：`jijibao-flash-data/games/<id>/session.log` 记录本局启动/退出；`launcher-error.txt` 不存在则启动正常。抓日志前移除账号、存档和游戏文件。

## 边界与诚实兼容

- 不包含任何 SWF、BIOS、存档、字体、Ruffle 二进制或商业游戏；SWF/播放器须自备合法来源。本启动器不是 RetroArch core，也不是 Ruffle 官方发行版。
- 0.2.0-alpha.1 的新 FN 覆盖层尚未在本机 R36S 上完成真机验收；兼容表把已有旧 Ruffle Handheld 实机启动记录与新版构建验证分开列。失败时请保留日志并在 Issue 模板填写机型、系统镜像、播放器版本和失败步骤。
- 已移植 NGP 的 24 行映射/连发/指针/亮度/备份逻辑；不同控制器 GUID 可能需要通过 `JJF_GAME_CONTROLLER_CONFIG` 覆盖映射。ROCKNIX Wayland 实机、其他 RK3326 固件、Android/muOS/EmuELEC 尚未宣称支持。
