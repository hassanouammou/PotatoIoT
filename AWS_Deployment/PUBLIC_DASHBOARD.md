# PotatoIoT public dashboard

The public dashboard is at https://potatoiot.hassanouammou.com.
The fallback address is https://production.d2udp4vn8f9zx8.amplifyapp.com.
AWS reports the custom domain as `AVAILABLE`; HTTPS was verified against its publicly resolved edge address. A local resolver can briefly keep an earlier negative DNS response cached.

## Data path

1. PotatoIoT-CAM sends a real JPEG over the existing local Wi-Fi connection to PotatoIoT-S3.
2. The S3 runs the unchanged INT8 model and publishes telemetry every five seconds.
3. The S3 also sends each newly observed photo version, with its own prediction, to `PotatoIoT/PotatoIoT-S3/images` using mutual TLS and MQTT QoS 1. Base64 and JSON keep the bounded 60 KiB JPEG within AWS IoT's MQTT payload limit. Photos are not retained MQTT messages.
4. The `PotatoIoT_Photos` rule invokes a Lambda function. It writes the JPEG to a private S3 bucket and metadata to `PotatoIoT-Photos`.
5. The HTTP API queries history and photo metadata, issuing a short-lived URL for the latest photo. Its capture/import routes publish commands to the authenticated S3 MQTT connection.
6. Amplify serves the public HTML/CSS/JavaScript. No AWS account credentials or device keys are included in the website.

The bucket blocks public access; visitors obtain a signed image URL through the intentionally public API. Public visitors can see photos and measurements and use **Importer une image** and **Capturer maintenant** when the circuit is online. Calibration remains on the local S3 dashboard.

When the circuit is off, AWS serves the stored measurements and photos, marked as archived. Hardware actions are disabled. There is no simulated camera or server-side substitute inference.

Remote actions have a 60-second delivery deadline, a shared ten-second minimum interval, and one active request on the S3. Imports are resized by the browser to 320×240 JPEG, up to 60 KiB, then forwarded through MQTT in fragments. They follow the same S3 inference path as local imports. Each result carries its remote request ID back into its archived photo metadata. A request accepted by AWS is shown as pending until the S3 result is archived, rejected, or times out.

The S3 queues the latest photo version when connected; it is not an offline archive of every capture. QoS 1 can deliver duplicates, which overwrite the same photo ID. A failed Lambda ingestion receives AWS asynchronous retries. The dashboard keeps a photo paired with its own prediction, even when newer telemetry has arrived.

## Displayed statistics

- Soil chart: up to 120 latest telemetry snapshots, normally about ten minutes. Each snapshot contains the age of its actual sensor reading.
- Soil percentage: a relative calibrated index. Uncalibrated values remain raw ADC readings with no invented percentage.
- Photo count, distribution and mean inference: the latest 20 archived photos, not lifetime totals or model accuracy.
- S3 online indicator: a telemetry snapshot received less than 20 seconds ago.
- Capture countdown: an estimate from the latest camera result, not a guaranteed camera schedule.
- Photos and measurement records have approximately 30-day retention. DynamoDB TTL and S3 lifecycle deletion run asynchronously.

## Update cloud functions or infrastructure

```powershell
python AWS_Deployment/build_potatoiot_cloud.py
aws cloudformation deploy --template-file AWS_Deployment/local/PotatoIoT_cloud.template.json --stack-name PotatoIoT-Cloud --capabilities CAPABILITY_IAM --region us-east-1 --no-fail-on-empty-changeset
```

`cloud_handler.py` contains the readable Lambda source; the builder embeds it in the template. The photo bucket and index table are retained on stack deletion. This stack does not change the existing history stack, older PotatoSensorData resources, or the domain's apex records.

## Update the public page

```powershell
node AWS_Deployment/tests/test_web.js
python -m unittest discover -s AWS_Deployment/tests -p test_cloud.py
python AWS_Deployment/package_potatoiot_web.py
python AWS_Deployment/deploy_potatoiot_web.py
```

Public HTML/JS sources are in `AWS_Deployment/web/`. The package reuses `ESP32_Deployment/web/dashboard.css`; cloud-only typography adjustments live in the cloud HTML. Packaging produces an ignored ZIP with static assets and the public API URL. It contains no certificate headers, Python files, or firmware binaries.

This website update requires no ESP32 build or upload. Hardware firmware changes still require compilation and upload. Both cloud API reads and storage incur AWS usage charges.

## Cloudflare DNS

Create these CNAME records in the `hassanouammou.com` zone, with **DNS only** (proxy disabled):

| Name | Target |
| --- | --- |
| `_fbc42097a6c16e5326c086b4c995d7b6` | `_af71907469089fa69fa9e3e6b0d64b79.wzccmgtwzk.acm-validations.aws` |
| `potatoiot` | `d28x7kxxtb55ls.cloudfront.net` |

Keep the validation record for certificate renewals. AWS domain status can be checked with:

```powershell
aws amplify get-domain-association --app-id d2udp4vn8f9zx8 --domain-name hassanouammou.com --region us-east-1 --query 'domainAssociation.{status:domainStatus,subdomains:subDomains}'
```

The local API, public API, retrieved JPEG checksums and frontend state tests were checked during deployment. A real remote capture completed. A genuine held-out Healthy leaf image was imported through AWS, classified Healthy by the S3, and archived byte-for-byte (27,345 bytes). These are integration checks, not a new accuracy measurement. Automated visual browser review was unavailable in this session.

With the S3 available at its current local address, repeat the byte-for-byte photo and prediction comparison with:

```powershell
python AWS_Deployment/verify_potatoiot_cloud.py
```

To intentionally trigger an actual remote action while the circuit is powered:

```powershell
python -u AWS_Deployment/verify_potatoiot_remote.py capture
python -u AWS_Deployment/verify_potatoiot_remote.py import --image path/to/prepared_genuine_image.jpg
```
