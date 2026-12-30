# Gamesboom Flash · gamesboom_flash

**在 Windows、macOS、Linux 电脑或 R36S 掌机上玩本地 Flash（SWF）游戏。**  
不刷机，不改系统输入，不捆绑游戏和 Ruffle；一份启动器，三种桌面系统 + ArkOS/ArkOS4Clone/ROCKNIX 掌机。

[下载最新版](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) · [图文手册 PDF](https://github.com/metahubaifeel/gamesboom_flash/releases/download/v0.2.0-alpha.8/manual.pdf) · [网页手册](docs/manual/index.html) · [English](README.en.md) · [性能笔记](docs/performance.md)

![R36S 真机运行 Kingdom Rush](docs/manual/images/real-game.png){width=48%}
![EmulationStation 顶层 Gamesboom Flash](docs/manual/images/es-flash.png){width=48%}
![Gamesboom Flash 游戏内菜单](docs/manual/images/menu-home.png){width=48%}

## 30 秒开始：按你的系统选

| 你的系统 | 下载 | 需要先装 | 怎么启动（不用命令行） |
|---|---|---|---|
| **Windows 10/11** | [gamesboom_flash-windows.zip](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) | [Python 3](https://www.python.org/downloads/)（勾选 Add python.exe to PATH）+ [Ruffle Desktop](https://ruffle.rs/#downloads) | 解压 → 双击 **`Launch.cmd`** → 选 SWF 文件夹 → 选游戏 → 开始游戏 |
| **macOS** | [gamesboom_flash-macos.zip](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) | [Python 3](https://www.python.org/downloads/) + [Ruffle Desktop](https://ruffle.rs/#downloads) | 解压 → 双击 **`Launch.command`**（首次被拦截时右键“打开”）→ 选文件夹/确认 Ruffle → 开始 |
| **Linux** | [gamesboom_flash-linux.zip](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) | `python3-tk`（如 Ubuntu/Debian：`sudo apt install python3-tk`）+ [Ruffle Desktop](https://ruffle.rs/#downloads) | 解压 → 运行 **`Launch.sh`**（或双击选运行）→ 选文件夹/确认 Ruffle → 开始 |
| **R36S · ArkOS4Clone / ArkOS** | [gamesboom_flash-arkos4clone.zip](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) | 已有 Ruffle Handheld 原生播放器 | 关机取卡，把包里的 `gamesboom_flash/` 解压到 **EASYROMS 根目录**；插卡开机，在顶层 **Gamesboom Flash** 分类选游戏 |
| **R36S · ROCKNIX** | [gamesboom_flash-rocknix-r36s.zip](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) | 已有 Ruffle Handheld 原生播放器 | 解压 `gamesboom_flash/` 到 `/storage/roms/`，首次执行一次 `install-rocknix.sh` 添加顶层 Flash 分类 |
| Android / iOS / 其他掌机 | 暂未提供 | — | 目前未适配；见 [适配说明](docs/adapter.md) 与 Issue 模板，欢迎贡献 |

> 桌面三个系统的启动器是同一个 `desktop.pyw`，只是启动脚本不同；启动器会自动检测 Ruffle 的常见安装位置，没有检测到就点“选播放器”选 `ruffle.exe` / `Ruffle.app` / `ruffle`。不附带任何游戏；自行选择合法取得的本地 `.swf` 文件夹。

### 桌面版第一次用（三步）

1. 安装 Python 3（安装器自带 Tk）和 Ruffle Desktop（官方下载页 <https://ruffle.rs/#downloads>）。
2. 解压对应系统包，双击 `Launch.cmd`（Windows）/ `Launch.command`（macOS）/ `Launch.sh`（Linux）。
3. 点“选游戏库”选一个放 `.swf` 的文件夹，点“开始游戏”。窗口标题为 Gamesboom Flash；游戏结束关闭 Ruffle 窗口即可回到启动器。

> 如果双击没反应：Windows 检查 Python 是否加入 PATH；macOS 在“隐私与安全性”里允许打开；Linux 安装 `python3-tk`。不要让系统关闭安全保护来运行来历不明的程序。

## 掌机版：单文件和多文件 Flash 怎么放

在 R36S 上，Flash 游戏统一放在 `EASYROMS/flash/`：

- **单文件**：直接把 `xxx.swf` 放进 `EASYROMS/flash/`，在 ES 顶层 **Gamesboom Flash** 分类选它。
- **多文件**：在 `EASYROMS/flash/` 下新建一个文件夹，把主 SWF 和全部资源（其他 SWF、XML、音频、图片）**按原目录结构一起**放进去；ES 里选 `main.swf` / `root.swf` 等主文件。不要只复制主 SWF、不要拆开资源文件夹、不要使用 `storage`/`config.ron`/`movie.swf` 保留名或符号链接。

卡里已有示例：单文件 `死神VS火影2.6.swf`、`街头霸王II.swf`、`双人旋转赛车.swf`；多文件 `乐高格斗忍者/main.swf`。详细说明与更多例子见 [图文手册 3.1 节](docs/manual/manual.md) 和 `EASYROMS/flash/放游戏说明.txt`。

## 两种加游戏方式：拖放 / SSH

**拖放（新手）：** 在电脑下载 `.swf`（多文件先解压），关机拔卡插读卡器，打开 `EASYROMS\flash`，把单文件或**整个游戏文件夹**拖进去，安全弹出插回掌机开机即可。

![拖放示意图](docs/manual/images/drag-drop-guide.png){width=72%}

**SSH：** 掌机与电脑同 Wi-Fi，打开 ArkOS 的 SSH/Remote Services；在电脑 PowerShell/终端：

```sh
scp "game.swf" ark@<掌机IP>:/roms/flash/
scp -r "多文件游戏文件夹" ark@<掌机IP>:/roms/flash/
```

也可登录掌机直接下载：

```sh
ssh ark@<掌机IP>
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.swf"
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.zip" --name "我的游戏"
```

默认账号 `ark`，请登录后及时 `passwd` 改密码。添加完成后重启掌机；开机脚本会自动 `sync-gamelist.sh` 刷新列表。

## 游戏内 FN 菜单

进入游戏后按 **FN / Guide** 打开菜单；**A** 确认、**B** 返回、**FN** 关闭回游戏。首页左侧为菜单，右侧显示当前项详情/滑动条：

- **按键映射**：24 行（10 个手柄键 + Select/Start + 十字键 + 双摇杆方向），每键 1–3 个键盘/鼠标动作，支持连发（按住 / 点按开关）与恢复默认。
- **摇杆与指针测试**：实时轴值/按键、死区、响应曲线图、靶心点击计数。
- **鼠标指针**：无 / 左摇杆 / 右摇杆 / 十字键；单层原生箭头光标。
- **屏幕亮度 / 音量**：带圆形滑块的连续滑动条；游戏内实体音量键显示 0–100% 缓动音量条。
- **进度备份 / 还原**：文件整树备份校验，不是即时存档；还原前自动备份当前进度。
- **保存设置 / 继续 / 退出**：每个游戏独立配置；Select+Start（704/705）或菜单退出回 ES。

## 截图

![摇杆与指针测试](docs/manual/images/menu-calibration.png){width=48%}
![Flash 主题海报](docs/manual/images/theme-flash.jpg){width=48%}

![按键映射](docs/manual/images/menu-bindings.png){width=32%}
![指针来源](docs/manual/images/menu-pointer.png){width=32%}
![开机图轮换](docs/manual/images/boot-art-sheet.jpg){width=32%}

## 安装与系统适配

- **ArkOS4Clone / ArkOS（R36S）**：把 `gamesboom_flash/` 解压到 EASYROMS 根目录即可（准备好的卡直接开机）；普通 ArkOS 卡首次执行一次 `gamesboom_flash/install-arkos.sh`。启动器自动设置 Epic 主题、中文、Flash 海报、swap/zram 防 OOM 和开机图轮换。
- **ROCKNIX（R36S）**：解压到 `/storage/roms/`，执行一次 `gamesboom_flash/install-rocknix.sh`；保留 Sway/Wayland 环境。实机兼容状态以 `compat/results.json` 为准。
- **桌面**：`Launch.cmd` / `Launch.command` / `Launch.sh` 是薄启动脚本；核心是 `desktop.pyw` + `core.py` + `backends.py`。用官方 Ruffle Desktop 渲染和输入，桌面没有掌机 FN 覆盖菜单。
- **其他系统**：新增前端/播放器 ABI 需在 `adapters/` 与 `tests/` 提交适配；不要只改设备名。详见 [docs/adapter.md](docs/adapter.md) 与 [CONTRIBUTING.md](CONTRIBUTING.md)。

## 常见问题

- **游戏进不去 / 闪退**：看 `EASYROMS/gamesboom_flash-data/games/<id>/session.log`；大 SWF 首次加载可能 30–60 秒，请等待。
- **卡顿 / 打开地图卡死**：1GB 内存机型已配置 512MB zram + 512MB swapfile、`MALLOC_ARENA_MAX=2` 等；检查 `cat /proc/swaps`、`dmesg | grep -i oom`。
- **没有声音或音量条不动**：确认 `amixer sget Playback` 可读，FN 菜单首页音量滑块每次 ±5%；实体音量键会显示底部音量条。
- **新增游戏不显示**：退出游戏回 ES 执行 UPDATE GAMES LISTS / 更新游戏列表，或重启掌机。
- **卸载**：删除 `gamesboom_flash/`；存档在 `gamesboom_flash-data/`，备份后自行删除；恢复 `.orig`/`.gamesboom.bak` 备份即可还原原入口和 ES 配置。

## 许可与贡献

MIT（见 [LICENSE](LICENSE)）；第三方边界见 [THIRD_PARTY.md](THIRD_PARTY.md)。不包含 SWF、BIOS、存档、字体或 Ruffle 二进制。欢迎按 Issue/PR 模板提交机型适配、兼容性记录和翻译；本项目不是 Ruffle / RetroArch / PPSSPP 官方项目。
