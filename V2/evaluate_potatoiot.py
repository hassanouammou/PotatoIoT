"""Finalize a validation-selected PotatoIoT model and evaluate the held-out test.

Do not use this report to choose subsequent candidates on the same test set.
V1's reconstructed old split is reported separately from V2's audited split.
"""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
from sklearn.metrics import accuracy_score, classification_report, confusion_matrix
from sklearn.model_selection import train_test_split
from potatoiot_common import (ARTIFACTS, CLASSES, ROOT, SEED, configure, dataset,
                             load_image, load_split, read_manifest, sha256, tf, write_json)
from convert_potatoiot import inspect_tflite


def metrics(y, probabilities):
    predicted = np.argmax(probabilities, axis=1)
    n = len(y)
    accuracy = float(accuracy_score(y, predicted))
    # Wilson 95% confidence interval; describes sampling uncertainty only.
    z = 1.95996398454
    center = (accuracy + z*z/(2*n))/(1+z*z/n)
    half = z*np.sqrt(accuracy*(1-accuracy)/n+z*z/(4*n*n))/(1+z*z/n)
    return {"accuracy": accuracy, "correct": int(np.sum(y == predicted)), "samples": n,
            "wilson_95_percent_interval": [float(center-half), float(center+half)],
            "classification_report": classification_report(y, predicted, labels=range(3), target_names=CLASSES, output_dict=True, zero_division=0),
            "confusion_matrix_rows_true_columns_predicted": confusion_matrix(y, predicted, labels=range(3)).tolist()}


def tflite_predict(path, x):
    interpreter = tf.lite.Interpreter(model_path=str(path), num_threads=4)
    interpreter.allocate_tensors()
    inp, out = interpreter.get_input_details()[0], interpreter.get_output_details()[0]
    scale, zero = inp["quantization"]
    out_scale, out_zero = out["quantization"]
    predictions = []
    for image in x:
        quantized = np.clip(np.rint(image/scale+zero), -128, 127).astype(np.int8)
        interpreter.set_tensor(inp["index"], quantized[None])
        interpreter.invoke()
        predictions.append((interpreter.get_tensor(out["index"])[0].astype(np.float32)-out_zero)*out_scale)
    return np.asarray(predictions)


def original_v1_partitions(manifest):
    # V1 used sorted files within this exact class order, before deduplication.
    indices = np.arange(len(manifest["images"]))
    labels = np.array([row["label"] for row in manifest["images"]])
    train, holdout = train_test_split(indices, test_size=0.3, stratify=labels, random_state=SEED)
    val, test = train_test_split(holdout, test_size=0.5, stratify=labels[holdout], random_state=SEED)
    return train, val, test


