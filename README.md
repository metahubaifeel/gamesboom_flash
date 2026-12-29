# 机机爆 Flash · Jijibao Flash

[English](README.en.md) · [验收表](docs/acceptance.md) · [贡献](CONTRIBUTING.md) · [适配器](docs/adapter.md) · [第三方许可](THIRD_PARTY.md)

**0.1.0-alpha.1：给测试者，不是稳定版。** 一个启动器版本、独立的设备配置、可替换的播放器。不刷机，不改 ES 注册、内核、全局输入、原启动脚本。自备合法取得的本地 SWF 和可信播放器；不包含任何游戏、BIOS、存档、Ruffle 或字体。机机爆与 Ruffle、RetroArch、PPSSPP 无隶属关系。

| 包 | 这次做了什么 | 尚不能承诺 |
|---|---|---|
| arkos4clone | R36S / ArkOS4Clone 20261008 的 ES **Ports 并行入口**；已编译 ARM64 连发模块，模拟卡目录安装/卸载测试 | 尚无本版真机或陌生玩家安装报告；不改原 Flash 顶层入口 |
| linux | 实际 Ruffle Desktop 0.6.0 在 Xvfb 中显示原创色块，读回像素后退出 | 非真屏、非手柄实玩，不能证明音效/存档兼容 |
| windows / macos | 同版本桌面前端源码包，分别提供启动入口 | 未在这些系统执行；不是免依赖的 EXE、DMG 或签名安装包 |
| NGP45HT | 继续使用原来的 release-ui8 / M 菜单；不覆盖 | 本版不是其替代版，未移植其全部十键连发、M 菜单、亮度与游戏特例 |
| ROCKNIX、muOS、EmuELEC、Android、PortMaster 目录发行 | 欢迎按模板提交适配 | **未支持**。Ports 菜单不等于已上架 PortMaster |

## R36S：不用命令行的测试安装

1. 只适用于已装好 Ruffle Handheld v0.8.36-rc4（冻结播放器 v0.7.7）的 **ArkOS4Clone** 测试机。需要系统已有 Python 3.7+、SDL2、Cairo、可用的 SDL 手柄映射、可写的数据盘与可执行的 Ports。中文界面还依赖系统的中文字体（包内不带字体）；默认语言跟随系统，可在首页切换。中文界面还依赖系统的中文字体（包内不带字体）；默认语言跟随系统，可在首页切换。不是此环境，请保留原启动方式。不要为了测试刷机。
2. 关机取卡，用文件管理器打开 **EASYROMS**。解压 arkos4clone 包，将包内的 `ports/Jijibao Flash.sh` 和 `ports/jijibao-flash/` 放到同名位置（不要套两层 ports）。**若已有同名文件或文件夹，取消覆盖**，先移走旧的机机爆测试程序。绝不替换 Ruffle Handheld.sh 或系统 Flash 菜单。
3. 把自己的 SWF 放进 EASYROMS 的 `flash/`；多文件游戏单独建一层文件夹，原样保留相邻资源，进菜单选主 SWF。资源里出现 storage、config.ron、冲突的 movie.swf 或符号链接会拒绝启动。
4. 开机，ES 刷新列表 → **Ports → Jijibao Flash**。先选“测试摇杆与按键”，查看两根摇杆轴值、扳机及按钮；长按右侧面键一秒返回。再选“游戏库” → 游戏 → “按键与连发”。East / West / North 是右、左、上三个逻辑面键，**不假设外壳字母**。方向和这三键可改；这三键可各自选 off / hold / toggle（关闭／按住／点按开关）。改动只用于本游戏。原 NGP 的十键不是这版三键。
5. 选“开始游戏”。先实际同时按 Select + Start 再完全松开，才交给播放器。游戏中同时按住两键 0.7 秒请求退出；停止无响应进程可能丢失尚未写出的进度，先在游戏里保存。退出后先回机机爆菜单，再选“退出到系统”回 ES。没有已映射手柄时不进游戏。此流程已测软件事件，**仍需物理手柄验收**。
6. 新入口走独立的 `jijibao-flash-data/games/<id>/`，不自动迁移原入口存档。同一数据根下游戏改名、移动会改变 ID。退游戏后可在游戏页备份、还原；还原默认取消，会先备份当前进度。这里备份的是文件，不是即时存档。不自动删除备份，请留足空间。可分享该目录的 **profile.json**，不要上传 saves 或整个数据目录。
7. 卸载：完全退出，取卡，仅删除第 2 步的两个新增项目。游戏库、原入口、原存档均不动。新进度留在 `jijibao-flash-data`；要彻底移除时，先复制留存，再自行删除这个独立目录。不要删除整个 ports 或 flash。

## 桌面安装

解压与你系统对应的包到自己的可写目录，保留里面的 jijibao-flash 文件夹。需要 Python 3.7+（含 Tk）和有图形界面的 Ruffle Desktop。Linux 点击 Launch.sh（选择“运行”）；Windows 用 Python Launcher 打开 desktop.pyw；macOS 打开 Launch.command。如系统没有这些依赖，或安全设置不允许打开，**不要关闭系统安全保护**；当前没有一键独立安装包。

点“选游戏库”，选择只存放自己 SWF 的目录；点“选播放器”，选择官方 Ruffle 的**可执行文件**。选择游戏 → “按键”可修改映射 → “开始游戏”先展示有效按键，再打开播放器。键盘与桌面鼠标直接交给 Ruffle，游戏手柄映射由 Ruffle 自己处理，不起第二套注入器。普通退出关闭播放器窗口，失去响应时用启动器的“停止”。桌面包没有连发、掌机摇杆测试或掌机 M 菜单。

桌面数据默认在程序文件夹旁的 **Jijibao Flash Data**。不同游戏库隔离，移动库路径不会删除旧进度，但会获得新命名空间。退出两个程序后删除程序文件夹即可卸载；保留或单独移除数据目录。桌面备份：游戏关闭后复制该数据目录。

## 排错与证据

* 找不到游戏：检查扩展名、游戏库、解压层级；多 SWF 文件夹请选择主文件。库中有 SWF 不等于能运行。
* ArkOS 一点就退：用电脑看 EASYROMS 的 jijibao-flash-data/launcher-error.txt（如能创建）。检查 Python、SDL2/Cairo 和手柄映射，不要修改全局手柄表。出现 player unavailable / unrecognized build 时检查旧包版本；不会自动下载或替换它。
* 黑屏、鼠标不动、某一关卡死：回原入口，不把文件检查当实玩。只提交系统/版本、失败步骤、是否可退出。不要贴凭据、游戏、存档、完整日志。
* 当前证据详见 [兼容性数据](compat/results.json)。没有稳定支持组合；待验收的名单不是广告支持列表。可按 [验收表](docs/acceptance.md) 帮助把候选变成有证据的支持。
