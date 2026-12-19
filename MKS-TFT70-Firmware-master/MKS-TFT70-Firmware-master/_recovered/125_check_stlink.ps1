# ST-Link 连接诊断脚本
Write-Host "=== ST-Link 诊断 ===" -ForegroundColor Cyan

$st = Get-CimInstance Win32_PnPEntity | Where-Object {
    $_.DeviceID -match 'VID_0483|STLink|ST-LINK|STMicro|STLink'
}
if ($st) {
    Write-Host "[OK] 发现 ST-Link 设备:" -ForegroundColor Green
    $st | ForEach-Object { Write-Host "  $($_.Name) | $($_.DeviceID) | Status=$($_.Status)" }
} else {
    Write-Host "[!!] 未发现 ST-Link (USB VID 0483)" -ForegroundColor Red
    Write-Host "     当前 USB 设备列表:"
    Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -like 'USB\*' -and $_.Name -notmatch 'Hub|Root' } |
        ForEach-Object { Write-Host "       $($_.Name)" }
}

Write-Host ""
Write-Host "=== OpenOCD 探测 ===" -ForegroundColor Cyan
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $scriptDir
openocd -f openocd.cfg -c "transport select swd; init; targets; exit" 2>&1
