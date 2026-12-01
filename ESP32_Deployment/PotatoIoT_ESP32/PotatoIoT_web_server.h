// PotatoIoT local dashboard and camera JPEG uploads. Inference runs on core 1.
#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <nvs.h>
#include <mbedtls/base64.h>
#include <cJSON.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include "PotatoIoT_dashboard_state.h"
#include "PotatoIoT_web_page.h"
#include "PotatoIoT_wifi_config.h"
#include "../../AWS_Deployment/PotatoIoT_mqtt.h"

namespace PotatoIoTWeb {
static constexpr size_t maxJpegBytes = 60 * 1024;
static SemaphoreHandle_t mutex = nullptr;
static DashboardState* state = nullptr;
static uint8_t* publishedJpeg = nullptr;
static uint8_t* sendingJpeg = nullptr;
static WebServer server(80);
static uint32_t bootId = 0;
static const char* const* classes = nullptr;
static bool started = false;
static ActionInbox* inbox = nullptr;
static uint32_t lastCameraSeen = 0;
static bool cameraSeen = false;
static bool cameraHasResult = false;
static uint32_t cameraResultMs = 0;
static bool uploadOwnsSlot = false;
static unsigned uploadFiles = 0;
static int uploadError = 0;
static bool pendingIsCamera = false;
static uint32_t pendingSequence = 0, pendingCrc = 0;
static SoilState soil;
static uint32_t lastSoilRead = 0;
static uint32_t classCounts[3] = {};
static double totalInferenceMs = 0;
static uint32_t inferenceCount = 0;
static bool calibrationSaved = true;
static char remoteRequestId[37] = {}, remoteState[16] = "idle", remoteMessage[100] = {}, photoRemoteId[37] = {};
static uint32_t remoteInboxId = 0, remoteIssued = 0, remoteStarted = 0;
static bool remotePending = false;
inline void noCache();
inline bool cameraOnline();

inline void cloudCommand(const char* text, size_t length) {
  cJSON* command=cJSON_ParseWithLength(text,length);
  if (!command) return;
  const cJSON* id=cJSON_GetObjectItemCaseSensitive(command,"request_id");
  const cJSON* action=cJSON_GetObjectItemCaseSensitive(command,"action");
  const cJSON* expires=cJSON_GetObjectItemCaseSensitive(command,"expires_at");
  const cJSON* issued=cJSON_GetObjectItemCaseSensitive(command,"issued_at");
  if (!cJSON_IsString(id) || strlen(id->valuestring)!=32 || !cJSON_IsString(action) ||
      !cJSON_IsNumber(expires) || !cJSON_IsNumber(issued) || expires->valuedouble<time(nullptr) ||
      expires->valuedouble>time(nullptr)+120) { cJSON_Delete(command); return; }
  for (const char* p=id->valuestring;*p;++p) if (!isxdigit(static_cast<unsigned char>(*p))) { cJSON_Delete(command); return; }
  const bool capture=strcmp(action->valuestring,"capture")==0, imported=strcmp(action->valuestring,"import")==0;
  if (!capture && !imported) { cJSON_Delete(command); return; }
  uint8_t* decoded=nullptr; size_t decodedLength=0;
  if (imported) {
    const cJSON* image=cJSON_GetObjectItemCaseSensitive(command,"jpeg_base64");
    if (cJSON_IsString(image) && strlen(image->valuestring)<=81920) {
      decoded=static_cast<uint8_t*>(heap_caps_malloc(maxJpegBytes,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
      if (decoded && (mbedtls_base64_decode(decoded,maxJpegBytes,&decodedLength,
          reinterpret_cast<const unsigned char*>(image->valuestring),strlen(image->valuestring))!=0 ||
          decodedLength<4 || decoded[0]!=0xff || decoded[1]!=0xd8 || decoded[decodedLength-2]!=0xff || decoded[decodedLength-1]!=0xd9)) decodedLength=0;
    }
  }
  xSemaphoreTake(mutex,portMAX_DELAY);
  if (strcmp(remoteRequestId,id->valuestring)==0) { xSemaphoreGive(mutex); free(decoded); cJSON_Delete(command); return; }
  // Never replace an active action with another remote request.
  if (remotePending) { xSemaphoreGive(mutex); free(decoded); cJSON_Delete(command); return; }
  strlcpy(remoteRequestId,id->valuestring,sizeof(remoteRequestId)); remoteIssued=uint32_t(issued->valuedouble);
  strlcpy(remoteState,"error",sizeof(remoteState)); strlcpy(remoteMessage,"S3 busy; retry after the current action.",sizeof(remoteMessage));
  const bool available=!inbox->busy() && state->snapshot.activity!=Activity::Receiving && state->snapshot.activity!=Activity::Analyzing;
  bool accepted=false;
  if (capture && !cameraOnline()) strlcpy(remoteMessage,"Camera unavailable.",sizeof(remoteMessage));
  else if (imported && !decodedLength) strlcpy(remoteMessage,"Invalid JPEG import.",sizeof(remoteMessage));
  else if (available) {
    if (capture) accepted=inbox->queueCapture(millis());
    else if (inbox->beginUpload(millis())) {
      accepted=inbox->append(decoded,decodedLength) && inbox->finishUpload();
      if (accepted) { pendingIsCamera=false;pendingSequence=pendingCrc=0; }
      else inbox->clear();
    }
  }
  if (accepted) { remotePending=true;remoteInboxId=inbox->id;remoteStarted=millis();strlcpy(remoteState,"queued",sizeof(remoteState));remoteMessage[0]=0; }
  xSemaphoreGive(mutex);
  Serial.printf("PotatoIoT AWS command: %s %s -> %s.\n",id->valuestring,action->valuestring,accepted?"queued":"rejected");
  free(decoded);cJSON_Delete(command);
}

// Called only by the AWS worker. Copy a matching photo/result under the lock,
// then encode in PSRAM and transmit without blocking inference or local HTTP.
inline bool cloudPhoto() {
  static uint32_t uploadedVersion = 0;
  xSemaphoreTake(mutex, portMAX_DELAY);
  const bool pending = state->snapshot.hasResult && state->snapshot.version != uploadedVersion;
  xSemaphoreGive(mutex);
  if (!pending) return false;
  auto* jpeg = static_cast<uint8_t*>(heap_caps_malloc(maxJpegBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!jpeg) return false;
  xSemaphoreTake(mutex, portMAX_DELAY);
  const Snapshot snap = state->snapshot;
  char requestId[37]; strlcpy(requestId,photoRemoteId,sizeof(requestId));
  size_t length = 0;
  const bool copied = state->copyPhoto(snap.version,jpeg,maxJpegBytes,length);
  xSemaphoreGive(mutex);
  if (!copied) { free(jpeg); return false; }
  String prefix; prefix.reserve(600);
  prefix = "{\"device_id\":\"PotatoIoT-S3\",\"source\":\"esp32-s3\",\"timestamp\":";
  prefix += String(uint32_t(time(nullptr))-uint32_t(millis()-snap.updatedMs)/1000);
  prefix += ",\"boot_id\":" + String(bootId) + ",\"version\":" + String(snap.version);
  prefix += ",\"sequence\":" + String(snap.sequence) + ",\"image_source\":\"" + String(snap.imported?"import":"camera") + '"';
  prefix += ",\"remote_request_id\":\"" + String(requestId) + '"';
  prefix += ",\"predicted_index\":" + String(snap.predicted) + ",\"inference_ms\":" + String(snap.inferenceMs,3);
  prefix += ",\"probabilities\":[";
  for(int i=0;i<3;++i) { if(i) prefix+=','; prefix+=String(snap.probabilities[i],8); }
  prefix += "],\"jpeg_base64\":\"";
  const size_t capacity = prefix.length()+4*((length+2)/3)+4;
  auto* payload = static_cast<unsigned char*>(heap_caps_malloc(capacity,MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!payload) { free(jpeg); return false; }
  memcpy(payload,prefix.c_str(),prefix.length());
  size_t encoded = 0;
  const int status = mbedtls_base64_encode(payload+prefix.length(),capacity-prefix.length(),&encoded,jpeg,length);
  free(jpeg);
  bool sent = false;
  if (status == 0) {
    const size_t end = prefix.length()+encoded;
    payload[end]='"'; payload[end+1]='}'; payload[end+2]=0;
    sent = PotatoIoTAws::enqueuePhoto(reinterpret_cast<const char*>(payload),end+2);
  }
  free(payload);
  if (sent) uploadedVersion=snap.version;
  return sent;
}

inline String cloudSnapshot() {
  xSemaphoreTake(mutex, portMAX_DELAY);
  const SoilState sensor = soil;
  const Snapshot result = state->snapshot;
  const bool cameraReady=cameraOnline();
  const String requestId=remoteRequestId, requestState=remoteState, requestMessage=remoteMessage;
  const uint32_t requestIssued=remoteIssued;
  xSemaphoreGive(mutex);
  const uint32_t now = millis();
  String json; json.reserve(1100);
  json = "{\"schema_version\":1,\"device_id\":\"PotatoIoT-S3\",\"source\":\"esp32-s3\",\"timestamp\":" + String(uint32_t(time(nullptr)));
  json += ",\"boot_id\":" + String(bootId) + ",\"uptime_ms\":" + String(now);
  json += ",\"camera_ready\":" + String(cameraReady?"true":"false");
  json += ",\"remote_action\":{\"request_id\":\"" + requestId + "\",\"state\":\"" + requestState;
  json += "\",\"message\":\"" + requestMessage + "\",\"issued_at\":" + String(requestIssued) + '}';
  json += ",\"soil\":{\"available\":" + String(sensor.samples ? "true":"false");
  json += ",\"raw\":" + (sensor.samples ? String(sensor.raw):String("null"));
  json += ",\"digital\":" + (sensor.samples ? String(sensor.digital):String("null"));
  json += ",\"samples\":" + String(sensor.samples);
  json += ",\"age_ms\":" + (sensor.samples ? String(uint32_t(now-sensor.updated)):String("null"));
  json += ",\"calibrated\":" + String(sensor.calibrated()?"true":"false");
  json += ",\"percent\":" + (sensor.samples && sensor.calibrated() ? String(sensor.percent(sensor.raw),1):String("null")) + '}';
  json += ",\"vision\":{\"has_result\":" + String(result.hasResult?"true":"false");
  json += ",\"version\":" + String(result.version) + ",\"sequence\":" + String(result.sequence);
  json += ",\"source\":\"" + String(result.imported?"import":"camera") + '"';
  json += ",\"class\":" + (result.hasResult ? String('"')+classes[result.predicted]+'"':String("null"));
  json += ",\"predicted_index\":" + (result.hasResult ? String(result.predicted):String("null"));
  json += ",\"confidence\":" + (result.hasResult ? String(result.probabilities[result.predicted],8):String("null"));
  json += ",\"probabilities\":[";
  for (int i=0;i<3;++i) { if(i) json+=','; json += String(result.probabilities[i],8); }
  json += "],\"inference_ms\":" + String(result.inferenceMs,3);
  json += ",\"age_ms\":" + (result.hasResult ? String(uint32_t(now-result.updatedMs)):String("null"));
  json += ",\"accepted\":" + String(result.accepted) + ",\"rejected\":" + String(result.rejected) + '}';
  json += ",\"system\":{\"wifi_rssi\":" + String(WiFi.RSSI()) + ",\"free_heap\":" + String(ESP.getFreeHeap());
  json += ",\"free_psram\":" + String(ESP.getFreePsram()) + "}}";
  return json;
}

inline void readSoil() {
  const uint32_t now = millis();
  if (soil.samples && uint32_t(now-lastSoilRead) < 1000) return;
  lastSoilRead = now;
  uint32_t sum = 0;
  for (int i=0; i<8; ++i) sum += analogRead(4);
  const int raw = int((sum+4)/8), level = digitalRead(5);
  xSemaphoreTake(mutex, portMAX_DELAY); soil.sample(raw, level, now); xSemaphoreGive(mutex);
}

inline void soilCalibrationHandler() {
  const String point = server.arg("point");
  if (point != "dry" && point != "wet" && point != "reset") {
    noCache(); server.send(400,"application/json","{\"error\":\"Choisir dry, wet ou reset.\"}"); return;
  }
  xSemaphoreTake(mutex, portMAX_DELAY);
  const bool fresh = soil.samples && uint32_t(millis()-soil.updated) < 5000;
  if (point == "reset") soil.dry = soil.wet = -1;
  else if (fresh) { if (point == "dry") soil.dry = soil.raw; else soil.wet = soil.raw; }
  const int dry = soil.dry, wet = soil.wet;
  xSemaphoreGive(mutex);
  if (point != "reset" && !fresh) {
    noCache(); server.send(409,"application/json","{\"error\":\"Mesure du capteur indisponible.\"}"); return;
  }
  nvs_handle_t handle;
  bool saved = nvs_open("PotatoIoT_soil", NVS_READWRITE, &handle) == ESP_OK;
  if (saved) {
    saved = nvs_set_i32(handle,"dry",dry) == ESP_OK && nvs_set_i32(handle,"wet",wet) == ESP_OK && nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
  }
  xSemaphoreTake(mutex, portMAX_DELAY); calibrationSaved = saved; xSemaphoreGive(mutex);
  noCache(); server.send(200,"application/json", saved ? "{\"saved\":true}" : "{\"saved\":false}");
}
inline bool cameraOnline() { return cameraSeen && uint32_t(millis() - lastCameraSeen) < 45000; }

inline void cameraPollHandler() {
  uint32_t request = 0;
  xSemaphoreTake(mutex, portMAX_DELAY);
  cameraSeen = true; lastCameraSeen = millis();
  if (inbox->takeCapture(millis(), request))
    state->activity(Activity::Capturing, state->snapshot.accepted, state->snapshot.rejected);
  else if (inbox->phase == ActionInbox::Phase::CaptureWaiting) request = inbox->id;
  xSemaphoreGive(mutex);
  noCache(); server.send(200, "text/plain", String(request));
}

inline String quote(const char* text) {
  String value = "\"";
  for (const uint8_t* p = reinterpret_cast<const uint8_t*>(text); *p; ++p) {
    if (*p == '"' || *p == '\\') { value += '\\'; value += char(*p); }
    else if (*p < 32) { char escaped[7]; snprintf(escaped, sizeof(escaped), "\\u%04x", *p); value += escaped; }
    else value += char(*p);
  }
  return value + '"';
}
inline const char* activityName(Activity activity) {
  switch (activity) {
    case Activity::Capturing: return "capturing";
    case Activity::Receiving: return "receiving";
    case Activity::Analyzing: return "analyzing";
    case Activity::Ready: return "ready";
    case Activity::Error: return "error";
    default: return "waiting";
  }
}
inline void noCache() {
  server.sendHeader("Cache-Control", "no-store, max-age=0");
  server.sendHeader("X-Content-Type-Options", "nosniff");
}
inline void statusHandler() {
  xSemaphoreTake(mutex, portMAX_DELAY);
  const Snapshot snap = state->snapshot;
  const bool actionBusy = inbox->busy(), cameraReady = cameraOnline();
  const bool hasCameraAge = cameraHasResult;
  const uint32_t cameraAge = millis() - cameraResultMs;
  const SoilState sensor = soil;
  const bool saved = calibrationSaved;
  const uint32_t counts[3] = {classCounts[0],classCounts[1],classCounts[2]};
  const uint32_t analyses = inferenceCount;
  const double averageInference = analyses ? totalInferenceMs / analyses : 0;
  xSemaphoreGive(mutex);
  const uint32_t now = millis();
  String json; json.reserve(3400);
  json += "{\"boot_id\":" + String(bootId) + ",\"has_result\":" + (snap.hasResult ? "true" : "false");
  json += ",\"status\":" + quote(activityName(snap.activity)) + ",\"message\":" + quote(snap.message);
  json += ",\"action_busy\":" + String(actionBusy ? "true" : "false");
  json += ",\"camera_ready\":" + String(cameraReady ? "true" : "false");
  json += ",\"source\":" + quote(snap.imported ? "import" : "camera");
  json += ",\"camera_age_ms\":" + (hasCameraAge ? String(cameraAge) : String("null"));
  json += ",\"version\":" + String(snap.version) + ",\"sequence\":" + String(snap.sequence);
  json += ",\"age_ms\":" + (snap.hasResult ? String(uint32_t(millis() - snap.updatedMs)) : String("null"));
  json += ",\"accepted\":" + String(snap.accepted) + ",\"rejected\":" + String(snap.rejected);
  json += ",\"inference_ms\":" + String(snap.inferenceMs, 3) + ",\"total_ms\":" + String(snap.totalMs, 3);
  json += ",\"predicted_index\":" + String(snap.predicted) + ",\"classes\":[";
  for (int i = 0; i < 3; ++i) { if (i) json += ','; json += quote(classes[i]); }
  json += "],\"probabilities\":[";
  for (int i = 0; i < 3; ++i) { if (i) json += ','; json += String(snap.probabilities[i], 8); }
  json += "],\"uptime_ms\":" + String(now) + ",\"wifi_rssi\":" + String(WiFi.RSSI());
  json += ",\"free_heap\":" + String(ESP.getFreeHeap()) + ",\"free_psram\":" + String(ESP.getFreePsram());
  json += ",\"analysis_count\":" + String(analyses) + ",\"average_inference_ms\":" + String(averageInference,3);
  json += ",\"class_counts\":[" + String(counts[0]) + ',' + String(counts[1]) + ',' + String(counts[2]) + ']';
  json += ",\"soil\":{\"available\":" + String(sensor.samples ? "true" : "false");
  json += ",\"raw\":" + String(sensor.raw) + ",\"digital\":" + String(sensor.digital);
  json += ",\"age_ms\":" + (sensor.samples ? String(uint32_t(now-sensor.updated)) : String("null"));
  json += ",\"samples\":" + String(sensor.samples) + ",\"calibrated\":" + String(sensor.calibrated() ? "true" : "false");
  json += ",\"percent\":" + (sensor.calibrated() && sensor.samples ? String(sensor.percent(sensor.raw),1) : String("null"));
  json += ",\"dry\":" + String(sensor.dry) + ",\"wet\":" + String(sensor.wet) + ",\"saved\":" + String(saved ? "true" : "false");
  json += ",\"history\":[";
  for (size_t i=0;i<sensor.count;++i) {
    const SoilPoint p = sensor.point(i);
    if (i) json += ',';
    json += '[' + String(uint32_t(now-p.ms)) + ',' + String(p.raw) + ']';
  }
  json += "]},\"aws\":" + PotatoIoTAws::statusJson() + '}';
  noCache(); server.send(200, "application/json; charset=utf-8", json);
}
inline bool parseU32(const String& text, uint32_t& result) {
  if (text.isEmpty() || text.length() > 10) return false;
  uint64_t parsed = 0;
  for (unsigned i = 0; i < text.length(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    parsed = parsed * 10 + (text[i] - '0');
    if (parsed > UINT32_MAX) return false;
  }
  result = uint32_t(parsed); return true;
}
inline void photoHandler() {
  uint32_t version = 0, requestedBoot = 0;
  if (!parseU32(server.arg("v"), version) || !parseU32(server.arg("b"), requestedBoot)) {
    noCache(); server.send(400, "text/plain; charset=utf-8", "PotatoIoT: version manquante ou invalide."); return;
  }
  size_t length = 0;
  xSemaphoreTake(mutex, portMAX_DELAY);
  const bool hasResult = state->snapshot.hasResult;
  const bool matching = requestedBoot == bootId && state->copyPhoto(version, sendingJpeg, maxJpegBytes, length);
  xSemaphoreGive(mutex);  // Never hold the data lock while transmitting to a browser.
  noCache();
  if (!hasResult) { server.send(404, "text/plain; charset=utf-8", "PotatoIoT: aucune photo."); return; }
  if (!matching) { server.send(409, "text/plain; charset=utf-8", "PotatoIoT: nouvelle photo, actualisez le resultat."); return; }
  server.sendHeader("X-PotatoIoT-Version", String(version));
  server.sendHeader("X-PotatoIoT-Boot", String(bootId));
  server.setContentLength(length);
  server.send(200, "image/jpeg", "");
  server.sendContent(reinterpret_cast<const char*>(sendingJpeg), length);
}
inline void captureHandler() {
  xSemaphoreTake(mutex, portMAX_DELAY);
  const bool online = cameraOnline();
  const bool available = state->snapshot.activity != Activity::Receiving && state->snapshot.activity != Activity::Analyzing;
  const bool queued = online && available && inbox->queueCapture(millis());
  const uint32_t request = inbox->id;
  xSemaphoreGive(mutex);
  noCache();
  if (!online) server.send(503, "application/json", "{\"error\":\"Camera indisponible : verifier son alimentation et sa connexion Wi-Fi.\"}");
  else if (!queued) server.send(409, "application/json", "{\"error\":\"Une operation est deja en cours.\"}");
  else server.send(202, "application/json", "{\"request_id\":" + String(request) + "}");
}
inline void importUpload() {
  HTTPUpload& upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    if (uploadFiles++ == 0) {
      uploadError = 0; uploadOwnsSlot = false;
      xSemaphoreTake(mutex, portMAX_DELAY);
      const bool fromCamera = server.uri() == "/api/camera";
      uint32_t sequence = 0, checksum = 0, request = 0;
      if (fromCamera && (!parseU32(server.arg("sequence"), sequence) || !sequence ||
          !parseU32(server.arg("crc"), checksum) || !parseU32(server.arg("request"), request))) uploadError = 400;
      if (fromCamera && !uploadError && request && inbox->phase == ActionInbox::Phase::CaptureWaiting && inbox->id == request)
        inbox->clear();
      if (fromCamera && request && request != inbox->id) uploadError = 409;
      if (!uploadError) uploadOwnsSlot = inbox->beginUpload(millis());
      if (uploadOwnsSlot) { pendingIsCamera = fromCamera; pendingSequence = sequence; pendingCrc = checksum; }
      if (uploadOwnsSlot && fromCamera && remotePending && request==remoteInboxId) remoteInboxId=inbox->id;
      xSemaphoreGive(mutex);
      if (!uploadOwnsSlot && !uploadError) uploadError = 409;
    } else uploadError = 400;
    if (upload.name != "image") uploadError = 400;
  } else if (upload.status == UPLOAD_FILE_WRITE && !uploadError && uploadOwnsSlot) {
    xSemaphoreTake(mutex, portMAX_DELAY);
    const bool copied = inbox->append(upload.buf, upload.currentSize);
    xSemaphoreGive(mutex);
    if (!copied) uploadError = 413;
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    xSemaphoreTake(mutex, portMAX_DELAY);
    if (uploadOwnsSlot && inbox->phase == ActionInbox::Phase::Uploading) inbox->clear();
    xSemaphoreGive(mutex);
    uploadOwnsSlot = false; uploadFiles = 0; uploadError = 400;
  }
}
inline void importHandler() {
  if (!uploadFiles) uploadError = 400;
  xSemaphoreTake(mutex, portMAX_DELAY);
  if (!uploadError && uploadOwnsSlot && !inbox->finishUpload()) uploadError = 400;
  const uint32_t request = inbox->id;
  if (uploadError && uploadOwnsSlot && inbox->phase == ActionInbox::Phase::Uploading) inbox->clear();
  xSemaphoreGive(mutex);
  const int error = uploadError;
  uploadFiles = 0; uploadOwnsSlot = false; uploadError = 0;
  noCache();
  if (error) server.send(error, "application/json", "{\"error\":\"Import impossible : image JPEG de 60 Kio maximum ou operation deja en cours.\"}");
  else server.send(202, "application/json", "{\"request_id\":" + String(request) + "}");
}
inline void task(void*) {
  server.on("/", HTTP_GET, []() {
    noCache(); server.send_P(200, "text/html; charset=utf-8", PotatoIoT_web_page);
  });
  server.on("/api/status", HTTP_GET, statusHandler);
  server.on("/api/soil/calibrate", HTTP_POST, soilCalibrationHandler);
  server.on("/api/capture", HTTP_POST, captureHandler);
  server.on("/api/import", HTTP_POST, importHandler, importUpload);
  server.on("/api/camera", HTTP_POST, importHandler, importUpload);
  server.on("/api/camera/poll", HTTP_GET, cameraPollHandler);
  server.on("/photo.jpg", HTTP_GET, photoHandler);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "image/x-icon", ""); });
  server.onNotFound([]() { noCache(); server.send(404, "text/plain; charset=utf-8", "PotatoIoT: page introuvable."); });
  server.begin();
  Serial.println("PotatoIoT WEB started; waiting for the router-assigned IP address.");
  bool wasConnected = false;
  for (;;) {
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !wasConnected) {
      Serial.printf("PotatoIoT WEB connected to %s: http://%s/\n", PotatoIoT_wifi_ssid, WiFi.localIP().toString().c_str());
      if (MDNS.begin("potatoiot-s3")) MDNS.addService("potatoiot", "tcp", 80);
    }
    if (!connected && wasConnected)
      Serial.println("PotatoIoT WEB Wi-Fi disconnected; reconnecting to the configured network.");
    wasConnected = connected;
    readSoil();
    server.handleClient(); vTaskDelay(pdMS_TO_TICKS(2));
  }
}
inline bool begin(const char* const* classNames) {
  classes = classNames;
  mutex = xSemaphoreCreateMutex();
  pinMode(4, INPUT); pinMode(5, INPUT);
  analogReadResolution(12); analogSetPinAttenuation(4, ADC_11db);
  nvs_handle_t calibration;
  if (nvs_open("PotatoIoT_soil", NVS_READONLY, &calibration) == ESP_OK) {
    int32_t dry = -1, wet = -1;
    nvs_get_i32(calibration,"dry",&dry); nvs_get_i32(calibration,"wet",&wet);
    if (dry >= 0 && dry <= 4095) soil.dry = dry;
    if (wet >= 0 && wet <= 4095) soil.wet = wet;
    nvs_close(calibration);
  }
  publishedJpeg = static_cast<uint8_t*>(heap_caps_malloc(maxJpegBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  sendingJpeg = static_cast<uint8_t*>(heap_caps_malloc(maxJpegBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!mutex || !publishedJpeg || !sendingJpeg) return false;
  auto* incomingJpeg = static_cast<uint8_t*>(heap_caps_malloc(maxJpegBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!incomingJpeg) return false;
  static ActionInbox pending(incomingJpeg, maxJpegBytes); inbox = &pending;
  static DashboardState dashboard(publishedJpeg, maxJpegBytes); state = &dashboard;
  WiFi.setHostname("PotatoIoT");
  if (!WiFi.mode(WIFI_STA)) return false;
  WiFi.setAutoReconnect(true);
  WiFi.begin(PotatoIoT_wifi_ssid, PotatoIoT_wifi_password);  // Nonblocking: UART starts without waiting for the router.
  Serial.printf("PotatoIoT WEB connecting to Wi-Fi: %s\n", PotatoIoT_wifi_ssid);
  bootId = esp_random();
  started = xTaskCreatePinnedToCore(task, "PotatoIoTWeb", 8192, nullptr, 1, nullptr, 0) == pdPASS;
  if (started) Serial.printf("PotatoIoT WEB Wi-Fi station only: %s\n", PotatoIoT_wifi_ssid);
  if (started) PotatoIoTAws::begin(cloudSnapshot,cloudPhoto,cloudCommand);
  return started;
}
inline void setActivity(Activity activity, uint32_t accepted, uint32_t rejected, const char* message = "") {
  if (!started) return;
  xSemaphoreTake(mutex, portMAX_DELAY); state->activity(activity, accepted, rejected, message);
  if (activity==Activity::Error && remotePending && inbox->id==remoteInboxId) {
    remotePending=false;strlcpy(remoteState,"error",sizeof(remoteState));strlcpy(remoteMessage,"Image analysis failed.",sizeof(remoteMessage));
  }
  xSemaphoreGive(mutex);
}
inline void settle() {
  if (!started) return;
  xSemaphoreTake(mutex, portMAX_DELAY);
  if (inbox->phase == ActionInbox::Phase::CaptureWaiting && state->snapshot.activity == Activity::Receiving)
    state->activity(Activity::Capturing, state->snapshot.accepted, state->snapshot.rejected);
  else state->settle();
  xSemaphoreGive(mutex);
}
inline bool publish(const uint8_t* jpeg, size_t length, uint32_t sequence, const int8_t* raw,
                    float scale, int zero, float inference, float total, uint32_t accepted, uint32_t rejected, bool imported = false) {
  if (!started) return false;
  xSemaphoreTake(mutex, portMAX_DELAY);
  const bool ok = state->publish(jpeg, length, sequence, raw, scale, zero, inference, total, millis(), accepted, rejected, imported);
  photoRemoteId[0]=0;
  if (ok && remotePending && inbox->id==remoteInboxId && inbox->phase==ActionInbox::Phase::ImportProcessing) {
    strlcpy(photoRemoteId,remoteRequestId,sizeof(photoRemoteId));strlcpy(remoteState,"complete",sizeof(remoteState));remotePending=false;
  }
  if (ok) { ++classCounts[state->snapshot.predicted]; ++inferenceCount; totalInferenceMs += inference; }
  if (ok && !imported) { cameraHasResult = true; cameraResultMs = millis(); }
  xSemaphoreGive(mutex); return ok;
}
// Called only from the Arduino loop; parsing is suspended during binary JPEG frames.
inline void cameraLine(const char* line) {
  if (!started) return;
  unsigned long request = 0, sequence = 0;
  xSemaphoreTake(mutex, portMAX_DELAY);
  if (strcmp(line, "POTATOIOT READY") == 0) { cameraSeen = true; lastCameraSeen = millis(); }
  else if (sscanf(line, "POTATOIOT ACK %lu %lu", &request, &sequence) == 2) {
    cameraSeen = true; lastCameraSeen = millis(); inbox->acknowledge(request, sequence);
  } else if (sscanf(line, "POTATOIOT ERROR %lu", &request) == 1 && inbox->phase == ActionInbox::Phase::CaptureWaiting && inbox->id == request) {
    inbox->clear(); state->activity(Activity::Error, state->snapshot.accepted, state->snapshot.rejected, "La camera n'a pas pu capturer une image.");
  }
  xSemaphoreGive(mutex);
}
inline void finishFrame(uint32_t sequence, bool imported) {
  xSemaphoreTake(mutex, portMAX_DELAY);
  if ((imported && inbox->phase == ActionInbox::Phase::ImportProcessing) || (!imported && inbox->requestedFrame(sequence))) inbox->clear();
  xSemaphoreGive(mutex);
}
inline void processActions(bool receiverIdle, uint8_t* destination, size_t capacity,
                           void (*classify)(uint32_t, size_t, bool)) {
  size_t length = 0; uint32_t request = 0, sequence = 0, expectedCrc = 0;
  bool imported = false, fromCamera = false;
  xSemaphoreTake(mutex, portMAX_DELAY);
  if (remotePending && uint32_t(millis()-remoteStarted)>=60000) {
    remotePending=false;strlcpy(remoteState,"error",sizeof(remoteState));strlcpy(remoteMessage,"Remote action timed out.",sizeof(remoteMessage));
  }
  if (inbox->timedOut(millis())) {
    if (remotePending) {remotePending=false;strlcpy(remoteState,"error",sizeof(remoteState));strlcpy(remoteMessage,"Camera or image transfer timed out.",sizeof(remoteMessage));}
    inbox->clear(); state->activity(Activity::Error, state->snapshot.accepted, state->snapshot.rejected, "Delai depasse : verifier la camera et sa connexion Wi-Fi.");
  }
  if (receiverIdle) {
    imported = inbox->takeImport(destination, capacity, length, request);
    if (imported) { fromCamera = pendingIsCamera; sequence = pendingSequence; expectedCrc = pendingCrc; }
  }
  xSemaphoreGive(mutex);
  if (imported) {
    uint32_t crc = 0xFFFFFFFF;
    if (fromCamera) for (size_t i = 0; i < length; ++i) crc = PotatoIoT::crcByte(crc, destination[i]);
    if (fromCamera && ~crc != expectedCrc) {
      Serial.printf("PotatoIoT Wi-Fi photo #%lu: CRC mismatch; discarded.\n", (unsigned long)sequence);
      xSemaphoreTake(mutex, portMAX_DELAY);
      state->activity(Activity::Error, state->snapshot.accepted, state->snapshot.rejected + 1, "Photo Wi-Fi corrompue.");
      xSemaphoreGive(mutex);
    } else {
      if (fromCamera) Serial.printf("PotatoIoT Wi-Fi RX photo #%lu: %u bytes, CRC OK.\n", (unsigned long)sequence, (unsigned)length);
      classify(fromCamera ? sequence : request, length, !fromCamera);
    }
    finishFrame(request, true);
  }
}
}  // namespace PotatoIoTWeb
