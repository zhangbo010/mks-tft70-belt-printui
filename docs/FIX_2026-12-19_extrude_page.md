# 2026-12-19 挤出页误发 G-code 修复

## 问题

进入挤出页面（UI_PAGE_EXTRUDE）时 `extrude_enter()` 无条件调用 `ui_marlin_send("T0")`、`ui_marlin_temp_kick()`（→下一轮 M105）、`extrude_send_flow()`（→M221 S100）。
打印中进入页面就会把 T0 / M221 S100 插进发送 FIFO，造成打印中切换喷头、重置流量。

## 修改（只动 `User/ui_app/ui_pages.cpp`）

- `extrude_enter()`：删掉 `ui_marlin_send("T0")`、`ui_marlin_temp_kick()`、`extrude_send_flow()` 调用；
  也删掉 `s_ext_tool = 0` / `s_flow_pct = 100` 的每次进入重置（没有真正发送时，这两个重置会和机器实际状态不一致）。
  进入页面现在只重置 UI 临时标志、同步温度显示并画图，**不发串口命令**。
- `extrude_tap()`：`c == 0 || c == 1`（T0/T1 块）时先判断 `ui_marlin_print_active()`；
  打印中直接 return，不改 `s_ext_tool`、不发 `T%d`。T0/T1 的左右箭头温度调节不受影响（仍会发 M104）。
- 非打印状态点 T0/T1 切换喷头行为保持原样。

## 模拟器验证（2026-12-19）

- 首页→挤出：控制台 `{"total":0,"lines":[]}`（修改前是 T0 / M105 / M221 S100）。
- `/printing?on=1` 后点 T1 块中心：page 仍是 5，日志 0 条，没有 T1。
- 打印中仍可点 T0 右箭头：日志出现 `M104 T0 S100` 等温度命令（允许调温）。
- `/printing?on=0` 后点 T1 块：恢复正常，日志出现 `T1`。
- 模拟器新增调试接口 `/printing?on=1|0` 用来设置打印中状态。

## 重新编译

- `make -j8` → NORMAL_EXIT:0；`make -j8 SD=1` → SD_EXIT:0（xPack Arm GNU 14.2.1）。
- 新 `mkstft70.bin`：401,968 B，sha256 `d0be69db5d036c1bfdd97dbe4463a88cb76a7e27854cc2353f9b84dfeabaf169`
- 新 `mkstft70_sd.bin`：401,968 B，sha256 `fd6591336b346c7994686b62ba009ff95e1041ec3152eaf20aa443a366c9fec9`
- 已同步 `刷机文件/` 和 `build_gcc/sd_out/`。

## 未做 / 注意

- 未上机实测。
- 进料/退料按钮（`extrude_run_len`）仍会发 `T{s_ext_tool}` + G91/G1 E/G90，打印中按它仍可能插入挤出命令；这个问题不在这次 T0/T1 规则里，未改。
