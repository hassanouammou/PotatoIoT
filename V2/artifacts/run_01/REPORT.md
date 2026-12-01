# PotatoIoT V2 evaluation

Candidate selected using validation loss before test access.

| Model | Float test accuracy | INT8 test accuracy | INT8 size | Parameters |
|---|---:|---:|---:|---:|
| V1 (original test) | 88.54% | 88.54% | 10.91 KiB | 2,107 |
| V2 (audited test) | 96.28% | 96.28% | 32.49 KiB | 13,867 |

These use different test partitions; the difference is not a controlled accuracy gain.
V1 trained on 34 of V2's test images. Its shared-test INT8 score (89.16%) is descriptive only.
V1 calibration may also have used test images. V2 calibration uses only training images.

V2: 311/323 correct. Wilson 95% interval: 93.62% to 97.86%.
Float/INT8 prediction disagreements: 2.

| Class | Precision | Recall | F1 | Support |
|---|---:|---:|---:|---:|
| Healthy | 88.46% | 100.00% | 93.88% | 23 |
| Early_Blight | 99.30% | 94.67% | 96.93% | 150 |
| Late_Blight | 94.81% | 97.33% | 96.05% | 150 |

Confusion matrix: rows = true, columns = predicted; class order Healthy, Early_Blight, Late_Blight.

```text
[23, 0, 0]
[0, 142, 8]
[3, 1, 146]
```

![INT8 confusion matrix](confusion_matrix.png)

![Training curves](training_curves.png)

## Scope and hardware

Duplicate audit retains one representative per detected duplicate group, without deleting dataset images. Perceptual checks cannot establish unique physical leaves.
PlantVillage images do not validate real camera/field performance, and Healthy has only 23 test examples.
All TFLite tensors are integer. Batch normalization is folded; augmentation and dropout are absent at inference.
Operators: CONV_2D, DEPTHWISE_CONV_2D, FULLY_CONNECTED, MEAN, SOFTMAX.
Microcontroller-compatible operator set checked on desktop. ESP32-S3 execution, operator versions, tensor arena and latency remain unmeasured. No deployment was started.

Input: RGB, bilinear resize to 64x64, normalize by 255. Quantize with round(real / scale + zero_point), clamp to [-128,127]. See conversion.json for scales, class order and calibration paths.

Training details and exact predictions are in training_summary.json, config.json, history.csv, evaluation.json and test_predictions.csv.

Training-only batch-normalization recalibration selected: True. Validation before: {'accuracy': 0.9504643678665161, 'loss': 0.13010576367378235}; after: {'accuracy': 0.9845201373100281, 'loss': 0.04412849619984627}. No gradient updates or test images were used. Training curves show epoch metrics before this optional step.
