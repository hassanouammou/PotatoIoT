"""Run real C++ protocol tests and compare its resize/quantization with TensorFlow."""
import os
os.environ.setdefault("TF_CPP_MIN_LOG_LEVEL", "2")
os.environ.setdefault("TF_ENABLE_ONEDNN_OPTS", "0")
from pathlib import Path
import json
import shutil
import subprocess
import tempfile
import numpy as np
import tensorflow as tf

DEPLOYMENT = Path(__file__).resolve().parents[1]
ROOT = DEPLOYMENT.parent


def main():
    compiler = shutil.which("g++")
    if not compiler:
        raise SystemExit("A host g++ compiler is needed to run the shared C++ tests")
    manifest = json.loads((ROOT / "V2/artifacts/split_manifest.json").read_text())
    reference = json.loads((DEPLOYMENT / "PotatoIoT_test_reference.json").read_text())
    cases = []
    for label in range(3):
        row = next(r for r in manifest["images"] if r["split"] == "test" and r["label"] == label)
        image = tf.io.decode_jpeg(tf.io.read_file(str(ROOT / row["path"])), channels=3).numpy()
        cases.append((f"class_{label}_original", image))
        cases.append((f"class_{label}_odd_crop", image[3:218, 4:235]))
        cases.append((f"class_{label}_QVGA", tf.cast(tf.clip_by_value(tf.image.resize(image, (240, 320)), 0, 255), tf.uint8).numpy()))
    # Small geometries exercise upsampling/clamping; these are not classification tests.
    cases.append(("single_pixel", cases[0][1][:1, :1]))
    cases.append(("small_crop", cases[0][1][:7, :9]))
    results = []
    with tempfile.TemporaryDirectory(prefix="PotatoIoT_host_tests_") as temp:
        work = Path(temp)
        executable = work / "PotatoIoT_camera_tests.exe"
        subprocess.run([compiler, "-std=c++17", "-O2", "-ffp-contract=off", str(DEPLOYMENT / "tests/PotatoIoT_camera_tests.cpp"), "-o", str(executable)], check=True)
        subprocess.run([str(executable)], check=True)
        for name, rgb in cases:
            input_file, output_file = work / "input.rgb", work / "output.int8"
            input_file.write_bytes(rgb.tobytes())
            height, width, _ = rgb.shape
            subprocess.run([str(executable), "--rgb", str(input_file), str(width), str(height), str(reference["input_scale"]), str(reference["input_zero_point"]), str(output_file)], check=True)
            actual = np.frombuffer(output_file.read_bytes(), dtype=np.int8).reshape(64, 64, 3)
            resized = tf.image.resize(tf.cast(rgb, tf.float32), (64, 64)).numpy() / 255.0
            expected = np.clip(np.rint(resized / reference["input_scale"] + reference["input_zero_point"]), -128, 127).astype(np.int8)
            delta = np.abs(actual.astype(np.int16) - expected.astype(np.int16))
            result = {"case": name, "shape": list(rgb.shape), "different_values": int(np.count_nonzero(delta)), "max_int8_delta": int(delta.max())}
            results.append(result)
            print(result, flush=True)
            # Float implementations can differ around rounding boundaries by one LSB.
            assert delta.max() <= 1, result
    report = {"protocol_cpp_tests": "PASS", "resize_quantization_cases": results,
              "all_max_deltas_at_most_one_lsb": True,
              "jpeg_decoder_equivalence": "Not asserted: Espressif JPEG and TensorFlow/libjpeg may produce different decoded RGB pixels.",
              "camera_hardware_test": "Pending upload and live CAM frames"}
    (DEPLOYMENT / "PotatoIoT_camera_host_tests.json").write_text(json.dumps(report, indent=2) + "\n")


if __name__ == "__main__":
    main()
