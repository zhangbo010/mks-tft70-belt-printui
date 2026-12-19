# AGENTS.md — 给后续接手 Agent 的须知

本文件最后更新：**2026-12-19**　仓库：zhangbo010/mks-tft70-belt-printui（private）

**先读 [README.md](README.md)**（目录 / 构建 / 刷机）；时间线看 [CHANGELOG.md](CHANGELOG.md)；
本次重编的命令与校验值看 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

## 一眼看现状

- 最新源码修改：**2026-09-30 13:11:38**（User/ui_app/ui_app.cpp、Inc/dump_define.h、build_gcc/STM32F407VE.ld）。
- 上一次原编译停在 2026-09-29（不含 9-30 的改动）；**2026-12-19 已按 9-30 源码重编**，主板 Marlin 也重编了。
- 重编产物在 `刷机文件/`，哈希在 docs/REBUILD_2026-12-19.md。
- **重编后没有上机实测**。不要把它当作已实测固件来下结论。
- 原 TFT 仓库 .git 只有 1 个初始提交（2026-08-10，3d4a14b），之后约 100 条未提交改动。
  GitHub 仓库是工作树快照（不含原 .git）；不要把旧提交当最新版。
- 原始工作副本还在本机：~/Downloads/tft7.0/4lianxuprint/（有 .git / build 产物）；
  飞牛来源：/vol3/1000/定制开发项目/广州立体易/4lianxuprint/。

## 一、不能搞错的硬约束

1. **UI_APP_NEW=1** → 新 UI 在 `User/ui_app/`；旧 `User/ui/draw_*` 走的是旁路代码，改它看不到效果。
   Src/main.cpp 里搜索 UI_APP_NEW 可看到条件编译。
2. 屏幕物理 800×480，但 **UI_FAKE_PORTRAIT=1**：逻辑画布 480×800，逆时针 90° 映射到 800×480（屏竖持）。
   UI 代码里的坐标都是 480×800 逻辑坐标。
3. `User/ui_app/ui_str.h` 里的中文是 **GBK 字节十六进制常量**（与字库编码一致）。
   不要转成 UTF-8；字库没收录的字就换同义字（文件头有注释）。
4. 触屏翻转 UI_TOUCH_FLIP_180 默认 0；开机两点校准会吸收 180°/镜像，不要乱改。
5. 两种 mkstft70.bin 不能混：
   - `刷机文件/mkstft70.bin` = build/mkstft70.bin，链接 0x08000000，ST-Link 整片；会覆盖 bootloader。
   - `刷机文件/mkstft70_sd.bin` = build_sd/mkstft70.bin，链接 0x0800C000，SD 卡升级；**要改名 mkstft70.bin** 放 SD 根目录，需 bootloader。
   不要把 0x08000000 那版放 SD 卡；SD 版也不能烧到 0x08000000（会 hardfault）。
6. 编译器：必须用带 newlib 的 arm-none-eabi-gcc。本机 **Homebrew arm-none-eabi-gcc 16 缺 newlib**（stdint.h 报错），
   重建用 **xPack GNU Arm Embedded GCC 14.2.1**（等价原来 Windows 的 Arm GNU 14.2）。
   GCC 16 还默认 C23，`typedef signed char bool` 会报关键字错误 → 要么用 14.2.1，要么给 CFLAGS 加 -std=gnu17。
7. Marlin 的 platformio.ini 原来写死 `board_build.ldscript = C:/marlin-ld/ldscript.ld`（Windows 绝对路径）。
   已改成仓库内的 `buildroot/share/PlatformIO/variants/MARLIN_F4x7Vx/ldscript.ld`（可跨机器）。
8. 不要 `git reset --hard` 原工作副本——那会把 9-30 最新改动全丢掉（git 停在 8-10）。
9. `build_gcc/build`、`build_sd`、`sd_out`、`.pio` 没进 GitHub（.gitignore / 快照排除）。
   要产物就重编，或下载 Release 里的 zip。`刷机文件/` 是会进仓库的最终二进制。
10. 每次改完：重编两份 TFT（make 与 make SD=1）→ 同步 刷机文件 → 算 sha256 → 更新 CHANGELOG。

## 二、任务 → 文件 导航

| 要改什么 | 位置 |
|---|---|
| UI 开关 / 编译宏 | Inc/dump_define.h |
| UI 入口、触摸、校准、事件循环 | User/ui_app/ui_app.cpp |
| 页面画法 / 点击处理 / 布局 | User/ui_app/ui_pages.cpp |
| 图形基础（圆角、文字、像素） | User/ui_app/ui_gfx.cpp, ui_gfx.h, ui_widget.cpp |
| 中文文案（GBK） | User/ui_app/ui_str.h |
| 图标 / 字库 | ui_icon_data.c, ui_icon.cpp, ui_font16.c, ui_font.cpp |
| 串口协议、打印状态、SD 文件 | User/ui_app/ui_marlin.cpp, ui_marlin.h |
| 通知横幅 / 蜂鸣器 | ui_notify.cpp, ui_beep.cpp |
| main 入口 | Src/main.cpp（搜索 UI_APP_NEW） |
| 旧 emWin UI（旁路） | User/ui/ |
| 主板配置 | LTY_Marlin-2.1.3-b2/Marlin/Configuration.h, Configuration_adv.h |
| 传送带 / 批量打印 | Marlin/src/feature/conveyor_belt.cpp, Marlin/src/gcode/feature/M750-M755.cpp |
| 板引脚 | Marlin/src/pins/stm32f4/pins_MKS_MONSTER8_V2.h |
| 烧录地址 / bootloader | build_gcc/FLASH_LAYOUT.md, build_gcc/STM32F407VE*.ld |

