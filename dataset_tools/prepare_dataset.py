
from pathlib import Path
import kagglehub
import shutil

source = Path(kagglehub.dataset_download(
    "abdallahalidev/plantvillage-dataset"
))

destination = Path(__file__).resolve().parents[1] / "dataset"

classes = {
    "Potato___healthy": "Healthy",
    "Potato___Early_blight": "Early_Blight",
    "Potato___Late_blight": "Late_Blight"
}

for folder_name, class_name in classes.items():
    folders = [
        f for f in source.rglob(folder_name)
        if len(list(f.glob("*.jpg"))) > 0
    ]

    # Use only one dataset representation
    folder = next(
        (f for f in folders if "color" in f.parts),
        folders[0]
    )

    output = destination / class_name
    output.mkdir(parents=True, exist_ok=True)

    images = sorted(folder.glob("*.jpg"))

    for image in images:
        shutil.copy2(image, output / image.name)

    print(f"PotatoIoT {class_name}: {len(images)} images")

print("\nPotatoIoT dataset ready!")
