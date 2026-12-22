# CHANGELOG / 项目时间线

> 甲方客户：**广东立体易**。

> 原 TFT 固件的 .git 只有 2026-08-10 的一个初始提交，之后 85 个文件（git status 100 条）是未提交改动。
> 2026-09-29 的修复摘要来自 Cursor 会话「mks tft7.0 belt printUI」，属于导航级整理，细节以源码为准。

## 2026-12-22 15:02 — 追加：wait 循环温度报告广播到所有串口

- 只移除 wait_for_heatup 早退不够（SD 文件可能没启用 M155）。
- wait_for_hotend/wait_for_bed/chamber/cooler 每秒报告加 `PORT_REDIRECT(SerialMask::All)` … `PORT_RESTORE()`，不再被 SD 命令的无效 port mask 0 丢掉。
- 新 mks_monster8.bin 128,876 B，sha256 a30cb531…。

## 2026-12-22 — 加温等待时温度不刷新：Marlin AutoReport 修复

- 根因：SD 打印命令 command.port 无效 → wait 循环 print_heater_states 被 mask 0 吞掉；`wait_for_heatup` 时 M155 auto report 也被 early return。
- 改 Marlin/Temperature.cpp：AutoReportTemp::report() 去掉 wait_for_heatup 早退，M155 报告用 SerialMask::All 广播。
- 重编 mks_monster8.bin 128,836 B sha256 9177da51…；详见 docs/FIX_2026-12-22_marlin_temp_wait.md。未上机实测。

## 2026-12-21 — 首页挤出按钮 T0/T1 温度不刷新修复

- `home_poll()` 增加数值比较兜底：`ui_marlin_temp_cur(0/1)` 变化即重画首页挤出按钮两侧温度。
- 预热页发完 M104/M140 后 `ui_marlin_temp_kick()`，立刻 M105 回读。
- 重编 TFT70 两个镜像，402,016 B；详见 docs/FIX_2026-12-21_home_temp.md。未上机验证。

## 2026-12-19 17:10 — 挤出页误发 G-code 修复（重编）

- 进入挤出页不再发 T0 / M105 / M221 S100；打印中 T0/T1 只可调温，不能切换喷头（`ui_marlin_print_active()` 守卫）。
- 重新编译 TFT70 两个镜像：401,968 B；`mkstft70.bin` sha256 d0be69db…，`mkstft70_sd.bin` sha256 fd659133…。
- 详见 docs/FIX_2026-12-19_extrude_page.md；未上机实测。

## 2026-12-19 — 重编 + GitHub 归档