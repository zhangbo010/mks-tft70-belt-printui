# TFT70 新 UI — 本地主机端模拟器（host renderer）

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
