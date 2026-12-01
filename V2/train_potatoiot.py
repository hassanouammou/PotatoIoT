"""Train PotatoIoT V2 on CPU; select weights using validation loss only."""
import argparse
import json
import shutil
import time
from potatoiot_common import (ARTIFACTS, CLASSES, SEED, configure, dataset,
                             load_split, read_manifest, sha256, tf, write_json)
import numpy as np


def recalibrate_batchnorm(run):
    """Select original or training-only BN recalibration using validation loss.

    V2 has a final training batch of one image. Its exponentially averaged BN
    statistics can be noisy. Recompute weighted batch statistics on unaugmented
    training data without gradient updates, preserving the original checkpoint.
    """
    if (ARTIFACTS / "final_selection.json").exists():
        raise SystemExit("Test already unlocked; model selection is closed.")
    marker = run / "batchnorm_recalibration.json"
    if marker.exists():
        raise SystemExit("Batch normalization was already recalibrated for this run.")
    config = json.loads((run / "config.json").read_text())
    if config["split_sha256"] != sha256(ARTIFACTS / "split_manifest.json"):
        raise ValueError("Split changed since training")
    manifest = read_manifest()
    x, y, _ = load_split(manifest, "train")
    vx, vy, _ = load_split(manifest, "validation")
    model = tf.keras.models.load_model(run / "best.keras")
    original = model.evaluate(dataset(vx, vy), verbose=0, return_dict=True)
    shutil.copy2(run / "best.keras", run / "best_before_bn_recalibration.keras")
    layers = [layer for layer in model.layers if isinstance(layer, tf.keras.layers.BatchNormalization)]
    momenta = [layer.momentum for layer in layers]
    seen = 0
    for batch_x, _ in dataset(x, y):
        size = int(batch_x.shape[0])
        for layer in layers:
            layer.momentum = seen / (seen + size)
        model(batch_x, training=True)
        seen += size
    for layer, momentum in zip(layers, momenta):
        layer.momentum = momentum
    recalibrated = model.evaluate(dataset(vx, vy), verbose=0, return_dict=True)
    selected = recalibrated["loss"] < original["loss"]
    if selected:
        model.save(run / "best.keras")
        summary = json.loads((run / "training_summary.json").read_text())
        summary["validation_before_bn_recalibration"] = summary["validation"]
        summary["validation"] = recalibrated
        summary["batchnorm_recalibrated"] = True
        write_json(run / "training_summary.json", summary)
    write_json(marker, {"original_validation": original, "recalibrated_validation": recalibrated,
                       "selected_recalibrated": selected, "statistics_source": "unaugmented training images only",
                       "gradient_updates": 0, "selection": "validation loss only", "test_evaluated": False})
    print(f"PotatoIoT BN check: original={original}, recalibrated={recalibrated}, selected={selected}", flush=True)


