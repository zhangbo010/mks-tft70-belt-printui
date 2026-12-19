# MKS TFT70 belt printUI（4lianxuprint）

广州立体易 **4lianxuprint** 传送带式 3D 打印机项目：**MKS TFT70 触摸屏定制 UI 固件** + **MKS Monster8 主板 Marlin 2.1.3-b2 固件**。

| 项目 | 值 |
|---|---|
| 最新源码修改 | **2026-09-30 13:11:38**（UTC+8） |
| 最近一次重编 | **2026-12-19**（屏固件 xPack Arm GNU 14.2.1；主板 PlatformIO） |
| 原始 git 提交 | 2026-08-10 01:08:23 · 初始提交：MKS TFT70 定制 UI 固件（排序打印/联机监测） |
| 上机实测 | 2026-12-19 重编产物 **未上机实测** |

> **第一次接手，先读 [AGENTS.md](AGENTS.md)**，再看 [CHANGELOG.md](CHANGELOG.md) 和 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

## 目录

~~~text
MKS-TFT70-Firmware-master/
└── MKS-TFT70-Firmware-master/      # 屏固件源码（双层同名目录是原样保留）
    ├── Src/main.cpp                # 入口：HAL → GUI → UI
    ├── Inc/dump_define.h          # UI 编译开关（UI_APP_NEW 等）
    ├── User/ui_app/                # ★ 重写的新 UI
    ├── User/ui/                    # 旧 emWin UI（UI_APP_NEW=1 时旁路）
    ├── User/uart_model/            # 串口协议 / 打印控制
    ├── build_gcc/                  # GCC 构建（Makefile、链接脚本、flash 脚本、FLASH_LAYOUT.md）
    └── EWARM/                      # 原 IAR 工程
LTY_Marlin-2.1.3-b2/                # 主板 Marlin 2.1.3-b2（PlatformIO）
刷机文件/                           # 现成固件：mkstft70.bin / mkstft70_sd.bin / mks_monster8.bin
docs/                               # 重编记录等补充文档
~~~

## 重新写的 UI：User/ui_app/

- 入口：Src/main.cpp 在 **UI_APP_NEW=1** 时调 **ui_app_init() / ui_app_poll()**，旁路旧 emWin 页面。
- 页面（ui_pages.cpp）：首页、操作 TOOL、移动 MOVE、回零轴 HOME_AXES、预热 PREHEAT、挤出 EXTRUDE、设置 SET、更多 MORE。
- 首页：色块宫格 + 文件列表、重复次数（0 = ∞）、打印、红色停止、挤出温度、操作按钮；打印中显示状态面板并轮询 ui_marlin 的状态。
- 图形：ui_gfx.cpp（480×800 逻辑画布 → 800×480 物理屏，**UI_FAKE_PORTRAIT=1**）、ui_widget.cpp、ui_font.cpp / ui_font16.c、ui_icon_data.c。
- 协议：ui_marlin.cpp（解析/发送 Marlin 串口命令，管理 SD 文件列表、批量状态）。
- 中文字符串在 **ui_str.h** 里是 **GBK 字节转义常量**（字库限制，缺字用近义词）；不要改成 UTF-8。
- 页面用 ui_page_vtbl_t vtable，跳转 ui_page_goto()。

### 关键开关（Inc/dump_define.h）

| 宏 | 值 | 含义 |
|---|---:|---|
| UI_APP_NEW | 1 | 用 User/ui_app 新 UI，旁路旧 emWin 页面 |
| UI_FAKE_PORTRAIT | 1 | 逻辑 480×800 逆时针 90° 映射到 800×480（屏竖持） |
| UI_MASK_HOME | 1 | 色块控制首页 |
| UI_TOUCH_FLIP_180 | 0 | 触屏 180° 翻转补偿（开机两点校准会吸收 180°，保持 0） |
| UI_PORTRAIT | 0 | 物理屏固定横屏，不做 MADCTL 旋转 |
| LCD_FULLSCREEN_TEST | 0 | 0=正常 UI，1=全屏测试图 |

## 本地 UI 模拟器（simulator/，新增）

原工程没有 PC 模拟器；2026-12-19 补了一个**主机端渲染器**：直接编译 `User/ui_app/` 的真实绘制代码，把 LCD 接口换成内存 800×480 帧缓冲 + 假 Marlin 状态，导出 480×800 的 PNG。

~~~bash
cd simulator && ./build.sh
open preview.html
~~~

- 已生成 `simulator/out/01_home.png` … `08_more.png` + `09_home_printing.png` + `contact_sheet.png`；`simulator/preview.html` 可总览。
- 它是**渲染级**模拟（假温度/文件列表），不模拟触摸 ADC、串口、SD 卡；不能替代真机测试。
- **交互版 + G-code 控制台**：`cd simulator && ./build/tft70_sim_http 8777` → 打开 http://127.0.0.1:8777/，点左边画面=触摸，右边实时显示该按钮发出的 G-code。
- 细节：[simulator/README.md](simulator/README.md)。

## 程序显示样式（480×800 逻辑屏）

