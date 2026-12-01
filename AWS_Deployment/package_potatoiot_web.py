"""Package the public read-only dashboard using the deployed API endpoint."""
import json
import shutil
import subprocess
import zipfile
from pathlib import Path

ROOT=Path(__file__).resolve().parent


if __name__ == "__main__":
    result=subprocess.run(["aws","cloudformation","describe-stacks","--stack-name","PotatoIoT-Cloud","--region","us-east-1","--query","Stacks[0].Outputs","--output","json","--no-cli-pager"],check=True,capture_output=True,text=True)
    outputs={p["OutputKey"]:p["OutputValue"] for p in json.loads(result.stdout)}
    target=ROOT/"local"/"web"
    target.mkdir(exist_ok=True)
    for name in ("index.html","dashboard.js"):
        shutil.copyfile(ROOT/"web"/name,target/name)
    shutil.copyfile(ROOT.parent/"ESP32_Deployment"/"web"/"dashboard.css",target/"dashboard.css")
    (target/"config.js").write_text("window.PotatoIoTConfig="+json.dumps({"apiUrl":outputs["ApiUrl"]})+";\n",encoding="utf-8")
    archive=ROOT/"local"/"PotatoIoT_dashboard.zip"
    with zipfile.ZipFile(archive,"w",zipfile.ZIP_DEFLATED) as package:
        for file in sorted(target.iterdir()):
            package.write(file,file.name)
    print("PotatoIoT dashboard packaged:",archive)
    print("API:",outputs["ApiUrl"])
