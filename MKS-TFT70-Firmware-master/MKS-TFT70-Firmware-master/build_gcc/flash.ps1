# MKS TFT70 GCC firmware flash (ST-Link + OpenOCD)
# 警告：整片烧到 0x08000000，会覆盖官方 Bootloader，之后 SD 卡升级会失败/卡死。
# 若仍要保留 SD 升级能力，请改用：.\flash_boot_app.ps1
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;C:\Program Files (x86)\GnuWin32\bin;" + [System.Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [System.Environment]::GetEnvironmentVariable('Path','User')

if (-not (Test-Path "build\mkstft70.bin")) {
    Write-Host "Firmware missing, building..."
    make -j8
}

# Refuse SD-linked image (would hardfault if placed at 0x08000000)
$hdr = [System.IO.File]::ReadAllBytes("build\mkstft70.bin")
$sp = [BitConverter]::ToUInt32($hdr, 0)
$rh = [BitConverter]::ToUInt32($hdr, 4)
$nmi = [BitConverter]::ToUInt32($hdr, 8)
$rhc = $rh -band (-bnot 1)
$nmic = $nmi -band (-bnot 1)
Write-Host ("Image check: SP=0x{0:X8} RH=0x{1:X8} NMI=0x{2:X8}" -f $sp, $rh, $nmi)
if ($nmic -ge 0x0800C000) {
    throw "build\mkstft70.bin looks SD-linked (NMI>=0x0800C000). Rebuild with: make -j8  (NOT build_sd.ps1)"
}
if ($rhc -lt 0x08000000 -or $rhc -ge 0x08080000) {
    throw "Reset handler not in main flash; refuse to flash"
}

Write-Host "WARNING: This ERASES the MKS bootloader (0x08000000..0x0800C000)." -ForegroundColor Yellow
Write-Host "         SD-card update will NOT work until you run flash_boot_app.ps1." -ForegroundColor Yellow
Write-Host "Flashing build\mkstft70.bin -> 0x08000000 (full image, no bootloader) ..."
$cfg = @"
init
halt
stm32f2x unlock 0
halt
flash erase_sector 0 0 last
program build/mkstft70.bin 0x08000000 verify
flash read_bank 0 _v64.bin 0 64
reset halt
reset run
shutdown
"@
$cfgPath = Join-Path $scriptDir "_flash_run.cfg"
Set-Content -Path $cfgPath -Value $cfg -Encoding ascii

& openocd -f openocd_f407ve512.cfg -f $cfgPath
if ($LASTEXITCODE -ne 0) { throw "OpenOCD failed: $LASTEXITCODE" }

$fw = [System.IO.File]::ReadAllBytes("build\mkstft70.bin")[0..63]
$rb = [System.IO.File]::ReadAllBytes("_v64.bin")
$ok = ($fw.Length -eq 64)
if ($ok) {
  for ($i = 0; $i -lt 64; $i++) {
    if ($fw[$i] -ne $rb[$i]) { $ok = $false; break }
  }
}
if (-not $ok) { throw "Flash readback mismatch (first 64 bytes)" }

Write-Host "Flash OK. Disconnect ST-Link and power-cycle the screen." -ForegroundColor Green
Remove-Item $cfgPath, "_v64.bin" -ErrorAction SilentlyContinue
