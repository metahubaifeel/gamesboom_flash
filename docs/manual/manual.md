# Gamesboom Flash 安装与使用手册

**版本：0.3.0-alpha.1**  
项目地址：<https://github.com/metahubaifeel/gamesboom_flash>  
下载页面：<https://github.com/metahubaifeel/gamesboom_flash/releases>

> 本手册同时覆盖 R36S（RK3326）掌机与 Windows / macOS / Linux 桌面版。Flash 游戏在 EmulationStation 的**顶层 Flash 分类**里启动，进入游戏后按 **FN** 打开 Gamesboom 菜单。安装包不包含游戏、BIOS、存档、字体或 Ruffle 播放器。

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
| ArkOS4Clone / ArkOS（R36S） | `gamesboom_flash-0.3.0-alpha.1-arkos4clone.zip`（或 `-arkos.zip`） |
| ROCKNIX（R36S） | `gamesboom_flash-0.3.0-alpha.1-rocknix-r36s.zip` |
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

### 2.1 桌面电脑：Windows / macOS / Linux 快速开始

不需要命令行，也不需要刷机：

| 系统 | 下载包 | 需要安装 | 启动 |
|---|---|---|---|
| Windows 10/11 | `gamesboom_flash-0.3.0-alpha.1-windows.zip` | Python 3（安装时勾选 Add python.exe to PATH）+ 官方 Ruffle Desktop（<https://ruffle.rs/#downloads>） | 解压后双击 `Launch.cmd` |
| macOS | `gamesboom_flash-0.3.0-alpha.1-macos.zip` | Python 3 + Ruffle Desktop | 解压后双击 `Launch.command`；被系统拦时右键“打开” |
| Linux | `gamesboom_flash-0.3.0-alpha.1-linux.zip` | `python3-tk` + Ruffle Desktop | 解压后运行 `Launch.sh` |

第一次打开后（0.3.0 新界面）：

1. 启动器自动检测常见位置的 Ruffle；没有检测到就在主页点 **Ruffle 播放器** 卡片，选 `ruffle.exe` / `Ruffle.app` 里的 `ruffle` / `ruffle`。
2. 在主页点 **游戏库** 卡片，选择存放自己 `.swf` 的文件夹。
3. 选择一个游戏查看详情与按键；开始游戏前会显示 **启动前检查**（按键摘要、退出提示），确认后进入加载页并启动。关闭 Ruffle 窗口返回启动器。
4. 主页 **语言 / Language** 卡片可随时切换中文 / English；桌面版不包含掌机 FN 覆盖菜单。

> 如果启动失败：确认 Python 已安装且带 Tk（Windows 检查 PATH，Linux 安装 `python3-tk`）；不要把来源不明的可执行文件加入杀毒白名单。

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

### 3.1 单文件 Flash 和多文件 Flash 怎么区分、怎么放

Flash 游戏在卡上统一都是 `.swf` 文件，区别只在于它是否需要同目录的其他资源：

| 类型 | 表现 | 放置方式 | 菜单里选什么 |
|---|---|---|---|
| **单文件 Flash** | 只有一个 `.swf`，画面、音乐、代码都封装在里面 | 直接把 `xxx.swf` 放到 `EASYROMS/flash/` | 选这个 `.swf` |
| **多文件 Flash** | 一个文件夹里有主 SWF、素材 SWF、XML、音频、图片等 | 在 `EASYROMS/flash/` 下建一个文件夹，把**主文件和你下载到的全部资源原样**放进去 | 选主文件（通常是 `main.swf` 或 `root.swf`，以游戏说明为准） |

目录示例：

```
EASYROMS/flash/
├── 死神VS火影2.6.swf          ← 单文件：一个文件就是完整游戏
├── 街头霸王II.swf             ← 单文件
├── 双人旋转赛车.swf           ← 单文件（需要联网读取关卡）
└── 乐高格斗忍者/              ← 多文件：整个文件夹一起放
    ├── main.swf               ← 在 ES 里选这个主文件
    └── AchieveDisplay.swf     ← 主文件依赖的资源 SWF，不能删、不能拆开
```

重要规则：

