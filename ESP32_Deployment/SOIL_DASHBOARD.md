# PotatoIoT soil and camera dashboard

HW-080 controller: VCC → S3 3V3, GND → GND, AO → GPIO4 (ADC1), DO → GPIO5.
The camera continues sending JPEGs over Wi-Fi with its existing firmware.

The S3 averages eight 12-bit analog readings once per second. The dashboard polls every two seconds and retains the last 60 history points, sampled every five seconds (about five minutes). History and analysis statistics reset on reboot; calibration references persist in NVS.

## Calibration

1. Insert the probe into a dry reference sample of the soil being monitored. Keep the controller board dry. Wait for the raw ADC reading to settle, then select **Mémoriser sol sec**.
2. Repeat in a well-moistened reference sample of the same soil, then select **Mémoriser sol humide**.
3. If the references differ by fewer than 64 ADC points, the interface requests new references rather than showing a misleading percentage.

The displayed percentage is a relative index between these references, clamped to 0–100%. It is not a laboratory measurement of volumetric water content. Until both references are valid, the graph and statistics use raw ADC units and the moisture percentage stays blank.

DO is displayed as a high/low electrical level. Its threshold is set by the module's potentiometer; the software does not assume which level means dry soil.

The analog input may saturate near the top of its measurable range. A constant reading of 4095 is not a moisture percentage: check the response in both reference soils and the AO connection.

## Dashboard and measurements

- Moisture index or raw ADC, sample freshness, electrical threshold level.
- Real history, minimum/mean/maximum over the buffered points.
- Matched camera photo, classification scores, import, capture and countdown.
- Class counts, average inference, rejected photos, uptime, RSSI and free heap.
- Stale/offline indicators and disabled calibration controls when readings are stale.

No external scripts, fonts, image services or chart libraries are required. There are no emojis.
The dashboard is served locally by the S3; AWS hosting/integration is a separate step.

## Editable files

`web/dashboard.html`, `web/dashboard.css`, `web/dashboard.js` are the sources.
Run `python ESP32_Deployment/generate_potatoiot_web_page.py` after changes. It generates both `web/index.html` and the existing sketch header `PotatoIoT_web_page.h`.

`POST /api/soil/calibrate?point=dry|wet|reset` stores or clears calibration references. Normal polling never writes flash. Measurements and history are included in `/api/status` under `soil`.
