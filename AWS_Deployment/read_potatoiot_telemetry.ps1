# Read the actual latest device snapshot stored by AWS IoT Core.
$ErrorActionPreference = 'Stop'
$config = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'PotatoIoT_config.json') -Raw | ConvertFrom-Json
$reply = aws iot-data get-retained-message --topic $config.telemetry_topic --endpoint-url ('https://' + $config.endpoint) --region $config.region --output json --no-cli-pager
if ($LASTEXITCODE -ne 0) { throw 'Unable to read PotatoIoT telemetry from AWS.' }
$message = $reply | ConvertFrom-Json
$telemetry = [Text.Encoding]::UTF8.GetString([Convert]::FromBase64String($message.payload)) | ConvertFrom-Json
$age = [DateTimeOffset]::UtcNow.ToUnixTimeMilliseconds() - [long]$message.lastModifiedTime
Write-Host ('PotatoIoT | AWS IoT Core | ' + $config.region) -ForegroundColor Green
Write-Host ('Topic: ' + $message.topic)
Write-Host ('AWS received this snapshot ' + [math]::Round($age / 1000,1) + ' seconds ago.')
$telemetry | ConvertTo-Json -Depth 8
