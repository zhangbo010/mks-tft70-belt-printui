# Build MKS TFT70 SD-card upgrade firmware
# Output: sd_out\mkstft70.bin  (copy to SD card ROOT, then power-cycle)
# Requires: bootloader still present on device; app linked at 0x0800C000
# If bootloader was wiped by flash.ps1: run .\flash_boot_app.ps1

$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;C:\Program Files (x86)\GnuWin32\bin;" +
    [System.Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
    [System.Environment]::GetEnvironmentVariable('Path', 'User')

function Assert-AppAtC000([string]$binPath) {
    $b = [System.IO.File]::ReadAllBytes($binPath)
    if ($b.Length -lt 16) { throw "bin too small: $binPath" }
    $sp = [BitConverter]::ToUInt32($b, 0)
    $rh = [BitConverter]::ToUInt32($b, 4)
    $nmi = [BitConverter]::ToUInt32($b, 8)
    $rhc = $rh -band (-bnot 1)
    $nmic = $nmi -band (-bnot 1)
    Write-Host ("Vector check: SP=0x{0:X8} RH=0x{1:X8} NMI=0x{2:X8}" -f $sp, $rh, $nmi)
    if ($sp -lt 0x20000000 -or $sp -gt 0x20020000) {
        throw "SP not in SRAM range; refuse SD image"
    }
    # Factory Bootloader: (SP & 0x2FFE0000) == 0x20000000  (0x20020000 FAILS)
    if ( ($sp -band 0x2FFE0000) -ne 0x20000000 ) {
        throw ("SP 0x{0:X8} fails Bootloader stack mask; use _estack<=0x2001FFF0" -f $sp)
    }
    if ($rhc -lt 0x0800C000 -or $rhc -ge 0x08080000) {
        throw "Reset not in app region 0x0800C000; refuse SD image"
    }
    if ($nmic -lt 0x0800C000 -or $nmic -ge 0x08080000) {
        throw "NMI in bootloader region: looks like full 0x08000000 image"
    }
}

Write-Host "Building SD-card firmware (origin 0x0800C000, -DMKS_SD_BOOT) ..."
& make -j8 SD=1
if ($LASTEXITCODE -ne 0) { throw "make SD=1 failed" }

$src = Join-Path $scriptDir "build_sd\mkstft70.bin"
if (-not (Test-Path $src)) { throw "Output not found: $src" }
Assert-AppAtC000 $src

$outDir = Join-Path $scriptDir "sd_out"
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }
$out = Join-Path $outDir "mkstft70.bin"
Copy-Item -Force $src $out

$fi = Get-Item $out
Write-Host ""
Write-Host "OK: $($fi.FullName)"
Write-Host "Size: $($fi.Length) bytes"
Write-Host ""
Write-Host "SD usage:"
Write-Host "  1. Copy THIS file only (sd_out\mkstft70.bin) to SD card ROOT"
Write-Host "  2. Do NOT use build\mkstft70.bin (ST-Link full @ 0x08000000)"
Write-Host "  3. Power-cycle TFT70 and wait for bootloader update"
Write-Host ""
Write-Host "If update hangs: bootloader likely wiped by flash.ps1."
Write-Host "  Recover:  .\flash_boot_app.ps1"
Write-Host "  Docs:     .\FLASH_LAYOUT.md"
