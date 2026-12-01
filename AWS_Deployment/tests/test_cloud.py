"""Cloud boundary tests; all AWS clients are mocks, never publish test photos."""
import base64
import importlib.util
import json
import os
import sys
import time
import unittest
from decimal import Decimal
from pathlib import Path
from unittest.mock import MagicMock, patch

fake_boto = MagicMock()
with patch.dict(sys.modules, {"boto3": fake_boto, "boto3.dynamodb": MagicMock(), "boto3.dynamodb.conditions": MagicMock()}):
    spec = importlib.util.spec_from_file_location("potatoiot_cloud", Path(__file__).parents[1]/"cloud_handler.py")
    cloud = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(cloud)


class CloudTests(unittest.TestCase):
    def setUp(self):
        self.env=patch.dict(os.environ, {"PHOTO_BUCKET":"private-photos","PHOTO_TABLE":"photos","HISTORY_TABLE":"history","CONTROL_TABLE":"controls","IOT_ENDPOINT":"https://example.test"})
        self.env.start()
        self.addCleanup(self.env.stop)
        cloud.s3=MagicMock()
        cloud.db=MagicMock()

    def event(self):
        return {"device_id":"PotatoIoT-S3","source":"esp32-s3","timestamp":int(time.time()),
                "boot_id":10,"version":2,"sequence":7,"predicted_index":0,
                "probabilities":[0.99609375,0,0],"inference_ms":145.5,
                "jpeg_base64":base64.b64encode(b"\xff\xd8fixture\xff\xd9").decode()}

    def test_exact_photo_and_metadata(self):
        event=self.event()
        result=cloud.photo_handler(event,None)
        put=cloud.s3.put_object.call_args.kwargs
        item=cloud.db.Table.return_value.put_item.call_args.kwargs["Item"]
        self.assertEqual(put["Body"],base64.b64decode(event["jpeg_base64"]))
        self.assertEqual(item["version"],2)
        self.assertEqual(item["probabilities"],[Decimal("0.99609375"),0,0])
        self.assertEqual(item["object_key"],put["Key"])
        self.assertEqual(item["sha256"],put["Metadata"]["sha256"])
        self.assertTrue(result["stored"])

    def test_reject_invalid_device_image_and_scores(self):
        cases=[{"device_id":"other"},{"jpeg_base64":"invalid%%%"},
               {"jpeg_base64":base64.b64encode(b"not a jpeg").decode()},
               {"jpeg_base64":"A"*81924},{"probabilities":[float("nan"),0,1]},
               {"predicted_index":3},{"timestamp":1},{"boot_id":True}]
        for change in cases:
            with self.subTest(change=change):
                with self.assertRaises(ValueError): cloud.photo_handler(self.event()|change,None)
        cloud.s3.put_object.assert_not_called()

    def test_only_public_get_route(self):
        result=cloud.api_handler({"rawPath":"/api/calibrate","requestContext":{"http":{"method":"POST"}}},None)
        self.assertEqual(result["statusCode"],404)
        cloud.db.Table.assert_not_called()

    def test_expired_photos_hidden_and_decimal_preserved(self):
        now=int(time.time())
        history=MagicMock();photos=MagicMock()
        history.query.return_value={"Items":[{"soil":{"percent":None,"raw":Decimal(105)}}]}
        photos.query.return_value={"Items":[{"photo_id":"new","expires_at":now+1000,"object_key":"photos/new.jpg"},
                                            {"photo_id":"old","expires_at":now-1,"object_key":"photos/old.jpg"}]}
        controls=MagicMock();controls.get_item.return_value={}
        cloud.db.Table.side_effect=lambda name:{"history":history,"photos":photos,"controls":controls}[name]
        cloud.s3.generate_presigned_url.return_value="https://example.test/photo"
        result=cloud.api_handler({"rawPath":"/api/dashboard","requestContext":{"http":{"method":"GET"}}},None)
        payload=json.loads(result["body"])
        self.assertIsNone(payload["latest"]["soil"]["percent"])
        self.assertEqual(payload["latest"]["soil"]["raw"],105)
        self.assertEqual(len(payload["photos"]),1)
        self.assertEqual(payload["photos"][0]["url"],"https://example.test/photo")

    def test_remote_actions_reject_offline_and_bad_jpeg(self):
        cloud.db.Table.return_value.query.return_value={"Items":[]}
        event={"rawPath":"/api/capture","requestContext":{"http":{"method":"POST"}}}
        self.assertEqual(cloud.api_handler(event,None)["statusCode"],503)
        cloud.db.Table.return_value.query.return_value={"Items":[{"received_at_ms":int(time.time()*1000),"camera_ready":True}]}
        event["rawPath"]="/api/import";event["body"]='{"jpeg_base64":"not jpeg"}'
        self.assertEqual(cloud.api_handler(event,None)["statusCode"],400)
        cloud.db.Table.return_value.put_item.assert_not_called()

    def test_remote_capture_has_expiry_and_no_photo_payload(self):
        cloud.db.Table.return_value.query.return_value={"Items":[{"received_at_ms":int(time.time()*1000),"camera_ready":True}]}
        result=cloud.api_handler({"rawPath":"/api/capture","requestContext":{"http":{"method":"POST"}}},None)
        self.assertEqual(result["statusCode"],202)
        command=json.loads(fake_boto.client.return_value.publish.call_args.kwargs["payload"])
        self.assertEqual(command["action"],"capture")
        self.assertEqual(command["expires_at"]-command["issued_at"],60)
        self.assertNotIn("jpeg_base64",command)


if __name__=="__main__": unittest.main()
