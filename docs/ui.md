# Gamesboom Flash UI 设计系统 / UI Design System

本文件记录 0.3.0-alpha.1 UI 重做的设计 token、组件、页面和验证方式。目标不是照搬任何项目，而是在 RK3326 的 640×480 小屏和桌面 1024×768 上都能清晰操作；风格参考 [oled-ui-astra](https://github.com/AstraThreshold/oled-ui-astra) 的 OLED 深色、强焦点、少装饰原则，按掌机性能做轻量实现。

## 1. Design tokens

掌机覆盖层定义在 `overlay/menu-theme.h`，Python 启动器定义在 `ui_kit.py`；两边使用同一套语义颜色、间距和圆角。

| Token | 值 | 用途 |
|---|---|---|
| `BG` | `#080b10` | 页面底色（近黑 OLED） |
| `SURFACE` | `#11161f` | 卡片/面板 |
| `SURFACE2` | `#181f2b` | 列表行、次级卡片 |
| `SURFACE3` | `#202938` | 键帽、轨道、徽标底 |
| `STROKE` | `#2b374a` | 1px 边框 |
| `SELECT` | `#1f303b` | 选中行填充 |
| `TEXT` | `#f4f8fc` | 主文字 |
| `TEXT2` | `#bac5d4` | 次级文字 |
| `MUTED` | `#7e8da0` | 说明文字 |
| `DIM` | `#495769` | 禁用/空状态 |
| `ACCENT` | `#5ee7c3` | 焦点、主操作、滑块 |
| `ACCENT_INK` | `#07221e` | 强调色上的深色文字 |
| `WARN` | `#ffbe69` | 警告/未保存/还原提示 |
| `DANGER` | `#ff707e` | 退出、错误、危险操作 |
| `DANGER_BG` | `#3a1820` | 危险确认行底色 |

- 间距刻度：`4 / 8 / 12 / 16 / 24 / 32`（逻辑 640×480 单位，统一 padding / gutter）。
- 正文行高：`1.45`（范围 1.4–1.6）；文本按真实字形高度垂直居中，不贴边、不溢出。
- 圆角：键帽 `7–8`，列表行 `8–11`，卡片 `16`，对话框 `20`，胶囊 `999`。
- 字号层级：`34` 百分比/大数值，`23` 页面标题，`18` 卡片标题，`14` 正文/按钮，`11–12` 辅助标签/快捷键。
- 控件高度：列表行 `26–44`（按密度），主按钮 `30–44`，键帽 `24–42`，底部操作栏 `46`。
- 所有页面逻辑坐标固定为 640×480，按 `min(w/640, h/480)` 等比缩放并居中，所以 640×480 与 1024×768 都不会挤；不拉伸、不裁切。
- 选择框、键帽和文本按层顺序绘制（底框 → 内容），内容与选择框保留 4px 间距，避免边框压住文字或键帽。
- 鼠标指针：逻辑尺寸 12×18，热点为白色箭头尖端；1x 资源 12×18、HiDPI 2x 资源 24×36（整数像素），以 `lround` 映射窗口坐标，点击锚点与指针尖端一致。
- 图标：`theme/ui/icons/gamesboom-mark.svg` 为手写 24×24 SVG，`stroke-width=2`、round caps/joins、`currentColor`，不内嵌位图。

## 2. 可复用组件

| 组件 | 覆盖层 (`overlay/ui-kit.h`) | Python 启动器 (`ui_kit.py`) |
|---|---|---|
| 面板/卡片 | `ui_panel` | `panel` |
| 焦点/危险行 | `ui_focus_panel` | `focus_panel` / `button` |
| 键帽 | `ui_keycap` | `keycap` |
| 胶囊标签 | `ui_pill` | `pill` |
| 滑动条+圆形滑块 | `ui_progress` | `progress` |
| 图标 | `icon`（单色 16 网格线性图标） | `icon`（OpenMoji PNG 资产） |
| 页头/底部提示 | `paint_topbar` / `paint_footer` | `header` / `footer` |
| 状态栏 | `paint_status_line` | `status_line` |
| 弹窗 | `paint_confirm` | `dialog` |
| 自动换行 | `ui_text_wrap` | `wrap` / `paragraph` |

焦点态统一为 **2px 薄荷色/危险色圆角描边 + 选中底色**；非焦点卡片使用 1px 暗边框；危险操作同时使用红色边框、深红底和图标，不只依赖颜色。

## 3. 页面清单

| 页面 | 覆盖层 (FN 菜单) | SDL/Cairo 启动器 | 桌面 Tk |
|---|---|---|---|
| 首页 / 主菜单 | 左导航 + 右详情 | 2×2 卡片 | 2×2 卡片 |
| 游戏库列表 | 由 ES Flash 顶层系统承担 | 列表 + 右侧当前项 | 列表 + 右侧当前项 |
| 游戏详情与操作 | 由 ES 选择游戏承担 | 详情卡 + 操作列表 | 详情卡 + 操作列表 |
| 按键映射 | 可滚动列表 + 右侧预览 + 键盘/动作网格 | 左按键表 + 右连发 | 左按键表 + 右连发 |
| 鼠标指针设置 | 2×2 单选卡片 | 覆盖层负责 | 系统指针说明 |
| 连发模式 | 按键映射页 Y 循环 + 首页摘要 | 右侧三档胶囊 | 右侧三档胶囊 |
| 手柄测试 | 摇杆/按键/死区曲线/点击靶心 | 双摇杆 + 按键/扳机 | 覆盖层/启动器测试页 |
| 备份 / 还原 / 确认 | 还原列表 + 危险确认弹窗 | 还原列表 + 危险确认弹窗 | 还原列表 + 危险确认弹窗 |
| 启动前提示 | —（ES 直接启动） | 退出组合键检查 | 游戏/按键/退出方式确认 |
| 退出提示 | 退出确认弹窗（默认取消） | 退出确认弹窗（默认取消） | 退出确认弹窗（默认取消） |
| 加载 / 错误提示 | 备份/保存状态条 | 启动中进度页 + 错误弹窗 | 启动中进度页 + 错误弹窗 |
| 中英文切换 | 首页「界面语言」，A/左右切换，随配置保存 | 首页语言卡片 | 首页语言卡片 |

## 4. 截图与验证

- 游戏内菜单截图由 `overlay/test-menu-pages.c` 使用真实 `quick-menu.c` 与软件 SDL 渲染器输出；`FLASH_UI_LANG=en` 渲染英文界面。
- 启动器截图由 `python3 handheld.py arkos4clone --screenshots DIR --size 640x480|1024x768` 直接调用运行时的 `draw()` 输出 PNG，不需要游戏文件。
- 桌面截图由 `xvfb-run ... python3 desktop.pyw --screenshots DIR --size 1024x768` 渲染真实 Tk 窗口后抓取。
- 回归测试见 `tests/test_ui.py` 与 `tests/test_launcher.py`。真机验收与未验收项以 `compat/results.json` 和 README 为准。

## 5. 动效 / Motion

- 统一 token（`motion.py` / `overlay/motion.h`）：`duration-fast 150ms`、`duration-normal 250ms`、`duration-slow 400ms`，`stagger 30ms`；曲线为 `ease-standard` / `ease-emphasized` / `ease-out-quint` / `ease-out-expo` 的 cubic-bezier，避免 linear 与默认 ease-in-out；弹性场景使用可调 `stiffness/damping/mass` 的 spring。
- 页面切换（启动器 / 桌面 / 覆盖层）：退场 fade + `translateY(-8)` + `scale(0.98)`，入场 fade + `translateY(16→0)` + `scale(0.98→1)`；只改变 transform 与 opacity，不触发布局重排。桌面 Tk 用 Canvas 重绘实现位移/缩放版本。
- 共享元素（FLIP 思路）：启动器从主菜单卡片/列表选中项把标题文字平滑移动到子页面标题位置；原文字保持视觉连续，再与新页面衔接。
- 错峰入场：卡片、列表行、按键行、备份行按 30ms 间隔依次 fade + translateY(12) + scale(0.98→1)。
- 可访问性与性能：`GAMESBOOM_REDUCED_MOTION=1`（或 `FLASH_REDUCED_MOTION=1`）关闭全部页面/列表动效；覆盖层动画只在页面切换的 250ms 内渲染，静止页面不做持续重绘。
- 交互 states：组件支持 default / focus-visible / active(pressed) / disabled / loading；鼠标/手柄按下时选中项有短暂 active 高亮，加载中显示圆点提示。

## 6. 已知边界

- RK3326 覆盖层使用单色线性图标；动效仅在页面切换时短暂启用（transform/opacity），列表导航与滑块仍即时响应，避免常驻动画耗电。
- 掌机覆盖层的语言会写入当前游戏的 profile 注释（`#ui_lang=`），不会修改全局系统语言。
- 覆盖层文字纹理使用 192 项 LRU 缓存；摇杆测试页 50ms 刷新（20fps），避免 RK3326 每帧重复渲染几十段文字导致卡顿。
- 桌面启动器使用 Tk Canvas 自绘，不依赖 Pillow、pygame 或第三方主题包；图标加载失败时保留文字布局。


## Galaxy visual refresh (0.4.0-alpha.20)

- Palette follows Uiverse Galaxy language: deep-space near-black backgrounds
  with violet/pink/cyan radial glows, dark glass cards, violet primary accent,
  soft lavender text, pill-shaped footer hints and rounded icon tiles.
- Background is cached as a tiny 96x72 texture and stretched; no per-frame
  gradient cost.
- All coordinates/discs scale with `ui_density`, verified at 640x480 (R36S)
  and 1024x768 (NGP45HT).
