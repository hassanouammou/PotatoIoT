"""Build a self-contained CloudFormation template from readable Lambda source."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def build():
    sub = lambda value: {"Fn::Sub": value}
    ref = lambda value: {"Ref": value}
    arn = lambda value: {"Fn::GetAtt": [value, "Arn"]}
    resources = {}
    resources["Photos"] = {"Type": "AWS::S3::Bucket", "DeletionPolicy": "Retain", "UpdateReplacePolicy": "Retain", "Properties": {
        "BucketName": sub("potatoiot-photos-${AWS::AccountId}-${AWS::Region}"),
        "PublicAccessBlockConfiguration": {k: True for k in ("BlockPublicAcls", "IgnorePublicAcls", "BlockPublicPolicy", "RestrictPublicBuckets")},
        "OwnershipControls": {"Rules": [{"ObjectOwnership": "BucketOwnerEnforced"}]},
        "BucketEncryption": {"ServerSideEncryptionConfiguration": [{"ServerSideEncryptionByDefault": {"SSEAlgorithm": "AES256"}}]},
        "LifecycleConfiguration": {"Rules": [{"Id": "PotatoIoT30Days", "Status": "Enabled", "ExpirationInDays": 30}]}}}
    resources["PhotosPolicy"] = {"Type": "AWS::S3::BucketPolicy", "Properties": {"Bucket": ref("Photos"), "PolicyDocument": {
        "Version": "2012-10-17", "Statement": [{"Effect": "Deny", "Principal": "*", "Action": "s3:*",
        "Resource": [arn("Photos"), sub("${Photos.Arn}/*")], "Condition": {"Bool": {"aws:SecureTransport": "false"}}}]}}}
    resources["PhotoIndex"] = {"Type": "AWS::DynamoDB::Table", "DeletionPolicy": "Retain", "UpdateReplacePolicy": "Retain", "Properties": {
        "TableName": "PotatoIoT-Photos", "BillingMode": "PAY_PER_REQUEST",
        "AttributeDefinitions": [{"AttributeName": "device_id", "AttributeType": "S"}, {"AttributeName": "photo_id", "AttributeType": "S"}],
        "KeySchema": [{"AttributeName": "device_id", "KeyType": "HASH"}, {"AttributeName": "photo_id", "KeyType": "RANGE"}],
        "TimeToLiveSpecification": {"AttributeName": "expires_at", "Enabled": True}}}
    resources["Controls"] = {"Type":"AWS::DynamoDB::Table","Properties":{
        "TableName":"PotatoIoT-Controls","BillingMode":"PAY_PER_REQUEST",
        "AttributeDefinitions":[{"AttributeName":"device_id","AttributeType":"S"}],
        "KeySchema":[{"AttributeName":"device_id","KeyType":"HASH"}],
        "TimeToLiveSpecification":{"AttributeName":"expires_at","Enabled":True}}}
    endpoint=json.loads((ROOT/"PotatoIoT_config.json").read_text())["endpoint"]
    source = (ROOT / "cloud_handler.py").read_text(encoding="utf-8")
    for name, handler, statements in [
        ("Photo", "photo_handler", [
            {"Effect": "Allow", "Action": "s3:PutObject", "Resource": sub("${Photos.Arn}/photos/PotatoIoT-S3/*")},
            {"Effect": "Allow", "Action": "dynamodb:PutItem", "Resource": arn("PhotoIndex")}]),
        ("Api", "api_handler", [
            {"Effect":"Allow","Action":["dynamodb:GetItem","dynamodb:PutItem"],"Resource":arn("Controls")},
            {"Effect":"Allow","Action":"iot:Publish","Resource":sub("arn:${AWS::Partition}:iot:${AWS::Region}:${AWS::AccountId}:topic/PotatoIoT/PotatoIoT-S3/commands")},
            {"Effect": "Allow", "Action": "s3:GetObject", "Resource": sub("${Photos.Arn}/photos/PotatoIoT-S3/*")},
            {"Effect": "Allow", "Action": "dynamodb:Query", "Resource": [arn("PhotoIndex"), sub("arn:${AWS::Partition}:dynamodb:${AWS::Region}:${AWS::AccountId}:table/PotatoIoT-Telemetry")]}])]:
        function_name = f"PotatoIoT-{name}"
        resources[name+"Log"] = {"Type": "AWS::Logs::LogGroup", "Properties": {"LogGroupName": "/aws/lambda/"+function_name, "RetentionInDays": 7}}
        statements.append({"Effect": "Allow", "Action": ["logs:CreateLogStream", "logs:PutLogEvents"], "Resource": sub(f"arn:${{AWS::Partition}}:logs:${{AWS::Region}}:${{AWS::AccountId}}:log-group:/aws/lambda/{function_name}:*")})
        resources[name+"Role"] = {"Type": "AWS::IAM::Role", "Properties": {
            "AssumeRolePolicyDocument": {"Version": "2012-10-17", "Statement": [{"Effect": "Allow", "Principal": {"Service": "lambda.amazonaws.com"}, "Action": "sts:AssumeRole"}]},
            "Policies": [{"PolicyName": "PotatoIoT"+name, "PolicyDocument": {"Version": "2012-10-17", "Statement": statements}}]}}
        resources[name+"Function"] = {"Type": "AWS::Lambda::Function", "DependsOn": name+"Log", "Properties": {
            "FunctionName": function_name, "Runtime": "python3.13", "Handler": "index."+handler,
            "Role": arn(name+"Role"), "Timeout": 15, "MemorySize": 256,
            "Code": {"ZipFile": source}, "Environment": {"Variables": {"PHOTO_BUCKET": ref("Photos"), "PHOTO_TABLE": ref("PhotoIndex"), "HISTORY_TABLE": "PotatoIoT-Telemetry","CONTROL_TABLE":ref("Controls"),"IOT_ENDPOINT":"https://"+endpoint}}}}
    resources["PhotoPermission"] = {"Type": "AWS::Lambda::Permission", "Properties": {"Action": "lambda:InvokeFunction", "FunctionName": ref("PhotoFunction"), "Principal": "iot.amazonaws.com", "SourceAccount": ref("AWS::AccountId"), "SourceArn": sub("arn:${AWS::Partition}:iot:${AWS::Region}:${AWS::AccountId}:rule/PotatoIoT_Photos")}}
    resources["PhotoRule"] = {"Type": "AWS::IoT::TopicRule", "DependsOn": "PhotoPermission", "Properties": {"RuleName": "PotatoIoT_Photos", "TopicRulePayload": {
        "AwsIotSqlVersion": "2016-03-23", "Sql": "SELECT * FROM 'PotatoIoT/PotatoIoT-S3/images' WHERE device_id = 'PotatoIoT-S3' AND source = 'esp32-s3'", "RuleDisabled": False,
        "Actions": [{"Lambda": {"FunctionArn": arn("PhotoFunction")}}]}}}
    resources["Api"] = {"Type": "AWS::ApiGatewayV2::Api", "Properties": {"Name": "PotatoIoT-PublicRead", "ProtocolType": "HTTP",
        "CorsConfiguration": {"AllowOrigins": ["*"], "AllowMethods": ["GET","POST"],"AllowHeaders":["content-type"], "MaxAge": 300}}}
    resources["ApiIntegration"] = {"Type": "AWS::ApiGatewayV2::Integration", "Properties": {"ApiId": ref("Api"), "IntegrationType": "AWS_PROXY", "IntegrationUri": arn("ApiFunction"), "PayloadFormatVersion": "2.0"}}
    resources["ApiRoute"] = {"Type": "AWS::ApiGatewayV2::Route", "Properties": {"ApiId": ref("Api"), "RouteKey": "GET /api/dashboard", "AuthorizationType": "NONE", "Target": {"Fn::Join": ["/", ["integrations", ref("ApiIntegration")]]}}}
    for action in ("capture","import"):
        resources[action.title()+"Route"]={"Type":"AWS::ApiGatewayV2::Route","Properties":{
            "ApiId":ref("Api"),"RouteKey":"POST /api/"+action,"AuthorizationType":"NONE",
            "Target":{"Fn::Join":["/",["integrations",ref("ApiIntegration")]]}}}
        resources[action.title()+"Permission"]={"Type":"AWS::Lambda::Permission","Properties":{
            "Action":"lambda:InvokeFunction","FunctionName":ref("ApiFunction"),"Principal":"apigateway.amazonaws.com",
            "SourceArn":sub("arn:${AWS::Partition}:execute-api:${AWS::Region}:${AWS::AccountId}:${Api}/*/POST/api/"+action)}}
    resources["ApiStage"] = {"Type": "AWS::ApiGatewayV2::Stage", "Properties": {"ApiId": ref("Api"), "StageName": "$default", "AutoDeploy": True, "DefaultRouteSettings": {"ThrottlingBurstLimit": 10, "ThrottlingRateLimit": 5}}}
    resources["ApiPermission"] = {"Type": "AWS::Lambda::Permission", "Properties": {"Action": "lambda:InvokeFunction", "FunctionName": ref("ApiFunction"), "Principal": "apigateway.amazonaws.com", "SourceArn": sub("arn:${AWS::Partition}:execute-api:${AWS::Region}:${AWS::AccountId}:${Api}/*/GET/api/dashboard")}}
    return {"AWSTemplateFormatVersion": "2010-09-09", "Description": "PotatoIoT private photos and public read-only dashboard API", "Resources": resources, "Outputs": {
        "ApiUrl": {"Value": sub("https://${Api}.execute-api.${AWS::Region}.${AWS::URLSuffix}/api/dashboard")}, "PhotoBucket": {"Value": ref("Photos")}}}


if __name__ == "__main__":
    target = ROOT / "local" / "PotatoIoT_cloud.template.json"
    target.parent.mkdir(exist_ok=True)
    target.write_text(json.dumps(build(), indent=2), encoding="utf-8")
    print("PotatoIoT cloud template generated:", target)