def plot_results(run, results):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    matrix = np.array(results["v2_int8"]["confusion_matrix_rows_true_columns_predicted"])
    fig, ax = plt.subplots(figsize=(6.8, 5.2))
    ax.imshow(matrix, cmap="Blues")
    ax.set(xticks=range(3), yticks=range(3), xticklabels=CLASSES, yticklabels=CLASSES,
           xlabel="Predicted class", ylabel="True class", title="PotatoIoT V2 INT8 - held-out test")
    for i in range(3):
        for j in range(3):
            ax.text(j, i, str(matrix[i, j]), ha="center", va="center", color="white" if matrix[i, j] > matrix.max()/2 else "black")
    fig.tight_layout()
    fig.savefig(run / "confusion_matrix.png", dpi=160)
    plt.close(fig)
    with (run / "history.csv").open() as stream:
        history = list(csv.DictReader(stream))
    epochs = [int(row["epoch"])+1 for row in history]
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.6))
    for ax, metric in zip(axes, ["loss", "accuracy"]):
        for key, label in [(metric, "Training (augmented, weighted loss)"), ("val_"+metric, "Validation")]:
            ax.plot(epochs, [float(row[key]) for row in history], label=label)
        ax.set(xlabel="Epoch", ylabel=metric.title())
        ax.legend(fontsize=7)
    fig.suptitle("PotatoIoT V2 training")
    fig.tight_layout()
    fig.savefig(run / "training_curves.png", dpi=160)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", default="run_01")
    args = parser.parse_args()
    configure()
    manifest = read_manifest()
    run = ARTIFACTS / args.run
    if (ARTIFACTS / "final_selection.json").exists():
        raise SystemExit("Final test was already unlocked. Preserve its result; do not tune on this test.")
    summary = json.loads((run / "training_summary.json").read_text())
    conversion = json.loads((run / "conversion.json").read_text())
    model_path = run / "best.keras"
    int8_path = run / "PotatoIoT_V2_int8.tflite"
    if conversion["keras_sha256"] != sha256(model_path) or conversion["sha256"] != sha256(int8_path):
        raise ValueError("Model changed after conversion")
    if conversion["split_sha256"] != sha256(ARTIFACTS / "split_manifest.json"):
        raise ValueError("Split changed after conversion")
    inspect_tflite(int8_path)
    write_json(ARTIFACTS / "final_selection.json", {"run": args.run, "selection_basis": "validation loss only; candidate fixed before test access",
               "validation": summary["validation"], "keras_sha256": sha256(model_path), "int8_sha256": sha256(int8_path),
               "split_sha256": sha256(ARTIFACTS / "split_manifest.json")})
    x, y, rows = load_split(manifest, "test")
    model = tf.keras.models.load_model(model_path)
    float_prob = model.predict(dataset(x, y), verbose=0)
    int8_prob = tflite_predict(int8_path, x)
    v1_model = tf.keras.models.load_model(ROOT / "V1" / "potatoiot_v1.keras")
    old_train, old_val, old_test = original_v1_partitions(manifest)
    old_test_rows = [manifest["images"][i] for i in old_test]
    old_x = np.stack([load_image(ROOT / row["path"]).numpy() for row in old_test_rows])
    old_y = np.array([row["label"] for row in old_test_rows])
    old_float = v1_model.predict(dataset(old_x, old_y), verbose=0)
    old_quant = tflite_predict(ROOT / "V1" / "potatoiot_v1_int8.tflite", old_x)
    overlap = len({manifest["images"][i]["path"] for i in old_train} & {r["path"] for r in rows})
    v1_shared = tflite_predict(ROOT / "V1" / "potatoiot_v1_int8.tflite", x)
    old_partition = {manifest["images"][i]["path"]: split for split, indices in [("train", old_train), ("validation", old_val), ("test", old_test)] for i in indices}
    crossing = [m for m in json.loads((ARTIFACTS / "duplicate_audit.json").read_text())["matches"] if old_partition[m["a"]] != old_partition[m["b"]]]
    results = {"project": "PotatoIoT", "classes": CLASSES,
               "v2_float": metrics(y, float_prob), "v2_int8": metrics(y, int8_prob),
               "quantization_prediction_disagreements": int(np.sum(float_prob.argmax(1) != int8_prob.argmax(1))),
               "v2_parameters": model.count_params(), "v2_int8_bytes": int8_path.stat().st_size,
               "v1_parameters": v1_model.count_params(), "v1_int8_bytes": (ROOT / "V1" / "potatoiot_v1_int8.tflite").stat().st_size,
               "v1_original_test_float": metrics(old_y, old_float), "v1_original_test_int8": metrics(old_y, old_quant),
               "v1_int8_on_v2_test_descriptive_only": metrics(y, v1_shared),
               "comparison_limitations": {"v2_test_images_in_v1_training": overlap,
                   "v1_detected_duplicate_pairs_crossing_original_partitions": crossing,
                   "v1_calibration": "Existing V1 converter sampled the whole dataset; test calibration leakage possible.",
                   "interpretation": "V1 original test and V2 test are different. Shared-test V1 score may contain training overlap and is descriptive only. No controlled improvement estimate.",
                   "external_validity": "PlantVillage held-out accuracy does not establish field/camera accuracy; physical-leaf IDs unavailable."},
               "conversion": conversion}
    write_json(run / "evaluation.json", results)
    with (run / "test_predictions.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(["path", "true_class", "float_prediction", "int8_prediction", *[f"int8_probability_{name}" for name in CLASSES]])
        for row, truth, fp, qp in zip(rows, y, float_prob, int8_prob):
            writer.writerow([row["path"], CLASSES[truth], CLASSES[fp.argmax()], CLASSES[qp.argmax()], *qp.tolist()])
    plot_results(run, results)
    report = results["v2_int8"]["classification_report"]
    lines = ["# PotatoIoT V2 evaluation", "", "Candidate selected using validation loss before test access.", "",
             "| Model | Float test accuracy | INT8 test accuracy | INT8 size | Parameters |",
             "|---|---:|---:|---:|---:|",
             f"| V1 (original test) | {results['v1_original_test_float']['accuracy']:.2%} | {results['v1_original_test_int8']['accuracy']:.2%} | {results['v1_int8_bytes']/1024:.2f} KiB | {results['v1_parameters']:,} |",
             f"| V2 (audited test) | {results['v2_float']['accuracy']:.2%} | {results['v2_int8']['accuracy']:.2%} | {results['v2_int8_bytes']/1024:.2f} KiB | {results['v2_parameters']:,} |", "",
             "These use different test partitions; the difference is not a controlled accuracy gain.",
             f"V1 trained on {overlap} of V2's test images. Its shared-test INT8 score ({results['v1_int8_on_v2_test_descriptive_only']['accuracy']:.2%}) is descriptive only.",
             "V1 calibration may also have used test images. V2 calibration uses only training images.", "",
             f"V2: {results['v2_int8']['correct']}/{len(y)} correct. Wilson 95% interval: {results['v2_int8']['wilson_95_percent_interval'][0]:.2%} to {results['v2_int8']['wilson_95_percent_interval'][1]:.2%}.",
             f"Float/INT8 prediction disagreements: {results['quantization_prediction_disagreements']}.", "",
             "| Class | Precision | Recall | F1 | Support |", "|---|---:|---:|---:|---:|"]
    for name in CLASSES:
        item = report[name]
        lines.append(f"| {name} | {item['precision']:.2%} | {item['recall']:.2%} | {item['f1-score']:.2%} | {int(item['support'])} |")
    lines += ["", "Confusion matrix: rows = true, columns = predicted; class order Healthy, Early_Blight, Late_Blight.", "", "```text",
              *[str(row) for row in results["v2_int8"]["confusion_matrix_rows_true_columns_predicted"]], "```", "",
              "![INT8 confusion matrix](confusion_matrix.png)", "", "![Training curves](training_curves.png)", "",
              "## Scope and hardware", "", "Duplicate audit retains one representative per detected duplicate group, without deleting dataset images. Perceptual checks cannot establish unique physical leaves.",
              "PlantVillage images do not validate real camera/field performance, and Healthy has only 23 test examples.",
              "All TFLite tensors are integer. Batch normalization is folded; augmentation and dropout are absent at inference.",
              "Operators: " + ", ".join(conversion["operators"]) + ".",
              "Microcontroller-compatible operator set checked on desktop. ESP32-S3 execution, operator versions, tensor arena and latency remain unmeasured. No deployment was started.", "",
              "Input: RGB, bilinear resize to 64x64, normalize by 255. Quantize with round(real / scale + zero_point), clamp to [-128,127]. See conversion.json for scales, class order and calibration paths.",
              "", "Training details and exact predictions are in training_summary.json, config.json, history.csv, evaluation.json and test_predictions.csv."]
    if (run / "batchnorm_recalibration.json").exists():
        bn = json.loads((run / "batchnorm_recalibration.json").read_text())
        lines += ["", f"Training-only batch-normalization recalibration selected: {bn['selected_recalibrated']}. Validation before: {bn['original_validation']}; after: {bn['recalibrated_validation']}. No gradient updates or test images were used. Training curves show epoch metrics before this optional step."]
    (run / "REPORT.md").write_text("\n".join(lines)+"\n", encoding="utf-8")
    print("PotatoIoT V2 float test:", results["v2_float"]["accuracy"], flush=True)
    print("PotatoIoT V2 INT8 test:", results["v2_int8"]["accuracy"], flush=True)
    print("PotatoIoT report:", run / "REPORT.md", flush=True)


if __name__ == "__main__":
    main()
