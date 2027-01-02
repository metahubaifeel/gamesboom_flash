# AGENT QUICKSTART — 让 Agent 按系统安装

这是一个掌机 Flash（SWF）启动器。不要先让用户手工修系统文件：**先识别系统与主控，再下载对应的发布包并执行包里的安装脚本**。项目不提供游戏、ROM、BIOS 或存档。

## 0. 先问清楚这三件事

1. 设备型号与主控（R36S / RK3326？NGP45HT / RK3562？）
2. 系统镜像（ROCKNIX 20261201？ArkOS4Clone 20261008？普通 ArkOS？）
3. ROM 根目录挂载在哪里（`/roms`、`/storage/roms`，还是离线 `STORAGE` 分区？）

不同主控或系统不要混用脚本、驱动、播放器二进制。当前标准安装包仅面向 **R36S / RK3326**；RK3562 / NGP45HT 属于实验适配，先停下来对照设备环境，再决定是否需要人工部署现有启动器，不能直接运行 R36S 脚本。

## 1. 选择最新发布包

GitHub 发布页：<https://github.com/metahubaifeel/gamesboom_flash/releases>
当前测试版：`v0.4.0-alpha.22`（下载文件名中的版本与页面一致）：

- **ROCKNIX R36S**：`gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip`
- **ArkOS4Clone R36S**：`gamesboom_flash-0.4.0-alpha.22-arkos4clone.zip`
- **ArkOS R36S**：`gamesboom_flash-0.4.0-alpha.22-arkos.zip`
- **桌面**：`gamesboom_flash-0.4.0-alpha.22-linux.zip` / `-windows.zip` / `-macos.zip`
- **源码**：`gamesboom_flash-0.4.0-alpha.22-source.zip`

下载后可用 `SHA256SUMS` 核对。不要下载或分发包含 SWF / ROM 的第三方归档。

## 2. ROCKNIX R36S（RK3326）

关键事实：开机后的 `/storage/roms` 是 `/storage/games-internal/roms` 的 bind mount，离线写卡要写后者。

在掌机上（SSH `root@设备IP`）：

```sh
unzip gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip -d /tmp/gbf
sudo bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sudo systemctl restart essway.service
```

离线读卡器（假设 STORAGE 挂载在 `/media/$USER/STORAGE`）：

```sh
unzip gamesboom_flash-0.4.0-alpha.22-rocknix-r36s.zip -d /tmp/gbf
sudo ROCKNIX_STORAGE_ROOT=/media/$USER/STORAGE \
  bash /tmp/gbf/gamesboom_flash/install-rocknix.sh
sync
sudo umount /media/$USER/STORAGE
```

安装脚本会：

- 复制启动器到 `<ROM>/gamesboom_flash`（实际 ROM 为 `games-internal/roms`）；
- 仅当没有可用运行时，安装包内 `vendor/rocknix/` 的 Ruffle Handheld 与补丁播放器；
- 准备 `/storage/swapfile` 与 `gamesboom-swap.service`（已存在则避免重复 `mkswap`）；
- 备份 `es_systems.cfg`，仅在缺少时添加顶层 `Gamesboom Flash` 系统；
- 注册 `gamesboom-sync.service` 在 `essway.service` 前刷新多 SWF 列表。

不要为了“修复显示”覆盖设备自己的控制器配置、主题、系统服务或网络设置。安装前备份要改的系统文件，不要整卡覆盖。

## 3. ArkOS4Clone / ArkOS R36S（RK3326）

关机取卡，把 `gamesboom_flash/` 解压到 EASYROMS 根目录，保持已有 `ports/rufflehandheld/` 运行时；普通 ArkOS 卡首次执行：

```sh
sudo bash /roms/gamesboom_flash/install-arkos.sh /roms
sudo systemctl restart emulationstation
```

脚本会保留已有游戏、存档、每游戏 profile，并只在需要时改 `/usr/local/bin/flash.sh`（先备份 `.orig`）。如果卡上没有 Ruffle Handheld 运行时，先报告缺失，不要伪造或从网盘抓不明二进制。

## 4. 多 SWF 游戏

把**整个游戏文件夹**放到 `<ROM>/flash/`，然后：

```sh
python3 <ROM>/gamesboom_flash/sync_gamelist.py <ROM>
```

ROCKNIX 重启 `essway.service`；ArkOS 重启 `emulationstation.service`。脚本会把入口整理为 `flash/<游戏名>.swf`，把完整资源移到 `flash_data/<游戏名>/`，ES 只显示一个可点击条目。详见 `docs/multi-swf.md`。不要手动拆散资源或移动入口名，否则存档与 profile 的哈希路径会改变。

## 5. 验证与排错

日志：`<ROM>/gamesboom_flash-data/games/<sha256>/session.log`。

- 正常启动：`player=ruffle-native-keys`、`[quick-menu] FN listener active`。
- 游戏内按 FN：日志出现 `button b=… down`、`[quick-menu] opened`。
- 没有 `opened`：检查 SDL 映射（ROCKNIX 需 `guide:b10`）、字体路径、是否 OOM。
- 闪退：看 session.log 最后 40 行与 `dmesg | grep -i oom`，不要只根据构建通过或启动日志宣称可玩。
- 不要要求用户上传存档、密钥、完整 SWF 或完整卡镜像。

## 6. 参考文件

- `docs/rocknix-card.md`：ROCKNIX 内部 ROM、swap、FN guide 映射
- `docs/arkos4clone-player.md`：补丁播放器与 ArkOS 运行时
- `docs/multi-swf.md`：多文件入口与资源规则
- `docs/ui.md`：当前 FN 菜单交互与验证边界
- `docs/manual/manual.md` / `manual.pdf`：完整用户手册
- `compat/results.json`：实测、宿主渲染与未验证项
