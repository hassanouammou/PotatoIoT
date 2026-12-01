# PotatoIoT TinyML V2

CPU training for ESP32-S3-N16R8, using Python 3.11.9 and TensorFlow 2.16.2.
The task is Healthy / Early_Blight / Late_Blight classification in that order.

Completed V2 result: **96.28% float and INT8 test accuracy** (311/323), **33,272
bytes** (32.49 KiB), **13,867 parameters**. The preserved V1 scores 88.54% on
its original test split, with 11,176 bytes and 2,107 parameters. Splits differ;
this is not a controlled estimate of improvement. See the [evaluation report](artifacts/run_01/REPORT.md),
[INT8 model](artifacts/run_01/PotatoIoT_V2_int8.tflite) and
[selected Keras checkpoint](artifacts/run_01/best.keras).

## Files and outputs

- `../V1/backup/`: byte-identical V1 model backups and archived scripts with naming updated to PotatoIoT.
- `../V1/potatoiot_v1.keras`, `../V1/potatoiot_v1_int8.tflite`, `../V1/potatoiot_v1_savedmodel/`: preserved V1 baseline artifacts.
- `audit_potatoiot.py`: decoded-pixel SHA256 and conservative pHash/dHash duplicate audit, then seeded stratified 70/15/15 splitting.
- `train_potatoiot.py`: separable CNN, training-only augmentation, inverse-frequency class weights, validation-loss checkpoint, early stopping and learning-rate reduction.
- `convert_potatoiot.py`: SavedModel export and full integer conversion with training-only calibration; strict size limit of 50,000 bytes.
- `evaluate_potatoiot.py`: lock final selection before test access, then produce float/INT8 metrics, comparison, predictions and plots.
- `potatoiot_common.py`: identical preprocessing and split integrity checks for all stages.
- `artifacts/`: frozen manifest, audit, logs and separate experiment folders.
- `../requirements-lock.txt`: installed environment snapshot; no dependency downloads were required for V2.

## Reproduce on Windows

Run these commands from the parent `TinyML` directory using the shared environment. The dataset is already available; downloading it again is unnecessary.

```powershell
.\.venv\Scripts\python.exe V2/audit_potatoiot.py
.\.venv\Scripts\python.exe -u V2/train_potatoiot.py --epochs 100 --run run_01
.\.venv\Scripts\python.exe V2/train_potatoiot.py --run run_01 --recalibrate
.\.venv\Scripts\python.exe V2/convert_potatoiot.py --run run_01
.\.venv\Scripts\python.exe V2/evaluate_potatoiot.py --run run_01
```

The audit refuses to overwrite an existing split or replace a split used by experiments.
For additional validation-only experiments, choose a fresh `--run` name. Final evaluation
refuses a second test unlock. Do not tune later experiments on the final test report.
Reproduction in a clean copy requires the same images and pinned dependencies; exact
floating-point results across different CPU/software platforms are not guaranteed.

The optional `--recalibrate` step recomputes batch-normalization moving statistics
from unaugmented training images, without changing learned weights through gradients.
It selects the original or recalibrated checkpoint using validation loss and preserves
the original as `best_before_bn_recalibration.keras`. This addresses noisy statistics
from the one-image final training batch. Its validation results are recorded separately.

## Data and inference contract

The audit found one near-duplicate pair (visually confirmed), excludes one image from
experiments and preserves every dataset file. Training: 1,505 images; validation: 323;
test: 323. Each evaluation partition has 23 Healthy and 150 images per disease class.
Detected duplicate groups cannot cross partitions. Hashing cannot detect all related
photographs or prove that images depict distinct physical leaves.

Input preprocessing: JPEG decode to RGB, TensorFlow bilinear resize to 64x64, float32
division by 255. No EXIF correction is applied at inference, matching the V1 pipeline.
Training augmentation includes flips, rotation up to 43.2 degrees, modest zoom/translation,
contrast and brightness variation. Validation, test and calibration are unaugmented.

The inference graph contains convolution, depthwise convolution, mean pooling, dense and
softmax operations. Training-only augmentation and dropout are excluded; normalization
is folded into convolution weights. All input/output activations and weights use INT8;
integer bias/shape tensors may use INT32/INT64. `conversion.json` records input/output
scales and zero points. Quantize normalized input using `round(x/scale + zero_point)`
and clamp to [-128,127]. Decode output using `(q-zero_point)*scale`.

Desktop integer inference and an operator allowlist are checked. The firmware's TFLM
operator versions, tensor arena size and ESP32-S3 latency still require on-device checks.
Model file size is not runtime RAM usage. No ESP32 deployment is included.

V1 and V2 have different test partitions after deduplication. V1 may have trained on
V2 test images and its original converter sampled calibration images from the whole
dataset. Its original-test and shared-test scores are labeled separately in the report.
PlantVillage test performance does not establish field-camera accuracy.

The conversion approach follows TensorFlow's [integer quantization guidance](https://github.com/tensorflow/tensorflow/blob/master/tensorflow/lite/g3doc/performance/post_training_quantization.md).
On-device integration follows the [microcontroller workflow](https://developers.google.com/edge/litert/microcontrollers/get_started).
