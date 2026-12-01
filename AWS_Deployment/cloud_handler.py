"""PotatoIoT Lambda handlers: authenticated IoT photo ingestion and public reads."""
import base64
import hashlib
import json
import math
import os
import time
import uuid
from decimal import Decimal

import boto3
from boto3.dynamodb.conditions import Key

DEVICE = "PotatoIoT-S3"
CLASSES = ["Healthy", "Early_Blight", "Late_Blight"]
db = boto3.resource("dynamodb")
s3 = boto3.client("s3", config=boto3.session.Config(signature_version="s3v4"))


def number(value):
    if isinstance(value, Decimal):
        return int(value) if value == int(value) else float(value)
    raise TypeError(type(value).__name__)


def photo_handler(event, context):
    if event.get("device_id") != DEVICE or event.get("source") != "esp32-s3":
        raise ValueError("Invalid device source")
    for field in ("timestamp", "boot_id", "version", "sequence", "predicted_index"):
        if type(event.get(field)) is not int or event[field] < 0:
            raise ValueError("Invalid " + field)
    if abs(time.time() - event["timestamp"]) > 86400:
        raise ValueError("Photo timestamp is outside the ingestion window")
    probabilities = event.get("probabilities")
    if (not isinstance(probabilities, list) or len(probabilities) != 3
            or any(type(p) not in (int, float) or not math.isfinite(p) or not 0 <= p <= 1 for p in probabilities)
            or event["predicted_index"] not in range(3)):
        raise ValueError("Invalid prediction")
    encoded = event.get("jpeg_base64", "")
    if not isinstance(encoded, str) or len(encoded) > 81920:
        raise ValueError("JPEG exceeds 60 KiB")
    jpeg = base64.b64decode(encoded, validate=True)
    if not 4 <= len(jpeg) <= 61440 or not jpeg.startswith(b"\xff\xd8") or not jpeg.endswith(b"\xff\xd9"):
        raise ValueError("Invalid JPEG framing")
    photo_id = f'{event["timestamp"]:010d}-{event["boot_id"]:010d}-{event["version"]:010d}'
    key = f"photos/{DEVICE}/{photo_id}.jpg"
    digest = hashlib.sha256(jpeg).hexdigest()
    s3.put_object(Bucket=os.environ["PHOTO_BUCKET"], Key=key, Body=jpeg,
                  ContentType="image/jpeg", CacheControl="private, max-age=300",
                  Metadata={"sha256": digest, "boot-id": str(event["boot_id"]), "version": str(event["version"])})
    now = int(time.time())
    item = {field: event[field] for field in ("device_id", "boot_id", "version", "sequence", "timestamp", "predicted_index", "probabilities")}
    item.update(photo_id=photo_id, object_key=key, received_at_ms=int(time.time()*1000),
                expires_at=now+30*86400, jpeg_bytes=len(jpeg), sha256=digest,
                image_source=event.get("image_source", "camera"),
                inference_ms=event.get("inference_ms", 0), classes=CLASSES,
                remote_request_id=event.get("remote_request_id", ""))
    db.Table(os.environ["PHOTO_TABLE"]).put_item(Item=json.loads(json.dumps(item), parse_float=Decimal))
    print(json.dumps({"device": DEVICE, "photo_id": photo_id, "bytes": len(jpeg), "sha256": digest}))
    return {"stored": True, "photo_id": photo_id}


def reply(status, body):
    return {"statusCode": status, "headers": {"Content-Type": "application/json", "Cache-Control": "no-store",
            "X-Content-Type-Options": "nosniff"}, "body": json.dumps(body, default=number, allow_nan=False)}


