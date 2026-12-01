param(
    [string]$S3Port = "COM8",
    [string]$CamPort = "COM7",
    [string]$DeviceUrl = "",
    [switch]$CaptureOnce,
    [int]$DurationSeconds = 0,
    [string]$StopFile = ""
)
# PotatoIoT: one terminal for both USB logs, real capture requests and JPEG verification.
$ErrorActionPreference = "Stop"
$logPath = Join-Path $PSScriptRoot ("PotatoIoT_debug_" + (Get-Date -Format "yyyyMMdd_HHmmss") + ".log")
$photoDirectory = Join-Path $PSScriptRoot "received_photos"
$connections = @()
$partials = @{}
$lastPoll = [datetime]::MinValue
$lastPhoto = ""
$captureAttempted = $false
$timer = [Diagnostics.Stopwatch]::StartNew()

function Write-DebugLine([string]$Label, [string]$Message, [ConsoleColor]$Color = "Gray") {
    $line = "[$(Get-Date -Format 'HH:mm:ss')] [$Label] $Message"
    Write-Host $line -ForegroundColor $Color
    [IO.File]::AppendAllText($logPath, $line + [Environment]::NewLine)
}
function Request-Camera {
    if (!$script:DeviceUrl) { Write-DebugLine "CAPTURE" "Waiting for the S3 IP address." "Yellow"; return }
    try {
        $reply = Invoke-RestMethod -Uri ($script:DeviceUrl.TrimEnd('/') + "/api/capture") -Method Post -TimeoutSec 3
        Write-DebugLine "CAPTURE" ("Command accepted by S3. Request=" + $reply.request_id + "; waiting for CAM ACK and JPEG.") "Cyan"
    } catch {
        $reason = $_.ErrorDetails.Message
        if (!$reason) { $reason = $_.Exception.Message }
        Write-DebugLine "CAPTURE" ("Not accepted: " + $reason) "Yellow"
    }
}
try {
    Write-DebugLine "PotatoIoT" "LIVE DIAGNOSTICS: CAM -> UART -> S3 -> INT8 -> HTTP photo" "Green"
    Write-DebugLine "PotatoIoT" "Keys: C = real camera capture, R = built-in S3 test, Q = close ports."
    Write-DebugLine "LOG" $logPath
    foreach ($entry in @(@{Port=$CamPort;Label="CAM"},@{Port=$S3Port;Label="S3"})) {
        $serial = [IO.Ports.SerialPort]::new($entry.Port,115200)
        $serial.DtrEnable = $false; $serial.RtsEnable = $false
        $serial.Open()
        $connections += @{Serial=$serial;Label=$entry.Label}
        $partials[$entry.Label] = ""
        Write-DebugLine $entry.Label ("Monitoring " + $entry.Port + " at 115200 baud.") "Cyan"
    }
    while (!$DurationSeconds -or $timer.Elapsed.TotalSeconds -lt $DurationSeconds) {
        if ($StopFile -and (Test-Path -LiteralPath $StopFile)) { break }
        foreach ($entry in $connections) {
            $text = $entry.Serial.ReadExisting()
            if (!$text) { continue }
            $parts = ($partials[$entry.Label] + $text) -split "`n"
            $partials[$entry.Label] = $parts[-1]
            for ($i=0; $i -lt $parts.Count-1; $i++) {
                $line = $parts[$i].TrimEnd("`r")
                if (!$line.Trim()) { continue }
                $color = if ($entry.Label -eq "CAM") { "DarkCyan" } else { "Gray" }
                if ($line -match "rejected|failed|ERROR|timeout") { $color="Yellow" }
                if ($line -match "CRC OK|prediction:|sent to ESP32-S3") { $color="Green" }
                Write-DebugLine $entry.Label $line $color
                if ($entry.Label -eq "S3" -and $line -match "connected to .*: (http://[0-9.]+/)") {
                    $script:DeviceUrl=$Matches[1]
                    Write-DebugLine "WEB" ("Actual device address: " + $script:DeviceUrl) "Green"
                }
            }
        }
        if ($DeviceUrl -and ([datetime]::Now-$lastPoll).TotalSeconds -ge 5) {
            $lastPoll=[datetime]::Now
            try {
                $base=$DeviceUrl.TrimEnd('/')
                $status=Invoke-RestMethod -Uri ($base+"/api/status") -TimeoutSec 2
                Write-DebugLine "WEB" ("state="+$status.status+"; camera_ready="+$status.camera_ready+"; accepted="+$status.accepted+"; rejected="+$status.rejected)
                if ($CaptureOnce -and !$captureAttempted -and $status.camera_ready -and !$status.action_busy) {
                    $captureAttempted=$true; Request-Camera
                }
                $key=[string]$status.boot_id+":"+[string]$status.version
                if ($status.has_result -and $key -ne $lastPhoto) {
                    $photo=Invoke-WebRequest -Uri ($base+"/photo.jpg?v="+$status.version+"&b="+$status.boot_id) -TimeoutSec 3
                    if ([string]$photo.Headers["X-PotatoIoT-Version"] -ne [string]$status.version -or [string]$photo.Headers["X-PotatoIoT-Boot"] -ne [string]$status.boot_id) { throw "Photo/result version mismatch; retrying." }
                    if ($photo.Content -isnot [byte[]]) { throw "Expected binary JPEG response." }
                    New-Item -ItemType Directory -Path $photoDirectory -Force | Out-Null
                    $name="PotatoIoT_"+$status.source+"_"+$status.boot_id+"_"+$status.version
                    $path=Join-Path $photoDirectory ($name+".jpg")
                    [IO.File]::WriteAllBytes($path,$photo.Content)
                    $status | ConvertTo-Json -Depth 5 | Set-Content -Encoding utf8 (Join-Path $photoDirectory ($name+".json"))
                    $predicted=$status.classes[$status.predicted_index]
                    $confidence=100*$status.probabilities[$status.predicted_index]
                    Write-DebugLine "PHOTO" ("REAL "+$status.source+" JPEG saved: "+$photo.Content.Length+" bytes | "+$predicted+" "+$confidence.ToString("F2")+"% | "+$path) "Green"
                    $lastPhoto=$key
                }
            } catch { Write-DebugLine "WEB" $_.Exception.Message "Yellow" }
        }
        if (![Console]::IsInputRedirected -and [Console]::KeyAvailable) {
            $key=[Console]::ReadKey($true).KeyChar
            if ($key -eq 'q' -or $key -eq 'Q') { break }
            if ($key -eq 'c' -or $key -eq 'C') { Request-Camera }
            if ($key -eq 'r' -or $key -eq 'R') { ($connections | Where-Object {$_.Label -eq "S3"}).Serial.Write("r") }
        }
        Start-Sleep -Milliseconds 80
    }
} catch { Write-DebugLine "ERROR" $_.Exception.Message "Red" }
finally {
    foreach ($entry in $connections) { if ($entry.Serial.IsOpen) { $entry.Serial.Close() }; $entry.Serial.Dispose() }
    Write-DebugLine "PotatoIoT" "Monitor stopped. Serial ports released."
}