## 三、最短重编流程（repo 根目录下）

~~~bash
# --- 屏固件：两份 ---
cd MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc
export PATH=/path/to/xpack-gnu-arm-none-eabi-14.2.1/bin:$PATH
make -j8 && make -j8 SD=1
cp build/mkstft70.bin    ../../../刷机文件/mkstft70.bin
cp build_sd/mkstft70.bin ../../../刷机文件/mkstft70_sd.bin
cp build_sd/mkstft70.bin sd_out/mkstft70.bin

# --- 主板 Marlin ---
cd ../../../LTY_Marlin-2.1.3-b2
~/.platformio/penv/bin/platformio run -e mks_monster8_usb_flash_drive_msc
cp .pio/build/mks_monster8_usb_flash_drive_msc/firmware.bin ../刷机文件/mks_monster8.bin
~~~

细节、工具链准备、Windows 脚本等价物都在 README.md 与 docs/REBUILD_2026-12-19.md。

## 本地 UI 模拟器（simulator/）

- 目的：改完 UI 先在 macOS 上看画面。`cd simulator && ./build.sh` → out/*.png + preview.html。
- 原理：`sim_stubs.cpp` 用 `sim_fb[800*480]` 替换 LCD_FillRect565/LCD_setWindowArea，并假造 ui_marlin/tick/beep；
  `sim_main.cpp` 调 `ui_page_goto()` 触各页 on_enter，再按映射还原为 480×800。
- 它编译的是真实 `User/ui_app` 代码（ui_gfx/ui_font/ui_icon/ui_widget/ui_notify/ui_pages + fontHz18.c）。
- 局限：只渲染页面，假数据；不模拟触摸 ADC / 串口 / SD / 打印流程。不能当实机测试。
- 改动 UI 后如果需要新的模拟截图，重跑 build.sh（依赖 macOS clang + Pillow）。
- 交互版：`./build/tft70_sim_http 8777` → http://127.0.0.1:8777/ ；左画面可点（真实 on_press/on_release/on_tap），右边控制台显示按钮发出的 G-code（sim_stubs 的 ui_marlin_* 会记录；ui_marlin.cpp 里格式为据）。

## 四、容易踩的坑 / 排错

- **Homebrew arm-none-eabi-gcc 16 缺 newlib** → `stdint.h: No such file or directory`。解法见 docs（xPack 14.2.1）。
- **GCC 16 的 C23 默认** → `'bool' cannot be defined via 'typedef'`。用 14.2.1 或 `make CFLAGS... += -std=gnu17`。
- **~/.platformio/packages 之前是失效 SSD 软链接**（指向 /Volumes/ComfySSD/.../dot-platformio/packages）。
  已把旧链接改名为 packages.broken-20261219 并换成本地目录，PlatformIO 自动装了 ststm32 依赖。
- **Marlin 的 C:/marlin-ld/ldscript.ld** 在 macOS 上没有 → 已经改 repo-local 变体脚本（见 CHANGELOG）。
- **PowerShell 脚本（flash.ps1、build_sd.ps1）是 Windows 专用**；Mac/Linux 按 README 命令手工做。
- 如果 SD 升级卡死：可能 bootloader 已被 ST-Link 整片烧写覆盖。见 FLASH_LAYOUT.md，用 flash_boot_app.ps1 或重烧 bootloader。
- 改 UI 文字出现『方框』：字库没有这个字；换 `ui_str.h` 里已收录的字或改 `ui_font16.c` 字库（字库是 GBK，不要混编码）。

## 五、2026-09-29 那轮修复的要点（别改回去）

- 停止（皮带批量）：TFT 先清发送队列然后 M753→M524→M25；Marlin 的 belt_eject 结束后要再检查 batch_mode_active，
  已停就不许重开文件。
- 批量结束：关风扇/加热，热保护窗口 80 秒 / 8°C；每次弹出先关模型风扇。
- 温度显示：TFT 箭头改的设定以本机为准，不回读覆盖；解析到的 target==current 且本机设定不同 → 丢弃；M104 后 3 秒不采信回读。
- 断链不再弹无按钮全屏窗：改顶部横幅，掉线后仍 M105 探活；触摸粘连 2.5 秒强制抬起；UART 中断不关全局中断。
- PID 默认：Kp 8.63 / Ki 0.06 / Kd 316.07（Configuration.h）。

以上是从 2026-09-29 Cursor 会话（mks tft7.0 belt printUI）总结的导航信息，细节以源码为准。

## 六、遗留 / 待做

- 2026-12-19 重编产物未上机验证（屏幕显示、触摸、打印流程都未测）。
- 9-30 的三处最后改动没有提交说明（只能从文件时间知道）；改了什么可用与 8-10 提交的 git diff 看。
- 原 TFT 仓库有 100 条未提交改动；本 GitHub 快照也不含旧 git 历史。
- 原始 9-29 的旧二进制（旧 401,912 B）已备份在 /tmp/tft70_build_old（临时，可删）。