<p align="center">
  <img src="docs/images/gamesboom-banner.png" alt="Gamesboom Flash — 把 Flash 小游戏重新装进口袋" width="100%">
</p>

<p align="center">
  <a href="https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.22"><img alt="Release" src="https://img.shields.io/badge/release-0.4.0--alpha.22-deea7e"></a>
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-68756c"></a>
  <a href="compat/results.json"><img alt="Compatibility" src="https://img.shields.io/badge/compatibility-alpha%20testers%20wanted-deea7e"></a>
  <a href="https://github.com/metahubaifeel/gamesboom_flash/issues"><img alt="Issues" src="https://img.shields.io/badge/issues-welcome-68756c"></a>
</p>

<p align="center">
  <strong>简体中文</strong> · <a href="README.en.md">English</a>
</p>

**Gamesboom Flash（机机爆）** 是一个给开源掌机准备的 **Flash（SWF）游戏启动器**。它不重写 Flash 播放器，也不修改系统全局键位；它把 Ruffle Handheld、EmulationStation 和每个游戏的独立配置连在一起，让你把手里合法拥有的 SWF 小游戏重新装进掌机。

> 不附带游戏、ROM、存档或 BIOS。项目当前为 **测试版（alpha）**，欢迎带上机型和现象来一起修。

## 它解决了什么

- **一个游戏一个入口**：多 SWF 游戏不再显示一堆积木文件。目录自动整理为单个可点击条目，资源与存档原样保留。
- **每个游戏独立配置**：24 个物理控制行，每行可同时触发 1–3 个键盘键或鼠标动作；默认 **A = J + 鼠标左键**，长按可设定连发。
- **掌机也能操作 Flash 的鼠标游戏**：左摇杆 / 右摇杆 / 十字键可切为鼠标指针，支持死区、响应曲线和 50%–300% 指针速度。
- **FN 游戏内控制台**：不退出游戏，按 **FN / Guide** 打开菜单。首页分成「游戏 / 操作 / 设备」三组，选中项展开，右侧实时显示对应键位、进度文件或音量/亮度。
- **2× / 4× 快进（实验性）**：FN → 设备页切换游戏速度，快进时静音并显示右上角箭头标记；每次启动恢复 1×，不是跳关或即时存档。新播放器还默认 2× MSAA 并在无新画面时休眠。
- **保存不靠运气**：保存的是完整存档目录的带校验备份，而不是模拟器即时存档；还原先确认、再在下次启动前生效。
- **中英文与低动效开关**：界面中英双语；`GAMESBOOM_REDUCED_MOTION=1` 可关闭动效。

## 界面

<p align="center">
  <img src="docs/images/rocknix-131-fn-home.png" width="48%" alt="ROCKNIX 实机：FN 菜单「游戏」分组">
  <img src="docs/images/rocknix-131-fn-controls.png" width="48%" alt="ROCKNIX 实机：按键映射与右侧键位预览">
  <img src="docs/images/rocknix-131-fn-keyboard.png" width="48%" alt="ROCKNIX 实机：键盘映射编辑，已绑定 J 与鼠标左键">
  <img src="docs/images/rocknix-131-fn-pointer.png" width="48%" alt="ROCKNIX 实机：鼠标指针来源与速度">
</p>
<p align="center"><sub>以上四张来自 ROCKNIX / R36S 实机合成按键测试（640×480，非设计稿）。</sub></p>

<p align="center">
  <img src="docs/images/overlay-console-zh.png" width="72%" alt="游戏内菜单：游戏 / 操作 / 设备三组，按键映射与键盘编辑的本地渲染合集">
</p>
<p align="center"><sub>主机 SDL 实际渲染：四个页面合集（640×480）。</sub></p>

## 支持情况

| 目标 | 状态 | 说明 |
|---|---|---|
| **R36S · ROCKNIX**（RK3326） | 测试版可用 | 已在 ROCKNIX 20261201 / 640×480 实机运行 FN 菜单，完成分组切换、键盘编辑、三动作绑定与指针速度测试；物理按键手感和全部游戏兼容仍欢迎反馈 |
| **R36S · ArkOS4Clone**（RK3326） | 测试版可用 | 有早期实机验证与打包；当前控制台 UI 仍需更多实机回归 |
| **R36S · ArkOS**（RK3326） | 试验中 | 安装脚本已提供；需要卡里已有 Ruffle Handheld 运行时，真机验证较少 |
| **NGP45HT 等 RK3562 机型** | 实验适配 | 现有 dArkOS 启动器通道已用于验证；尚未提供统一安装 ZIP，欢迎提交设备适配 |
| **Windows / macOS / Linux 桌面** | 可用 | 纯 Python Tk 启动器，配合官方 Ruffle Desktop；不需要掌机系统 |
| 其他掌机 | 未适配 | 欢迎按 [适配说明](docs/adapter.md) 贡献 |

逐项证据和未验证项见 [`compat/results.json`](compat/results.json)。**Alpha 不是稳定版**，请不要把 `build-only` 或宿主渲染写成真机通过。

## 安装

### 1. 下载对应压缩包

前往 [v0.4.0-alpha.22 发布页](https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.22)：

