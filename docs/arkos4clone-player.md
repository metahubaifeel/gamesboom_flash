# ArkOS / ArkOS4Clone 掌机播放器与《死神VS火影》按键说明

## 根因（2026-12-31 实机复核）

ArkOS / ArkOS4Clone 自带 Ruffle Handheld 的 `native_v020/ruffle-native.aarch64`
是只处理原生生柄事件的冻结播放器；`quick-menu.so` 为了兼容只监听键盘的 Flash
游戏，会把方向键、ABXY 等物理按键转换成 SDL 键盘事件（`compile-face-profile.py
--free-keys`）。**原版播放器会丢弃这些 SDL 键盘事件**，表现为《死神VS火影》等游戏
里方向键和 ABXY 全部无反应，但 FN 菜单、摇杆指针仍正常。

旧卡实际使用的是打过补丁的键盘播放器：
`/roms/gamesboom_flash/player/ruffle-native-keys`。
判断依据是 `launch.py` 优先选择该文件，且 `session.log` 会显示
`player=ruffle-native-keys`；缺少它时会回落到 `player=ruffle-native.aarch64`。

## 仓库内已持久化

- `player/ruffle-native-keys`：AArch64 补丁播放器，最高要求 GLIBC 2.30，
  SHA-256 `895b103bdbb88a4715972b5863634a78980ed1af52e8aef496adafc11526dffb`。
  许可证与来源见 `player/README.md` 和 `player/LICENSE.Ruffle-Handheld.txt`。
- `presets/bvs26.profile`：《死神VS火影2.6》首次运行的按键档案：
  - 方向键同时发送 方向键 + WASD（`38+87` / `40+83` / `37+65` / `39+68`）
  - ABXY 发送 J / K / U / I（`74` / `75` / `85` / `73`）
  - 首次启动且该游戏还没有独立 profile 时由 `launch.py` 自动播种；用户已有的
    每个游戏独立 profile 不会被覆盖。
- `tools/pack.py`：`arkos` / `arkos4clone` 发布包包含
  `gamesboom_flash/player/ruffle-native-keys`、许可证与 `presets/bvs26.profile`；
  `rocknix-r36s` 包不绑定 ArkOS 的播放器。

## 掌机部署/更新

把发布包解压到 `EASYROMS` 根目录后确认：

```sh
ls -l /roms/gamesboom_flash/player/ruffle-native-keys
sha256sum /roms/gamesboom_flash/player/ruffle-native-keys
# 期望 895b103bdbb88a4715972b5863634a78980ed1af52e8aef496adafc11526dffb
```

如果是从旧卡升级，可直接从旧卡复制该文件到新卡相同路径，并保留可执行权限。
确认 `launch.py` 已存在：

```sh
grep -n 'ruffle-native-keys' /roms/gamesboom_flash/launch.py
```

## 真机确认

重新启动游戏（旧进程不会加载新文件），在掌机上查看最新 session 日志：

```sh
tail -n 20 /roms/gamesboom_flash-data/games/*/session.log
```

应首先看到 `player=ruffle-native-keys`，而不是 `player=ruffle-native.aarch64`；
随后物理手柄输入会记录为 `[in] button ...` / `[in] stick ...`，且游戏内角色能
响应上下左右与 ABXY。日志只能证明输入到达播放器层，最终可玩性仍需在游戏画面中
目视确认。

## 新卡 SSH 提醒

新刷的 ArkOS4Clone 官方 rootfs 可能没有启动 sshd；`ping` 通但 22 端口拒绝连接时，
可在掌机 ES 的联网/共享菜单开启 SSH，或在卡上启用 `ssh.service`。默认用户 `ark`，
首次使用后请修改默认密码。


## 2027-01-02：优先使用 `ruffle-native-turbo`

`player/ruffle-native-turbo`（SHA-256
`2f427aa5ee0d38801cf7c735604ab8770ce5ae9d069d84d7a39db09a10c4c056`，最高 GLIBC 2.30）
在键盘事件播放器基础上加入 FN 菜单恢复时钟、静音 2×/4× 快进、2× MSAA 默认值和
无画面时的短暂休眠。`launch.py` 先找它，再回落 `ruffle-native-keys` 或卡上自带
`ruffle-native.aarch64`；只有 turbo 播放器会收到 `GAMESBOOM_TURBO=1` 和独立会话的
快进状态文件路径。两枚补丁播放器都随 ArkOS / ArkOS4Clone 包发布；旧文件保留以便
单组件回退。隔离 ROCKNIX 试验与未验证项见 `docs/fast-forward.md`。
