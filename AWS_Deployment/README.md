# PotatoIoT AWS deployment

## Provisioned foundation

- Region: `us-east-1`.
- IoT Thing and MQTT client ID: `PotatoIoT-S3`.
- Device policy: `PotatoIoT-S3-Policy`, restricted to this client's topics.
- Endpoint and topics: `PotatoIoT_config.json`.
- An active device certificate is attached to both the Thing and its policy.
- Certificate, private key and Amazon Root CA 1 are under ignored `local/`.
- The existing `potato-esp32-01` Thing and its policy were left unchanged.

The S3 firmware now connects using mutual TLS and publishes real soil readings and image classification results every five seconds. Messages use QoS 1 and retain the latest snapshot. The local camera reception and dashboard remain available.

The soil percentage stays `null` until dry/wet calibration is completed locally. Raw ADC readings and the digital threshold state are published immediately. This is relative soil moisture, not a calibrated volumetric water measurement.

## Read actual device telemetry

From the project root, with the AWS CLI authenticated:

```powershell
powershell -NoProfile -File AWS_Deployment/read_potatoiot_telemetry.ps1
```

This reads the retained snapshot directly from AWS, including its receive age. The local `/api/status` response also exposes MQTT connection and acknowledgement counters under `aws`. MQTT reconnects automatically; the bounded outbox avoids unbounded buffering during a connection failure. It does not archive every offline sample.

Firmware integration uses the ESP-MQTT library already bundled with Arduino ESP32 4.0.0, without an additional Arduino library installation. Generate the ignored credential header with `python AWS_Deployment/generate_potatoiot_credentials.py` before compiling on a new checkout. Keep all files under `local/` private; the compiled firmware also contains the device key.

## Verify the foundation

From the project root:

```powershell
aws sts get-caller-identity
aws iot describe-thing --thing-name PotatoIoT-S3 --region us-east-1
aws iot describe-endpoint --endpoint-type iot:Data-ATS --region us-east-1
python AWS_Deployment/verify_potatoiot_connection.py
```

Run the PC connection test only before the physical S3 uses this client ID; simultaneous connections with the same MQTT client ID disconnect each other.

## Next milestones

The private photo store, public API and Amplify dashboard are deployed at https://potatoiot.hassanouammou.com. Capture and import commands work through AWS when the S3 is online; archived observations remain visible when it is off. See [Public dashboard](PUBLIC_DASHBOARD.md) for data flow, update commands and Cloudflare records.

## Measurement history

`PotatoIoT_history.template.json` defines the separate `PotatoIoT-History` CloudFormation stack:

- DynamoDB table `PotatoIoT-Telemetry`, using on-demand billing.
- Partition key `device_id`; numeric sort key `received_at_ms`, assigned by AWS IoT.
- IoT rule `PotatoIoT_TelemetryHistory`, receiving the existing device telemetry topic.
- A role restricted to writing this table from this rule.
- `expires_at` TTL set 30 days after receipt. Expiry deletion is asynchronous; consumers should filter expired records when implementing the API.

Each published snapshot becomes a record, including the latest vision result and its age; these records do not represent separate camera captures. MQTT QoS 1 may deliver duplicates. The retained MQTT snapshot remains available independently of this history table.

Deploy or update from the project root:

```powershell
aws cloudformation deploy --template-file AWS_Deployment/PotatoIoT_history.template.json --stack-name PotatoIoT-History --capabilities CAPABILITY_IAM --region us-east-1 --no-fail-on-empty-changeset
python AWS_Deployment/read_potatoiot_history.py
```

Cloud writes and storage incur AWS usage charges. The table is retained if the stack is deleted, preserving collected history. Existing `PotatoSensorData` resources are not modified.

The MQTT/photo firmware compiled and was uploaded to the physical S3. AWS receipt of real readings and matching camera predictions was verified. JPEGs are now copied to the private cloud photo store; local camera reception and the local dashboard remain available.