- **不要只复制主 SWF**：多文件游戏如果只拿 `main.swf` 出来，页面/关卡/资源会缺，表现为黑屏、无图或报错。
- **不要拆散目录结构**：主文件、子目录、XML/音频/图片保持压缩包原来的相对路径和大小写；不要重命名目录。
- **选对主文件**：ES 会列出文件夹里的 `.swf`；多文件包里通常选 `main.swf`、`root.swf`，或文件名带“开始/Start”的那个。选错了会只显示加载器或广告页。
- **一个游戏一个文件夹**：不要把两个游戏的资源混在同一目录，避免同名文件覆盖。
- **保留名限制**：文件夹里不要放名为 `storage`、`config.ron`、`movie.swf` 的文件，也不要放符号链接；启动器会拒绝这种包。
- **存档互不影响**：启动器按“游戏相对路径”隔离存档；之后不要随意改主文件名或移动文件夹，否则会变成新游戏、找不到旧存档。
- 多文件游戏首次加载一般更慢，请等待，不要连续按退出。

### 3.2 卡里已经加入的游戏

本次从你本地游戏库加入（只保存在这张卡，不上传到 GitHub 公开仓库）：

**Flash 分类（`EASYROMS/flash/`）：**

| 游戏 | 类型 | 说明 |
|---|---|---|
| 死神VS火影2.6 | 格斗 | 单文件 8.5MB |
| 街头霸王II | 格斗 | 单文件 2.3MB |
| 游戏明星大乱斗4.3 | 格斗 | 单文件 1.6MB |
| 真人快打 | 格斗 | 单文件 1.6MB |
| 恐龙快打双人选关版 | 格斗/清版动作 | 单文件 1.8MB |
| 乐高格斗忍者 | 格斗 | 多文件示例：文件夹内 `main.swf` + `AchieveDisplay.swf` |
| 双人旋转赛车 | 赛车 | 单文件；需要联网加载关卡 |

**Game Boy Advance 分类（`EASYROMS/gba/`）：**

| 游戏 | 类型 |
|---|---|
| 少年街霸3 / Super Street Fighter 3 Alpha | 格斗 |
| 拳皇EX+ 新血 | 格斗 |
| 龙珠Z 舞空斗剧 | 格斗 |
| 古惑狼赛车 / 马里奥赛车 / V拉力赛车3 / 极品飞车10 卡本峡谷 | 赛车 |

> 新增后若 ES 没有立刻显示，退出当前游戏回到主菜单，执行 **UPDATE GAMES LISTS / 更新游戏列表**，或重启一次掌机。GBA 游戏使用 ArkOS 自带 GBA 模拟器（RetroArch）运行；本手册不再展开 GBA 模拟器设置。

### 3.3 两种添加游戏的方法：电脑拖放 / SSH

#### 方法 A：电脑下载，插卡拖动（推荐新手）

<img src="../images/add-games-drag-drop.png" width="100%" alt="Windows 资源管理器拖放示意图">

1. 在 Windows / macOS / Linux 电脑上下载好 `.swf` 文件（多文件游戏先解压出文件夹）。
2. **关机，拔出内存卡**，用读卡器插到电脑。
3. 打开 `EASYROMS` 里的 `flash` 文件夹：
   - 单文件：把 `.swf` 直接拖到 `flash` 窗口空白处；
   - 多文件：把**整个游戏文件夹**拖到 `flash` 窗口（保持里面主 SWF 和资源在一起）。
4. 等复制完成，点击系统“安全弹出/推出”再拔卡。
5. 插回掌机开机。本卡已将 Flash 设为第一项并自动扫描列表，新游戏会出现在 **Gamesboom Flash** 分类里。

#### 方法 B：SSH 连接掌机安装/下载

掌机和电脑连同一个 Wi-Fi；在 ArkOS 中打开 SSH / Remote Services 开关（默认用户 `ark`，默认密码建议拿到卡后立刻用 `passwd` 修改）。电脑打开终端 / PowerShell：

```sh
# 1) 从电脑上传单个 SWF 或整个多文件夹
scp "死神VS火影2.6.swf" ark@<掌机IP>:/roms/flash/
scp -r "乐高格斗忍者" ark@<掌机IP>:/roms/flash/

# 2) 也可以在掌机上直接 SSH 登录并下载（支持 SWF 或 zip）
ssh ark@<掌机IP>
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.swf"
python3 /roms/gamesboom_flash/add_game.py "https://example.com/game.zip" --name "我的游戏"
```

- `add_game.py` 会校验 SWF 头、拒绝覆盖已有文件、拒绝 zip 路径穿越，并自动刷新 `gamelist.xml`。
- 也可手动同步并重启 ES：

```sh
/roms/gamesboom_flash/sync-gamelist.sh
sudo systemctl restart emulationstation
```

