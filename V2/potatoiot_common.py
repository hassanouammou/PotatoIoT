"""Shared, CPU-only PotatoIoT data and reproducibility utilities."""
import os
os.environ.setdefault("CUDA_VISIBLE_DEVICES", "-1")
os.environ.setdefault("TF_CPP_MIN_LOG_LEVEL", "2")
os.environ.setdefault("TF_ENABLE_ONEDNN_OPTS", "0")
import hashlib
import json
from pathlib import Path
import numpy as np
import tensorflow as tf

VERSION_DIR = Path(__file__).resolve().parent
ROOT = VERSION_DIR.parent
ARTIFACTS = VERSION_DIR / "artifacts"
CLASSES = ["Healthy", "Early_Blight", "Late_Blight"]
SEED = 42
IMAGE_SIZE = 64


def configure(seed=SEED):
    tf.config.set_visible_devices([], "GPU")
    tf.config.threading.set_intra_op_parallelism_threads(4)
    tf.config.threading.set_inter_op_parallelism_threads(2)
    tf.keras.utils.set_random_seed(seed)
    tf.config.experimental.enable_op_determinism()


def write_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def read_manifest():
    data = json.loads((ARTIFACTS / "split_manifest.json").read_text(encoding="utf-8"))
    paths, group_splits = set(), {}
    for row in data["images"]:
        if row["path"] in paths:
            raise ValueError(f"Repeated manifest path: {row['path']}")
        paths.add(row["path"])
        if row["split"] not in {"train", "validation", "test", "excluded_duplicate"}:
            raise ValueError("Unknown manifest partition")
        if row["split"] != "excluded_duplicate":
            group_splits.setdefault(row["duplicate_group"], set()).add(row["split"])
        if sha256(ROOT / row["path"]) != row["sha256"]:
            raise ValueError(f"Dataset changed since audit: {row['path']}")
    if any(len(splits) > 1 for splits in group_splits.values()):
        raise ValueError("Duplicate group crosses dataset partitions")
    return data


def load_image(path):
    image = tf.io.decode_jpeg(tf.io.read_file(str(path)), channels=3)
    return tf.image.resize(tf.cast(image, tf.float32), (IMAGE_SIZE, IMAGE_SIZE)) / 255.0


def load_split(manifest, split):
    rows = [r for r in manifest["images"] if r["split"] == split]
    x = np.stack([load_image(ROOT / r["path"]).numpy() for r in rows])
    y = np.array([r["label"] for r in rows], dtype=np.int32)
    return x, y, rows


def dataset(x, y, training=False, batch=32):
    ds = tf.data.Dataset.from_tensor_slices((x, y))
    if training:
        ds = ds.shuffle(len(x), seed=SEED, reshuffle_each_iteration=True)
    options = tf.data.Options()
    options.threading.private_threadpool_size = 2
    options.experimental_deterministic = True
    return ds.with_options(options).batch(batch).prefetch(1)
