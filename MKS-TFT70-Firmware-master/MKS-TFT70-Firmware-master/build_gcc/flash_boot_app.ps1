# Flash TFT70 with app @ 0x0800C000 + small jump stub @ 0x08000000
#
# App address 0x0800C000 is the official IAR/MKS offset.
# The old mks_f407_bootloader.bin is TFT35 ("MKSTFT3.5-V1"), NOT TFT70 —
# that is why "bootloader + app" failed to start.
#
# Default -BootVariant jump uses a tiny stub that only remaps VTOR and
# jumps to 0x0800C000. It does NOT provide SD-card update.
# Factory SD update needs an original TFT70 bootloader dump (closed source).
#
# Usage:
#   .\flash_boot_app.ps1
#   .\flash_boot_app.ps1 -SkipBuild
#   .\flash_boot_app.ps1 -BootVariant mks   # legacy TFT35 boot (usually wrong for TFT70)

param(
    [ValidateSet("jump", "mks", "open")]
    [string]$BootVariant = "jump",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir
$root = Split-Path -Parent $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;C:\Program Files (x86)\GnuWin32\bin;" +
    [System.Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
    [System.Environment]::GetEnvironmentVariable('Path', 'User')

function Test-AppAtC000([string]$binPath) {
    $b = [System.IO.File]::ReadAllBytes($binPath)
    if ($b.Length -lt 16) { return $false }
    $rh = [BitConverter]::ToUInt32($b, 4)
    $nmi = [BitConverter]::ToUInt32($b, 8)
    $rhc = $rh -band (-bnot 1)
    $nmic = $nmi -band (-bnot 1)
    return ($rhc -ge 0x0800C000 -and $rhc -lt 0x08080000 -and
            $nmic -ge 0x0800C000 -and $nmic -lt 0x08080000)
}

if ($BootVariant -eq "jump") {
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $scriptDir "build_jump_boot.ps1")
    if ($LASTEXITCODE -ne 0) { throw "build_jump_boot.ps1 failed" }
    $bootBin = Join-Path $scriptDir "jump_boot.bin"
} else {
    $bootMap = @{
        mks  = @(
            (Join-Path $root "bootloader_try\mks_f407_bootloader.bin"),
            (Join-Path $scriptDir "boot.bin")
        )
        open = @(
            (Join-Path $root "bootloader_try\mkstft35_open_boot.bin")
        )
    }
    $bootBin = $bootMap[$BootVariant] | Where-Object { Test-Path $_ } | Select-Object -First 1
    if (-not $bootBin) {
        throw "Bootloader bin not found for Variant=$BootVariant"
    }
    Write-Host "WARNING: Variant=$BootVariant is TFT35 bootloader, often fails on TFT70." -ForegroundColor Yellow
}

if (-not $SkipBuild) {
    Write-Host "Building SD app (origin 0x0800C000) ..."
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $scriptDir "build_sd.ps1")
    if ($LASTEXITCODE -ne 0) { throw "build_sd.ps1 failed" }
}

$appCandidates = @(
    (Join-Path $scriptDir "sd_out\mkstft70.bin"),
    (Join-Path $scriptDir "build_sd\mkstft70.bin")
)
$appBin = $appCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $appBin) { throw "SD app mkstft70.bin not found. Run .\build_sd.ps1 first." }
if (-not (Test-AppAtC000 $appBin)) {
    throw "Refuse flash: $appBin is not linked at 0x0800C000"
}

$bootLen = (Get-Item $bootBin).Length
$appLen = (Get-Item $appBin).Length
if ($bootLen -gt 0xC000) { throw "Boot image too large ($bootLen > 48KB)" }
if ((0xC000 + $appLen) -gt 0x80000) { throw "App too large for flash" }

Write-Host "=== TFT70 jump/boot + App ==="
Write-Host "Boot/stub  : $bootBin ($bootLen) -> 0x08000000  (variant=$BootVariant)"
Write-Host "App        : $appBin ($appLen) -> 0x0800C000"
Write-Host ""

$bootLocal = Join-Path $scriptDir "_flash_boot.bin"
$appLocal = Join-Path $scriptDir "_flash_app.bin"
Copy-Item -Force $bootBin $bootLocal
Copy-Item -Force $appBin $appLocal

$cfg = @"
init
halt
stm32f2x unlock 0
halt
flash erase_address 0x08000000 0x80000
program _flash_boot.bin 0x08000000 verify
program _flash_app.bin 0x0800C000 verify
flash read_bank 0 _v_boot64.bin 0 64
flash read_bank 0 _v_app64.bin 0xC000 64
reset run
shutdown
"@
$cfgPath = Join-Path $scriptDir "_flash_boot_app.cfg"
Set-Content -Path $cfgPath -Value $cfg -Encoding ascii

& openocd -f openocd_f407ve512.cfg -f $cfgPath
if ($LASTEXITCODE -ne 0) { throw "OpenOCD failed: $LASTEXITCODE" }

$bootHead = [System.IO.File]::ReadAllBytes($bootBin)[0..63]
$rbBoot = [System.IO.File]::ReadAllBytes((Join-Path $scriptDir "_v_boot64.bin"))
$appHead = [System.IO.File]::ReadAllBytes($appBin)[0..63]
$rbApp = [System.IO.File]::ReadAllBytes((Join-Path $scriptDir "_v_app64.bin"))
for ($i = 0; $i -lt 64; $i++) {
    if ($bootHead[$i] -ne $rbBoot[$i]) { throw "Boot readback mismatch" }
    if ($appHead[$i] -ne $rbApp[$i]) { throw "App readback mismatch" }
}

Write-Host "Flash OK. Power-cycle to test." -ForegroundColor Green
if ($BootVariant -eq "jump") {
    Write-Host "Note: jump stub boots app@0x0800C000 but has NO SD-card updater." -ForegroundColor Yellow
}
Remove-Item $cfgPath, "_v_boot64.bin", "_v_app64.bin", "_flash_boot.bin", "_flash_app.bin" -ErrorAction SilentlyContinue