- 开机时 `emulationstation.service` 的 `ExecStartPre` 会自动运行 `sync-gamelist.sh`，所以拖放/SSH 添加后重启掌机就能看到新游戏。

## 4. 开机后的画面

首次进游戏时，启动器会自动：

- 将 ES 主题设为 **R36S-theme-epic**，写入中文 `Language=zh-CN`；
- 给 Epic 主题补上 `flash` 页面、**GAMESBOOM / FLASH** 海报（使用原 Flash 主视觉图，不加叠字）；
- 把 ES 里的系统名显示为 **Gamesboom Flash**；
- 配置 512MB zram + 512MB swapfile，防止 R36S 的 1GB 内存被 ES 和 Ruffle 用满；
- 安装开机图轮换：每次开机自动换下一张 `/boot/logo.bmp`（共 30 张 640×480 开机图）。

<img src="../images/es-flash.png" width="85%" alt="R36S 真机 EmulationStation 顶层 Gamesboom Flash">

> 在普通的 ArkOS 卡上，主题/中文会在第一次进游戏时自动写入；开机图服务也会在第一次进游戏时自动安装。之后重启即生效。无需手动进设置调整主题或语言。

## 5. 游戏内操作：FN 菜单

进入游戏后，按手柄的 **FN / Guide 键** 打开菜单。菜单会覆盖在游戏上方，左右/十字键移动，**A** 确定，**B** 返回，**FN** 关闭菜单回到游戏。

<img src="../images/ui-overlay-home-zh.png" width="85%" alt="游戏内菜单首页">

<img src="../images/ui-launcher-home-zh.png" width="85%" alt="新版启动器主页（SDL/Cairo）">

首页左侧是项目列表，右侧显示当前选中项的说明与滑块；选中音量/亮度后左右调整。首页项目：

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

<img src="../images/ui-overlay-controls-zh.png" width="85%" alt="按键映射页面">

<img src="../images/ui-overlay-key-picker-zh.png" width="85%" alt="键盘按键选择页">

- 每行是一个物理按键/方向；进入一行后可用可视键盘选择 **1～3 个动作**（键盘键或鼠标左/右键）。
- 在按键行按 **Y** 循环：普通 → 按住连发 → 点按开关连发。
- 按 **X** 恢复本页默认。
- 按 **B** 返回首页；只有回到首页选 **保存设置** 后才生效。
- 每个游戏的配置独立存放，不会影响其他游戏。

### 5.2 鼠标指针

<img src="../images/ui-overlay-pointer-zh.png" width="85%" alt="鼠标指针来源">

可选：**无** / **左摇杆** / **右摇杆** / **十字键**。  
选为指针的那组方向只移动鼠标，不再同时触发方向键。光标使用单层原生箭头，不会出现两个十字准星。

### 5.3 摇杆与指针测试

<img src="../images/ui-overlay-stick-test-zh.png" width="85%" alt="摇杆与指针测试页">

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

### 5.6 启动器与桌面新界面

启动器（SDL/Cairo）和桌面启动器（Tk）使用与 FN 菜单相同的 OLED 深色 token 和圆角卡片组件。主页、游戏库、游戏详情、按键与连发、手柄测试、备份/还原、启动前检查、加载/错误提示、退出确认都可完整用键盘/手柄/鼠标操作，并支持主页切换中文 / English。

<img src="../images/ui-launcher-library-zh.png" width="85%" alt="启动器游戏库">
<img src="../images/ui-launcher-controls-zh.png" width="85%" alt="启动器按键与连发">
<img src="../images/ui-launcher-before-launch-zh.png" width="85%" alt="启动前检查">
<img src="../images/ui-desktop-home-zh.png" width="85%" alt="桌面启动器主页">
<img src="../images/ui-desktop-controls-zh.png" width="85%" alt="桌面按键与连发">

## 6. 真机游戏画面

<img src="../images/real-game.png" width="85%" alt="R36S 真机运行 Kingdom Rush">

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
查看 `/roms/gamesboom_flash-data/games/<id>/session.log`。常见原因：配置文件格式不兼容、播放器缺失、SWF 头损坏或 OOM。0.3.0 还修复了：在 FN 菜单选“继续游戏”时，旧代码在 `TTF_Quit()` 之后关闭第二个字体导致 `player exit=-11` SIGSEGV，从而直接退回 ES。新版本已调整字体关闭顺序，并加入退出确认弹窗（默认取消）。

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
