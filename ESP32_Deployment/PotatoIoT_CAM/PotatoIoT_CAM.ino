// PotatoIoT ESP32-CAM: capture first, stop camera, then transmit over Wi-Fi.
#include "esp_camera.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "driver/rtc_io.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include "PotatoIoT_wifi_config.h"

// ---------- Settings ----------
#define LINK_BAUD              460800      // must be the same on the ESP32-S3
#define LINK_TX_PIN            14
#define LINK_RX_PIN            13

#define CAPTURE_INTERVAL_MS    60000UL     // 1 photo every minute (wake-up to wake-up)
#define FIRST_CAPTURE_DELAY_MS 10000UL     // after power-on, wait so the S3 is ready
#define FRAME_SIZE             FRAMESIZE_QVGA   // 320x240
#define JPEG_QUALITY           15
#define XCLK_HZ                10000000    // 10 MHz = cooler. If frames keep failing, try 20000000
#define MAX_SEND_BYTES         (60 * 1024) // must be <= MAX_IMAGE_BYTES on the S3

#define HOLD_TX_PIN            0           // 1 = hold the UART TX pin HIGH during sleep (off: the S3 has a pull-up instead)

#define USE_FLASH              1           // 1 = flash LED lights up during the photo, 0 = no flash
#define FLASH_SETTLE_MS        250         // wait after the flash turns on, before taking frames
#define WARMUP_FRAMES          3           // first frames are thrown away (dark / still adapting)

#define INIT_ATTEMPTS          3           // camera init is retried this many times
#define CAPTURE_ROUNDS         2           // whole "start camera + grab" sequence is retried this many times
#define GRAB_ATTEMPTS          4           // frame grabs per round
#define MIN_GOOD_BYTES         1500        // smaller JPEGs are treated as broken frames
// -----------------------------

// AI-Thinker ESP32-CAM pin map
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define FLASH_LED          4               // on-board white flash LED

RTC_DATA_ATTR uint32_t captureCounter = 0;   // survives deep sleep

// ---------- CRC32 (same function on the S3) ----------
uint32_t crc32_calc(const uint8_t* data, size_t len) {
  uint32_t crc = 0xFFFFFFFFUL;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320UL : (crc >> 1);
    }
  }
  return ~crc;
}

void putU32(uint8_t* p, uint32_t v) {
  p[0] = v;
  p[1] = v >> 8;
  p[2] = v >> 16;
  p[3] = v >> 24;
}

// ---------- Camera ----------
bool initCameraOnce() {
  camera_config_t config = {};               // zero-initialised: no random leftover values (this is what the self-test used)
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = XCLK_HZ;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode    = CAMERA_GRAB_LATEST;  // always the newest frame, avoids FB-OVF
  config.frame_size   = FRAME_SIZE;
  config.jpeg_quality = JPEG_QUALITY;

  if (psramFound()) {
    config.fb_count    = 2;
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.fb_count    = 1;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("  camera init failed, error 0x%x\n", err);
    return false;
  }

  // Automatic exposure / gain / white balance ON (they need a few frames to settle)
  sensor_t* s = esp_camera_sensor_get();
  if (s) {
    Serial.printf("  sensor PID: 0x%02x\n", s->id.PID);
    s->set_exposure_ctrl(s, 1);
    s->set_gain_ctrl(s, 1);
    s->set_whitebal(s, 1);
    s->set_awb_gain(s, 1);
    s->set_aec2(s, 1);
  }
  return true;
}

// Init with retries: the first init after a wake-up sometimes fails
bool startCamera() {
  for (int attempt = 1; attempt <= INIT_ATTEMPTS; attempt++) {
    delay(50);                               // let the sensor power up
    if (initCameraOnce()) {
      if (attempt > 1) Serial.printf("  camera init OK on attempt %d\n", attempt);
      return true;
    }
    esp_camera_deinit();
    delay(200 * attempt);                    // wait a little longer each time
  }
  return false;
}

// A usable JPEG starts with FF D8, ends with FF D9 and is not tiny
bool frameLooksValid(const camera_fb_t* fb) {
  if (!fb || fb->len < MIN_GOOD_BYTES) return false;
  if (fb->buf[0] != 0xFF || fb->buf[1] != 0xD8) return false;
  for (size_t i = fb->len - 1; i > fb->len - 8; i--) {      // end marker may be followed by padding
    if (fb->buf[i - 1] == 0xFF && fb->buf[i] == 0xD9) return true;
  }
  return false;
}

