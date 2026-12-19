# 尝试烧录 MKS F407 系列 Bootloader（来自 TFT35 同源芯片）
# 用法:
#   .\flash_bootloader_try.ps1              # 默认: mks_f407_bootloader.bin
#   .\flash_bootloader_try.ps1 -Variant open
#   .\flash_bootloader_try.ps1 -SkipApp     # 只烧 bootloader，不烧应用

param(
    [ValidateSet("mks", "open")]
    [string]$Variant = "mks",
    [switch]$SkipApp
)

$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;C:\Program Files (x86)\GnuWin32\bin;" +
    [System.Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
    [System.Environment]::GetEnvironmentVariable('Path', 'User')

$bootDir = Join-Path (Split-Path $scriptDir -Parent) "bootloader_try"
$bootFiles = @{
    mks  = Join-Path $bootDir "mks_f407_bootloader.bin"
    open = Join-Path $bootDir "mkstft35_open_boot.bin"
}

$bootBin = $bootFiles[$Variant]
if (-not (Test-Path $bootBin)) {
    throw "Bootloader 文件不存在: $bootBin"
}

$appCandidates = @(
    (Join-Path (Split-Path $scriptDir -Parent) "bootloader_check\extract\TFT70_V1.0.7 Release file\Firmware\TFT70 firmware\mkstft70.bin"),
    (Join-Path $scriptDir "build\mkstft70.bin")
)

$appBin = $appCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1

Write-Host "=== MKS TFT70 Bootloader 试验烧录 ==="
Write-Host "Bootloader : $bootBin ($(Get-Item $bootBin).Length bytes) -> 0x08000000"
if ($SkipApp) {
    Write-Host "应用固件   : 跳过"
} elseif ($appBin) {
    Write-Host "应用固件   : $appBin ($(Get-Item $appBin).Length bytes) -> 0x0800C000"
} else {
    Write-Host "应用固件   : 未找到 mkstft70.bin，将只烧 Bootloader"
    $SkipApp = $true
}

$ocd = @(
    "-f", "openocd.cfg",
    "-c", "init",
    "-c", "reset halt",
    "-c", "flash erase_address 0x08000000 0x80000",
    "-c", "program `"$bootBin`" 0x08000000 verify"
)

if (-not $SkipApp) {
    $ocd += "-c", "program `"$appBin`" 0x0800C000 verify"
}

$ocd += "-c", "reset run"
$ocd += "-c", "shutdown"

Write-Host ""
Write-Host "执行: openocd $($ocd -join ' ')"
& openocd @ocd

Write-Host ""
Write-Host "烧录完成。上电后应看到 Bootloader 界面（如 booting / 旋转图标）。"
Write-Host "若需 SD 卡升级: 根目录放 mkstft70.bin 后重启。"
