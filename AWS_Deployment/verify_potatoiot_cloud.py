"""Compare an actual S3 device photo/result with its publicly readable AWS copy."""
import hashlib
import json
import time
import urllib.error
import urllib.request
from datetime import datetime, timezone
from pathlib import Path

ROOT=Path(__file__).resolve().parent


def fetch(url):
    with urllib.request.urlopen(url,timeout=15) as response:
        return response.read()


def main():
    hosting=json.loads((ROOT/"PotatoIoT_hosting.json").read_text())
    local="http://10.29.152.106"
    for attempt in range(5):
        cloud=json.loads(fetch(hosting["api_url"]))
        status=json.loads(fetch(local+"/api/status"))
        photo=cloud["photos"][0] if cloud["photos"] else None
        if photo and (photo["boot_id"],photo["version"])==(status["boot_id"],status["version"]):
            try:
                device_jpeg=fetch(f'{local}/photo.jpg?v={status["version"]}&b={status["boot_id"]}')
                cloud_jpeg=fetch(photo["url"])
                break
            except urllib.error.HTTPError as error:
                if error.code!=409: raise
        time.sleep(2)
    else:
        raise RuntimeError("No matching local/cloud frame yet; check device connectivity and retry.")
    digest=hashlib.sha256(cloud_jpeg).hexdigest()
    proof={"checked_at_utc":datetime.now(timezone.utc).isoformat(),
           "cloud_photo_count":len(cloud["photos"]),"boot_id":photo["boot_id"],
           "version":photo["version"],"sequence":photo["sequence"],"jpeg_bytes":len(cloud_jpeg),
           "metadata_hash_match":digest==photo["sha256"],
           "local_cloud_identical":device_jpeg==cloud_jpeg,
           "prediction_index_match":photo["predicted_index"]==status["predicted_index"],
           "probabilities_match":photo["probabilities"]==status["probabilities"],
           "website_html_ok":b"PotatoIoT" in fetch(hosting["default_url"]),
           "current_js_deployed":b"apiAvailable=true" in fetch(hosting["default_url"]+"/dashboard.js"),
           "aws":status["aws"],"heap":status["free_heap"],"psram":status["free_psram"]}
    (ROOT/"local"/"PotatoIoT_cloud_verification.json").write_text(json.dumps(proof,indent=2))
    print(json.dumps(proof,indent=2))
    if not all(proof[k] for k in ("metadata_hash_match","local_cloud_identical","prediction_index_match","probabilities_match","website_html_ok","current_js_deployed")):
        raise RuntimeError("Cloud verification failed")


if __name__=="__main__": main()
