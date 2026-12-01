"""Re-evaluate the frozen PotatoIoT INT8 model and print screenshot-ready results.

Read-only: no training, conversion, split changes or artifact overwrites.
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "V2"))

from potatoiot_common import (  # noqa: E402
    ARTIFACTS, CLASSES, configure, load_split, read_manifest, sha256, tf,
)
from evaluate_potatoiot import metrics, tflite_predict  # noqa: E402


def main():
    configure()
    run = ARTIFACTS / "run_01"
    int8_path = run / "PotatoIoT_V2_int8.tflite"
    keras_path = run / "best.keras"
    selected = json.loads((ARTIFACTS / "final_selection.json").read_text())
    for path, key in [(int8_path, "int8_sha256"), (keras_path, "keras_sha256"),
                      (ARTIFACTS / "split_manifest.json", "split_sha256")]:
        if sha256(path) != selected[key]:
            raise SystemExit(f"PotatoIoT: fichier different du modele/split valide : {path}")
    print("PotatoIoT : verification des images et evaluation INT8 sur CPU...", flush=True)
    manifest = read_manifest()
    x, y, _ = load_split(manifest, "test")
    results = metrics(y, tflite_predict(int8_path, x))
    model = tf.keras.models.load_model(keras_path, compile=False)
    size = int8_path.stat().st_size
    line = "=" * 74
    print("\n" + line)
    print("                  PotatoIoT V2 - RESULTATS DU MODELE")
    print(line)
    print("  Evaluation reelle du fichier .tflite INT8 sur le jeu de test separe")
    print("-" * 74)
    print(f"  Precision INT8             : {results['accuracy']:.2%}")
    print(f"  Images correctement classees: {results['correct']} / {results['samples']}")
    print(f"  Taille du modele           : {size / 1024:.2f} Kio ({size:,} octets)")
    print(f"  Nombre de parametres CNN   : {model.count_params():,}")
    print("  Entree                     : 64 x 64 pixels, RGB")
    print("  Quantification             : INT8 (entree et sortie)")
    print(f"  Objectif taille < 50 Kio   : {'ATTEINT' if size < 50 * 1024 else 'NON ATTEINT'}")
    print("-" * 74)
    print(f"  {'Classe':<20}{'Precision':>12}{'Rappel':>12}{'Images':>10}")
    for name in CLASSES:
        row = results["classification_report"][name]
        print(f"  {name:<20}{row['precision']:>12.2%}{row['recall']:>12.2%}{int(row['support']):>10}")
    print("-" * 74)
    print("  Matrice de confusion : lignes = vraies classes, colonnes = predictions")
    print(f"  {'':20}{'Healthy':>12}{'Early':>12}{'Late':>10}")
    for name, row in zip(CLASSES, results["confusion_matrix_rows_true_columns_predicted"]):
        print(f"  {name:<20}{row[0]:>12}{row[1]:>12}{row[2]:>10}")
    print("-" * 74)
    print("  Precision mesuree sur PlantVillage. Validation camera en cours.")
    print(line, flush=True)


if __name__ == "__main__":
    main()
