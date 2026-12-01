"""Freeze stratified splits after exact and conservative near-duplicate checks.

Duplicate files stay on disk. Each connected duplicate group contributes one
image. Perceptual hashing cannot identify every photograph of the same leaf.
"""
import argparse
import hashlib
import json
from collections import Counter
import numpy as np
from PIL import Image, ImageOps
from scipy.fft import dctn
from sklearn.model_selection import train_test_split
from potatoiot_common import ARTIFACTS, CLASSES, ROOT, SEED, sha256, write_json


def fingerprints(path):
    with Image.open(path) as source:
        rgb = ImageOps.exif_transpose(source).convert("RGB")
        exact = hashlib.sha256(str(rgb.size).encode() + rgb.tobytes()).hexdigest()
        gray = rgb.convert("L")
        small = np.asarray(gray.resize((32, 32), Image.Resampling.LANCZOS), dtype=float)
        freq = dctn(small, type=2, norm="ortho")[:8, :8].ravel()[1:]
        phash = int("".join("1" if b else "0" for b in freq > np.median(freq)), 2)
        diff = np.asarray(gray.resize((9, 8), Image.Resampling.LANCZOS), dtype=float)
        dhash = int("".join("1" if b else "0" for b in (diff[:, 1:] > diff[:, :-1]).ravel()), 2)
    return exact, phash, dhash


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--force", action="store_true", help="Replace split only before starting experiments")
    args = parser.parse_args()
    target = ARTIFACTS / "split_manifest.json"
    if list(ARTIFACTS.glob("*/config.json")) or (ARTIFACTS / "final_selection.json").exists():
        raise SystemExit("Experiments already exist. Their frozen split must be preserved.")
    if target.exists() and not args.force:
        raise SystemExit("Frozen split exists. Keep it for all experiments; --force explicitly replaces it.")
    rows, hashes = [], []
    for label, name in enumerate(CLASSES):
        paths = sorted(p for p in (ROOT / "dataset" / name).iterdir() if p.suffix.lower() in {".jpg", ".jpeg"})
        print(f"PotatoIoT audit: {name}: {len(paths)} images", flush=True)
        for path in paths:
            rows.append({"path": path.relative_to(ROOT).as_posix(), "label": label, "sha256": sha256(path)})
            hashes.append(fingerprints(path))
    if len(rows) != 2152:
        raise ValueError(f"Expected 2,152 images, found {len(rows)}")
    parent = list(range(len(rows)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    matches = []
    for i, (exact_i, ph_i, dh_i) in enumerate(hashes):
        for j in range(i):
            exact_j, ph_j, dh_j = hashes[j]
            exact = exact_i == exact_j
            near = (ph_i ^ ph_j).bit_count() <= 4 and (dh_i ^ dh_j).bit_count() <= 6
            if exact or near:
                if rows[i]["label"] != rows[j]["label"]:
                    raise ValueError(f"Conflicting duplicate labels: {rows[i]['path']}, {rows[j]['path']}")
                parent[find(i)] = find(j)
                matches.append({"a": rows[j]["path"], "b": rows[i]["path"], "kind": "decoded_exact" if exact else "perceptual_near"})
    groups = {}
    for i in range(len(rows)):
        groups.setdefault(find(i), []).append(i)
    unique = sorted(min(group) for group in groups.values())
    train, holdout = train_test_split(unique, test_size=0.3, stratify=[rows[i]["label"] for i in unique], random_state=SEED)
    val, test = train_test_split(holdout, test_size=0.5, stratify=[rows[i]["label"] for i in holdout], random_state=SEED)
    for row in rows:
        row["split"] = "excluded_duplicate"
    for split, indices in [("train", train), ("validation", val), ("test", test)]:
        for i in indices:
            rows[i]["split"] = split
    for group in groups.values():
        for i in group:
            rows[i]["duplicate_group"] = rows[min(group)]["path"]
    counts = {split: dict(Counter(CLASSES[r["label"]] for r in rows if r["split"] == split)) for split in ["train", "validation", "test", "excluded_duplicate"]}
    manifest = {"project": "PotatoIoT", "seed": SEED, "classes": CLASSES, "ratios": [0.70, 0.15, 0.15],
                "preprocessing": "TensorFlow decode_jpeg RGB, bilinear resize 64x64, float32 / 255",
                "duplicate_policy": "One representative per connected group; decoded RGB SHA256 or pHash distance <=4 AND dHash distance <=6",
                "limitations": "Perceptual hashes do not detect every related photo or shared physical leaf; no source leaf IDs available.",
                "counts": counts, "images": rows}
    write_json(target, manifest)
    write_json(ARTIFACTS / "duplicate_audit.json", {"input_images": len(rows), "retained_images": len(unique), "excluded_images": len(rows)-len(unique), "matches": matches, "counts": counts})
    print(json.dumps(counts, indent=2), flush=True)
    print(f"PotatoIoT: excluded {len(rows)-len(unique)} duplicates; frozen manifest: {target}", flush=True)


if __name__ == "__main__":
    main()
