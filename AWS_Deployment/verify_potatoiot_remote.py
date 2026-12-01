"""Exercise a real remote capture/import; requires the powered PotatoIoT circuit."""
import argparse
import base64
import hashlib
import json
import time
import urllib.request
from pathlib import Path

ROOT=Path(__file__).resolve().parent


def request(url,body=None):
    options={"data":body,"headers":{"Content-Type":"application/json"}} if body is not None else {}
    with urllib.request.urlopen(urllib.request.Request(url,**options),timeout=20) as response:
        return json.loads(response.read())


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action",choices=["capture","import"])
    parser.add_argument("--image",type=Path,help="Prepared genuine JPEG, at most 60 KiB")
    args=parser.parse_args()
    hosting=json.loads((ROOT/"PotatoIoT_hosting.json").read_text())
    jpeg=None
    if args.action=="import":
        if not args.image: parser.error("--image is required for import")
        jpeg=args.image.read_bytes()
        if len(jpeg)>61440: parser.error("Prepare a JPEG at most 60 KiB")
    body=json.dumps({"jpeg_base64":base64.b64encode(jpeg).decode()}).encode() if jpeg else b"{}"
    action=request(hosting["api_url"].rsplit("/",1)[0]+"/"+args.action,body)
    print("PotatoIoT remote",args.action,"accepted:",action["request_id"],flush=True)
    deadline=time.monotonic()+65
    while time.monotonic()<deadline:
        data=request(hosting["api_url"])
        remote=(data["latest"] or {}).get("remote_action",{})
        photo=next((p for p in data["photos"] if p.get("remote_request_id")==action["request_id"]),None)
        if photo:
            if not photo.get("url"): raise RuntimeError("Result archived but a newer photo is already displayed")
            with urllib.request.urlopen(photo["url"],timeout=15) as response: stored=response.read()
            proof={"action":args.action,"request_id":action["request_id"],"state":remote.get("state"),
                   "boot_id":photo["boot_id"],"version":photo["version"],"sequence":photo["sequence"],
                   "class":photo["classes"][photo["predicted_index"]],"probabilities":photo["probabilities"],
                   "jpeg_bytes":len(stored),"hash_match":hashlib.sha256(stored).hexdigest()==photo["sha256"],
                   "import_bytes_preserved":stored==jpeg if jpeg else None}
            (ROOT/"local"/("PotatoIoT_remote_"+args.action+"_verification.json")).write_text(json.dumps(proof,indent=2))
            print(json.dumps(proof,indent=2),flush=True)
            if not proof["hash_match"] or (jpeg and not proof["import_bytes_preserved"]): raise RuntimeError("Photo integrity failed")
            return
        if remote.get("request_id")==action["request_id"] and remote.get("state")=="error":
            raise RuntimeError(remote.get("message"))
        print("Waiting for S3:",remote.get("state","not received yet"),flush=True)
        time.sleep(3)
    raise RuntimeError("Remote result did not reach AWS within 65 seconds")


if __name__=="__main__": main()
