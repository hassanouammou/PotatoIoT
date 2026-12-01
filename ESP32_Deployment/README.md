# PotatoIoT ESP32-S3 deployment

## Importer une image et capturer sur demande

Le mode PC démarre avec
`.\.venv\Scripts\python.exe ESP32_Deployment\run_potatoiot_web.py` depuis la racine,
puis **http://127.0.0.1:8765/**. Il effectue une véritable inférence INT8 sur PC
pour les imports. La page précise ce mode et désactive la capture matérielle.
Les nouveaux firmwares S3 et CAM ajoutent l'import sur le S3 et la capture UART
sur commande, avec acquittement et délai d'attente. Voir
[installation et fonctionnement](IMPORT_AND_CAPTURE.md). La caméra reste
éveillée pour accepter ces commandes. La validation physique de la liaison
UART reste nécessaire.

The fixed held-out image was verified on the ESP32-S3 with exact desktop INT8
output agreement. The sketch now also receives 320x240 JPEG images from the
ESP32-CAM on RX18 at 460800 baud, verifies CRC32, decodes RGB and runs inference.
Live camera operation still requires uploading and testing this updated firmware.

**Open `PotatoIoT_ESP32/PotatoIoT_ESP32.ino` in Arduino IDE.**
See [Arduino IDE setup and instructions](ARDUINO_IDE.md) for exact board settings,
library versions, Verify/Upload steps and expected desktop results.

The sketch now joins the configured Wi-Fi **40dollars** without delaying UART
startup. Use the IP address printed in Serial Monitor; the verified address
for this session is **http://10.59.41.106/** (DHCP may change it).
The page and its countdown returned HTTP 200 during the hardware check.
Camera image reception is still unresolved: isolated UART bytes were
observed, with no complete frame recognized. A simultaneous COM7/COM8 trace
confirmed a CAM report of 4,460 bytes sent at 460800 baud on GPIO14 while the
S3's received-byte count stayed at 1. This narrows the fault to the UART path
or pin configuration; it does not establish a specific electrical cause. Consult
`PotatoIoT_wifi_serial.log` and the ESP32-CAM's own serial log for diagnosis.

The S3 uses **40dollars only**, in Wi-Fi station mode. It no longer creates a
PotatoIoT hotspot. Open the router-assigned address printed in Serial Monitor
from another device on the same Wi-Fi. Internet access is not required.
The S3 reconnects to the same network after a disconnection.

## Files

- `PotatoIoT_model.h`: model bytes in a 16-byte-aligned constant array.
- `PotatoIoT_model_details.json`: inspected tensor parameters, operator versions,
  checksums and byte-for-byte verification results.
- `generate_potatoiot_header.py`: reproducible inspection and header generator.
- `PotatoIoT_ESP32/`: Arduino sketch and its model/test-image headers.
- `export_potatoiot_test_image.py`: deterministic held-out image exporter.
- `PotatoIoT_test_reference.json`: desktop prediction and fixture provenance.
- `PotatoIoT_build.log`: local Arduino compiler output.
- `PotatoIoT_build_info.json`: successful build configuration, sizes and checksums.
- `PotatoIoT_ESP32/PotatoIoT_camera_pipeline.h`: UART parser and RGB preprocessing.
- `backups/PotatoIoT_ESP32_fixed_image.ino`: original sketch before UART integration.
- `PotatoIoT_camera_build.log`: camera-enabled compilation log.
- `PotatoIoT_camera_build_info.json`: successful final camera build and source hashes.
- `PotatoIoT_camera_host_tests.json`: shared C++ protocol and TensorFlow comparison tests.
- `web/index.html`: standalone dashboard source.
- `generate_potatoiot_web_page.py`: embeds the HTML into the sketch's flash header.
- `PotatoIoT_ESP32/PotatoIoT_web_server.h`: local Wi-Fi access point and HTTP API.
- `PotatoIoT_ESP32/PotatoIoT_dashboard_state.h`: consistent photo/result publication.
- `backups/PotatoIoT_ESP32_uart_only.ino`: sketch saved before the web integration.
- `PotatoIoT_web_build.log`: web-enabled firmware compilation output.
- `tests/PotatoIoT_dashboard_tests.cpp` and `tests/test_potatoiot_web.js`: host checks
  for photo/result consistency, rejected frames, connection loss and device restarts.
- `PotatoIoT_wifi_build_info.json`: Wi-Fi build, upload and HTTP verification.
- `PotatoIoT_wifi_serial.log`: hardware UART reception diagnostics.

Original model: `../V2/artifacts/run_01/PotatoIoT_V2_int8.tflite`.
Model and training files were left unchanged.

## Verified model contract

Model size: **33,272 bytes (32.49 KiB)**. The header is 214,164 bytes of textual
C/C++ source; its embedded model array remains 33,272 bytes.

| Tensor | Shape | Type | Scale | Zero point |
|---|---|---|---|---|
| Input | `[1, 64, 64, 3]` | INT8 | `0.0038638983387500048` | `-128` |
| Output | `[1, 3]` | INT8 | `0.00390625` | `-128` |

Input layout: NHWC, RGB. Match training preprocessing: bilinear resize to 64×64,
then normalize channel values by 255. Quantize normalized values as
`q = clamp(round(x / scale) + zero_point, -128, 127)`.
The measured input scale must be used; subtracting 128 from raw RGB bytes is
not the same preprocessing for this model.

Dequantize output as `p = (q - zero_point) * scale`.
Class order: **Healthy, Early Blight, Late Blight**.

| Operator | TFLite version | Count |
|---|---:|---:|
| CONV_2D | 3 | 6 |
| DEPTHWISE_CONV_2D | 3 | 5 |
| FULLY_CONNECTED | 4 | 1 |
| MEAN | 2 | 1 |
| SOFTMAX | 2 | 1 |

All 43 tensors are integer: 27 INT8 and 16 INT32. No custom operators were found.
The desktop reference interpreter allocated the model successfully. Firmware
operator execution, actual tensor arena usage and timing require running the sketch
on the device.

Array symbol: `PotatoIoT_model`. Length symbol: `PotatoIoT_model_len`.
The header supports C++11 or C11 and uses no Arduino-specific dependencies.
Include it in one translation unit to avoid duplicate static model arrays.

## Regenerate

From the parent `TinyML` directory:

```powershell
.\.venv\Scripts\python.exe ESP32_Deployment/generate_potatoiot_header.py
```

The generator checks the source against the evaluated model checksum, inspects
the actual FlatBuffer, then reconstructs the header bytes and compares them with
the original. It does not retrain, requantize or modify the source model.
