# MKS TFT70 belt printUI（4lianxuprint）

**甲方客户：广东立体易** · **4lianxuprint** 传送带式 3D 打印机项目：**MKS TFT70 触摸屏定制 UI 固件** + **MKS Monster8 主板 Marlin 2.1.3-b2 固件**。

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
