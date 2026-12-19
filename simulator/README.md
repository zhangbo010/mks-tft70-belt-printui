# TFT70 新 UI — 本地主机端模拟器（静态渲染 + 交互 G-code 控制台）

> 本目录是 **2026-12-19 新加的**主机端渲染器，不是原工程自带。

它直接编译 `User/ui_app/` 的**真实绘制代码**，把 LCD 接口换成内存里 800×480 的帧缓冲，
再用假的 Marlin 状态（温度 205/34℃ 等）触发页面，导出 480×800 的逻辑画面 PNG。

## 原理

- `sim_stubs.cpp` 实现 LCD_FillRect565 / LCD_setWindowArea → `sim_fb[800*480]`；
  实现 getTick/getTickDiff、ui_marlin_*、ui_touch_calibrate、ui_beep_ms 等假状态。
- `sim_main.cpp` 依次 `ui_page_goto(...)` 调各页 on_enter 绘制，按 UI 的旋转映射还原为 480×800，写 PPM。
- 编译的真实 UI 源码：ui_gfx.cpp、ui_font.cpp、ui_icon.cpp、ui_icon_data.c、ui_font16.c、ui_widget.cpp、
  ui_notify.cpp、ui_pages.cpp、User/others/fontHz18.c（中文 GBK 字库）。

## 运行（macOS，本次用 clang）

~~~bash
cd simulator
chmod +x build.sh
./build.sh
# → out/*.ppm + out/*.png
open preview.html
~~~

需要：Xcode Command Line Tools 的 clang、python3 + Pillow（转 PNG 用）；Windows/Linux 改一下 build.sh 的 clang 即可。

## 输出（本次已生成）

- `out/01_home.png` … `out/08_more.png`：8 个页面
- `out/09_home_printing.png`：打印中首页（假打印状态）
- `out/contact_sheet.png`：九宫格总览
- `preview.html`：浏览器看全部

## 局限（重要）

- 这是**渲染级模拟**：状态是假的（温度 205/34、坐标 0、4 个示例 .gcode 文件）。
- 不模拟真实触摸 ADC / 串口 / SD 卡 / Marlin 打印确认流程 / 蜂鸣器。
- 不是 emulator，不能替代真机测试；也不改固件行为。
## 交互模拟 + G-code 控制台（新增）

~~~bash
cd simulator
./build/tft70_sim_http 8777
# 浏览器打开 http://127.0.0.1:8777/
~~~

- 左侧 canvas 是真实 `ui_pages` 画出来的 480×800 画面，点击 = 把坐标传给 `ui_page_vtbl()->on_press / on_release / on_tap`。
- 右侧控制台实时显示这一下按钮发出的 G-code：`ui_marlin_send` 直接发送的（移动/加热/挤出/调温等）以及
  `ui_marlin_temp_set`、`ui_marlin_sd_print_queue`、`ui_marlin_print_stop` 等高级入口模拟出来的命令。
- 已经实测：首页点「操作」→ page1；返回→首页；点「挤出」→page5，进入时日志出现 T0 / M105 / M221 S100；
  点 T0 右箭头 → M104 T0 S100（源码 UI_TEMP_MAX=100，所以被限到 100）。
- 局限：只做单点点击（on_press→on_release→on_tap→on_poll），没有长按/拖动/滑条；状态是假数据；命令序列按 ui_marlin.cpp 的格式在 sim_stubs 中重建，不是真机串口抓包。

调试接口：`/printing?on=1` / `/printing?on=0` 可在模拟器里切换「打印中」状态（用于验证打印中不能点 T0/T1 切喷头）。