def action_handler(event, action):
    now=int(time.time())
    records=db.Table(os.environ["HISTORY_TABLE"]).query(
        KeyConditionExpression=Key("device_id").eq(DEVICE),ScanIndexForward=False,Limit=1)["Items"]
    latest=records[0] if records else None
    if not latest or time.time()*1000-int(latest["received_at_ms"])>=20000:
        return reply(503,{"error":"Circuit hors ligne. Les résultats enregistrés restent disponibles."})
    if action=="capture" and latest.get("camera_ready") is not True:
        return reply(503,{"error":"Caméra indisponible. Vérifiez son alimentation."})
    remote=latest.get("remote_action",{})
    if remote.get("state") in ("queued","running") and now-int(remote.get("issued_at",0))<60:
        return reply(409,{"error":"Une action est déjà en cours sur le S3."})
    command={"request_id":uuid.uuid4().hex,"action":action,"issued_at":now,"expires_at":now+60}
    if action=="import":
        try:
            body=event.get("body","")
            if event.get("isBase64Encoded"): body=base64.b64decode(body,validate=True).decode()
            if len(body)>85000: raise ValueError("Too large")
            encoded=json.loads(body)["jpeg_base64"]
            if not isinstance(encoded,str) or len(encoded)>81920: raise ValueError("Too large")
            jpeg=base64.b64decode(encoded,validate=True)
            if not 4<=len(jpeg)<=61440 or not jpeg.startswith(b"\xff\xd8") or not jpeg.endswith(b"\xff\xd9"): raise ValueError("Invalid JPEG")
        except (ValueError,KeyError,TypeError):
            return reply(400,{"error":"Choisissez une image JPEG préparée de 60 Kio maximum."})
        command["jpeg_base64"]=encoded
    try:
        db.Table(os.environ["CONTROL_TABLE"]).put_item(Item={
            "device_id":DEVICE,"request_id":command["request_id"],"action":action,
            "issued_at":now,"lock_until":now+10,"expires_at":now+86400},
            ConditionExpression="attribute_not_exists(device_id) OR lock_until <= :now",
            ExpressionAttributeValues={":now":now})
    except Exception as error:
        if getattr(error,"response",{}).get("Error",{}).get("Code")=="ConditionalCheckFailedException":
            return reply(429,{"error":"Patientez dix secondes entre deux demandes."})
        raise
    boto3.client("iot-data",endpoint_url=os.environ["IOT_ENDPOINT"]).publish(
        topic=f"PotatoIoT/{DEVICE}/commands",qos=1,payload=json.dumps(command,separators=(",",":")).encode())
    return reply(202,{"request_id":command["request_id"],"action":action,"issued_at":now})


def api_handler(event, context):
    method=event.get("requestContext",{}).get("http",{}).get("method")
    path=event.get("rawPath")
    if method=="POST" and path in ("/api/capture","/api/import"):
        return action_handler(event,path.rsplit("/",1)[-1])
    if method!="GET" or path!="/api/dashboard":
        return reply(404,{"error":"Not found"})
    now = int(time.time()*1000)
    history = db.Table(os.environ["HISTORY_TABLE"]).query(
        KeyConditionExpression=Key("device_id").eq(DEVICE) & Key("received_at_ms").gt(now-30*86400000),
        ScanIndexForward=False, Limit=120)["Items"]
    photos = db.Table(os.environ["PHOTO_TABLE"]).query(
        KeyConditionExpression=Key("device_id").eq(DEVICE), ScanIndexForward=False, Limit=20)["Items"]
    photos = [p for p in photos if int(p.get("expires_at", 0))*1000 > now]
    # Only the latest photo needs a short-lived URL; all predictions keep their own photo identity.
    if photos:
        photos[0]["url"] = s3.generate_presigned_url("get_object", Params={
            "Bucket": os.environ["PHOTO_BUCKET"], "Key": photos[0]["object_key"]}, ExpiresIn=900)
    request=db.Table(os.environ["CONTROL_TABLE"]).get_item(Key={"device_id":DEVICE},ConsistentRead=True).get("Item")
    payload = {"server_time_ms": now, "latest": history[0] if history else None,
               "history": list(reversed(history)), "photos": photos, "classes": CLASSES,"last_request":request}
    return reply(200,payload)
