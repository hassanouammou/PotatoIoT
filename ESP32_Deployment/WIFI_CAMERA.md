# PotatoIoT camera transfer over Wi-Fi

Both boards use the existing `40dollars` router. Neither creates a hotspot.
The original UART firmware is preserved in `backups/PotatoIoT_UART_*`.
The V2 model and training files are unchanged.

## Capture and transfer

1. The CAM polls the S3 every two seconds for a dashboard capture request.
2. For a requested or automatic capture, the CAM turns Wi-Fi off.
3. It captures a 320×240 JPEG and copies it into PSRAM.
4. It deinitializes the camera and sets sensor power-down HIGH.
5. It reconnects to Wi-Fi and posts the JPEG to the S3.
6. The S3 checks its size, JPEG decoding and CRC32 before inference.
7. The dashboard displays the photo together with its classification.

Automatic capture remains every 60 seconds, measured from capture start.
The first capture starts after the initial connection and startup delay.
Manual captures restart the interval. Camera requests time out after 45 seconds.
Browser imports remain available and do not restart the camera countdown.

## Networking

- CAM destination: mDNS `potatoiot-s3.local`, with last-known IP `10.142.88.106` as fallback.
- S3 dashboard: use the IP printed in its Serial Monitor at 115200 baud.
- `GET /api/camera/poll`: heartbeat; returns `0` or the requested capture ID.
- `POST /api/camera?sequence=N&crc=DECIMAL_CRC32&request=ID`: multipart field `image`, one JPEG, maximum 61,440 bytes. Automatic captures use request `0`.
- HTTP `202` means queued, not inference completed. Check the S3 log or dashboard for the final result.
- CRC failures preserve the previous valid result. Network failures are printed by the CAM; the failed photo is not silently claimed as delivered.

Both boards must be reachable on the same LAN; router client isolation can block them.
If mDNS is blocked and the router changes the S3 address, update the fallback in the CAM sketch.
Wi-Fi settings are in each sketch's ignored `PotatoIoT_wifi_config.h`.

## Wiring and upload

GPIO14→GPIO18 and GPIO17→GPIO13 are no longer used by this firmware.
Each board still needs adequate power. Shared grounds may remain connected.
Keep GPIO0 grounded only while uploading the CAM; remove that jumper and reset afterward.

Use the existing Arduino board settings: S3 16 MB flash / OPI PSRAM; CAM AI-Thinker ESP32-CAM.
No extra networking libraries need downloading: WiFi, HTTPClient, WebServer and ESPmDNS ship with the installed ESP32 Arduino core.

## Expected serial evidence

CAM: `PotatoIoT HTTP TX: photo=..., JPEG=... bytes, CRC32=...`

CAM: `PotatoIoT S3 HTTP response: 202 ...`

S3: `PotatoIoT Wi-Fi RX photo #...: ... bytes, CRC OK.`

S3 then prints the predicted class and probabilities. Only those received and decoded photos demonstrate the full hardware path.
