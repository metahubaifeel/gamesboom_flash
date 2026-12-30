# Gamesboom Flash 安装与使用手册

**版本：0.2.0-alpha.6**  
项目地址：<https://github.com/metahubaifeel/gamesboom_flash>  
下载页面：<https://github.com/metahubaifeel/gamesboom_flash/releases>

> 本手册适用于 R36S（RK3326）掌机。Flash 游戏在 EmulationStation 的**顶层 Flash 分类**里启动，进入游戏后按 **FN** 打开 Gamesboom 菜单。安装包不包含游戏、BIOS、存档、字体或 Ruffle 播放器。

## 1. 你需要准备什么

- 一台 R36S，系统为 **ArkOS4Clone / ArkOS**（或 **ROCKNIX**）
- 内存卡（建议 32GB 以上），以及可读写卡的电脑
- 已安装的 **Ruffle Handheld 原生播放器**
  `ports/rufflehandheld/runtime/core/native_v020/ruffle-native.aarch64`
  （播放器是运行 Flash 的核心，本项目只提供启动器、菜单和控制层，不分发 Ruffle）
- 合法取得的 `.swf` 游戏文件
- 系统已有 Python 3.7+、SDL2、SDL2_ttf 与中文字体（ArkOS / ROCKNIX 自带）

## 2. 卡里的文件怎么放

选择对应压缩包：

| 系统 | 下载文件 |
|---|---|
| ArkOS4Clone / ArkOS（R36S） | `gamesboom_flash-0.2.0-alpha.6-arkos4clone.zip`（或 `-arkos.zip`） |
| ROCKNIX（R36S） | `gamesboom_flash-0.2.0-alpha.6-rocknix-r36s.zip` |
| 桌面 Linux / Windows / macOS | 对应桌面包（可选） |

### ArkOS4Clone / ArkOS

1. 关机，拔出内存卡，用读卡器插入电脑。
2. 打开卡的 **EASYROMS** 分区。
3. 把压缩包里的 `gamesboom_flash/` 文件夹解压到 EASYROMS **根目录**。完成后应当看到：

   ```
   EASYROMS/
   ├── flash/                 ← 放 .swf 游戏
   ├── gamesboom_flash/       ← 启动器菜单、脚本、开机图、主题素材
   ├── ports/                 ← 原有模拟器/PortMaster，不用改动
   └── themes/                ← 主题（保留原有 Epic 主题）
   ```

4. 不要删 `ports/rufflehandheld/` 里的播放器文件。
5. 如果是已经准备好的机机爆/客户卡，插回掌机开机即可；如果是普通 ArkOS 卡，首次在电脑或掌机上执行一次 `gamesboom_flash/install-arkos.sh`，它会把 `/usr/local/bin/flash.sh` 备份为 `.orig` 并指向新启动器。
6. 安全弹出卡，插回 R36S 开机。

### ROCKNIX

1. 把 `gamesboom_flash/` 解压到 `/storage/roms/`。
2. 首次执行一次 `gamesboom_flash/install-rocknix.sh`；脚本会备份 `es_systems.cfg`，只在缺少时添加顶层 `Flash` 分类。
3. 游戏放到 `/storage/roms/flash/`，开机后从顶层 **Gamesboom Flash** 进入。

## 3. 把游戏放进卡里

- **单文件游戏**：把 `xxx.swf` 直接放进 `EASYROMS/flash/`。
- **带资源的游戏**（多个 SWF、XML、音频、图片）：在 `EASYROMS/flash/` 下新建一个子文件夹，把主 SWF 和全部同目录资源原样放进去，再在菜单里选主 SWF。

```
EASYROMS/flash/
├── kingdomrush.swf
└── 另一个多文件游戏/
    ├── main.swf
    ├── assets/
    └── data.xml
```

> 不要修改游戏文件、不要放 `storage`、`movie.swf`、`config.ron` 这类保留名字；带符号链接的包会被拒绝。

## 4. 开机后的画面

首次进游戏时，启动器会自动：

