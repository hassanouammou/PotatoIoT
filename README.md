# PotatoIoT TinyML

Current deployment: [CAM → S3 photo transfer over Wi-Fi](ESP32_Deployment/WIFI_CAMERA.md).
Dashboard: [live soil moisture, calibration, camera images and statistics](ESP32_Deployment/SOIL_DASHBOARD.md).
Public AWS dashboard: https://potatoiot.hassanouammou.com/.
See [AWS deployment and custom domain](AWS_Deployment/PUBLIC_DASHBOARD.md) for photo storage, history, API and update commands.
The CAM captures with Wi-Fi off, stops its sensor, then reconnects to send the JPEG.
The S3 runs the existing INT8 model and serves the dashboard. UART transfer is disabled in the current sketches.

```text
TinyML/
├── V1/                   Original model and backup
├── V2/                   Current training pipeline and evaluated model
│   ├── audit_potatoiot.py     Check duplicates and freeze dataset splits
│   ├── train_potatoiot.py     Train the CNN
│   ├── convert_potatoiot.py   Export SavedModel and INT8 TFLite
│   ├── evaluate_potatoiot.py  Evaluate and generate reports
│   ├── potatoiot_common.py   Shared paths and preprocessing
│   └── artifacts/
│       ├── split_manifest.json   Frozen image partitions
│       ├── duplicate_audit.json  Duplicate findings
│       ├── final_selection.json  Selected model checksums
│       ├── *.log                Execution logs
│       └── run_01/              Models, metrics, plots and report
├── dataset/              Shared potato leaf images
├── dataset_tools/        Download and dataset preparation utilities
├── .venv/                Shared Python environment
└── requirements-lock.txt Installed dependency versions
```

Start with **[V2's evaluation report](V2/artifacts/run_01/REPORT.md)**.
The current **[INT8 model](V2/artifacts/run_01/PotatoIoT_V2_int8.tflite)** achieves
96.28% test accuracy and is 32.49 KiB. Its Keras checkpoint is
[best.keras](V2/artifacts/run_01/best.keras).

See [V2 instructions](V2/README.md) for commands and methodology, or
[V1 contents](V1/README.md) for the original baseline. Run commands from this
`TinyML` directory using `.\.venv\Scripts\python.exe V2/<script>.py`.
The dataset is already prepared; download utilities are optional.
