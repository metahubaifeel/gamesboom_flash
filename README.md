# Gamesboom Flash · gamesboom_flash

[![Release](https://img.shields.io/github/v/release/metahubaifeel/gamesboom_flash?include_prereleases&label=release)](https://github.com/metahubaifeel/gamesboom_flash/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-5ee7c3)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-R36S%20%7C%20Windows%20%7C%20macOS%20%7C%20Linux-5ee7c3)](#安装方法)
[![i18n](https://img.shields.io/badge/i18n-zh--CN%20%7C%20en--US-5ee7c3)](docs/i18n.md)

简体中文 | [English](README.en.md)

**在 R36S 掌机和 Windows / macOS / Linux 电脑上运行本地 Flash（SWF）游戏的统一启动器。**  
不刷机，不改系统全局输入，不捆绑游戏；一个项目同时提供掌机顶层 Flash 入口、游戏内 FN 菜单和桌面启动器。

[下载 0.4.0-alpha.6](https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.6) · [图文手册 PDF](https://github.com/metahubaifeel/gamesboom_flash/releases/download/v0.4.0-alpha.6/manual.pdf) · [网页手册](docs/manual/index.html) · [兼容性记录](compat/results.json) · [UI 设计说明](docs/ui.md) · [多语言说明](docs/i18n.md)

## 项目定位

- 掌机：EmulationStation 顶层 **Gamesboom Flash** 分类启动游戏；游戏内 **FN / Guide** 打开控制台风格菜单，管理按键映射、连发、鼠标指针、摇杆死区/曲线、亮度、音量、文件备份与可靠退出。
- 桌面：纯 Python 标准库启动器（Tk），自动检测 Ruffle Desktop，管理游戏库、每个游戏的按键/连发和文件备份。
- 不修改系统全局输入映射，不打包 SWF、ROM、存档、BIOS；掌机包附带带许可证的 `player/ruffle-native-keys` 键盘兼容播放器（见 [播放器说明](docs/arkos4clone-player.md)）。

## 当前状态与真实证据

当前版本：**0.4.0-alpha.6**（预发布，ROCKNIX FN 字体/映射、swap 与多 SWF 修复）。Agent 直接先读 [`AGENT.md`](AGENT.md)。以下按证据等级如实区分，未完成的真机验收不写成已通过。

| 项目 | 当前状态 | 证据 |
|---|---|---|
| 掌机 ES 顶层 Flash 入口 | 已实机确认：开机直接进入 **Gamesboom Flash**；主题海报、OpenMoji 键盘/鼠标/手柄图、9 款游戏列表可见 | 真机截图 `docs/images/es-flash.png` |
| 游戏内 FN 菜单 UI（0.4.0） | 设计 token + 可复用组件 + 页面动效 + 中英文 locale；已构建并部署到 ArkOS4Clone 测试机，真机 session.log 确认 `quick-menu.so` 启动与 1x 指针加载 | 实际渲染截图、主机测试、真机加载日志；**实体手柄手感仍需用户确认** |
| “继续游戏”退回 ES 的崩溃 | 已定位根因：退出菜单路径在 `TTF_Quit()` 之后关闭第二个字体，触发 `player exit=-11` SIGSEGV；已调整顺序并加注释 | 设备 `session.log` 证据 + 修复代码；待实机确认 |
| 启动器 UI（`handheld.py` / SDL+Cairo） | 主页、游戏库、详情/操作、按键与连发、手柄测试、备份/还原、启动前检查、加载、错误、退出确认、中英文切换全部重做 | 同一套真实渲染代码输出 640×480 与 1024×768 截图 |
| 桌面启动器 UI（`desktop.pyw` / Tk） | 主页、游戏库、详情、按键与连发、还原确认、启动前提示、加载、错误提示重做 | Xvfb 下实际 Tk 窗口截图；Python 编译检查 |
| Ruffle Desktop 播放器 | 核心调用层未改动；Linux Xvfb 冒烟测试曾确认 Ruffle 实际渲染 | `tests/desktop_smoke.py`（需本机 Ruffle） |
| 全机型稳定性 | 未声称全部通过；部分仅为构建/宿主渲染验证 | 见 `compat/results.json` |

## 安装方法

| 你的系统 | 下载包 | 需要准备 | 启动方式 |
|---|---|---|---|
| **Windows 10/11** | [最新版](https://github.com/metahubaifeel/gamesboom_flash/releases/latest) 里的 `gamesboom_flash-*-windows.zip` | Python 3（勾选 Add python.exe to PATH）+ 官方 [Ruffle Desktop](https://ruffle.rs/#downloads) | 解压 → 双击 **`Launch.cmd`** → 选游戏库 → 打开详情 → 开始游戏 |
| **macOS** | `gamesboom_flash-*-macos.zip` | Python 3 + Ruffle Desktop | 解压 → 双击 **`Launch.command`**（首次被拦时右键“打开”） |
| **Linux** | `gamesboom_flash-*-linux.zip` | `python3-tk`（Ubuntu/Debian：`sudo apt install python3-tk`）+ Ruffle Desktop | 解压 → 运行 **`Launch.sh`** |
| **R36S · ArkOS4Clone / ArkOS** | `gamesboom_flash-*-arkos4clone.zip` 或 `-arkos.zip` | 卡里已有 Ruffle Handheld 目录（包内已附 `player/ruffle-native-keys`） | 关机取卡，把包里的 `gamesboom_flash/` 解压到 **EASYROMS 根目录**；普通 ArkOS 卡首次执行一次 `gamesboom_flash/install-arkos.sh`；插卡开机，在顶层 **Gamesboom Flash** 选游戏 |
| **R36S · ROCKNIX** | `gamesboom_flash-*-rocknix-r36s.zip` | 无需预装（包内附 Ruffle Handheld 运行时与补丁播放器） | 按 [ROCKNIX 安装说明](docs/rocknix-card.md)：离线用 `ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE` 运行 `install-rocknix.sh`，不要只写底层 `/storage/roms` |
| Android / iOS / 其他掌机 | 暂未提供 | — | 未适配；欢迎按 [适配说明](docs/adapter.md) 贡献 |

桌面版首次使用：安装 Python 3 和 Ruffle Desktop；解压后启动；启动器会自动检测常见 Ruffle 路径，检测不到就在主页点“Ruffle 播放器”手动选择；点“游戏库”选自己的 SWF 文件夹；选中游戏查看详情与按键，开始游戏前会显示启动前检查；关闭 Ruffle 窗口回到启动器。桌面不包含掌机 FN 覆盖菜单。

### 添加游戏：电脑拖放 / SSH

**单文件与多文件规则：** 单文件 `xxx.swf` 直接放 `EASYROMS/flash/`；带资源的多文件游戏在 `EASYROMS/flash/` 下保留原文件夹结构，把主 SWF 和全部资源一起放入（例如 `乐高格斗忍者/main.swf`）。不要使用 `storage`、`config.ron`、`movie.swf` 作为游戏目录/文件名。

**多文件（多 SWF）游戏规则：** 把整个文件夹放到 `flash/` 下，入口识别支持 `xcmFlashConfig.json`/`game.json` 的 `core` 字段、`main.swf`、`用Animate打开我开始玩.swf` 等；详见 [多文件说明](docs/multi-swf.md)。

**方法 A · 电脑下载后拖放（新手）：** 下载 `.swf`（多文件先解压）→ 关机拔卡插读卡器 → 打开 `EASYROMS\flash` → 单文件拖进根目录，多文件把**整个文件夹**拖进去 → 安全弹出 → 插回掌机开机。开机时 `sync-gamelist.sh` 自动刷新列表。

<img src="docs/images/add-games-drag-drop.png" width="640" alt="把下载好的 SWF 文件或整个游戏文件夹拖进内存卡 EASYROMS/flash">

**方法 B · SSH 上传或掌机直接下载：** 掌机与电脑连同一 Wi-Fi，在 ArkOS 中开启 SSH / Remote Services；默认用户 `ark`，拿到卡后请及时用 `passwd` 改密码。

```sh
# 从电脑上传（单文件 / 整个文件夹）
scp "死神VS火影2.6.swf" ark@<掌机IP>:/roms/flash/
scp -r "乐高格斗忍者" ark@<掌机IP>:/roms/flash/

# 或登录掌机直接下载 SWF / zip，自动校验并刷新 gamelist
ssh ark@<掌机IP>
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.swf"
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.zip" --name "我的游戏"
```

`add_game.py` 会校验 SWF 头、拒绝覆盖已有文件、拒绝 zip 路径穿越，并自动刷新 `gamelist.xml`。也可以手动执行 `/roms/gamesboom_flash/sync-gamelist.sh` 后重启 EmulationStation。

## 支持设备

| 目标 | 状态 | 说明 |
|---|---|---|
| R36S · ArkOS4Clone 20261008 | 实机进入过 ES Flash、主题和游戏列表；0.4.0 新 UI、动效、1x 指针已部署并确认加载 | 主要开发目标；RK3326，1GB 内存，已配置 zram + swap |
| R36S · ArkOS | 适配器与安装脚本已提供，未完成同等级真机验证 | 需要已有 Ruffle Handheld 播放器 |
| R36S · ROCKNIX | 适配器与安装脚本已提供；Wayland/Sway 环境保留 | 未完成本轮新 UI 实机验证 |
| Windows 10/11 桌面 | UI 与 Python 编译通过检查；Ruffle Desktop 路径自动检测 | 未在本次改动中运行真实 Windows 播放器 |
| macOS 桌面 | 共享同一套 `desktop.pyw`；未实机运行 | 需 Python 3 + Ruffle Desktop |
| Linux 桌面 | UI 在 Xvfb 下实际渲染；Ruffle Desktop 冒烟测试流程保留 | 需要 `python3-tk` |
| Android / iOS / 其他掌机 | 不支持 | 需要新的前端/播放器适配，见 Issue 模板 |

## 实机与界面截图

以下截图均来自**实际运行代码**：游戏内菜单来自当前 `quick-menu.c` 的软件渲染，启动器来自 `handheld.py` 的 SDL/Cairo 渲染，桌面版来自 Xvfb 下真实 Tk 窗口；不是设计稿或合成效果图。

### 真机画面

<p>
<img src="docs/images/es-flash.png" width="48%" alt="R36S 真机 EmulationStation 顶层 Gamesboom Flash，9 款游戏可用">
<img src="docs/images/real-game.png" width="48%" alt="R36S 真机运行 Kingdom Rush">
</p>

### 新旧 UI 对比（游戏内 FN 菜单）

<img src="docs/images/ui-before-after.png" width="100%" alt="重做前旧版游戏内菜单与 0.3.0 OLED 控制台风格界面对比">

### 游戏内 FN 菜单（640×480，支持 1024×768 等比缩放与中英文）

<p>
<img src="docs/images/ui-overlay-home-zh.png" width="48%" alt="游戏内菜单首页：左侧导航、右侧详情">
<img src="docs/images/ui-overlay-controls-zh.png" width="48%" alt="按键映射页">
<img src="docs/images/ui-overlay-pointer-zh.png" width="48%" alt="鼠标指针来源设置">
<img src="docs/images/ui-overlay-pointer-en.png" width="48%" alt="Mouse pointer source page in English">
<img src="docs/images/ui-overlay-stick-test-zh.png" width="48%" alt="手柄与摇杆测试页">
<img src="docs/images/ui-overlay-key-picker-zh.png" width="48%" alt="键盘按键选择页">
<img src="docs/images/ui-overlay-restore-confirm-zh.png" width="48%" alt="还原进度确认弹窗">
<img src="docs/images/ui-overlay-home-en.png" width="48%" alt="游戏内菜单英文界面">
<img src="docs/images/ui-overlay-home-1024.png" width="48%" alt="游戏内菜单 1024×768 缩放效果">
</p>

### 启动器界面（SDL/Cairo，640×480 与 1024×768）

<p>
<img src="docs/images/ui-launcher-home-zh.png" width="48%" alt="启动器主页">
<img src="docs/images/ui-launcher-library-zh.png" width="48%" alt="游戏库列表">
<img src="docs/images/ui-launcher-game-zh.png" width="48%" alt="游戏详情与操作菜单">
<img src="docs/images/ui-launcher-controls-zh.png" width="48%" alt="按键与连发设置">
<img src="docs/images/ui-launcher-controller-test-zh.png" width="48%" alt="手柄测试页">
<img src="docs/images/ui-launcher-before-launch-zh.png" width="48%" alt="启动前检查">
<img src="docs/images/ui-launcher-restore-confirm-zh.png" width="48%" alt="还原确认弹窗">
<img src="docs/images/ui-launcher-error-zh.png" width="48%" alt="错误提示弹窗">
<img src="docs/images/ui-launcher-home-en.png" width="48%" alt="启动器英文界面">
<img src="docs/images/ui-launcher-controls-en.png" width="48%" alt="启动器英文按键与连发页面">
<img src="docs/images/ui-launcher-home-1024.png" width="48%" alt="启动器 1024×768 效果">
</p>

### 桌面启动器（Windows / macOS / Linux，1024×768）

<p>
<img src="docs/images/ui-desktop-home-zh.png" width="48%" alt="桌面启动器主页">
<img src="docs/images/ui-desktop-library-zh.png" width="48%" alt="桌面游戏库">
<img src="docs/images/ui-desktop-game-zh.png" width="48%" alt="桌面游戏详情">
<img src="docs/images/ui-desktop-controls-zh.png" width="48%" alt="桌面按键与连发设置">
<img src="docs/images/ui-desktop-before-launch-zh.png" width="48%" alt="桌面启动前检查">
<img src="docs/images/ui-desktop-restore-confirm-zh.png" width="48%" alt="桌面还原确认弹窗">
</p>

## 按键说明

### 掌机游戏内 FN 菜单

- 游戏内按 **FN / Guide** 打开菜单；**十字键 / 左摇杆** 移动；**A** 确定；**B** 返回或继续；**FN** 直接关闭回游戏。
- **Select + Start**（R36S 键码 704/705）同时按住约 0.7 秒退出游戏并回到 EmulationStation。
- 首页：按键映射、摇杆与指针测试、鼠标指针、屏幕亮度（左右调整）、音量（左右每次 ±5%）、备份进度、还原进度、界面语言（中文 / English）、保存设置、继续游戏、退出游戏。退出游戏默认选中“取消”，危险操作使用红色确认。
- **按键映射**：24 行（A/B/X/Y、L1/R1、L2/R2、L3/R3、Select/Start、十字键、左右摇杆方向）。按 **A** 打开可视键盘/动作选择，每键可组合 1–3 个键盘键或鼠标左/右键；按 **Y** 循环连发模式（关闭 → 按住 → 点按开关）；按 **X** 恢复默认；回首页按“保存设置”才写入本游戏配置。
- **鼠标指针**：无 / 左摇杆 / 右摇杆 / 十字键；单层原生箭头光标。
- **摇杆与指针测试**：实时左右轴值与按键；十字键左右调死区（5%–50%），上下调曲线（0.50×–2.50×）；把指针移到靶心按鼠标左键计数。
- **备份 / 还原**：复制并校验整棵存档目录；还原前自动备份当前进度，下次启动时生效，不是即时存档。
- **音量 / 亮度**：实体音量键触发底部缓动音量条；亮度立即生效。
- 修改在回首页选择“保存设置”后写入当前游戏；每个游戏独立配置和存档目录。

### 桌面启动器

- 键盘：方向键移动，**Enter / Space** 确认，**Esc / Backspace** 返回；鼠标点击卡片、列表和按钮。默认焦点停在“取消”等安全选项，退出时弹出确认。
- 游戏内鼠标使用系统指针；关闭 Ruffle 窗口即回到启动器。

## 兼容性

完整逐项记录与证据等级见 [compat/results.json](compat/results.json)。`build-only` 仅表示代码可构建/编译，`offscreen` 表示宿主渲染或测试通过，`hardware` 表示在实体设备上验收；未达到 `hardware` 的项目不写成稳定通过。播放器使用 Ruffle Handheld 原生 `native_v020`/多文件构建，并通过 SHA-256 固定；ArkOS/ArkOS4Clone 包额外附带带许可证的 `player/ruffle-native-keys`，详见 [播放器说明](docs/arkos4clone-player.md)。

动效与可访问性：页面切换使用共享元素转场与 30ms 错峰入场，token 见 `motion.py` / `overlay/motion.h`；设置 `GAMESBOOM_REDUCED_MOTION=1`（或 `FLASH_REDUCED_MOTION=1`）可关闭全部动效。

多语言：界面文案抽到 `locales/zh-CN.json` / `locales/en-US.json`，命名采用 `namespace.key`；桌面与掌机启动器通过 `i18n.py` 读取并持久化语言选择，覆盖层通过 `tools/gen_locales.py` 生成的 C 表读取，缺失 key 自动回退到英文。详见 [docs/i18n.md](docs/i18n.md)。

测试命令：

```sh
python3 tools/validate.py
SDL_VIDEODRIVER=dummy python3 -m unittest discover -s tests -v
# 渲染游戏内菜单截图（需要主机 SDL2/SDL2_ttf 与 Noto CJK）
cc -std=gnu11 -O2 -Ioverlay overlay/test-menu-pages.c ... -o /tmp/test-menu-pages
/tmp/test-menu-pages 640 /tmp/out
```

## 贡献方式

欢迎提交机型适配、兼容性记录、翻译和 UI/交互改进；请先读 [CONTRIBUTING.md](CONTRIBUTING.md) 与 Issue/PR 模板：

- 不提交游戏、ROM、存档、BIOS、字体；仅允许带许可证与校验和的掌机兼容播放器（`player/`）。
- 只通过 `adapters/` 与 `compat/results.json` 添加设备支持，并在 PR 中写清验证环境、命令与证据等级。
- 新增 UI 请复用 `overlay/ui-kit.h`（掌机覆盖层）或 `ui_kit.py`（Python 启动器）的 token 和组件，不另起一套颜色/圆角/间距。

## 许可证

MIT，见 [LICENSE](LICENSE)。第三方素材与许可边界见 [THIRD_PARTY.md](THIRD_PARTY.md)：OpenMoji 图标为 CC BY-SA 4.0；Epic 主题按其原许可使用。本项目不是 Ruffle、RetroArch、PPSSPP 或 EmulationStation 官方项目。