- 将 ES 主题设为 **R36S-theme-epic**，写入中文 `Language=zh-CN`；
- 给 Epic 主题补上 `flash` 页面、**GAMESBOOM / FLASH** 海报（使用原 Flash 主视觉图，不加叠字）；
- 把 ES 里的系统名显示为 **Gamesboom Flash**；
- 配置 512MB zram + 512MB swapfile，防止 R36S 的 1GB 内存被 ES 和 Ruffle 用满；
- 安装开机图轮换：每次开机自动换下一张 `/boot/logo.bmp`（共 30 张 640×480 开机图）。

![Flash 主题海报（原图，无叠字）](images/theme-flash.jpg){width=80%}

![开机图轮换中的 30 张图](images/boot-art-sheet.jpg){width=100%}

> 在普通的 ArkOS 卡上，主题/中文会在第一次进游戏时自动写入；开机图服务也会在第一次进游戏时自动安装。之后重启即生效。无需手动进设置调整主题或语言。

## 5. 游戏内操作：FN 菜单

进入游戏后，按手柄的 **FN / Guide 键** 打开菜单。菜单会覆盖在游戏上方，左右/十字键移动，**A** 确定，**B** 返回，**FN** 关闭菜单回到游戏。

![游戏内菜单首页](images/menu-home.png){width=85%}

首页项目：

| 项目 | 说明 |
|---|---|
| 按键映射 | 24 行完整映射；A/B/X/Y、L1/R1、L2/R2、L3/R3、Select/Start、十字键、左右摇杆方向 |
| 摇杆与指针测试 | 自定义死区、响应曲线、点击测试 |
| 鼠标指针 | 无 / 左摇杆 / 右摇杆 / 十字键 |
| 屏幕亮度 | 左右调整并显示滑块（0–100%） |
| 音量 | 左右调整，每次 ±5%，显示滑块与百分比 |
| 备份进度 | 把该游戏存档整树备份并校验 |
| 还原进度 | 先选择备份，再确认；不是即时存档 |
| 保存设置 | 保存当前草稿（按键/指针/死区/曲线/连发） |
| 继续游戏 | 关闭菜单并回到游戏；未保存草稿丢弃 |
| 退出游戏 | 正常退出并回到 ES |

> 修改后要选中 **保存设置** 才会写入本游戏配置。拖动菜单里的滑块时，滑块和百分比会连续变化；游戏内按实体音量键会在画面底部显示带缓动的音量条。

### 5.1 按键映射

![按键映射页面](images/menu-bindings.png){width=85%}

- 每行是一个物理按键/方向；进入一行后可用可视键盘选择 **1～3 个动作**（键盘键或鼠标左/右键）。
- 在按键行按 **Y** 循环：普通 → 按住连发 → 点按开关连发。
- 按 **X** 恢复本页默认。
- 按 **B** 返回首页；只有回到首页选 **保存设置** 后才生效。
- 每个游戏的配置独立存放，不会影响其他游戏。

### 5.2 鼠标指针

![鼠标指针来源](images/menu-pointer.png){width=85%}

可选：**无** / **左摇杆** / **右摇杆** / **十字键**。  
选为指针的那组方向只移动鼠标，不再同时触发方向键。光标使用单层原生箭头，不会出现两个十字准星。

### 5.3 摇杆与指针测试

![摇杆与指针测试页](images/menu-calibration.png){width=85%}

- 上方两个圆盘显示左右摇杆实时 X/Y 数值；按键卡片显示当前按下的键。
- **死区**：十字键左右调整（5%–50%）。
- **响应曲线**：十字键上下调整（0.50×–2.50×），右侧显示曲线图。
- **点击测试**：移动指针到右侧靶心，按配置里的鼠标左键，命中次数增加。
- 调整完成后回首页选 **保存设置**，该设置只对当前游戏生效。

### 5.4 音量与亮度

- **音量**：FN 菜单首页选中「音量」，左右每次调整 5%；游戏内按掌机实体音量键时，底部会出现一条 0–100% 连续变化的音量条（180ms 缓动），不会卡在 0%/1%。
- **亮度**：首页选中「屏幕亮度」，左右调整，立即生效。
- 音频输出路径（喇叭/耳机）由 ArkOS 原有音量键服务管理，本启动器不覆盖系统混音器配置。

### 5.5 备份、还原与退出