// Grab frames until one is valid (or give up)
camera_fb_t* grabValidFrame() {
  for (int i = 1; i <= GRAB_ATTEMPTS; i++) {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
      Serial.printf("  grab %d: no frame\n", i);
      delay(150);
      continue;
    }
    if (frameLooksValid(fb)) return fb;
    Serial.printf("  grab %d: bad frame (%u bytes), retrying\n", i, (unsigned)fb->len);
    esp_camera_fb_return(fb);
    delay(150);
  }
  return nullptr;
}

// ---------- Pin hold helpers (keep pins at a fixed level during deep sleep) ----------
void holdPin(gpio_num_t pin, int level) {
  rtc_gpio_init(pin);
  rtc_gpio_set_direction(pin, RTC_GPIO_MODE_OUTPUT_ONLY);
  rtc_gpio_set_level(pin, level);
  rtc_gpio_hold_en(pin);
}

void releaseHeldPins() {
  const gpio_num_t pins[] = {GPIO_NUM_32, GPIO_NUM_4, GPIO_NUM_14};
  const int count = 3;  // Clear UART pin holds left by previous firmware.
  for (int i = 0; i < count; i++) {
    rtc_gpio_hold_dis(pins[i]);
    rtc_gpio_deinit(pins[i]);
  }
}

// ---------- Wi-Fi photo transfer ----------
static String PotatoIoT_s3Url = "http://10.142.88.106"; // Last known IP; refreshed by mDNS.
static uint32_t PotatoIoT_request = 0;
bool PotatoIoT_connect() {
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("PotatoIoT-CAM");
  WiFi.begin(PotatoIoT_wifi_ssid, PotatoIoT_wifi_password);
  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && uint32_t(millis()-start) < 12000) delay(100);
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("PotatoIoT Wi-Fi connection failed; photo not delivered."); return false;
  }
  Serial.printf("PotatoIoT CAM Wi-Fi IP: %s\n", WiFi.localIP().toString().c_str());
  if (MDNS.begin("potatoiot-cam")) {
    IPAddress address = MDNS.queryHost("potatoiot-s3", 1500);
    if (address != IPAddress()) PotatoIoT_s3Url = "http://" + address.toString();
  }
  Serial.printf("PotatoIoT S3 destination: %s\n", PotatoIoT_s3Url.c_str());
  return true;
}
void PotatoIoT_wifiOff() {
  MDNS.end(); WiFi.disconnect(true); WiFi.mode(WIFI_OFF); delay(100);
}
bool sendFrame(const uint8_t* data, size_t len, uint32_t seq) {
  if (!PotatoIoT_connect()) return false;
  const uint32_t checksum = crc32_calc(data, len);
  const String boundary = "PotatoIoTPhotoBoundary";
  const String prefix = "--" + boundary + "\r\nContent-Disposition: form-data; name=\"image\"; filename=\"PotatoIoT.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
  const String suffix = "\r\n--" + boundary + "--\r\n";
  const size_t total = prefix.length() + len + suffix.length();
  uint8_t* body = psramFound() ? (uint8_t*)ps_malloc(total) : (uint8_t*)malloc(total);
  if (!body) { Serial.println("PotatoIoT HTTP buffer allocation failed."); return false; }
  memcpy(body, prefix.c_str(), prefix.length());
  memcpy(body + prefix.length(), data, len);
  memcpy(body + prefix.length() + len, suffix.c_str(), suffix.length());
  HTTPClient http;
  const String url = PotatoIoT_s3Url + "/api/camera?sequence=" + String(seq) + "&crc=" + String(checksum) + "&request=" + String(PotatoIoT_request);
  http.setConnectTimeout(3000); http.setTimeout(8000);
  if (!http.begin(url)) { free(body); return false; }
  http.addHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
  Serial.printf("PotatoIoT HTTP TX: photo=%lu, JPEG=%u bytes, CRC32=%08lx\n", (unsigned long)seq, (unsigned)len, (unsigned long)checksum);
  const int code = http.POST(body, total);
  Serial.printf("PotatoIoT S3 HTTP response: %d %s\n", code, http.getString().c_str());
  http.end(); free(body);
  return code == 202; // Queued on S3; inference follows separately.
}

