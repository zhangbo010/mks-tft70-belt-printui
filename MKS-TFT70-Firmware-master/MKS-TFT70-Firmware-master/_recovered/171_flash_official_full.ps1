# Flash official mkstft70.bin at 0x08000000 (no bootloader split)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

if (-not (Test-Path "app_official.bin")) {
    throw "app_official.bin not found"
}

Write-Host "Erasing and flashing official firmware to 0x08000000 ..."
& openocd -f openocd_f407ve512.cfg -c "init; reset halt; flash erase_address 0x08000000 0x80000; program app_official.bin 0x08000000; reset run; shutdown"

Write-Host "Done. Disconnect ST-Link and power cycle the screen."
