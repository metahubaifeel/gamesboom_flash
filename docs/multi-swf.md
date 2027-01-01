# 多文件 Flash（多 SWF）游戏支持

一个多文件 Flash 游戏就是一个文件夹，放在 `/roms/flash/`（ROCKNIX 为
`/storage/games-internal/roms/flash/`）下：

```
flash/
  造梦西游/
    0_L4399Main_gamefile-offine-mod.swf
    ActivityInterfacev3840.swf
    ...
    xcmFlashConfig.json
  死神vs火影vs造梦西游/
    用Animate打开我开始玩.swf
    OtherMat_v8.swf
    ...
```

## 启动入口识别

`sync_gamelist.py` 只把一个入口 SWF 展示到 ES，避免资源 SWF 占满列表；优先级：

1. 文件夹内 `xcmFlashConfig.json` / `game.json` / `launch.json` 的
   `core` / `main` / `entry` / `swf` 字段；
2. 根目录 `main.swf` / `root.swf` / `index.swf` / `start.swf` / `launch.swf`；
3. 根目录名称含 `开始玩` / `开始游戏`，或 `start` / `play` / `index` / `launch`
   的 SWF（例如 `用Animate打开我开始玩.swf`）；
4. 根目录第一个 SWF；否则目录内第一个 SWF。

## 运行时

`launch.py` 判断入口 SWF 位于 `/roms/flash/` 子目录时进入多文件模式，把该文件夹
里的资源（包括子目录、SWF、音乐、地图数据等）逐个链接到游戏会话目录，然后使用
补丁键盘播放器 `player/ruffle-native-keys` 启动。每个游戏在
`gamesboom_flash-data/games/<hash>/` 下有独立 storage 和按键 profile。

ROCKNIX 包里也内置了 `ports/rufflehandheld/runtime/core/native_multifile` 作为
回退。旧版 RKH 的 `native_multifile` 固定读取 `/tmp/gdata_`，当前启动器优先使用
`ruffle-native-keys`（读取会话 `./ruffle_data`），所以多文件游戏不需要手工复制
sidecar 到 `flash_data/`。

修改游戏目录后执行一次：

```sh
python3 /storage/roms/gamesboom_flash/sync_gamelist.py /storage/roms
systemctl restart essway.service        # ROCKNIX
# 或 sudo systemctl restart emulationstation  # ArkOS
```

ROCKNIX 若离线在电脑上改卡，路径必须是 `STORAGE/games-internal/roms/flash/`，
不是被 bind mount 遮挡的底层 `STORAGE/roms/flash/`。
