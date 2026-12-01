"""Export PotatoIoT via SavedModel; calibrate fully INT8 with training data."""
import argparse
import json
import numpy as np
from potatoiot_common import (ARTIFACTS, CLASSES, SEED, configure, load_split,
                             read_manifest, sha256, tf, write_json)


def inspect_tflite(path):
    interpreter = tf.lite.Interpreter(model_path=str(path), experimental_op_resolver_type=tf.lite.experimental.OpResolverType.BUILTIN_REF)
    interpreter.allocate_tensors()
    inputs, outputs = interpreter.get_input_details()[0], interpreter.get_output_details()[0]
    tensors = interpreter.get_tensor_details()
    if inputs["dtype"] != np.int8 or outputs["dtype"] != np.int8:
        raise ValueError("INT8 input and output required")
    floats = [t["name"] for t in tensors if np.issubdtype(t["dtype"], np.floating)]
    if floats:
        raise ValueError(f"Floating point tensors found: {floats}")
    ops = sorted({op["op_name"] for op in interpreter._get_ops_details()})
    allowed = {"CONV_2D", "DEPTHWISE_CONV_2D", "MEAN", "FULLY_CONNECTED", "SOFTMAX", "RESHAPE"}
    if set(ops) - allowed:
        raise ValueError(f"Unexpected microcontroller operators: {ops}")
    return {"size_bytes": path.stat().st_size, "size_kib": path.stat().st_size/1024,
            "sha256": sha256(path), "operators": ops, "all_tensors_integer": True,
            "input": {"shape": inputs["shape"].tolist(), "dtype": "int8", "scale": float(inputs["quantization"][0]), "zero_point": int(inputs["quantization"][1])},
            "output": {"shape": outputs["shape"].tolist(), "dtype": "int8", "scale": float(outputs["quantization"][0]), "zero_point": int(outputs["quantization"][1])},
            "tensor_bytes_sum_not_arena_measurement": int(sum(np.prod(t["shape"])*np.dtype(t["dtype"]).itemsize for t in tensors)),
            "hardware_validation": "Not performed. ESP32 tensor arena, operator versions, latency and firmware require on-device validation."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--run", default="run_01")
    args = parser.parse_args()
    configure()
    manifest = read_manifest()
    run = ARTIFACTS / args.run
    config = json.loads((run / "config.json").read_text())
    if config["split_sha256"] != sha256(ARTIFACTS / "split_manifest.json"):
        raise ValueError("Training split has changed")
    model = tf.keras.models.load_model(run / "best.keras")
    saved = run / "PotatoIoT_savedmodel"
    if saved.exists():
        raise SystemExit(f"SavedModel already exists: {saved}; preserve the existing conversion")
    model.export(str(saved))
    x, y, rows = load_split(manifest, "train")
    rng = np.random.default_rng(SEED)
    indices = np.concatenate([rng.permutation(np.where(y == i)[0])[:100] for i in range(len(CLASSES))])

    def representative_data():
        for i in indices:
            yield [x[i:i+1].astype(np.float32)]

    converter = tf.lite.TFLiteConverter.from_saved_model(str(saved))
    converter.optimizations = [tf.lite.Optimize.DEFAULT]
    converter.representative_dataset = representative_data
    converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
    converter.inference_input_type = tf.int8
    converter.inference_output_type = tf.int8
    output = run / "PotatoIoT_V2_int8.tflite"
    output.write_bytes(converter.convert())
    details = inspect_tflite(output)
    details["calibration_paths"] = [rows[i]["path"] for i in indices]
    details["keras_sha256"] = sha256(run / "best.keras")
    details["split_sha256"] = config["split_sha256"]
    write_json(run / "conversion.json", details)
    if output.stat().st_size >= 50_000:
        raise ValueError("PotatoIoT INT8 model exceeds the strict 50,000-byte budget")
    print(f"PotatoIoT fully INT8: {details['size_bytes']} bytes; operators: {details['operators']}", flush=True)


if __name__ == "__main__":
    main()
