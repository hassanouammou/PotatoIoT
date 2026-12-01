// PotatoIoT AWS MQTT publisher. ESP-MQTT/TLS run separately from camera inference.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <ctime>
#include <esp_heap_caps.h>
#include <mqtt_client.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "local/PotatoIoT_aws_credentials.h"

namespace PotatoIoTAws {
static esp_mqtt_client_handle_t client = nullptr;
static String (*snapshotProvider)() = nullptr;
static bool (*photoProvider)() = nullptr;
static void (*commandProvider)(const char*,size_t) = nullptr;
static char* incomingCommand = nullptr;
static size_t commandReceived = 0, commandLength = 0;
static std::atomic<bool> connected{false};
static std::atomic<uint32_t> connections{0}, acknowledged{0}, lastAck{0}, queued{0}, dropped{0};
static bool workerStarted = false;

inline void event(void*, esp_event_base_t, int32_t id, void* data) {
  const auto* message = static_cast<esp_mqtt_event_handle_t>(data);
  if (id == MQTT_EVENT_CONNECTED) {
    connected.store(true); ++connections;
    esp_mqtt_client_subscribe(client,"PotatoIoT/PotatoIoT-S3/commands",1);
    Serial.println("PotatoIoT AWS: MQTT connected; authenticated device PotatoIoT-S3.");
  } else if (id == MQTT_EVENT_DISCONNECTED) {
    connected.store(false);
    free(incomingCommand); incomingCommand=nullptr; commandReceived=commandLength=0;
    Serial.println("PotatoIoT AWS: disconnected; automatic reconnect enabled.");
  } else if (id == MQTT_EVENT_PUBLISHED) {
    ++acknowledged; lastAck.store(millis());
    Serial.printf("PotatoIoT AWS: broker acknowledged message %d.\n", message->msg_id);
  } else if (id == MQTT_EVENT_DATA && commandProvider) {
    // ESP-MQTT delivers large MQTT messages in ordered fragments.
    if (message->current_data_offset == 0) {
      free(incomingCommand); incomingCommand=nullptr; commandReceived=commandLength=0;
      const char* topic="PotatoIoT/PotatoIoT-S3/commands";
      if (message->topic_len != int(strlen(topic)) || memcmp(message->topic,topic,strlen(topic)) ||
          message->total_data_len<=0 || message->total_data_len>85000) return;
      commandLength=message->total_data_len;
      incomingCommand=static_cast<char*>(heap_caps_malloc(commandLength+1,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    }
    if (!incomingCommand) return;
    if (message->current_data_offset != int(commandReceived) || message->data_len<0 || size_t(message->data_len)>commandLength-commandReceived) {
      free(incomingCommand); incomingCommand=nullptr; commandReceived=commandLength=0; return;
    }
    memcpy(incomingCommand+commandReceived,message->data,message->data_len); commandReceived+=message->data_len;
    if (commandReceived==commandLength) {
      incomingCommand[commandLength]=0;
      commandProvider(incomingCommand,commandLength);
      free(incomingCommand); incomingCommand=nullptr; commandReceived=commandLength=0;
    }
  } else if (id == MQTT_EVENT_ERROR && message->error_handle) {
    const auto* error = message->error_handle;
    Serial.printf("PotatoIoT AWS error: type=%d TLS=%d stack=%d verify=%d socket=%d.\n",
        int(error->error_type), error->esp_tls_last_esp_err, error->esp_tls_stack_err,
        error->esp_tls_cert_verify_flags, error->esp_transport_sock_errno);
  }
}

inline String statusJson() {
  const uint32_t acknowledgements = acknowledged.load();
  String json = "{\"configured\":true,\"connected\":" + String(connected.load()?"true":"false");
  json += ",\"queued\":" + String(queued.load()) + ",\"acknowledged\":" + String(acknowledgements);
  json += ",\"dropped\":" + String(dropped.load()) + ",\"connections\":" + String(connections.load());
  json += ",\"last_ack_age_ms\":" + (acknowledgements ? String(uint32_t(millis()-lastAck.load())) : String("null"));
  return json + '}';
}

inline bool enqueue(const char* topic, const String& payload) {
  // A photo may occupy ~82 KiB until acknowledged. Leave room for telemetry
  // alongside it instead of dropping readings merely because a photo is queued.
  if (!connected.load() || esp_mqtt_client_get_outbox_size(client) > 90000) { ++dropped; return false; }
  const int id = esp_mqtt_client_enqueue(client,topic,payload.c_str(),payload.length(),1,1,true);
  if (id < 0) { ++dropped; Serial.printf("PotatoIoT AWS: enqueue failed (%d).\n",id); return false; }
  ++queued; return true;
}

inline bool enqueuePhoto(const char* payload, size_t length) {
  if (!client || !connected.load() || length > 85000 || esp_mqtt_client_get_outbox_size(client) > 4096) return false;
  const int id = esp_mqtt_client_enqueue(client,"PotatoIoT/PotatoIoT-S3/images",payload,length,1,0,true);
  if (id < 0) { Serial.printf("PotatoIoT AWS: photo enqueue failed (%d).\n",id); return false; }
  ++queued;
  Serial.printf("PotatoIoT AWS: photo queued (%u bytes), message %d.\n",unsigned(length),id);
  return true;
}

inline void task(void*) {
  // TLS validates AWS's CA chain, server name and certificate dates; never insecure.
  while (WiFi.status() != WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(500));
  configTime(0,0,"time.aws.com","pool.ntp.org","time.cloudflare.com");
  uint32_t lastClockLog = 0;
  while (time(nullptr) < 1735689600) {
    if (!lastClockLog || uint32_t(millis()-lastClockLog) >= 15000) {
      Serial.println("PotatoIoT AWS: waiting for network time before TLS."); lastClockLog=millis();
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  esp_mqtt_client_config_t config = {};
  config.broker.address.hostname = PotatoIoT_aws_endpoint;
  config.broker.address.port = 8883;
  config.broker.address.transport = MQTT_TRANSPORT_OVER_SSL;
  config.broker.verification.certificate = PotatoIoT_aws_rootCa;
  config.credentials.client_id = PotatoIoT_aws_clientId;
  config.credentials.authentication.certificate = PotatoIoT_aws_certificate;
  config.credentials.authentication.key = PotatoIoT_aws_privateKey;
  config.session.protocol_ver = MQTT_PROTOCOL_V_3_1_1;
  config.session.keepalive = 30;
  config.session.last_will.topic = PotatoIoT_aws_statusTopic;
  config.session.last_will.msg = "{\"device_id\":\"PotatoIoT-S3\",\"online\":false,\"source\":\"broker-last-will\"}";
  config.session.last_will.qos = 1; config.session.last_will.retain = 1;
  config.network.reconnect_timeout_ms = 10000; config.network.timeout_ms = 8000;
  config.task.stack_size = 8192; config.task.priority = 2;
  config.buffer.size = 2048; config.buffer.out_size = 2048; config.outbox.limit = 98304;
  client = esp_mqtt_client_init(&config);
  if (!client) { Serial.println("PotatoIoT AWS: MQTT allocation failed."); vTaskDelete(nullptr); return; }
  if (esp_mqtt_client_register_event(client,static_cast<esp_mqtt_event_id_t>(ESP_EVENT_ANY_ID),event,nullptr) != ESP_OK ||
      esp_mqtt_client_start(client) != ESP_OK) {
    Serial.println("PotatoIoT AWS: MQTT startup failed.");
    esp_mqtt_client_destroy(client); client=nullptr; vTaskDelete(nullptr); return;
  }
  uint32_t reportedConnection=0, lastPublish=0, lastPhotoCheck=0;
  for (;;) {
    const uint32_t generation = connections.load();
    if (connected.load()) {
      if (generation != reportedConnection) {
        const String online = "{\"device_id\":\"PotatoIoT-S3\",\"online\":true,\"timestamp\":" + String(uint32_t(time(nullptr))) + '}';
        if (enqueue(PotatoIoT_aws_statusTopic,online)) reportedConnection=generation;
        lastPublish=0;
      }
      if (!lastPublish || uint32_t(millis()-lastPublish) >= 5000) {
        const String payload = snapshotProvider();
        if (payload.length() && enqueue(PotatoIoT_aws_telemetryTopic,payload))
          Serial.printf("PotatoIoT AWS: real telemetry queued (%u bytes).\n",unsigned(payload.length()));
        lastPublish=millis();
      }
      if (photoProvider && uint32_t(millis()-lastPhotoCheck) >= 2000) {
        photoProvider(); lastPhotoCheck=millis();
      }
    }
    vTaskDelay(pdMS_TO_TICKS(250));
  }
}

inline bool begin(String (*provider)(), bool (*photos)() = nullptr, void (*commands)(const char*,size_t) = nullptr) {
  if (workerStarted) return true;
  snapshotProvider = provider;
  photoProvider = photos;
  commandProvider = commands;
  workerStarted = xTaskCreatePinnedToCore(task,"PotatoIoTAws",8192,nullptr,1,nullptr,0) == pdPASS;
  if (!workerStarted) Serial.println("PotatoIoT AWS: worker allocation failed; local dashboard remains available.");
  return workerStarted;
}
} // namespace PotatoIoTAws
