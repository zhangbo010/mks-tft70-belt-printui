# Build minimal jump stub -> jump_boot.bin (loads at 0x08000000, jumps to 0x0800C000)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;" +
    [System.Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' +
    [System.Environment]::GetEnvironmentVariable('Path', 'User')

$outDir = Join-Path $scriptDir "jump_boot"
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

& arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -c tft70_jump_boot.s -o (Join-Path $outDir "jump.o")
if ($LASTEXITCODE -ne 0) { throw "assemble failed" }

$mapArg = "-Wl,-Map=" + (Join-Path $outDir "jump.map")
& arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -nostdlib "-TSTM32F407VE_jump_boot.ld" `
    (Join-Path $outDir "jump.o") "-o" (Join-Path $outDir "jump.elf") $mapArg
if ($LASTEXITCODE -ne 0) { throw "link failed" }

& arm-none-eabi-objcopy -O binary (Join-Path $outDir "jump.elf") (Join-Path $scriptDir "jump_boot.bin")
if ($LASTEXITCODE -ne 0) { throw "objcopy failed" }

$fi = Get-Item (Join-Path $scriptDir "jump_boot.bin")
Write-Host ("OK: {0} ({1} bytes) -> 0x08000000, jumps to 0x0800C000" -f $fi.FullName, $fi.Length)
& arm-none-eabi-size (Join-Path $outDir "jump.elf")
