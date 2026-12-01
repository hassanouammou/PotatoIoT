"""Generate a local-only C++ credential header; never print private key material."""
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parent


def main():
    target = ROOT / "local/PotatoIoT_aws_credentials.h"
    subprocess.run(["git", "check-ignore", "--quiet", str(target)], cwd=ROOT.parent, check=True)
    config = json.loads((ROOT / "PotatoIoT_config.json").read_text(encoding="utf-8"))
    lines = ["// PotatoIoT private device credentials. Generated locally; excluded from Git.", "#pragma once"]
    for name, field in [("endpoint", "endpoint"), ("clientId", "client_id"),
                        ("telemetryTopic", "telemetry_topic"), ("statusTopic", "status_topic")]:
        lines.append(f"static const char PotatoIoT_aws_{name}[] = {json.dumps(config[field])};")
    for name, filename in [("rootCa", "AmazonRootCA1.pem"), ("certificate", "PotatoIoT_certificate.pem.crt"),
                           ("privateKey", "PotatoIoT_private.pem.key")]:
        pem = (ROOT / "local" / filename).read_text(encoding="utf-8").strip() + "\n"
        if not pem.startswith("-----BEGIN ") or ')PotatoIoTPEM"' in pem:
            raise ValueError(f"Invalid PEM file: {filename}")
        lines.append(f'static const char PotatoIoT_aws_{name}[] = R"PotatoIoTPEM({pem})PotatoIoTPEM";')
    target.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print("PotatoIoT local credential header generated; private contents not displayed.")


if __name__ == "__main__":
    main()
