# PotatoIoT — Build with live logs and timing

$board = "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,FlashMode=qio,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,UploadSpeed=115200"

$sketch = ".\ESP32_Deployment\PotatoIoT_ESP32"
$build  = ".\.arduino-build"
$log    = ".\potatoiot-build.log"

Write-Host "`n========== PotatoIoT BUILD ==========" -ForegroundColor Cyan

$start = Get-Date

arduino-cli compile `
    --fqbn $board `
    --build-path $build `
    --verbose `
    $sketch 2>&1 | Tee-Object -FilePath $log

$exitCode = $LASTEXITCODE
$duration = (Get-Date) - $start

Write-Host "`n====================================="

if ($exitCode -eq 0) {
    Write-Host "BUILD SUCCESSFUL" -ForegroundColor Green
} else {
    Write-Host "BUILD FAILED (exit code: $exitCode)" -ForegroundColor Red
}

Write-Host "Duration: $($duration.ToString('hh\:mm\:ss'))"
Write-Host "Log saved to: $log"
Write-Host "====================================="