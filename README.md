# MKS TFT70 belt printUI（4lianxuprint）

**广东立体易 4lianxuprint 传送带式 3D 打印机项目的 MKS TFT70 触摸屏定制 UI 固件 + MKS Monster8 主板 Marlin 2.1.3-b2 固件。**

[![GitHub stars](https://img.shields.io/github/stars/zhangbo010/mks-tft70-belt-printui?style=social)](https://github.com/zhangbo010/mks-tft70-belt-printui/stargazers)
[![GitHub last commit](https://img.shields.io/github/last-commit/zhangbo010/mks-tft70-belt-printui)](https://github.com/zhangbo010/mks-tft70-belt-printui/commits)
[![Latest release](https://img.shields.io/github/v/release/zhangbo010/mks-tft70-belt-printui?style=flat)](https://github.com/zhangbo010/mks-tft70-belt-printui/releases/latest)

![MKS TFT70](https://img.shields.io/badge/screen-MKS%20TFT70-0078d4.svg)
![Marlin 2.1.3-b2](https://img.shields.io/badge/Marlin-2.1.3--b2-orange.svg)
![PlatformIO](https://img.shields.io/badge/PlatformIO-6.1.19-orange.svg)
![xPack GCC 14.2.1](https://img.shields.io/badge/xPack%20GCC-14.2.1-blueviolet.svg)

<p align="center">
  <a href="#快速开始">快速开始</a> · <a href="#使用指南">使用指南</a> · <a href="AGENTS.md">AGENTS.md</a> · <a href="CHANGELOG.md">CHANGELOG.md</a> · <a href="docs/REBUILD_2026-12-19.md">重编记录</a>
</p>

![MKS TFT70 新 UI 模拟器九宫格总览](simulator/out/contact_sheet.png)

*模拟器九宫格总览（480×800 逻辑屏）*

---

## 功能概览

- **双固件项目**：MKS TFT70 触摸屏定制 UI 固件 + MKS Monster8 主板 Marlin 2.1.3-b2 固件，用于广东立体易的 4lianxuprint 传送带式 3D 打印机。
- **重写的新 UI**：`User/ui_app/` 新 UI（首页、操作 TOOL、移动 MOVE、回零轴 HOME_AXES、预热 PREHEAT、挤出 EXTRUDE、设置 SET、更多 MORE），`UI_APP_NEW=1` 时接管界面、旁路旧 emWin UI。
- **480×800 逻辑竖屏**：物理屏 800×480，`UI_FAKE_PORTRAIT=1` 逆时针 90° 映射为 480×800（屏竖持）。
- **传送带 / 批量打印**：Marlin 端启用 `CONVEYOR_BELT` + `BATCH_PRODUCTION`，含 `M750`–`M755` 定制 G-code 与 4 路挤出机配置。
- **本地 UI 模拟器**：主机端渲染真实的 `User/ui_app` 绘制代码，产出 9 张 480×800 截图与交互式 G-code 控制台（`http://127.0.0.1:8777/`）。
- **2026-12-19 重编**：按 2026-09-30 最新源码重编屏固件与主板固件，使用 xPack GNU Arm Embedded GCC 14.2.1 + PlatformIO Core 6.1.19；**重编产物未上机实测**。
- **挤出页误发 G-code 修复**：进入挤出页不再发 `T0` / `M105` / `M221 S100`；打印中 `T0` / `T1` 只能调温，不能切换喷头。
- **首页挤出温度刷新修复**：TFT 侧 `home_poll()` 值变化比较兜底 + 预热后 `ui_marlin_temp_kick()`；Marlin 侧 AutoReport 在 `wait_for_heatup` 期间继续广播（修 SD 打印 M109 加热等待期间温度不刷新）。
- **发布归档**：Release `v2026.09.30` 提供源码快照、固件包、单独固件文件、模拟器包和 SHA256SUMS。

---

## 支持状态

| 形态 | 状态 | 说明 |
| --- | --- | --- |
| MKS TFT70 屏固件（2026-12-21 重编） | 已编译，**未上机实测** | xPack Arm GNU 14.2.1；`mkstft70.bin` / `mkstft70_sd.bin` 各 402,016 B |
| MKS Monster8 主板固件（2026-12-22 重编） | 已重编，**未上机实测** | Marlin 2.1.3-b2；`mks_monster8.bin` 128,876 B |
| 主机端 UI 模拟器 | 模拟器验证通过（2026-12-19） | 渲染级模拟，不代表真机表现，不能替代真机测试 |
| 最新源码 | 最后修改 2026-09-30 13:11:38 | 原始 git 初始提交 2026-08-10 01:08:23 |
| 发布 | `v2026.09.30` | 最新 Release，2026-12-19 发布 |

默认分支 `main`；最新 Release 为 [v2026.09.30](https://github.com/zhangbo010/mks-tft70-belt-printui/releases/latest)。

---

## 快速开始

> **第一次接手，先读 [AGENTS.md](AGENTS.md)**，再看 [CHANGELOG.md](CHANGELOG.md) 和 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

**看 UI 效果（主机端模拟器，macOS）**

```bash
cd simulator
./build.sh
./build/tft70_sim_http 8777
# 浏览器打开 http://127.0.0.1:8777/
```

**刷固件**：现成固件在 `刷机文件/`，也可以从 [Releases](https://github.com/zhangbo010/mks-tft70-belt-printui/releases/latest) 下载 `v2026.09.30` 的资产。三个文件的用途见[刷机文件对应](#刷机文件对应)；刷机前必读 [build_gcc/FLASH_LAYOUT.md](MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc/FLASH_LAYOUT.md)。

**重编**：见[构建](#构建)。重编命令与校验值见 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md) 与 [docs/FIX_2026-12-19_extrude_page.md](docs/FIX_2026-12-19_extrude_page.md)。

---

## 技术栈

| 类别 | 技术 |
| --- | --- |
| 屏固件 | C/C++，MKS TFT70（STM32F407VE） |
| 屏固件构建 | Makefile + xPack GNU Arm Embedded GCC 14.2.1（arm-none-eabi-gcc 14.2.1 20241119，含 newlib） |
| 旧 UI | emWin（`User/ui/`，`UI_APP_NEW=1` 时旁路） |
| 主板固件 | Marlin 2.1.3-b2，MKS Monster8 V2（`BOARD_MKS_MONSTER8_V2`） |
| 主板构建 | PlatformIO Core 6.1.19、ststm32 12.1.1、toolchain-gccarmnoneeabi 1.90201.191206（GCC 9.2.1） |
| 传送带 / 批量打印 | `CONVEYOR_BELT`、`BATCH_PRODUCTION`，定制 G-code `M750`–`M755` |
| 主机端模拟器 | C++（clang）、Python 3 + Pillow、本地 HTTP 交互控制台 |
| 通信 | Marlin 串口命令（`User/ui_app/ui_marlin.cpp`） |

---

## 使用指南

### 项目状态

**甲方客户：广东立体易** · **4lianxuprint** 传送带式 3D 打印机项目：**MKS TFT70 触摸屏定制 UI 固件** + **MKS Monster8 主板 Marlin 2.1.3-b2 固件**。

| 项目 | 值 |
|---|---|
| 最新源码修改 | **2026-09-30 13:11:38**（UTC+8） |
| 最近一次重编 | **2026-12-19**（屏固件 xPack Arm GNU 14.2.1；主板 PlatformIO） |
| 原始 git 提交 | 2026-08-10 01:08:23 · 初始提交：MKS TFT70 定制 UI 固件（排序打印/联机监测） |
| 上机实测 | 2026-12-19 重编产物 **未上机实测** |

### 目录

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

### 接手须知（AGENTS.md）

- 最新源码修改：**2026-09-30 13:11:38**（`User/ui_app/ui_app.cpp`、`Inc/dump_define.h`、`build_gcc/STM32F407VE.ld`）。
- 上一次原编译停在 2026-09-29（不含 9-30 的改动）；**2026-12-19 已按 9-30 源码重编**，主板 Marlin 也重编了。
- 重编产物在 `刷机文件/`，哈希在 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。
- **重编后没有上机实测**。不要把它当作已实测固件来下结论。
- 原 TFT 仓库 `.git` 只有 1 个初始提交（2026-08-10，3d4a14b），之后约 100 条未提交改动。GitHub 仓库是工作树快照（不含原 `.git`）；不要把旧提交当最新版。

硬约束：

1. **UI_APP_NEW=1** → 新 UI 在 `User/ui_app/`；旧 `User/ui/draw_*` 走的是旁路代码，改它看不到效果。`Src/main.cpp` 里搜索 `UI_APP_NEW` 可看到条件编译。
2. 屏幕物理 800×480，但 **UI_FAKE_PORTRAIT=1**：逻辑画布 480×800，逆时针 90° 映射到 800×480（屏竖持）。UI 代码里的坐标都是 480×800 逻辑坐标。
3. `User/ui_app/ui_str.h` 里的中文是 **GBK 字节十六进制常量**（与字库编码一致）；不要转成 UTF-8，字库没收录的字就换同义字。
4. 触屏翻转 `UI_TOUCH_FLIP_180` 默认 0；开机两点校准会吸收 180°/镜像，不要乱改。
5. 两种 `mkstft70.bin` 不能混：见[刷机文件对应](#刷机文件对应)。
6. 编译器：必须用带 newlib 的 arm-none-eabi-gcc。**Homebrew arm-none-eabi-gcc 16 缺 newlib**（stdint.h 报错），重建用 **xPack GNU Arm Embedded GCC 14.2.1**。GCC 16 还默认 C23，`typedef signed char bool` 会报关键字错误 → 要么用 14.2.1，要么给 CFLAGS 加 `-std=gnu17`。
7. Marlin 的 platformio.ini 原来写死 `board_build.ldscript = C:/marlin-ld/ldscript.ld`（Windows 绝对路径），已改成仓库内的 `buildroot/share/PlatformIO/variants/MARLIN_F4x7Vx/ldscript.ld`（可跨机器）。
8. 不要 `git reset --hard` 原工作副本——那会把 9-30 最新改动全丢掉（git 停在 8-10）。
9. `build_gcc/build`、`build_sd`、`sd_out`、`.pio` 没进 GitHub（.gitignore / 快照排除）。要产物就重编，或下载 Release 里的 zip。`刷机文件/` 是会进仓库的最终二进制。
10. 每次改完：重编两份 TFT（make 与 make SD=1）→ 同步 刷机文件 → 算 sha256 → 更新 CHANGELOG。

### 新 UI：`User/ui_app/`

- 入口：`Src/main.cpp` 在 **UI_APP_NEW=1** 时调 **ui_app_init() / ui_app_poll()**，旁路旧 emWin 页面。
- 页面（`ui_pages.cpp`）：首页、操作 TOOL、移动 MOVE、回零轴 HOME_AXES、预热 PREHEAT、挤出 EXTRUDE、设置 SET、更多 MORE。
- 首页：色块宫格 + 文件列表、重复次数（0 = ∞）、打印、红色停止、挤出温度、操作按钮；打印中显示状态面板并轮询 `ui_marlin` 的状态。
- 图形：`ui_gfx.cpp`（480×800 逻辑画布 → 800×480 物理屏，**UI_FAKE_PORTRAIT=1**）、`ui_widget.cpp`、`ui_font.cpp` / `ui_font16.c`、`ui_icon_data.c`。
- 协议：`ui_marlin.cpp`（解析/发送 Marlin 串口命令，管理 SD 文件列表、批量状态）。
- 中文字符串在 `ui_str.h` 里是 **GBK 字节转义常量**（字库限制，缺字用近义词）；不要改成 UTF-8。
- 页面用 `ui_page_vtbl_t` vtable，跳转 `ui_page_goto()`。

### 关键开关（Inc/dump_define.h）

| 宏 | 值 | 含义 |
| --- | ---: | --- |
| UI_APP_NEW | 1 | 用 User/ui_app 新 UI，旁路旧 emWin 页面 |
| UI_FAKE_PORTRAIT | 1 | 逻辑 480×800 逆时针 90° 映射到 800×480（屏竖持） |
| UI_MASK_HOME | 1 | 色块控制首页 |
| UI_TOUCH_FLIP_180 | 0 | 触屏 180° 翻转补偿（开机两点校准会吸收 180°，保持 0） |
| UI_PORTRAIT | 0 | 物理屏固定横屏，不做 MADCTL 旋转 |
| LCD_FULLSCREEN_TEST | 0 | 0=正常 UI，1=全屏测试图 |

### 本地 UI 模拟器（simulator/）

原工程没有 PC 模拟器；2026-12-19 补了一个**主机端渲染器**：直接编译 `User/ui_app/` 的真实绘制代码，把 LCD 接口换成内存 800×480 帧缓冲 + 假 Marlin 状态，导出 480×800 的 PNG。

```bash
cd simulator
chmod +x build.sh
./build.sh
# → out/*.ppm + out/*.png
open preview.html
```

需要：Xcode Command Line Tools 的 clang、python3 + Pillow（转 PNG 用）；Windows/Linux 改一下 build.sh 的 clang 即可。

- 已生成 `simulator/out/01_home.png` … `08_more.png` + `09_home_printing.png` + `contact_sheet.png`；`simulator/preview.html` 可总览。
- 它是**渲染级**模拟（假温度/文件列表，状态是 205/34℃、坐标 0、4 个示例 .gcode 文件），不模拟触摸 ADC、串口、SD 卡、打印确认流程；不能替代真机测试。
- **交互版 + G-code 控制台**：`cd simulator && ./build/tft70_sim_http 8777` → 打开 http://127.0.0.1:8777/ ，点左边画面=触摸，右边实时显示该按钮发出的 G-code。
- 只看单点点击（on_press→on_release→on_tap→on_poll），没有长按/拖动/滑条；命令文本按 `ui_marlin.cpp` 的格式在 sim_stubs 中重建，不是真机串口抓包。
- 调试接口：`/printing?on=1` / `/printing?on=0` 可在模拟器里切换「打印中」状态（用于验证打印中不能点 T0/T1 切喷头）。
- 细节：[simulator/README.md](simulator/README.md)。

### 主板 Marlin：LTY_Marlin-2.1.3-b2/

- 板：**MOTHERBOARD BOARD_MKS_MONSTER8_V2**；PlatformIO env：**mks_monster8_usb_flash_drive_msc**。
- **E_STEPPERS 4** + **DUAL_PAIR_SYNC_EXTRUDERS**：逻辑 T0→E0+E1，T1→E2+E3；E4 只是独立下料轴 **I**（G1 A…）。
- **CONVEYOR_BELT** + **BATCH_PRODUCTION**：传送带 / 批量打印。BELT_EJECT_DISTANCE=200，BELT_EJECT_FEEDRATE=30，BELT_EJECT_Z_LIFT=5，BELT_EJECT_PAUSE=3，BELT_Y_MAX_TRAVEL=5000。
- 定制 G-code：**M752 C<n>** 开批量（C0=无限）、**M753** 停批量；另有 M750（弹出）、M751（参数）、M754（状态）、M755（Y 复位）。
- PID 默认值：**Kp 8.63 / Ki 0.06 / Kd 316.07**（Configuration.h）；热保护窗口 80s / 8°C（Configuration_adv.h）。
- 最近改动集中在传送带/批量/温控/停止逻辑，见 [CHANGELOG.md](CHANGELOG.md)。

### 构建

#### 1) TFT70 屏固件（GCC Makefile）

需要带 newlib 的 arm-none-eabi-gcc。**不要用 Homebrew 的 arm-none-eabi-gcc 16（缺 newlib 的 stdint.h）**；重建用的是 xPack GNU Arm Embedded GCC **14.2.1**（与原来 Windows 的 Arm GNU 14.2 同代）。

```bash
cd MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc
export PATH=/path/to/arm-none-eabi-gcc-14.2.1/bin:$PATH

make -j8        # -> build/mkstft70.bin        链接 0x08000000（ST-Link 整片）
make -j8 SD=1   # -> build_sd/mkstft70.bin     链接 0x0800C000（SD 卡升级）

# 把产物同步到两份发布位置（与 build_sd.ps1 等价）
cp build/mkstft70.bin       ../../../刷机文件/mkstft70.bin
cp build_sd/mkstft70.bin    ../../../刷机文件/mkstft70_sd.bin
cp build_sd/mkstft70.bin    sd_out/mkstft70.bin
```

- 额外输出：build/mkstft70.hex / .elf / .map。
- build_sd.ps1、flash.ps1 是 Windows PowerShell 封装；macOS/Linux 按上面命令手工做等价步骤。
- 链接脚本：build_gcc/STM32F407VE.ld（0x08000000）和 STM32F407VE_sd.ld（0x0800C000，前面 48KB 留给 bootloader）。
- 用 GCC 16 时会报 `typedef signed char bool` 的 C23 关键字错误，加 **-std=gnu17** 即可（本次用 14.2.1 没改源码）。
- 烧录地址/风险先读：[build_gcc/FLASH_LAYOUT.md](MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/build_gcc/FLASH_LAYOUT.md)。

#### 2) 主板 Marlin（PlatformIO）

```bash
cd LTY_Marlin-2.1.3-b2
~/.platformio/penv/bin/platformio run -e mks_monster8_usb_flash_drive_msc
# 产物：.pio/build/mks_monster8_usb_flash_drive_msc/firmware.bin → 刷机文件/mks_monster8.bin
```

- Windows 原配置里的 board_build.ldscript = C:/marlin-ld/ldscript.ld 是绝对路径，其他机器需改成随仓库的本地脚本（见 docs/REBUILD_2026-12-19.md）。
- 本机 ~/.platformio/packages 曾经是一个失效的 SSD 软链接，已改回本地目录并重新安装 platformio/ststm32 依赖。
- 完整命令、校验值见 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

#### 工具链（2026-12-19 重编）

- TFT70：xPack GNU Arm Embedded GCC **14.2.1**（arm-none-eabi-gcc 14.2.1 20241119，含 newlib）
- Marlin：PlatformIO Core **6.1.19**；ststm32 **12.1.1**；toolchain-gccarmnoneeabi **1.90201.191206**（GCC 9.2.1）
- 本机 Homebrew arm-none-eabi-gcc 16 缺 newlib（不能直接编 TFT70）；且 GCC16 默认 C23 与旧源码的 `typedef signed char bool` 冲突。

### 刷机文件对应

| 文件 | 用途 |
| --- | --- |
| 刷机文件/mkstft70.bin | 屏 ST-Link 整片，链接 0x08000000；**会覆盖 bootloader**，之后 SD 升级失效 |
| 刷机文件/mkstft70_sd.bin | 屏 SD 卡升级，链接 0x0800C000；**改名 mkstft70.bin 放 SD 根目录**，断电上电；需要 bootloader 在 |
| 刷机文件/mks_monster8.bin | 主板 ST-Link 烧录 |

> 两者都叫 mkstft70.bin 但地址不同：**不要把 0x08000000 的 build/mkstft70.bin 放到 SD 卡**。
> 用 ST-Link 整片烧 build/mkstft70.bin 会擦掉原厂 bootloader。之前若已覆盖，SD 升级不可用（详见 FLASH_LAYOUT.md）。

### 2026-12-19 重编摘要

- 环境：macOS arm64 + xPack Arm GNU 14.2.1 + PlatformIO Core 6.1.19。
- 屏固件：make -j8 与 make -j8 SD=1 都成功；向量表已检查：SP 在 0x20000000 段，SD 版 reset 在 0x0800C000 区。
- 主板：见 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。
- 本次没有上机，也没有烧录验证；请在实机验证后再下结论。
- 后续 12-21 首页温度修复（docs/FIX_2026-12-21_home_temp.md）与 12-22 Marlin AutoReport 修复（docs/FIX_2026-12-22_marlin_temp_wait.md）后的哈希以这两篇为准；本节是 12-19 的记录。

### 挤出页误发 G-code 修复（2026-12-19 17:10）

**问题**

进入挤出页面（`UI_PAGE_EXTRUDE`）时 `extrude_enter()` 无条件调用 `ui_marlin_send("T0")`、`ui_marlin_temp_kick()`（→下一轮 M105）、`extrude_send_flow()`（→M221 S100）。打印中进入页面就会把 T0 / M221 S100 插进发送 FIFO，造成打印中切换喷头、重置流量。

**修改（只动 `User/ui_app/ui_pages.cpp`）**

- `extrude_enter()`：删掉 `ui_marlin_send("T0")`、`ui_marlin_temp_kick()`、`extrude_send_flow()` 调用；也删掉 `s_ext_tool = 0` / `s_flow_pct = 100` 的每次进入重置（没有真正发送时，这两个重置会和机器实际状态不一致）。进入页面现在只重置 UI 临时标志、同步温度显示并画图，**不发串口命令**。
- `extrude_tap()`：`c == 0 || c == 1`（T0/T1 块）时先判断 `ui_marlin_print_active()`；打印中直接 return，不改 `s_ext_tool`、不发 `T%d`。T0/T1 的左右箭头温度调节不受影响（仍会发 M104）。
- 非打印状态点 T0/T1 切换喷头行为保持原样。

**模拟器验证（2026-12-19）**

- 首页→挤出：控制台 `{"total":0,"lines":[]}`（修改前是 T0 / M105 / M221 S100）。
- `/printing?on=1` 后点 T1 块中心：page 仍是 5，日志 0 条，没有 T1。
- 打印中仍可点 T0 右箭头：日志出现 `M104 T0 S100` 等温度命令（允许调温）。
- `/printing?on=0` 后点 T1 块：恢复正常，日志出现 `T1`。
- 模拟器新增调试接口 `/printing?on=1|0` 用来设置打印中状态。

**重新编译**

- `make -j8` → NORMAL_EXIT:0；`make -j8 SD=1` → SD_EXIT:0（xPack Arm GNU 14.2.1）。
- 新 `mkstft70.bin`：402,016 B，sha256 `b1cb231a4e4bf29435de9889aaffa6463697a64a6d70e804822b554dd72f42ce`
- 新 `mkstft70_sd.bin`：402,016 B，sha256 `b092aee002ab643d955cc2bc5798062aab820745ecf16934ea9519076e37e4de`
- 已同步 `刷机文件/` 和 `build_gcc/sd_out/`。

**未做 / 注意**

- 未上机实测。
- 进料/退料按钮（`extrude_run_len`）仍会发 `T{s_ext_tool}` + G91/G1 E/G90，打印中按它仍可能插入挤出命令；这个问题不在这次 T0/T1 规则里，未改。

### 固件校验值（Release v2026.09.30）

| 文件 | 大小 | SHA-256 |
| --- | ---: | --- |
| `mkstft70.bin`（ST-Link，0x08000000） | 402,016 B | `b1cb231a4e4bf29435de9889aaffa6463697a64a6d70e804822b554dd72f42ce` |
| `mkstft70_sd.bin`（SD，0x0800C000，改名 `mkstft70.bin` 放 SD 根目录） | 402,016 B | `b092aee002ab643d955cc2bc5798062aab820745ecf16934ea9519076e37e4de` |
| `mks_monster8.bin`（主板，0x0800C000） | 128,876 B | `a30cb531a61f23a1366ff63d4557f1ba1d7d1b89a298a7e184ae88acc34ba3dd` |

---

## 贡献

欢迎通过 [Issue](https://github.com/zhangbo010/mks-tft70-belt-printui/issues) 或 Pull Request 反馈问题与改进。改动后请按 [AGENTS.md](AGENTS.md) 的约束重编并验证：`make -j8`、`make -j8 SD=1` 与 PlatformIO 的 `mks_monster8_usb_flash_drive_msc` 环境。

---

## 许可证

未声明许可证：仓库根目录没有 LICENSE 文件。

仓库内的上游固件各自附带许可证：MKS TFT70 原固件的 `MKS-TFT70-Firmware-master/MKS-TFT70-Firmware-master/LICENSE` 为 GNU GPL v3，Marlin 2.1.3-b2 的 `LTY_Marlin-2.1.3-b2/LICENSE` 为 GNU GPL v3。

---

## 作者

[zhangbo010](https://github.com/zhangbo010)

---

## 贡献者

<a href="https://github.com/zhangbo010/mks-tft70-belt-printui/graphs/contributors">
  <img src="https://contrib.rocks/image?repo=zhangbo010/mks-tft70-belt-printui" alt="贡献者" />
</a>

---

## 安全致谢

如发现安全问题，请先私下联系作者，并在修复前避免公开披露细节。

---

[zhangbo010/mks-tft70-belt-printui](https://github.com/zhangbo010/mks-tft70-belt-printui) · [Releases](https://github.com/zhangbo010/mks-tft70-belt-printui/releases) · [Issues](https://github.com/zhangbo010/mks-tft70-belt-printui/issues) · [AGENTS.md](AGENTS.md)

---

## 星标历史

<a href="https://star-history.com/#zhangbo010/mks-tft70-belt-printui&Date">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/svg?repos=zhangbo010/mks-tft70-belt-printui&type=Date&theme=dark" />
    <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/svg?repos=zhangbo010/mks-tft70-belt-printui&type=Date" />
    <img alt="星标历史" src="https://api.star-history.com/svg?repos=zhangbo010/mks-tft70-belt-printui&type=Date" />
  </picture>
</a>

<!-- 草稿说明：当前 README（source/mks-tft70-belt-printui.md，与 GitHub main 一致）在 2026-12-19 的 commit 97e82139 中被截短。本稿的「构建」「刷机文件对应」「主板 Marlin」「新 UI 页面与关键开关」「本地 UI 模拟器」等补充细节，取自其父提交 9b9c72e6d587e3a3c96e5addcc5bc246877795a5 的 README.md / AGENTS.md / CHANGELOG.md（并已用当前 main 的 Inc/dump_define.h、Marlin/Configuration.h、ui_pages.cpp 等源码核对）；最终固件大小与 SHA-256 以当前 docs/FIX_2026-12-19_extrude_page.md 为准，旧 402,000 B 数据已不采用。simulator 补充来自当前 main 的 simulator/README.md。 -->
