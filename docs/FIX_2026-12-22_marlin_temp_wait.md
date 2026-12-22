# 2026-12-22 加温等待期间 TFT 温度不刷新（Marlin AutoReport 根因）

## 现象

升温过程中屏幕上的当前温度不刷新；等恒温（M109/M190 的等待结束）后才突然跳到实时温度。
12-21 的 TFT 侧 `home_poll()` 数值比较兜底没有解决，因为瓶颈不在 TFT 刷新。

## 根因（Marlin 2.1.3-b2）

1. SD 打印文件里的 G-code 用 `ring_buffer.commit_command(true)` 入队，没有传 serial index → `command.port` 是默认 `serial_index_t(-1)`。
2. `GcodeSuite::process_next_command()`（`gcode.cpp:1198`）做 `PORT_REDIRECT(SERIAL_PORTMASK(command.port))`；
   对 -1，`SerialMask::from()` 返回 mask 0 → 这条 SD 命令执行期间的 `SERIAL_ECHO` 输出全部被丢弃。
3. `wait_for_hotend()`（M109）设 `wait_for_heatup=true`，而 `Temperature::AutoReportTemp::report()` 看到 `wait_for_heatup` 就直接 return ——
   UI 发的 `M155 S2` 自动上报在这个等待期间也被静音。
4. 等待循环每秒调用的 `print_heater_states(target_extruder)` 又被第 2 条的 mask 0 吞掉；
   等 wait 结束、`wait_for_heatup=false` 后，`AutoReporter::tick()` 的 `PORT_REDIRECT(SerialMask::All)` 恢复广播 → TFT 此时才拿到温度。

## 改动（只改 Marlin/src/module/temperature.cpp）

`Temperature::AutoReportTemp::report()` 里删掉 `if (wait_for_heatup) return;`。
现在等待加温期间 `idle()` 仍会调 `AutoReporter::tick()`，M155 S2 报告走 `SerialMask::All` 广播，TFT 能正常收到并刷新。
TFT 侧 12-21 的两处改动保留。

## 重编

- `~/.platformio/penv/bin/platformio run -e mks_monster8_usb_flash_drive_msc` → SUCCESS（2026-12-22）
- 新 `mks_monster8.bin`：128,836 B，sha256 `9177da519e66a640a3d7edb83e26e71e2555fbf87842c1e3534d65ec3c9cbfc8`
- 旧 `mks_monster8.bin` 128,844 B，sha256 `e2d5d04f...`
- 已拷 `刷机文件/mks_monster8.bin`；TFT 两个 bin（402,016 B）不变。

## 备注

- 仅按代码路径和编译验证；未上机实测。
- 若实际是通过 预热页「加热」发 M104（不是 M109/M190），wait_for_heatup 为 false，这条不是它的路径。
## 15:02 追加（上一版刷后仍不刷新）

用户确认是 **SD 卡 G-code 里的 M109**，升温全程数字不动、恒温后才变。上一条只去掉 `wait_for_heatup` 早退还不够（如果 M155 S2 没生效/被文件停掉，就没有报告可发）。

再改：`wait_for_hotend` / `wait_for_bed` / chamber / cooler 等待循环里的每秒 `print_heater_states()` 现在包上 `PORT_REDIRECT(SerialMask::All); ... SERIAL_EOL(); PORT_RESTORE();`。这些报告的原始输出走 SD 命令的无效 port（mask 0）会被丢掉；改成广播后 TFT 必收到，不依赖 M155。

- 新 `mks_monster8.bin`：128,876 B，sha256 `a30cb531a61f23a1366ff63d4557f1ba1d7d1b89a298a7e184ae88acc34ba3dd`
- 仍保留 AutoReportTemp 的 wait_for_heatup 早退移除。未上机验证。
