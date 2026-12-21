# CHANGELOG / 项目时间线

> 甲方客户：**广东立体易**。

> 原 TFT 固件的 .git 只有 2026-08-10 的一个初始提交，之后 85 个文件（git status 100 条）是未提交改动。
> 2026-09-29 的修复摘要来自 Cursor 会话「mks tft7.0 belt printUI」，属于导航级整理，细节以源码为准。

## 2026-12-21 — 首页挤出按钮 T0/T1 温度不刷新修复

- `home_poll()` 增加数值比较兜底：`ui_marlin_temp_cur(0/1)` 变化即重画首页挤出按钮两侧温度。
- 预热页发完 M104/M140 后 `ui_marlin_temp_kick()`，立刻 M105 回读。
- 重编 TFT70 两个镜像，402,016 B；详见 docs/FIX_2026-12-21_home_temp.md。未上机验证。

## 2026-12-19 17:10 — 挤出页误发 G-code 修复（重编）

- 进入挤出页不再发 T0 / M105 / M221 S100；打印中 T0/T1 只可调温，不能切换喷头（`ui_marlin_print_active()` 守卫）。
- 重新编译 TFT70 两个镜像：401,968 B；`mkstft70.bin` sha256 d0be69db…，`mkstft70_sd.bin` sha256 fd659133…。
- 详见 docs/FIX_2026-12-19_extrude_page.md；未上机实测。

## 2026-12-19 — 重编 + GitHub 归档

- 按 2026-09-30 最新源码重编 **MKS TFT70 屏固件**（xPack GNU Arm Embedded GCC 14.2.1）：
  - `build/mkstft70.bin`（0x08000000，ST-Link）402,000 B → `刷机文件/mkstft70.bin`