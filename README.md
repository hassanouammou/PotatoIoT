# PotatoIoT

### Potato leaf classification and soil monitoring, from the microcontroller to the cloud.

PotatoIoT combines an **ESP32-CAM**, an **ESP32-S3** and a **soil moisture sensor** to observe potato plants. A compact neural network classifies leaf images directly on the S3. A public dashboard brings together camera photos, prediction scores, soil readings and device statistics—and keeps archived observations available when the circuit is switched off.

**[Open the public dashboard](https://potatoiot.hassanouammou.com)** · [Model evaluation](V2/artifacts/run_01/REPORT.md) · [Cloud deployment](AWS_Deployment/PUBLIC_DASHBOARD.md)

| INT8 test accuracy | Model size | CNN parameters | Model input |
| --- | --- | --- | --- |
| **96.28%** · 311/323 images | **32.49 KiB** · 33,272 bytes | **13,867** | **64 × 64 RGB** |

These accuracy results belong to the deployed **INT8 `.tflite` model**, evaluated on the held-out PlantVillage test set. They are not a field-camera accuracy measurement.

![PotatoIoT public dashboard overview, showing archived observations while the S3 is offline](Screenshots/App/vue-d'ensemble.png)

## What the application does

- **Automatic observation:** the CAM captures a JPEG approximately every 60 seconds and sends it to the S3 over the local Wi-Fi network.
- **On-device classification:** the S3 predicts **Healthy**, **Early Blight** or **Late Blight**, then publishes the photo with its matching scores and inference time.
- **Soil monitoring:** the HW-080 provides analog readings and a digital threshold signal. Dry/wet calibration enables a relative moisture percentage.
- **Remote interaction:** **Capturer maintenant** requests a new camera photo; **Importer une image** sends an image to the S3 for analysis through AWS.
- **Persistent observations:** photos and measurement history remain accessible through the public URL when the hardware is offline.

| Circuit state | What visitors see | Capture and import |
| --- | --- | --- |
| Online | Live soil readings, new photos and classification results | Available when the S3 is ready; capture also requires the CAM |
| Offline | Stored photos and measurements, clearly marked as old or archived | Disabled until the circuit reconnects |

The public page refreshes every five seconds. Its soil chart displays up to **120 telemetry snapshots**, normally about ten minutes. Photo statistics describe the **20 latest archived photos**, not lifetime totals. Cloud retention is approximately **30 days**; expiration cleanup is asynchronous.

## Inside the dashboard

### Soil moisture

Raw ADC history, sample statistics, the hardware threshold state and calibration status make the sensor readings visible. Until calibration is complete, the application displays ADC values rather than inventing a moisture percentage.

![Soil readings, historical chart and calibration status](Screenshots/App/humidit%C3%A9-de-sol.png)

### Leaf analysis

Each displayed photo is paired with its own prediction, three class scores and measured inference time. A newer telemetry message does not silently replace the classification associated with an older photo.

![Archived camera photo with its class scores and inference time](Screenshots/App/analyse-des-feuilles.png)

### Device and prediction statistics

The dashboard also shows prediction distribution, Wi-Fi signal strength, uptime, available memory and rejected-photo counts. These describe system operation and model outputs, not diagnostic accuracy.

![Prediction distribution and device statistics preserved in offline mode](Screenshots/App/%C3%A9tat-du-sys.png)

The screenshots above show **archived mode**: the circuit was offline, so the last observations remained visible and hardware actions were disabled. The sensor had not yet been calibrated, which is why the moisture percentage is blank.

## How it works

```mermaid
flowchart LR
    CAM["ESP32-CAM<br/>320 × 240 JPEG"] -->|"Wi-Fi · HTTP + CRC32"| S3["ESP32-S3<br/>INT8 inference"]
    SOIL["HW-080<br/>Soil moisture"] -->|"AO: GPIO4 · DO: GPIO5"| S3
    S3 --> LOCAL["Local dashboard<br/>Calibration and controls"]

    subgraph AWS["AWS · us-east-1"]
        IOT["IoT Core<br/>MQTT over mutual TLS"]
        RULES["IoT rules and Lambda"]
        DB["DynamoDB<br/>Readings and photo metadata"]
        PHOTOS["Private S3 bucket<br/>JPEG photos"]
        API["API Gateway + Lambda<br/>Data and remote actions"]
        WEB["Amplify Hosting<br/>Public dashboard"]
        IOT --> RULES
        RULES --> DB
        RULES --> PHOTOS
        DB --> API
        PHOTOS -->|"Signed photo URLs"| API
        API --> WEB
        WEB -->|"Capture / import"| API
        API -->|"Commands"| IOT
    end

    S3 -->|"Telemetry and photos"| IOT
    IOT -->|"Remote commands"| S3
    S3 -. "Capture request via CAM polling" .-> CAM
```

**The S3 runs the neural network.** AWS transports commands, stores observations and serves the public application; it does not replace the device with cloud inference.

The CAM switches Wi-Fi off during capture, copies the JPEG to PSRAM, stops the camera sensor, then reconnects to upload. Both boards join the same existing Wi-Fi network. The current firmware uses **Wi-Fi rather than UART** for communication between boards and does not create a separate PotatoIoT hotspot.

## The TinyML model

### Small by design

The CNN uses **depthwise separable convolutions**: depthwise spatial filters followed by 1 × 1 convolutions. A 64 × 64 input and global average pooling keep computation and parameter count low. Full INT8 quantization reduces the deployed representation while retaining the measured test accuracy.

Training uses augmentation, class weights, early stopping and learning-rate reduction. Model selection uses validation loss; representative samples for quantization come from the training partition.

The C/C++ model header packages the TFLite bytes into the firmware's flash image. **The C array itself does not make the model smaller or more accurate.**

| Property | Value |
| --- | --- |
| Evaluated deployment artifact | [`PotatoIoT_V2_int8.tflite`](V2/artifacts/run_01/PotatoIoT_V2_int8.tflite) |
| Keras checkpoint | [`best.keras`](V2/artifacts/run_01/best.keras) |
| Input | `[1, 64, 64, 3]` · RGB · INT8 |
| Output | `[1, 3]` · INT8 |
| Class indices | `0: Healthy`, `1: Early_Blight`, `2: Late_Blight` |
| Required operators | `CONV_2D`, `DEPTHWISE_CONV_2D`, `FULLY_CONNECTED`, `MEAN`, `SOFTMAX` |
| Export route | Keras → SavedModel → fully integer TFLite → C/C++ header |
| Runtime | TensorFlow Lite Micro on ESP32-S3 |

### Evaluation

The source dataset contains **2,152 PlantVillage potato images**: 152 Healthy, 1,000 Early Blight and 1,000 Late Blight. The duplicate audit excludes one image from experiments without deleting it. The frozen, seeded and stratified partitions contain **1,505 training**, **323 validation** and **323 test** images.

| Class | INT8 precision | INT8 recall | Test images |
| --- | ---: | ---: | ---: |
| Healthy | 88.46% | 100.00% | 23 |
| Early Blight | 99.30% | 94.67% | 150 |
| Late Blight | 94.81% | 97.33% | 150 |

**Overall INT8 test accuracy: 96.28% (311/323).** See the [evaluation report](V2/artifacts/run_01/REPORT.md) for the confusion matrix, uncertainty interval, training curves and methodology.

<details>
<summary>View the INT8 confusion matrix and model presentation</summary>

![INT8 confusion matrix on the held-out test partition](V2/artifacts/run_01/confusion_matrix.png)

![PotatoIoT V2 model presentation](Screenshots/PotatoIoT_V2_presentation.png)

The presentation's V1 and V2 scores use different test partitions. Their difference is not a controlled estimate of accuracy improvement. V1 is a historical baseline; its files are no longer part of this workspace.

</details>

### Verified on hardware

- The fixed held-out test image produced **exactly the same INT8 output bytes** on the ESP32-S3 and the desktop reference interpreter.
- That fixed-image test measured **165.242 ms** for inference and **47,028 bytes** of used tensor arena. These are observations from that run, not universal timing or RAM guarantees.
- Real CAM photos completed the camera → S3 → AWS path; downloaded cloud JPEGs matched the local copies byte for byte.
- Remote capture and image import were exercised through the public API. A genuine held-out Healthy image was classified Healthy by the S3 and archived with its matching result.

PlantVillage test accuracy does not establish performance under field lighting, camera blur or different backgrounds. The classifier always chooses among its three trained classes; it does not independently verify that an image contains a potato leaf. Soil percentages are relative to calibration references, not laboratory measurements of volumetric water content.

## Hardware and software

| Component | Role |
| --- | --- |
| ESP32-S3-N16R8 | Inference, soil sampling, local dashboard and AWS connection; 16 MB flash, 8 MB OPI PSRAM |
| AI-Thinker ESP32-CAM | JPEG capture and Wi-Fi transfer to the S3 |
| HW-080 soil moisture module | Analog measurement and adjustable digital threshold |
| Existing Wi-Fi network | Local communication between boards and access to AWS |

### Soil sensor wiring

| HW-080 | ESP32-S3 | Function |
| --- | --- | --- |
| VCC | 3V3 | Power |
| GND | GND | Common ground |
| AO | GPIO4 | Analog measurement |
| DO | GPIO5 | Hardware threshold state |

Calibrate using dry and well-moistened samples of the same soil in the **local S3 dashboard**. Calibration references persist in NVS. See the [soil dashboard guide](ESP32_Deployment/SOIL_DASHBOARD.md).

The verified environment uses **Arduino IDE 2.x / Arduino CLI**, **Arduino ESP32 core 4.0.0**, and **Chirale_TensorFLowLite 2.0.0**. Desktop model work uses **Python 3.11.9** and **TensorFlow 2.16.2**. No PlatformIO project is required.

## Explore or run the project

### View the application

Open **https://potatoiot.hassanouammou.com**. No local installation is needed for the public dashboard. The [Amplify address](https://production.d2udp4vn8f9zx8.amplifyapp.com) is also available.

When the circuit is powered and connected, visitors can request a capture or import an image. Imports are prepared as 320 × 240 JPEGs of at most 60 KiB before forwarding to the S3. Shared remote requests have a ten-second minimum interval and a 60-second delivery deadline.

### Work with the boards

1. Configure each sketch's ignored `PotatoIoT_wifi_config.h` using the [Wi-Fi configuration example](ESP32_Deployment/PotatoIoT_wifi_config.example.txt).
2. For the cloud-enabled S3 firmware, provision your own AWS device certificate and generate the ignored credential header as described in the [AWS setup](AWS_Deployment/README.md). Private credentials are not included in this repository.
3. Open [`PotatoIoT_ESP32.ino`](ESP32_Deployment/PotatoIoT_ESP32/PotatoIoT_ESP32.ino) for the S3, or [`PotatoIoT_CAM.ino`](ESP32_Deployment/PotatoIoT_CAM/PotatoIoT_CAM.ino) for the CAM, in Arduino IDE.
4. Use 16 MB flash and OPI PSRAM for the S3, or the AI-Thinker ESP32-CAM board profile for the CAM. Open Serial Monitor at **115200 baud**.
5. Read the S3's router-assigned URL from Serial Monitor to access its local dashboard. Both boards must be reachable on the same network; do not rely on a previously assigned IP address.

The [current Wi-Fi camera guide](ESP32_Deployment/WIFI_CAMERA.md) describes the active inter-board protocol. Older deployment notes also contain historical UART experiments; they do not describe the current transfer method.

### Recheck the model results

From this `TinyML` directory, with the existing Python environment and dataset:

```powershell
.\.venv\Scripts\python.exe Screenshots/show_potatoiot_results.py
```

This re-evaluates the frozen INT8 model and prints its metrics for a terminal screenshot. It does not retrain or overwrite the selected model. See [the V2 training guide](V2/README.md) for pipeline details; use a fresh experiment name for new training runs.

### Run cloud and dashboard checks

```powershell
python -m unittest discover -s AWS_Deployment/tests -p test_cloud.py
node AWS_Deployment/tests/test_web.js
```

These use mocked cloud clients and frontend state checks. They do not trigger a camera capture or publish test images. Real hardware verification commands and cloud update instructions are in the [public dashboard guide](AWS_Deployment/PUBLIC_DASHBOARD.md).

## Repository map

```text
TinyML/
├── V2/                         Training, conversion and evaluation pipeline
│   └── artifacts/run_01/      Evaluated model, checkpoint, metrics and plots
├── ESP32_Deployment/
│   ├── PotatoIoT_ESP32/       S3 Arduino sketch and supporting headers
│   ├── PotatoIoT_CAM/         CAM Arduino sketch
│   ├── web/                   Local dashboard HTML, CSS and JavaScript
│   └── tests/                 Firmware and local dashboard checks
├── AWS_Deployment/
│   ├── web/                   Public dashboard HTML and JavaScript
│   ├── tests/                 Cloud and public dashboard checks
│   ├── cloud_handler.py       Lambda photo ingestion and dashboard/actions API
│   └── *.py / *.json          Infrastructure, packaging and verification tools
├── Screenshots/               Model presentation and terminal results utility
│   └── App/                   Dashboard captures used in this README
├── dataset_tools/             Dataset preparation utilities
├── dataset/                   Local dataset · excluded from Git
├── .venv/                     Local Python environment · excluded from Git
└── requirements-lock.txt      Desktop Python dependency snapshot
```

`V2/` creates and evaluates the model. `ESP32_Deployment/` runs it on the hardware. `AWS_Deployment/` connects that hardware to the public application. Model size, runtime RAM usage and total firmware size are separate measurements.

Device keys, Wi-Fi credentials, local captures, build outputs and generated deployment packages are excluded from Git. The cloud resources and domain configuration in this project refer to the existing deployment; a separate deployment requires your own AWS account, certificates and DNS configuration.
