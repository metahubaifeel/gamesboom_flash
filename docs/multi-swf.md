# 多文件 Flash（多 SWF）游戏：自动变成单选入口

把整个多 SWF 游戏文件夹直接拖进 `<roms>/flash/` 即可；**不需要用户自己判断
点哪个 SWF**。

`sync_gamelist.py` 会对 `flash/` 下的每个子文件夹执行自动整理：

1. 识别入口 SWF：
   - `xcmFlashConfig.json` / `game.json` / `launch.json` 的
     `core` / `main` / `entry` / `swf` 字段优先；
   - 其次 `main.swf` / `root.swf` / `index.swf` / `start.swf` / `launch.swf`；
   - 再找根目录名含 `开始玩` / `开始游戏`，或 `start` / `play` / `index` /
     `launch` 的 SWF（例如 `用Animate打开我开始玩.swf`）。
2. 把入口 SWF 复制到 `flash/<游戏名>.swf`，作为 ES 中唯一可点的游戏条目。
3. 把原文件夹整体移动到 `flash_data/<游戏名>/`（不在 `flash/` 扫描树里，
   不会占满 ES 列表）。
4. `launch.py` 检测到顶层 `<游戏名>.swf` 有对应的 `flash_data/<游戏名>/`，
   自动进入多文件模式，把资源全部软链接进本次会话目录，再启动 Ruffle。
5. 原有的游戏名、playcount、lastplayed 等 gamelist 元数据会保留迁移。

所以 ES 的 Flash 列表只显示：

```
flash/
  kingdomrush.swf
  死神VS火影2.6.swf
  死神vs火影vs造梦西游.swf   ← 自动生成的单一入口
  造梦西游.swf               ← 自动生成的单一入口
  冒险王·神兵传奇.swf        ← 自动生成的单一入口
flash_data/
  死神vs火影vs造梦西游/      ← 完整资源，不显示在 ES 列表
  造梦西游/
  冒险王·神兵传奇/
```

刷新命令：

```sh
python3 /storage/roms/gamesboom_flash/sync_gamelist.py /storage/roms
systemctl restart essway.service        # ROCKNIX
# sudo systemctl restart emulationstation  # ArkOS
```

ROCKNIX 离线写卡必须写到 `STORAGE/games-internal/roms/`；`flash_data/` 和
`flash/` 同级，不需要手动编辑 ES 系统配置或判断主 SWF。