- **备份进度**：复制整个 `storage/` 存档树并校验。
- **还原进度**：选中备份 → 二次确认 → 退出到系统；下次启动前替换文件，替换前会先备份当前进度。不是模拟器即时存档，也不会回到截图时刻。
- **退出**：
  - 菜单里选「退出游戏」；
  - 或按 **Select + Start**（R36S 键码 704/705），只向当前 Ruffle 进程发信号，ES 自动恢复；
  - 如遇到彻底卡死的进程，菜单退出会触发清理，最多等待几秒后结束子进程。

## 6. 真机游戏画面

![R36S 真机运行 Kingdom Rush](images/real-game.png){width=85%}

上面是从 R36S 实际屏幕抓取的画面。第一次打开较大的 SWF（如 32MB 的 Kingdom Rush）在 RK3326 上可能需要约 40 秒加载；加载期间黑屏/未响应是正常的，请耐心等待，不要连续按退出。加载完成后即可操作。

## 7. 性能与卡顿说明

R36S 只有约 918MB 可用内存，而 EmulationStation 与 Ruffle 会同时运行。本版本已做：

- 卡内持久化 **512MB zram + 512MB swapfile**，`vm.swappiness=80`；
- Ruffle 以 `MALLOC_ARENA_MAX=2`、`MALLOC_TRIM_THRESHOLD_=131072`、`MALLOC_MMAP_THRESHOLD_=131072` 运行；
- `quick-menu.so` 按 Cortex-A35 `-mcpu=cortex-a35 -O3` 编译；
- 单层光标，关闭菜单不做动画，不做后台解码；
- 更多说明见仓库 `docs/performance.md`（包含 Arm 开发工具入口）。

> 如果游戏在读取大地图时卡顿，先确认 swap 已启用：`cat /proc/swaps` 应看到 `/dev/zram0` 和 `/swapfile`；或查看 `dmesg | grep -i oom` 是否有内存不足。游戏内日志在 `gamesboom_flash-data/games/<id>/session.log`。

## 8. 常见问题

**Q：点游戏后马上回到 ES？**  
查看 `/roms/gamesboom_flash-data/games/<id>/session.log`。常见原因：配置文件格式不兼容、播放器缺失、SWF 头损坏或 OOM。当前版本已修复 Python 3.7 组合键 bug 和 OOM。

**Q：第一次打开很慢，是卡死了吗？**  
大 SWF 首次加载需要 30–60 秒，期间请不要反复退出；加载完成后 FN 菜单才可响应。

**Q：按 FN 没反应？**  
确认按的是掌机 **FN/Guide** 键，且游戏已经进入可操作画面；菜单日志在 `session.log` 里会显示 `[quick-menu] opened`。

**Q：为什么光标不是箭头或有重影？**  
本版本已用 `arrowcursor.so` 替换旧的十字准星叠加层，只保留单层原生箭头；如果看到旧画面，重新进一次游戏或重启即可。

**Q：怎么卸载？**  
退出游戏后删除 `EASYROMS/gamesboom_flash/`；存档在 `EASYROMS/gamesboom_flash-data/`，按需自行备份后删除。如果改过 `/usr/local/bin/flash.sh`，恢复同目录下的 `.orig`；ES 配置备份是 `es_settings.cfg.gamesboom.bak`、`es_systems.cfg.gamesboom.bak`。

**Q：会删除我原来的游戏/存档/PortMaster 吗？**  
不会。启动器和数据都在独立目录；安装包不带游戏。旧 Ruffle Handheld 存档不会自动迁移到新数据目录，请先自行备份。

## 9. 文件位置速查

| 内容 | 路径 |
|---|---|
| 游戏 | `EASYROMS/flash/` |
| 启动器与主题素材 | `EASYROMS/gamesboom_flash/` |
| 存档与每游戏配置 | `EASYROMS/gamesboom_flash-data/games/<id>/` |
| 备份快照 | `.../snapshots/` |
| 运行日志 | `.../session.log`、`previous.log` |
| 开机图 | `EASYROMS/gamesboom_flash/boot/`；当前 `/boot/logo.bmp` |
| Epic 主题 | `EASYROMS/themes/R36S-theme-epic/` |

---

**项目主页**：<https://github.com/metahubaifeel/gamesboom_flash>  
**问题反馈**：请附上机型、系统版本、游戏名称/大小、`session.log` 摘要（不要上传存档、密钥或完整 SWF）。
