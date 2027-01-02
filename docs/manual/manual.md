# Gamesboom Flash 安装与使用手册

**版本：0.4.0-alpha.22（测试版）**
项目主页：<https://github.com/metahubaifeel/gamesboom_flash>
下载页面：<https://github.com/metahubaifeel/gamesboom_flash/releases/tag/v0.4.0-alpha.22>

> 本手册覆盖 R36S（RK3326）上的 ArkOS4Clone / ArkOS / ROCKNIX 包，以及 Windows / macOS / Linux 桌面启动器。安装包**不包含**游戏 SWF、ROM、BIOS、存档或字体；请使用你合法拥有的游戏文件。

## 1. 它是什么

Gamesboom Flash 是 Flash（SWF）游戏启动器：在 EmulationStation 顶层增加 **Gamesboom Flash** 入口，使用 Ruffle Handheld 播放，进入游戏后按 **FN / Guide** 打开游戏内控制台菜单。

- 多文件 SWF 自动整理为一个可点击入口；
- 每个游戏独立保存键位、指针源、死区、曲线、连发和存档；
- 支持 1–3 个同时动作（键盘键、鼠标左/右键），默认 **A = J + 鼠标左键**；
- 备份/还原针对存档目录文件，不是模拟器即时存档。

## 2. 选择发布包

| 设备 / 系统 | 下载文件 | 备注 |
|---|---|---|
| R36S · ROCKNIX | `gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip` | 包含 Ruffle Handheld 运行时与补丁播放器 |
| R36S · ArkOS4Clone | `gamesboom_flash-0.4.0-alpha.22-arkos4clone.zip` | 使用包内补丁播放器；沿用卡上现有运行时 |
| R36S · ArkOS | `gamesboom_flash-0.4.0-alpha.22-arkos.zip` | 需要卡上已有 Ruffle Handheld 运行时 |
| Windows / macOS / Linux | 对应的 `-windows.zip` / `-macos.zip` / `-linux.zip` | 需要 Python 3 和官方 Ruffle Desktop |
| 源码 | `gamesboom_flash-0.4.0-alpha.22-source.zip` | 源码、构建脚本与校验清单 |
| 校验 | `SHA256SUMS` | 下载后建议校验 |

**RK3562 / NGP45HT 等**目前是实验适配，没有统一 ZIP。不要直接把 R36S 系统脚本套到不同系统的 RK3562 设备上。

## 3. ROCKNIX（R36S）

1. 把 ZIP 解压到掌机 `/tmp` 或电脑临时目录。
2. 在掌机 SSH / 终端中执行：

   ```sh
   sudo bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
   sudo systemctl restart essway.service
   ```

   脚本会备份 `es_systems.cfg`，在缺少时添加 `flash` 系统，准备 2GB `/storage/swapfile` 与 `gamesboom-swap.service`，并同步 `gamelist.xml`。
3. 游戏放 `/storage/roms/flash/`。注意 ROCKNIX 的 `/storage/roms` 开机时是 `/storage/games-internal/roms` 的 bind mount。**离线读卡器写卡**必须写 `games-internal/roms`，或使用：

   ```sh
   sudo ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE \
     bash /media/$USER/STORAGE/.../gamesboom_flash/install-rocknix.sh
   ```

4. 重启后进入顶层 **Gamesboom Flash**。

详细说明及风险边界见 `docs/rocknix-card.md`。

## 4. ArkOS4Clone / ArkOS（R36S）

1. 关机取卡，把 `gamesboom_flash/` 文件夹解压到 **EASYROMS 根目录**。
2. 保持卡上已有 `ports/rufflehandheld/` 播放器运行时，不要手工覆盖它。
3. 普通 ArkOS 卡首次执行一次：

   ```sh
   sudo bash /roms/gamesboom_flash/install-arkos.sh /roms
   sudo systemctl restart emulationstation
   ```

4. 游戏放 `EASYROMS/flash/`。插卡开机后从顶层 **Gamesboom Flash** 选择游戏。

ArkOS 上的内存/swap 配置随镜像和版本不同，不保证与本项目测试卡相同；遇到 OOM 请查看 session.log 与 `dmesg | grep -i oom`。

## 5. 桌面（Windows / macOS / Linux）

1. 安装 Python 3；Linux 还需 `python3-tk`。
2. 从 <https://ruffle.rs/#downloads> 安装官方 Ruffle Desktop。
3. 解压对应 ZIP 后运行：
   - Windows：双击 `Launch.cmd`；
   - macOS：双击 `Launch.command`（被拦截时右键「打开」）；
   - Linux：运行 `Launch.sh`。
4. 在主页选择游戏库文件夹，选中 SWF 后进入详情、检查启动前摘要并开始。关闭 Ruffle 窗口返回启动器。
5. 主页可切换中文 / English；桌面版不包含掌机 FN 菜单。

## 6. 放入游戏

### 单文件

把 `game.swf` 直接放入 `<ROM>/flash/`。

### 多文件（多 SWF / XML / 音频 / 图片）

把**整个原始文件夹**放入 `<ROM>/flash/`，保持相对路径和大小写。运行一次同步或重启：

```sh
python3 /storage/roms/gamesboom_flash/sync_gamelist.py /storage/roms
```

脚本会自动生成：

- `flash/<游戏名>.swf`：唯一的 ES 入口；
- `flash_data/<游戏名>/`：原游戏资源，避免在 ES 扫描目录中出现一堆资源 SWF；
- 更新 `gamelist.xml`，保留已有元数据。