新 UI 是 480×800 的**逻辑竖屏**（物理 800×480，逆时针 90° 映射，见 UI_FAKE_PORTRAIT=1）。样式全部由 `User/ui_app` 的绘制代码逐像素生成，不是 UI 素材图：

- **底/顶栏**：深灰蓝底 `UI_COL_BG=0x10A2`、顶栏 `UI_COL_TITLE=0x18C3`，100px 顶栏中上方一条高亮条 `UI_COL_TITLE2`；顶栏白字 `X: 0.00  Y: 0.00  Z: 0.00`。
- **宫格**：2×4 格（每格 228×165，间距 8，起点 x=8、y=108），大圆角（按钮 `BTN_R=18`、面板 `PANEL_R=16`），按下会变暗/下沉并带阴影。
- **配色**：`ui_gfx.h` 里 `UI_COL_BTN0..BTN7` 轮流用 青蓝/青绿/琥珀/橙/紫蓝/青绿/灰紫/钢蓝；停止键红色 `UI_COL_STOP=0xC145`，选中框 `UI_COL_SEL=0xFD20`。
- **字**：中文 `GUI_FontHZ_fontHz18` 点阵字（GBK）；数字/ASCII 用 `ui_gfx_text` 的 16×32 字体（scale=2）；图标来自 `ui_icon_data.c` 的 100×100 位图。
- **页面**：首页 / 操作 / 移动 / 回零轴 / 预热 / 挤出 / 设置 / 更多 + 打印中首页；页面用 `ui_page_vtbl_t`（on_enter/on_paint/on_press/on_drag/on_release/on_tap/on_poll），由 `ui_page_goto()` 切换。

![九宫格总览](simulator/out/contact_sheet.png)

| 首页 | 操作 TOOL | 移动 MOVE |
|---|---|---|
| [![首页](simulator/out/01_home.png)](simulator/out/01_home.png) | [![操作](simulator/out/02_tool.png)](simulator/out/02_tool.png) | [![移动](simulator/out/03_move.png)](simulator/out/03_move.png) |
| 顶部状态栏 + 文件列表（文件图标卡、↑↓/刷新）；下方 2×2 色块：挤出（T0/T1 温度）、操作、打印（◀ 次数 ▶，1=单次，0=∞）、红色停止。 | 移动、回零、换料、BEEP、CAL（触摸校准）、返回。 | X+ X- Y+ Y- Z+ Z-，步进 1.0，返回。 |

| 回零轴 HOME_AXES | 预热 PREHEAT | 挤出 EXTRUDE |
|---|---|---|
| [![回零轴](simulator/out/04_home_axes.png)](simulator/out/04_home_axes.png) | [![预热](simulator/out/05_preheat.png)](simulator/out/05_preheat.png) | [![挤出](simulator/out/06_extrude.png)](simulator/out/06_extrude.png) |
| X / Y / Z / 全 / 关闭 / 返回。 | 加热 / 停止 / 热床 / 关闭 / 返回。 | T0/T1 当前温度 + 设定值（左右箭头调温，步进 1℃、长按 10℃），进料/退料长度 10，比例条 100%，返回。 |

| 设置 SET | 更多 MORE | 打印中首页 |
|---|---|---|
| [![设置](simulator/out/07_set.png)](simulator/out/07_set.png) | [![更多](simulator/out/08_more.png)](simulator/out/08_more.png) | [![打印中](simulator/out/09_home_printing.png)](simulator/out/09_home_printing.png) |
| 更新（刷新 SD 列表）/ CAL / 返回。 | 预热 / 移动 / 回零 / 返回。 | 文件、重复 x3、已打 1、预计时间 20:00、单件时间 15:20、绿色进度条 57%；下方挤出/操作、打印/停止。 |

### 交互模拟器 + G-code 控制台

![交互模拟器 + G-code 控制台](simulator/out/interactive_console.png)

浏览器打开 http://127.0.0.1:8777/ ：左边是真实 `ui_pages` 画出的可点击画面（点击 → on_press → on_release → on_tap），右边是 G-code / 命令控制台。已实测：进入挤出版画面时日志出现 `T0 / M105 / M221 S100`，点 T0 右箭头出现 `M104 T0 S100`（源码上限 UI_TEMP_MAX=100）。

运行：`cd simulator && ./build.sh` 会生成静态渲染与 `build/tft70_sim`、`build/tft70_sim_http`；本机执行 `./build/tft70_sim_http 8777` 后打开 http://127.0.0.1:8777/ 。静态图在 `simulator/out/`，浏览器总览 `simulator/preview.html`。

注意：这是渲染级模拟，状态是假数据（205/34℃、坐标 0、4 个示例 .gcode），不模拟触摸 ADC/串口/SD/打印确认流程；点击支持单点，还没有长按/拖动/滑条。命令文本是按 `ui_marlin.cpp` 的格式由 sim_stubs 重放，不是串口抓包。

## 主板 Marlin：LTY_Marlin-2.1.3-b2/

