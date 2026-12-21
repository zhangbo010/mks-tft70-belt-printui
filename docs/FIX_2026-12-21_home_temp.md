# 2026-12-21 首页挤出按钮 T0/T1 温度不刷新修复

实际使用反馈：正常加温时，首页「挤出」按钮左右两侧的 T0/T1 当前温度没有更新。

## 改动（User/ui_app/ui_pages.cpp）

- `home_poll()`：原来只在 `ui_marlin_temp_take_dirty()` 为真时调用 `home_draw_ext_temps()`。
  现在同时比较 `ui_marlin_temp_cur(0/1)` 与上一次画出的值，**数值变化也会重画**；
  即使 dirty 标志漏掉/被提前消费，温度变了也能刷新。
- `preheat_cell()`：预热页发完 M104/M140（加热/停止/热床/关闭）后调用 `ui_marlin_temp_kick()`，
  让下一次 `ui_marlin_temp_poll()` 立刻发 M105 回读温度，不必等最多 4 秒的 `UI_TEMP_STALE_MS` 轮询。
- 没有改 M155 自动上报、M105 轮询周期或温度解析逻辑。

## 验证（PC 上真实 ui_marlin + ui_pages 重放）

- `ui_marlin_note_rx("T0:120.00 /210.00 ...")` 后 `on_poll()`：首页从初始值变为 120，再变 150（像素对比确认）。
- 故意先调用 `ui_marlin_temp_take_dirty()` 吞掉 dirty 标志，再喂 120→150：仍会按数值变化重画。
- `make -j8` → NORMAL_EXIT:0；`make -j8 SD=1` → SD_EXIT:0。
- 新 `mkstft70.bin`：402,016 B，sha256 `b1cb231a4e4bf29435de9889aaffa6463697a64a6d70e804822b554dd72f42ce`
- 新 `mkstft70_sd.bin`：402,016 B，sha256 `b092aee002ab643d955cc2bc5798062aab820745ecf16934ea9519076e37e4de`
- 已同步 `刷机文件/`、`sd_out/`；未上机验证本版。
