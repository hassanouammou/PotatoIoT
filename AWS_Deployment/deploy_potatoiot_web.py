"""Upload the packaged static dashboard to the existing PotatoIoT Amplify app."""
import json
import subprocess
import urllib.request
from pathlib import Path

ROOT=Path(__file__).resolve().parent


def aws(*args):
    result=subprocess.run(["aws",*args,"--region","us-east-1","--output","json","--no-cli-pager"],check=True,capture_output=True,text=True)
    return json.loads(result.stdout)


if __name__ == "__main__":
    hosting=json.loads((ROOT/"PotatoIoT_hosting.json").read_text(encoding="utf-8"))
    app_id=hosting["app_id"]
    deployment=aws("amplify","create-deployment","--app-id",app_id,"--branch-name",hosting["branch"])
    # Presigned deployment URL is used in memory, never written to logs or source.
    request=urllib.request.Request(deployment["zipUploadUrl"],data=(ROOT/"local"/"PotatoIoT_dashboard.zip").read_bytes(),method="PUT",headers={"Content-Type":"application/zip"})
    with urllib.request.urlopen(request,timeout=90) as response:
        if response.status not in (200,201):
            raise RuntimeError("Dashboard upload failed")
    job=aws("amplify","start-deployment","--app-id",app_id,"--branch-name",hosting["branch"],"--job-id",deployment["jobId"])
    (ROOT/"local"/"PotatoIoT_web_job.json").write_text(json.dumps(job,indent=2),encoding="utf-8")
    print("PotatoIoT deployment started; job",deployment["jobId"])
    print("Dashboard:",hosting["default_url"])
