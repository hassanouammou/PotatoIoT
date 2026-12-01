"""Exercise the running local server with a genuine held-out image and invalid imports."""
from io import BytesIO
import json
from pathlib import Path
import urllib.error
import urllib.request
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
BASE = "http://127.0.0.1:8765"


def get(path):
    return urllib.request.urlopen(BASE + path, timeout=15)


def post(path, data=b"", headers=None, expected=202):
    request = urllib.request.Request(BASE + path, data=data, headers=headers or {}, method="POST")
    try:
        response = urllib.request.urlopen(request, timeout=20)
    except urllib.error.HTTPError as error:
        response = error
    assert response.status == expected, (response.status,response.read())
    return json.load(response)


def upload(image, expected=202):
    boundary = "PotatoIoT-test-boundary"
    body = (f'--{boundary}\r\nContent-Disposition: form-data; name="image"; filename="PotatoIoT_test.jpg"\r\n'
            'Content-Type: image/jpeg\r\n\r\n').encode() + image + f"\r\n--{boundary}--\r\n".encode()
    return post("/api/import",body,{"Content-Type":f"multipart/form-data; boundary={boundary}"},expected)


def main():
    assert b"Importer une image" in get("/").read()
    manifest = json.loads((ROOT / "V2/artifacts/split_manifest.json").read_text())
    row = next(row for row in manifest["images"] if row["split"] == "test" and row["label"] == 0)
    with Image.open(ROOT / row["path"]) as image:
        data = BytesIO()
        image.convert("RGB").resize((320,240)).save(data,format="JPEG",quality=85)
    upload(data.getvalue())
    result = json.load(get("/api/status"))
    assert result["engine"] == "desktop" and result["has_result"] and result["source"] == "import"
    assert result["camera_ready"] is False and result["camera_age_ms"] is None
    assert len(result["probabilities"]) == 3 and 0 <= result["predicted_index"] < 3
    assert all(0 <= score <= 1 for score in result["probabilities"])
    photo = get(f'/photo.jpg?v={result["version"]}&b={result["boot_id"]}')
    assert photo.headers["X-PotatoIoT-Version"] == str(result["version"])
    assert photo.read() == data.getvalue()
    try:
        get(f'/photo.jpg?v={result["version"]+1}&b={result["boot_id"]}')
        raise AssertionError("Mismatched photo version accepted")
    except urllib.error.HTTPError as error:
        assert error.code == 409
    upload(b"not a JPEG", expected=400)
    after = json.load(get("/api/status"))
    assert after["has_result"] and after["version"] == result["version"] and after["probabilities"] == result["probabilities"]
    post("/api/capture",expected=503)
    upload(data.getvalue())
    restored = json.load(get("/api/status"))
    assert restored["status"] == "ready" and restored["version"] == result["version"]+1
    print("PotatoIoT local HTTP: PASS (real INT8 import, matched JPEG/result, malformed upload, camera unavailable)")
    print("Image source:",row["path"])
    print("Predicted:",result["classes"][result["predicted_index"]],"scores:",result["probabilities"])


if __name__ == "__main__": main()