| 系统 | 文件 |
|---|---|
| R36S · ROCKNIX | `gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip` |
| R36S · ArkOS4Clone | `gamesboom_flash-0.4.0-alpha.22-arkos4clone.zip` |
| R36S · ArkOS | `gamesboom_flash-0.4.0-alpha.22-arkos.zip` |
| 桌面 Linux / Windows / macOS | `gamesboom_flash-0.4.0-alpha.22-linux.zip` / `-windows.zip` / `-macos.zip` |
| 源码与全部文件清单 | `gamesboom_flash-0.4.0-alpha.22-source.zip`、`SHA256SUMS` |

### 2. ROCKNIX（R36S）

在掌机终端里：

```sh
unzip gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip -d /tmp/gbf
sudo bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sudo systemctl restart essway.service
```

离线读卡器方式、`/storage/roms` 实际是 bind mount 的坑和换卡说明见 [ROCKNIX 说明](docs/rocknix-card.md)。

### 3. ArkOS4Clone / ArkOS（R36S）

关机取卡，把压缩包里的 `gamesboom_flash/` 解压到 **EASYROMS 根目录**，插回开机；普通 ArkOS 卡首次执行一次：

```sh
sudo bash /roms/gamesboom_flash/install-arkos.sh /roms
sudo systemctl restart emulationstation
```

播放器、预设和 FN 菜单字体路径已随包处理；不需要手工改系统输入或桌面主题。详见 [播放器说明](docs/arkos4clone-player.md)。

### 4. Windows / macOS / Linux 桌面

解压对应 ZIP，安装 Python 3 和官方 [Ruffle Desktop](https://ruffle.rs/#downloads)，然后双击 / 运行：

- Windows：`Launch.cmd`
- macOS：`Launch.command`（首次可能右键「打开」）
- Linux：`Launch.sh`（需要 `python3-tk`）

桌面启动器只使用 Python 标准库；它不包含掌机 FN 菜单。

### 让 Agent 帮你安装

把仓库链接和 [`AGENT.md`](AGENT.md) 一起交给 Agent，它会先识别系统再选择对应包。**不要用 R36S 的脚本去套 RK3562 / 其他机型。**

## 放入自己的游戏

| 类型 | 放在哪里 |
|---|---|
| 单文件 `.swf` | `<ROM>/flash/`（ROCKNIX 为 `/storage/roms/flash/`） |
| 多 SWF / 带素材的文件夹 | 整个文件夹原样放 `<ROM>/flash/`，启动/同步后自动整理成一个入口 |

不要重命名 `storage`、`config.ron`、`movie.swf` 等保留路径；不要放符号链接。多文件规则见 [多文件说明](docs/multi-swf.md)，SSH / 拖放 / 自动拉取工具见 [`add_game.py`](overlay/add_game.py)。

## 游戏内 FN 菜单

- **FN / Guide**：打开或关闭菜单；**B** 继续游戏。**Select + Start** 长按约 0.7 秒退出当前游戏并回到 EmulationStation。
- **游戏**：继续游戏、备份进度、还原进度、退出。
- **操作**：按键映射、鼠标指针、摇杆与指针测试、保存设置。
- **设备**：屏幕亮度、音量、界面语言。
- **L1 / R1**：切换分组（会记住每组上次位置）；**A** 进入，**D-pad / 左摇杆** 在当前组移动。
- **修改后记得保存设置**：每个游戏独立保存键位、指针源、速度、死区、曲线和连发；默认不覆盖旧配置。按键映射页的 **A** 是添加/移除动作，**X** 清空当前控制，**B** 完成。

完整安装与操作说明见 [图文手册 PDF](docs/manual/manual.pdf) / [Markdown](docs/manual/manual.md)。

## 常见问题

**为什么 FN 菜单显示 FLASH 占位而不是游戏缩略图？**
ROCKNIX 当前版本的播放器缩略图捕获在测试机上不可用，界面会显示中性占位；这不影响打开菜单、设置或回到游戏。

**为什么退出菜单后游戏声音或输入不对？**
先确认没有同时开两份播放器，并在游戏内重新切到 FN 菜单把指针来源设为「无」或重新保存。遇到问题请附 `gamesboom_flash-data/games/<hash>/session.log` 的最后 40 行，不要发完整存档或游戏文件。

**支持哪些系统？**
目前只有 R36S 系列的 ArkOS4Clone / ArkOS / ROCKNIX 安装包经过维护；NGP45HT 等 RK3562 设备是实验适配，欢迎通过 Issue 提供系统镜像版本、主控、分辨率和输入设备名。

## 贡献

欢迎三类贡献：兼容性报告、新设备适配、文档/翻译/UI 修正。

- 先读 [`CONTRIBUTING.md`](CONTRIBUTING.md)、[`AGENT.md`](AGENT.md) 和 Issue 模板。
- **不要提交游戏、ROM、存档、BIOS、字体或第三方完整镜像**。
- 新增设备请同时提交 `adapters/` 配置、`compat/results.json` 记录和可复现命令；只有实测通过后才能写 `hardware`。
- UI 改动用 640×480 和 1024×768 实际渲染截图说明；不要只换颜色。
- 相关说明：[多文件 SWF](docs/multi-swf.md) · [ROCKNIX 卡](docs/rocknix-card.md) · [UI 设计](docs/ui.md) · [适配器](docs/adapter.md)

## 许可

项目原创代码与文档采用 **MIT**（见 [LICENSE](LICENSE)）。Ruffle 与 `player/ruffle-native-keys` 的许可、OpenMoji 图标署名和游戏版权边界见 [THIRD_PARTY.md](THIRD_PARTY.md)。本项目不是 Ruffle、RetroArch、PPSSPP 或 EmulationStation 的官方项目。
