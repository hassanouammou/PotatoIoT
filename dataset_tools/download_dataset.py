
import kagglehub
from pathlib import Path

path = Path(kagglehub.dataset_download("abdallahalidev/plantvillage-dataset"))

print("\nPotatoIoT dataset location:", path)

for name in [
    "Potato___healthy",
    "Potato___Early_blight",
    "Potato___Late_blight"
]:
    folders = list(path.rglob(name))
    count = sum(len(list(f.glob("*.jpg"))) for f in folders)
    print(f"{name}: {count} JPG images")
