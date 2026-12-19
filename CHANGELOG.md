# CHANGELOG / 项目时间线

> 原 TFT 固件的 .git 只有 2026-08-10 的一个初始提交，之后 85 个文件（git status 100 条）是未提交改动。
> 2026-09-29 的修复摘要来自 Cursor 会话「mks tft7.0 belt printUI」，属于导航级整理，细节以源码为准。

## 2026-12-19 17:10 — 挤出页误发 G-code 修复（重编）

- 进入挤出页不再发 T0 / M105 / M221 S100；打印中 T0/T1 只可调温，不能切换喷头（`ui_marlin_print_active()` 守卫）。
- 重新编译 TFT70 两个镜像：401,968 B；`mkstft70.bin` sha256 d0be69db…，`mkstft70_sd.bin` sha256 fd659133…。
- 详见 docs/FIX_2026-12-19_extrude_page.md；未上机实测。

## 2026-12-19 — 重编 + GitHub 归档

- 按 2026-09-30 最新源码重编 **MKS TFT70 屏固件**（xPack GNU Arm Embedded GCC 14.2.1）：
  - `build/mkstft70.bin`（0x08000000，ST-Link）402,000 B → `刷机文件/mkstft70.bin`
  - `build_sd/mkstft70.bin`（0x0800C000，SD 升级）402,000 B → `刷机文件/mkstft70_sd.bin`、`sd_out/mkstft70.bin`
  - 旧产物（9-29）401,912 B，已备份在 /tmp（临时）。
- 重编 **主板 Marlin**（PlatformIO env `mks_monster8_usb_flash_drive_msc`）；结果见 docs/REBUILD_2026-12-19.md。
- 修了跨机器构建问题：
  - platformio.ini 的 Windows 绝对路径 ldscript 改为 `buildroot/share/PlatformIO/variants/MARLIN_F4x7Vx/ldscript.ld`。
  - 启用 xPack 14.2.1 工具链（Homebrew GCC16 无 newlib / 默认 C23 会 fail）。
  - 处理了失效的 ~/.platformio/packages 软链接。
- 新增 README.md、AGENTS.md、CHANGELOG.md、docs/REBUILD_2026-12-19.md，发布到 GitHub（public）。
- **没有上机实测**。

- 新增 `simulator/` 主机端 UI 渲染器（真实 ui_app 绘制代码 + 内存帧缓冲 + 假状态），输出 9 张 PNG / preview.html。
- 新增交互版 `tft70_sim_http`：点击画布 = on_press/on_release/on_tap；旁边 G-code 控制台实时显示按钮发出的命令。
- 没有上机实测。

## 2026-09-30 13:11:38 — 最后一版源码改动

- 最后被修改的 3 个文件：`User/ui_app/ui_app.cpp`、`Inc/dump_define.h`、`build_gcc/STM32F407VE.ld`。
- 此前最后编译在 9-29 11:01，所以 9-30 的改动一直没进当时的 build/ 和 刷机文件；12-19 才第一次编进固件。
- 没有提交记录，没有单独的改动说明。

## 2026-09-29 — 传送带批量打印与稳定性修复（据 Cursor 会话）

- **停不下来**：TFT 停止按钮先清发送队列，发 M753→M524→M25 硬停；Marlin 的 belt_eject() 结束后再次检查 batch_mode_active，
  已停就不再重新打开文件续打。
- **批量结束热失控**：每次弹出先关模型风扇；批量结束马上关风扇和加热；热保护窗口调为 80s / 8°C。
- **温度设定被实际温度覆盖**：箭头改的设定以 TFT 本地为准，回读不再覆盖；解析到的 target==current 且本地不同则丢弃；
  M104 之后 3 秒内不采信回读 target。
- **连续打印后触屏卡死**：断链不再弹全屏无按钮窗（改顶部横幅），15 秒内不判掉线，掉线后仍发 M105 探活；
  触摸粘连 2.5 秒强制抬起；串口中断不再关全局中断。
- **PID 默认值更新**：Kp 8.63 / Ki 0.06 / Kd 316.07。
- 也修了批量弹出后的重启竞态 / finishSD skip M1001 / busy: processing 只发给 TFT / USB 写缓冲等（会话中记录）。

## 2026-08-19 前后 — GCC 构建环境

- 原工程是 IAR EWARM；后来加了 `build_gcc/` 的 GCC 构建（Makefile、链接脚本、OpenOCD 烧录、SD 版链接脚本）。
- 期间改过启动地址（0x08000000 直接启动 / 0x0800C000 配合 bootloader）。
- `build_gcc/FLASH_LAYOUT.md` 记录分区和风险。

## 2026-08-10 01:08:23 — 初始提交

- 原 TFT 仓库 git 初始提交 3d4a14b：`初始提交：MKS TFT70 定制 UI 固件（排序打印/联机监测）`。