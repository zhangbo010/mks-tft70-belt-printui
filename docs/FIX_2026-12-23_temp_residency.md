# 2026-12-23 取消 Marlin 温度稳定等待（TEMP_RESIDENCY_TIME=0）

用户要求：达到温度就立即开始打印，不再等温度稳定（现在 M109 等稳定时间太长）。

## 改动：`LTY_Marlin-2.1.3-b2/Marlin/Configuration.h`

| 宏 | 原值 | 新值 |
|---|---:|---:|
| `TEMP_RESIDENCY_TIME` | 10 s | **0** |
| `TEMP_BED_RESIDENCY_TIME` | 10 s | **0** |
| `TEMP_CHAMBER_RESIDENCY_TIME` | 10 s | **0** |

`TEMP_WINDOW` / `TEMP_HYSTERESIS` 保留原值（`TEMP_RESIDENCY_TIME=0` 时 M109 的判据是 `isHeatingHotend()`，不再用这两个窗口）。

## 行为变化

- M109：`TEMP_CONDITIONS` 走 `isHeatingHotend(target_extruder)`，即 `target > celsius`；一旦当前温度达到设定值就退出等待，立即执行下一条 G-code。
- M190（热床）、M191（腔体）同样立即退出，不再在 ±1℃ 窗口内等 10 秒稳定。
- 之前 M109 会先在 ±1℃（TEMP_WINDOW）内等 `TEMP_RESIDENCY_TIME=10s` 的稳定时间，超温还会回落到窗口，所以等待明显偏长。
- 提示：取消稳定等待后，到点的瞬间可能还差最后一点热惯性/会有小幅超调；这是取消稳定的预期代价。

## 编译

- PlatformIO env `mks_monster8_usb_flash_drive_msc` → SUCCESS。
- 新 `mks_monster8.bin`：**128,532 B**，sha256 `296071d2d90163b9202f3fa27bdb36dc638206d3fb0d994ba3548a3ac314a581`
- 已拷 `刷机文件/mks_monster8.bin`；TFT 的两个 bin 不变。未上机验证。