// ---------- Capture + send ----------
bool captureAndSend() {
  captureCounter++;
  uint8_t* copy = nullptr;
  size_t   copyLen = 0;

  for (int round = 1; round <= CAPTURE_ROUNDS && !copy; round++) {
    if (round > 1) Serial.printf("[%lu] retrying the whole capture (round %d)\n", (unsigned long)captureCounter, round);

    if (!startCamera()) {
      Serial.printf("[%lu] camera init FAILED\n", (unsigned long)captureCounter);
      esp_camera_deinit();
      delay(300);
      continue;
    }

#if USE_FLASH
    digitalWrite(FLASH_LED, HIGH);           // flash ON
    delay(FLASH_SETTLE_MS);
#endif

    // Throw away the first frames: they are dark or still adapting to the light
    for (int i = 0; i < WARMUP_FRAMES; i++) {
      camera_fb_t* w = esp_camera_fb_get();
      if (w) esp_camera_fb_return(w);
    }

    camera_fb_t* fb = grabValidFrame();      // the real photo

#if USE_FLASH
    digitalWrite(FLASH_LED, LOW);            // flash OFF right after the photo
#endif

    if (fb) {
      Serial.printf("[%lu] frame %ux%u, %u bytes | temp: %.1f C\n",
                    (unsigned long)captureCounter, fb->width, fb->height, (unsigned)fb->len, temperatureRead());
      if (fb->len <= MAX_SEND_BYTES) {
        copy = psramFound() ? (uint8_t*)ps_malloc(fb->len) : (uint8_t*)malloc(fb->len);
        if (copy) {
          memcpy(copy, fb->buf, fb->len);
          copyLen = fb->len;
        }
      } else {
        Serial.println("Photo too big, not sent");
      }
      esp_camera_fb_return(fb);
    } else {
      Serial.printf("[%lu] no valid frame in round %d\n", (unsigned long)captureCounter, round);
    }

    esp_camera_deinit();                     // camera stops here (PWDN is held HIGH before sleeping)
    if (!copy) delay(300);
  }

  digitalWrite(FLASH_LED, LOW);              // make sure the flash is off

  if (copy) {
    pinMode(PWDN_GPIO_NUM, OUTPUT); digitalWrite(PWDN_GPIO_NUM, HIGH);
    const bool delivered = sendFrame(copy, copyLen, captureCounter);
    free(copy);
    Serial.printf("PotatoIoT photo #%lu: %s\n", (unsigned long)captureCounter, delivered ? "queued on S3 over Wi-Fi" : "NOT delivered");
    return delivered;
  } else {
    Serial.printf("[%lu] NO photo this cycle\n", (unsigned long)captureCounter);
    return false;
  }
}


// PotatoIoT polls the S3 for dashboard capture requests while the sensor is off.
static uint32_t PotatoIoT_lastCapture = 0, PotatoIoT_lastReady = 0, PotatoIoT_bootMs = 0;
static bool PotatoIoT_captured = false;
void PotatoIoT_ready() {
  if (!PotatoIoT_connect()) return;
  PotatoIoT_lastReady = millis();
}
void PotatoIoT_capture(uint32_t request) {
  PotatoIoT_lastCapture = millis(); PotatoIoT_captured = true;
  PotatoIoT_request = request;
  Serial.println("PotatoIoT: Wi-Fi OFF; starting camera capture.");
  PotatoIoT_wifiOff();
  const bool ok = captureAndSend();
  if (!ok) Serial.println("PotatoIoT capture or delivery failed.");
  PotatoIoT_request = 0;
  pinMode(PWDN_GPIO_NUM, OUTPUT); digitalWrite(PWDN_GPIO_NUM, HIGH);
  PotatoIoT_ready();
}
void setup() {
  releaseHeldPins();
  pinMode(FLASH_LED, OUTPUT); digitalWrite(FLASH_LED, LOW);
  Serial.begin(115200); delay(300);
  pinMode(PWDN_GPIO_NUM, OUTPUT); digitalWrite(PWDN_GPIO_NUM, HIGH);
  Serial.println("PotatoIoT CAM: sequential capture then Wi-Fi; UART disabled.");
  PotatoIoT_bootMs = millis();
  PotatoIoT_ready();
}
void loop() {
  if (uint32_t(millis()-PotatoIoT_lastReady) >= 2000) {
    PotatoIoT_lastReady = millis();
    if (PotatoIoT_connect()) {
      HTTPClient http; http.setConnectTimeout(2000); http.setTimeout(3000);
      if (http.begin(PotatoIoT_s3Url + "/api/camera/poll")) {
        const int code = http.GET();
        const uint32_t request = code == 200 ? (uint32_t)strtoul(http.getString().c_str(), nullptr, 10) : 0;
        http.end();
        if (request) PotatoIoT_capture(request);
      }
    }
  }
  const uint32_t now = millis();
  if ((!PotatoIoT_captured && uint32_t(now-PotatoIoT_bootMs) >= FIRST_CAPTURE_DELAY_MS) ||
      (PotatoIoT_captured && uint32_t(now-PotatoIoT_lastCapture) >= CAPTURE_INTERVAL_MS))
    PotatoIoT_capture(0);
  delay(1);
}
