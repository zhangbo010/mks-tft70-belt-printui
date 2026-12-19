# 全片烧录官方固件 @ 0x08000000（无 Bootloader 分区）
# 适用于 Bootloader 不兼容、只需 ST-Link 恢复显示

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

if (-not (Test-Path "app_official.bin")) {
    throw "请先确保 app_official.bin 存在（官方 mkstft70.bin 副本）"
}

Write-Host "全片擦除 + 烧录官方固件到 0x08000000 ..."
& openocd -f openocd_f407ve512.cfg -c "init; reset halt; flash erase_address 0x08000000 0x80000; program app_official.bin 0x08000000; reset run; shutdown"

Write-Host "完成。请断开 ST-Link，重新上电测试。"
