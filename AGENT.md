# AGENT QUICKSTART — 让 Agent 直接照做

这是一个 R36S 掌机 Flash（SWF，含多文件 SWF）启动器。你不需要手工改系统；按下面选择目标系统并执行对应的发布包和安装脚本即可。

## 1. 选择最新发布包

从本仓库最新 prerelease 下载对应 ZIP：
- **ROCKNIX R36S**：`gamesboom_flash-*-rocknix-r36s.zip`
- **ArkOS4Clone / ArkOS R36S**：`gamesboom_flash-*-arkos4clone.zip` 或 `-arkos.zip`
- 桌面：`-linux.zip` / `-windows.zip` / `-macos.zip`

## 2. ROCKNIX 安装（自动处理内部 ROM 挂载、swap、ES 分类、运行时）

ROCKNIX 启动后会把 `/storage/roms` bind mount 到 `/storage/games-internal/roms`。
**离线写卡必须写到 `games-internal/roms`**，否则开机后文件会消失。

在掌机上（SSH root@IP，或通过掌机终端）：
```sh
unzip gamesboom_flash-*-rocknix-r36s.zip -d /tmp/gbf
sudo bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
systemctl restart essway.service
```

在电脑读卡器上（假设 STORAGE 挂载在 `/media/$USER/STORAGE`）：
```sh
unzip gamesboom_flash-*-rocknix-r36s.zip -d /tmp/gbf
sudo ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE \
  bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sync
sudo umount /media/$USER/STORAGE
```
脚本会自动：
- 复制启动器到 `games-internal/roms/gamesboom_flash`
- 安装包内自带的 Ruffle Handheld 运行时（若卡上没有）
- 安装 `player/ruffle-native-keys` 补丁播放器
- 创建 2GB `/storage/swapfile` 和 `gamesboom-swap.service`（1GB 机型防 OOM）
- 备份 `es_systems.cfg` 并添加顶层 `Gamesboom Flash` 分类

## 3. ArkOS4Clone / ArkOS 安装

```sh
# 把包解压到 EASYROMS 根目录，得到 /roms/gamesboom_flash/
unzip gamesboom_flash-*-arkos4clone.zip -d /tmp/gbf
sudo mkdir -p /roms
sudo cp -a /tmp/gbf/gamesboom_flash /roms/
sudo bash /roms/gamesboom_flash/install-arkos.sh /roms
sudo systemctl restart emulationstation
```
包内已经包含 `player/ruffle-native-keys`、`presets/bvs26.profile` 和 FN 菜单字体路径兼容，无需手工修系统文件。

## 4. 多 SWF（多文件）游戏

把一个游戏文件夹整个放到 `<roms>/flash/` 下（ROCKNIX 为
`/storage/games-internal/roms/flash/`）。入口识别顺序：
1. 文件夹内 `xcmFlashConfig.json` / `game.json` / `launch.json` 的
   `core` / `main` / `entry` / `swf`
2. `main.swf`、`root.swf`、`index.swf`、`start.swf`
3. 名称含 `开始玩` / `开始游戏`（如 `用Animate打开我开始玩.swf`）
4. 顶层第一个 SWF

然后刷新：
```sh
python3 /storage/roms/gamesboom_flash/sync_gamelist.py /storage/roms
systemctl restart essway.service        # ROCKNIX；ArkOS 用 emulationstation
```
详见 `docs/multi-swf.md`。

## 5. 关键文件/排错

- `docs/rocknix-card.md`：ROCKNIX 内部 ROM、swap、FN guide 映射说明
- `docs/arkos4clone-player.md`：为何需要 `ruffle-native-keys`
- `docs/multi-swf.md`：多 SWF 目录与入口规则
- 每次启动日志：`<roms>/gamesboom_flash-data/games/<hash>/session.log`
  - 正常应看到 `player=ruffle-native-keys`、`[quick-menu] FN listener active`
  - 游戏内按 FN 应看到 `button b=5 down` 和 `[quick-menu] opened`
  - 若没有 `opened`，先看是否是字体/映射/内存问题；`dmesg | grep -i oom` 查 OOM
- ArkOS 和 ROCKNIX 的 `/roms` 路径不同；ROCKNIX 不要只写底层 `/storage/roms`。