- 板：**MOTHERBOARD BOARD_MKS_MONSTER8_V2**；PlatformIO env：**mks_monster8_usb_flash_drive_msc**。
- **E_STEPPERS 4** + **DUAL_PAIR_SYNC_EXTRUDERS**：逻辑 T0→E0+E1，T1→E2+E3；E4 只是独立下料轴 **I**（G1 A…）。
- **CONVEYOR_BELT** + **BATCH_PRODUCTION**：传送带 / 批量打印。BELT_EJECT_DISTANCE=200，BELT_EJECT_FEEDRATE=30，BELT_EJECT_Z_LIFT=5，BELT_EJECT_PAUSE=3，BELT_Y_MAX_TRAVEL=5000。
- 定制 G-code：**M752 C<n>** 开批量（C0=无限）、**M753** 停批量；另有 M750（弹出）、M751（参数）、M754（状态）、M755（Y 复位）。
- PID 默认值：**Kp 8.63 / Ki 0.06 / Kd 316.07**（Configuration.h）。
- 最近改动集中在传送带/批量/温控/停止逻辑，见 [CHANGELOG.md](CHANGELOG.md)。

## 构建

### 1) TFT70 屏固件（GCC Makefile）

需要带 newlib 的 arm-none-eabi-gcc。**不要用 Homebrew 的 arm-none-eabi-gcc 16（缺 newlib 的 stdint.h）**；重建用的是 xPack GNU Arm Embedded GCC **14.2.1**（与原来 Windows 的 Arm GNU 14.2 同代）。

~~~bash
cd MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc
export PATH=/path/to/arm-none-eabi-gcc-14.2.1/bin:$PATH

make -j8        # -> build/mkstft70.bin        链接 0x08000000（ST-Link 整片）
make -j8 SD=1   # -> build_sd/mkstft70.bin     链接 0x0800C000（SD 卡升级）

# 把产物同步到两份发布位置（与 build_sd.ps1 等价）
cp build/mkstft70.bin       ../../../刷机文件/mkstft70.bin
cp build_sd/mkstft70.bin    ../../../刷机文件/mkstft70_sd.bin
cp build_sd/mkstft70.bin    sd_out/mkstft70.bin
~~~

- 额外输出：build/mkstft70.hex / .elf / .map。
- build_sd.ps1、flash.ps1 是 Windows PowerShell 封装；macOS/Linux 按上面命令手工做等价步骤。
- 链接脚本：build_gcc/STM32F407VE.ld（0x08000000）和 STM32F407VE_sd.ld（0x0800C000，前面 48KB 留给 bootloader）。
- 用 GCC 16 时会报 `typedef signed char bool` 的 C23 关键字错误，加 **-std=gnu17** 即可（本次用 14.2.1 没改源码）。
- 烧录地址/风险先读：[build_gcc/FLASH_LAYOUT.md](MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc/FLASH_LAYOUT.md)。

### 2) 主板 Marlin（PlatformIO）

~~~bash
cd LTY_Marlin-2.1.3-b2
~/.platformio/penv/bin/platformio run -e mks_monster8_usb_flash_drive_msc
# 产物：.pio/build/mks_monster8_usb_flash_drive_msc/firmware.bin → 刷机文件/mks_monster8.bin
~~~

- Windows 原配置里的 board_build.ldscript = C:/marlin-ld/ldscript.ld 是绝对路径，其他机器需改成随仓库的本地脚本（见 docs/REBUILD_2026-12-19.md）。
- 本机 ~/.platformio/packages 曾经是一个失效的 SSD 软链接，已改回本地目录并重新安装 platformio/ststm32 依赖。
- 完整命令、校验值见 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

## 刷机文件对应

| 文件 | 用途 |
|---|---|
| 刷机文件/mkstft70.bin | 屏 ST-Link 整片，链接 0x08000000；**会覆盖 bootloader**，之后 SD 升级失效 |
| 刷机文件/mkstft70_sd.bin | 屏 SD 卡升级，链接 0x0800C000；**改名 mkstft70.bin 放 SD 根目录**，断电上电；需要 bootloader 在 |
| 刷机文件/mks_monster8.bin | 主板 ST-Link 烧录 |

> 两者都叫 mkstft70.bin 但地址不同：**不要把 0x08000000 的 build/mkstft70.bin 放到 SD 卡**。
> 用 ST-Link 整片烧 build/mkstft70.bin 会擦掉原厂 bootloader。之前若已覆盖，SD 升级不可用（详见 FLASH_LAYOUT.md）。

## 2026-12-19 重编（摘要）

- 环境：macOS arm64 + xPack Arm GNU 14.2.1 + PlatformIO Core 6.1.19。
- 屏固件：make -j8 与 make -j8 SD=1 都成功；新产物 402,000 字节（旧 401,912）。向量表已检查：SP 在 0x20000000 段，SD 版 reset 在 0x0800C000 区。
- 主板：见 docs/REBUILD_2026-12-19.md。
- 本次没有上机，也没有烧录验证；请在实机验证后再下结论。

## 许可

- MKS-TFT70 原固件：LICENSE 在 MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/LICENSE（MKS 原许可）。
- Marlin：GPLv3，LTY_Marlin-2.1.3-b2/LICENSE。
- GitHub 仓库为 **public（开放）**。