"""Read recent real PotatoIoT measurements through the authenticated AWS CLI."""
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


def main():
    config = json.loads(Path(__file__).with_name("PotatoIoT_config.json").read_text())
    query = subprocess.run([
        "aws", "dynamodb", "query", "--table-name", "PotatoIoT-Telemetry",
        "--key-condition-expression", "device_id = :device",
        "--expression-attribute-values", json.dumps({":device": {"S": config["thing_name"]}}),
        "--no-scan-index-forward", "--limit", "10", "--region", config["region"],
        "--output", "json", "--no-cli-pager",
    ], check=True, capture_output=True, text=True)
    items = json.loads(query.stdout)["Items"]
    print(f"PotatoIoT | AWS measurement history | {len(items)} latest records")
    for item in items:
        timestamp = int(item["received_at_ms"]["N"]) / 1000
        stamp = datetime.fromtimestamp(timestamp, timezone.utc).isoformat(timespec="seconds")
        soil = item.get("soil", {}).get("M", {})
        vision = item.get("vision", {}).get("M", {})
        raw = soil.get("raw", {}).get("N", "unavailable")
        percent = soil.get("percent", {}).get("N")
        moisture = f"{percent}% relative" if percent is not None else "not calibrated"
        label = vision.get("class", {}).get("S", "no prediction")
        print(f"{stamp} | ADC {raw} | {moisture} | {label}")


if __name__ == "__main__":
    main()
