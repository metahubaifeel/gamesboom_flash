# Gamesboom Flash UI 设计说明

这是一份记录**已经实现**的掌机游戏内菜单与验证边界的说明，不是网页设计稿。覆盖层是原生 SDL2 + SDL2_ttf C 代码，以 640×480 逻辑坐标绘制，再按 `min(width/640, height/480)` 等比缩放居中，因此 640×480 和 1024×768 都使用同一套布局。

## 1. 设计方向

早期版本把设置项平铺成 11 行，并用大量发光卡片承载每一项；新版改为**低装饰的控制台布局**：

- 中性深色底，低对比度分隔线，只保留一个功能性强调色；
- 首页只显示三个分组和当前分组内容，避免长列表；
- 焦点行展开 28px 才显示该动作提示，右侧跟随显示**真实键位草稿、存档文件或当前数值**；
- 不再使用整页淡入缩放阻塞输入。聚焦过渡 110ms，可在任意时刻被下一次输入重定向，静止时不持续重绘；
- 中文/英文都由手写文本布局生成，不引入 Web 渲染器、位图字体或网络字体。

## 2. 颜色和排版 token

定义在 `overlay/menu-theme.h`，页面不直接选色。

| Token | 值 | 用途 |
|---|---|---|
| `UI_BG` | `#121416` | 页面底色 |
| `UI_SURFACE` / `UI_SURFACE2` / `UI_SURFACE3` | `#171a1d` / `#1d2125` / `#2b3034` | 两层面板、键位和轨道 |
| `UI_STROKE` | `#383e42` | 分隔线、未选中描边 |
| `UI_SELECT` | `#30342e` | 焦点行填充 |
| `UI_TEXT` / `UI_TEXT2` / `UI_MUTED` | `#f4f5ef` / `#c7ccc8` / `#98a19e` | 主、次、辅助文字 |
| `UI_ACCENT` | `#deea7e` | 焦点、选中目标、关键数值 |
| `UI_ACCENT2` | `#b1d3c0` | 次级提示、指针状态 |
| `UI_WARN` / `UI_DANGER` | `#f2ca7f` / `#f89181` | 未保存、退出等需要额外注意的状态 |

间距刻度为 `4 / 8 / 12 / 16 / 24 / 32`（逻辑像素）。圆角保持克制：面板 `<=4`，普通卡片 `<=3`，键帽 `3`，圆点图标才使用完整圆形。字体由系统提供，`open_ui_font()` 会尝试 ArkOS 与 ROCKNIX 的常见 Noto CJK / DejaVu / Liberation 路径。

## 3. 页面和交互

### 首页：三组 + 展开焦点

- 三组：**游戏**（继续游戏、备份进度、还原进度、退出）、**操作**（按键映射、鼠标指针、摇杆与指针测试、保存设置）、**设备**（屏幕亮度、音量、界面语言）。
- 默认焦点在「继续游戏」。**L1 / R1** 切换组并记住每组上次焦点；**D-pad / 左摇杆** 在当前组内循环。
- 焦点行展开并显示动作提示；右侧显示同一份草稿：
  - 游戏：真实缩略图（有则显示）或中性 `FLASH` 占位；
  - 操作：当前 A/B/X/Y 键位摘要或指针来源/速度；
  - 设备：亮度/音量条，或当前语言；
  - 备份/还原：文件示意图和「不是即时存档」提示；
  - 退出：二次确认语义。
- `console_motion` 状态结构在 `overlay/console-ui.h`。动画由输入循环的空闲路径调用 `console_frame_due()` 重绘，不阻塞 `SDL_PollEvent`。

### 控制器映射

- 左侧 8 行可见列表（24 个物理控制，每屏滚动），右侧显示当前控制的 3 个槽位、连发模式和计数 `N / 3`。
- `J + 鼠标左键` 会同时显示；添加第二个/第三个动作不替换已有动作。
- 键盘页：已绑定键为强调色填充并带 `✓`，导航焦点是白色描边；A 添加/移除、X 清空、B 完成。
- 配置只在首页「保存设置」后写入；已有每游戏 profile 不会被升级覆盖。

### 鼠标指针

- 四行来源选择：无 / 左摇杆 / 右摇杆 / 十字键，右侧用摇杆/十字键示意图区分，而非四张同样卡片。
- 指针速度 50%–300%、10% 步进，按 `#pointer_speed=NN` 写入当前游戏 profile；读取时按十进制百分比解析。
- 当前源只移动指针，不再同时注入方向键。

### 存档确认与退出

- 还原先选备份，再进入确认页，默认选项为取消；只有明确确认后才写 `restore.request`，并于下次启动前应用。
- 退出默认选中取消；危险行使用 `UI_DANGER` 文字、深红底和图标，不只靠颜色。

## 4. 可访问性和实现约束

- 所有屏幕都从有焦点的控件开始；打开和关闭确认弹窗时保留焦点。
- `GAMESBOOM_REDUCED_MOTION=1` 或 `FLASH_REDUCED_MOTION=1` 时，`motion_reduced()` 直接跳至最终布局，不做焦点过渡。
- 页面切换不强制延迟；收回 SDL_GL 上下文后返回 Ruffle 的 poll 钩子，不使用第二块 DRM 设备。
- 图标是一套 16×16 线性路径，统一在 `menu-theme.h` 绘制；不依赖额外图片文件。
- 旧版 `overlay/ui-kit.h` 的通用面板/进度/键帽函数仍可供其他页面复用，但新首页和指针页直接使用当前 token 与节奏。

## 5. 验证记录

- `python3 tools/validate.py` 通过；
- `SDL_VIDEODRIVER=dummy python3 -m unittest discover -s tests -q`：21 项通过（含新增 `tests/test_console_navigation.py`）；
- `gcc ... overlay/test-menu-pages.c` 在宿主渲染了 640×480 与 1024×768、中文与英文页面；这些是宿主软件渲染，不是设备截图；
- 交叉编译：`overlay/build-quick-menu.sh` 成功产出 AArch64 `prebuilt/quick-menu.so`，最高 GLIBC 需求 2.27；
- ROCKNIX 192.168.100.131 / R36S 实际合成器捕获了 640×480 的 FN 首页、映射页、键盘页和指针页；使用合成 evdev 输入完成三动作绑定保存/重载、移除第三动作和指针速度调整，截图见 `docs/images/rocknix-131-fn-*.png`；
- **未完成**：实体手柄按键手感、所有游戏的完整可玩性、全场景菜单延迟和缩略图捕获。不能把上述结果写成全部稳定通过。

## 6. 截图生成

```sh
# Overlay pages (host SDL2/SDL2_ttf + Noto CJK)
cc -std=gnu11 -O2 -Ioverlay overlay/test-menu-pages.c \
   /usr/lib/x86_64-linux-gnu/libSDL2-2.0.so.0 \
   ... -o /tmp/test-menu-pages
SDL_VIDEODRIVER=dummy /tmp/test-menu-pages 640 /tmp/out

# Navigation graph test
cc -std=c11 -Wall -Wextra -Werror overlay/test-console-navigation.c -o /tmp/console-nav
/tmp/console-nav
```

设备截图来自 ROCKNIX 合成器抓取，仅用于展示当前 UI 事实；发布前应重新依 `compat/results.json` 核对。