不要只复制主 SWF；不要使用 `storage`、`config.ron`、`movie.swf` 作为文件名，也不要使用符号链接。改名或移动游戏会切换独立的存档/配置命名空间。

## 7. 游戏内 FN 菜单

### 打开与退出

- 游戏内按 **FN / Guide** 打开菜单；再按**关闭并回到游戏**。
- **B** 通常返回/继续；**A** 确定；**L1 / R1** 切换首页分组；**D-pad / 左摇杆** 在当前组移动。
- 长按 **Select + Start** 约 0.7 秒退出当前游戏并回到 EmulationStation。

### 首页三组

首页不再是一次列出 11 项的列表：

- **游戏**：继续游戏、备份进度、还原进度、退出。
- **操作**：按键映射、鼠标指针、摇杆与指针测试、保存设置。
- **设备**：屏幕亮度、音量、界面语言、游戏快进。

焦点行会展开显示动作提示；右侧面板显示当前游戏的实际键位、存档示意图或数值条。切换组后再回来会记住上次焦点。

### 按键映射

- 共 24 行：A/B/X/Y、L1/R1、L2/R2、L3/R3、Select/Start、十字键、左右摇杆方向。
- 进入一行后，**A** 在键盘/鼠标/系统动作页添加或移除一个动作，**X** 清空当前控制，**B** 完成；每个物理控制最多 3 个同时动作。
- 已绑定键用强调色并带 `✓` 表示，白色描边只表示当前导航焦点。
- **Y** 切换连发（关闭 / 按住 / 开关）；**X** 在映射总览恢复默认控制。
- 回首页选择 **保存设置** 后才对当前游戏生效；修改后按继续会提示未保存。

### 鼠标指针

- 来源：无 / 左摇杆 / 右摇杆 / 十字键。
- **L1 / R1** 或左右方向调整指针速度，范围 50%–300%，10% 步进，并写入当前游戏的 `#pointer_speed=NN`。
- 指针页与摇杆测试页各自承担不同功能：前者选来源和速度，后者测死区、曲线、轴值与点击靶心。

### 存档备份与还原

- **备份进度**：复制并校验该游戏存档目录。
- **还原进度**：先选备份，再确认；默认取消。下次启动前生效，替换前会先备份当前文件。
- 不是即时存档，不能回到备份截图时的游戏画面。

### 亮度与音量

- 亮度：设备入口中左右调整，写入后立即生效（取决于背光节点权限）。
- 音量：每次调整 5%，并显示系统音量 OSD；实体音量键可触发底部 OSD 条。

### 快进（补丁播放器）

- FN → **设备** → **快进**，按 **A** 或左右方向在 `1× → 2× → 4× → 1×` 切换，按 **B** 回到游戏。
- 快进时 DSP 静音，右上角显示橙色 `▸▸` / `▸▸▸▸` 标记；每次启动恢复 1×。
- 这是游戏时钟加速，不是跳关或即时存档。需要包内的 `player/ruffle-native-turbo`；旧播放器或卡上自带播放器不显示可用快进。

### 界面语言

设备组内切换中文 / English，并写入当前游戏 profile；不会修改系统全局语言。

## 8. 日志与排错

每次启动日志位于：

```
<ROM>/gamesboom_flash-data/games/<sha256>/session.log
```

正常情况下可见 `player=ruffle-native-turbo`（旧包可能为 `player=ruffle-native-keys`）、`[quick-menu] FN listener active`；打开 FN 时可见 `[quick-menu] opened`。快进切换会记录 `[fast-forward] 2x` / `audio muted`，回到 1× 会显示 `audio restored`。常见问题：

- **FN 不打开**：确认在游戏画面中按的是 Guide/FN 映射键；看日志最后几行是否出现字体、映射或 OOM 信息。
- **从菜单继续时崩溃**：确保使用当前包，不要混用旧 `quick-menu.so` 与旧播放器。
- **黑屏但能看到鼠标指针**：先退出并保留日志；记录系统、游戏、播放器名称和是否设置过 `FLASH_STAGE_QUALITY`。开发中 1× MSAA 曾在 ROCKNIX Wayland 出现同样现象，现已不提供该档位；更新包默认 2× MSAA。
- **大 SWF 慢**：RK3326 上首次加载 30MB 级 SWF 可能接近一分钟；确认没有同时运行两个播放器。
- **play 无响应**：检查 Ruffle 是否支持该 SWF 的 AVM/AIR 特性；Ruffle 并非 100% 兼容全部 Flash 内容，请把报错与游戏名/大小提交到 Issue。
- **光标不对**：确认只启用一个指针来源，并使用新包中的 `arrowcursor.so`。

## 9. 安全卸载

删除游戏卡中的 `<ROM>/gamesboom_flash/` 即可移除启动器；`<ROM>/gamesboom_flash-data/` 中有该启动器保存的配置、存档副本与日志，请自行备份后处理。若安装脚本改过系统启动文件，恢复安装时保留的 `.orig` 或 `.before-gamesboom_flash` 备份。**不要删除你自己的游戏目录或保存卡。**

## 10. 许可与贡献

原创代码和文档使用 MIT 许可；Ruffle、补丁播放器、OpenMoji 图标与游戏版权边界见仓库 `THIRD_PARTY.md`。项目不是 Ruffle 或 EmulationStation 的官方项目。

欢迎提交设备适配与兼容性报告；不要上传游戏 SWF、ROM、BIOS、存档或密钥。证据记录格式与检查命令见 `compat/results.json`、`CONTRIBUTING.md` 和 `AGENT.md`。
