# AGENTS.md — 给后续接手 Agent 的须知

本文件最后更新：**2026-12-19**　仓库：zhangbo010/mks-tft70-belt-printui（public）

**先读 [README.md](README.md)**（目录 / 构建 / 刷机）；时间线看 [CHANGELOG.md](CHANGELOG.md)；
本次重编的命令与校验值看 [docs/REBUILD_2026-12-19.md](docs/REBUILD_2026-12-19.md)。

## 一眼看现状

- 最新源码修改：**2026-09-30 13:11:38**（User/ui_app/ui_app.cpp、Inc/dump_define.h、build_gcc/STM32F407VE.ld）。
- 上一次原编译停在 2026-09-29（不含 9-30 的改动）；**2026-12-19 已按 9-30 源码重编**，主板 Marlin 也重编了。
- 重编产物在 `刷机文件/`，哈希在 docs/REBUILD_2026-12-19.md。
- **重编后没有上机实测**。不要把它当作已实测固件来下结论。
- 原 TFT 仓库 .git 只有 1 个初始提交（2026-08-10，3d4a14b），之后约 100 条未提交改动。
  GitHub 仓库是工作树快照（不含原 .git）；不要把旧提交当最新版。
- 原始工作副本还在本机：~/Downloads/tft7.0/4lianxuprint/（有 .git / build 产物）；
  甲方客户：**广东立体易**（飞牛共享目录名仍为“广州立体易”）。
  飞牛来源：/vol3/1000/定制开发项目/广州立体易/4lianxuprint/。

## 一、不能搞错的硬约束

1. **UI_APP_NEW=1** → 新 UI 在 `User/ui_app/`；旧 `User/ui/draw_*` 走的是旁路代码，改它看不到效果。
   Src/main.cpp 里搜索 UI_APP_NEW 可看到条件编译。
2. 屏幕物理 800×480，但 **UI_FAKE_PORTRAIT=1**：逻辑画布 480×800，逆时针 90° 映射到 800×480（屏竖持）。
   UI 代码里的坐标都是 480×800 逻辑坐标。
3. `User/ui_app/ui_str.h` 里的中文是 **GBK 字节十六进制常量**（与字库编码一致）。