def build_model():
    inputs = tf.keras.Input((64, 64, 3), name="rgb")
    x = tf.keras.layers.Conv2D(16, 3, strides=2, padding="same", use_bias=False)(inputs)
    x = tf.keras.layers.BatchNormalization(momentum=0.9)(x)
    x = tf.keras.layers.ReLU()(x)
    for filters, stride in [(24, 1), (32, 2), (48, 1), (64, 2), (64, 1)]:
        x = tf.keras.layers.DepthwiseConv2D(3, strides=stride, padding="same", use_bias=False)(x)
        x = tf.keras.layers.BatchNormalization(momentum=0.9)(x)
        x = tf.keras.layers.ReLU()(x)
        x = tf.keras.layers.Conv2D(filters, 1, use_bias=False)(x)
        x = tf.keras.layers.BatchNormalization(momentum=0.9)(x)
        x = tf.keras.layers.ReLU()(x)
    x = tf.keras.layers.GlobalAveragePooling2D()(x)
    x = tf.keras.layers.Dropout(0.15)(x)
    outputs = tf.keras.layers.Dense(len(CLASSES), activation="softmax")(x)
    return tf.keras.Model(inputs, outputs, name="PotatoIoT_V2")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--epochs", type=int, default=100)
    parser.add_argument("--run", default="run_01")
    parser.add_argument("--recalibrate", action="store_true", help="Check training-only BN statistics before conversion/test")
    args = parser.parse_args()
    configure()
    if args.recalibrate:
        recalibrate_batchnorm(ARTIFACTS / args.run)
        return
    manifest = read_manifest()
    run = ARTIFACTS / args.run
    if run.exists():
        raise SystemExit(f"Run already exists: {run}; choose a new --run")
    run.mkdir(parents=True)
    print("PotatoIoT: loading only training and validation partitions", flush=True)
    train_x, train_y, _ = load_split(manifest, "train")
    val_x, val_y, _ = load_split(manifest, "validation")
    augmentation = tf.keras.Sequential([
        tf.keras.layers.RandomFlip("horizontal_and_vertical", seed=SEED),
        tf.keras.layers.RandomRotation(0.12, fill_mode="reflect", seed=SEED+1),
        tf.keras.layers.RandomZoom(0.10, 0.10, fill_mode="reflect", seed=SEED+2),
        tf.keras.layers.RandomTranslation(0.06, 0.06, fill_mode="reflect", seed=SEED+3),
        tf.keras.layers.RandomContrast(0.12, seed=SEED+4),
        tf.keras.layers.RandomBrightness(0.08, value_range=(0, 1), seed=SEED+5),
    ], name="PotatoIoT_training_augmentation")
    train_ds = dataset(train_x, train_y, training=True)
    train_ds = train_ds.map(lambda x, y: (tf.clip_by_value(augmentation(x, training=True), 0., 1.), y), num_parallel_calls=1)
    counts = np.bincount(train_y, minlength=len(CLASSES))
    weights = {i: float(len(train_y)/(len(CLASSES)*count)) for i, count in enumerate(counts)}
    model = build_model()
    model.compile(optimizer=tf.keras.optimizers.Adam(0.001), loss="sparse_categorical_crossentropy", metrics=["accuracy"])
    model.summary()
    config = {"project": "PotatoIoT", "seed": SEED, "epochs_limit": args.epochs,
              "parameters": model.count_params(), "class_weights": weights,
              "split_sha256": sha256(ARTIFACTS / "split_manifest.json"),
              "tensorflow": tf.__version__, "device": "CPU", "selection": "minimum validation loss",
              "augmentation": augmentation.get_config(), "learning_rate": 0.001}
    write_json(run / "config.json", config)
    callbacks = [
        tf.keras.callbacks.ModelCheckpoint(str(run / "best.keras"), monitor="val_loss", save_best_only=True),
        tf.keras.callbacks.EarlyStopping(monitor="val_loss", patience=18, min_delta=0.001, restore_best_weights=True),
        tf.keras.callbacks.ReduceLROnPlateau(monitor="val_loss", factor=0.5, patience=6, min_delta=0.001, min_lr=0.000015, verbose=1),
        tf.keras.callbacks.CSVLogger(str(run / "history.csv")),
        tf.keras.callbacks.TerminateOnNaN(),
    ]
    start = time.perf_counter()
    history = model.fit(train_ds, validation_data=dataset(val_x, val_y), epochs=args.epochs,
                        class_weight=weights, callbacks=callbacks, verbose=2)
    model = tf.keras.models.load_model(run / "best.keras")
    metrics = model.evaluate(dataset(val_x, val_y), verbose=0, return_dict=True)
    write_json(run / "training_summary.json", {"elapsed_seconds": time.perf_counter()-start,
               "epochs_completed": len(history.history["loss"]), "best_epoch": int(np.argmin(history.history["val_loss"]))+1,
               "validation": metrics, "parameters": model.count_params(), "test_evaluated": False})
    print(f"PotatoIoT validation: {metrics}; saved {run / 'best.keras'}", flush=True)


if __name__ == "__main__":
    main()
