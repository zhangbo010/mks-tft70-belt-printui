$ErrorActionPreference = "Stop"

$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir

$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin;C:\Program Files (x86)\GnuWin32\bin;" + [System.Environment]::GetEnvironmentVariable('Path','Machine') + ';' + [System.Environment]::GetEnvironmentVariable('Path','User')

if (-not (Test-Path "build\mkstft70.bin")) {
    Write-Host "固件不存在，先编译..."
    make
}

Write-Host "开始烧录到 0x0800C000 ..."
openocd -f openocd.cfg -c "program build/mkstft70.bin 0x0800C000 verify reset exit"
