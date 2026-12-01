// PotatoIoT V2: receive CAM JPEG photos over Wi-Fi and classify on ESP32-S3.
#include <Arduino.h>
#include <Chirale_TensorFlowLite.h>
#include <esp_heap_caps.h>
#include <esp_timer.h>
#include <driver/gpio.h>
#include <jpeg_decoder.h>
#include <cmath>
#include <cstring>
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "PotatoIoT_model.h"
#include "PotatoIoT_test_image.h"
#include "PotatoIoT_camera_pipeline.h"
#include "PotatoIoT_web_server.h"

constexpr size_t PotatoIoT_arena_bytes = 256 * 1024;
static tflite::MicroMutableOpResolver<5> PotatoIoT_resolver;
static tflite::MicroInterpreter* PotatoIoT_interpreter = nullptr;
static TfLiteTensor* PotatoIoT_input = nullptr;
static TfLiteTensor* PotatoIoT_output = nullptr;
static uint8_t* PotatoIoT_arena = nullptr;
constexpr int PotatoIoT_camera_rx = 18, PotatoIoT_camera_tx = 17;
constexpr uint32_t PotatoIoT_camera_baud = 460800;
constexpr size_t PotatoIoT_max_jpeg = 60 * 1024;
constexpr int PotatoIoT_camera_width = 320, PotatoIoT_camera_height = 240;
constexpr size_t PotatoIoT_rgb_bytes = PotatoIoT_camera_width * PotatoIoT_camera_height * 3;
static HardwareSerial PotatoIoT_camera_uart(1);
static uint8_t* PotatoIoT_jpeg = nullptr;
static uint8_t* PotatoIoT_rgb = nullptr;
static PotatoIoT::CameraReceiver* PotatoIoT_receiver = nullptr;
static uint32_t PotatoIoT_last_status = 0, PotatoIoT_accepted = 0, PotatoIoT_rejected = 0;
static uint32_t PotatoIoT_uart_bytes = 0;

void PotatoIoT_stop(const char* message) {
  Serial.printf("PotatoIoT ERROR: %s\n", message);
  while (true) { delay(1000); }
}

void PotatoIoT_print_memory(const char* stage) {
  Serial.printf("PotatoIoT memory (%s): internal free=%u, largest=%u, min=%u bytes\n",
      stage, (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT),
      (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  Serial.printf("PotatoIoT PSRAM: total=%u, free=%u, largest=%u bytes\n",
      (unsigned)ESP.getPsramSize(), (unsigned)ESP.getFreePsram(),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
}

bool PotatoIoT_scale_matches(float actual, float expected) {
  return std::isfinite(actual) && std::fabs(actual - expected) <= expected * 0.00001f;
}

void PotatoIoT_check_tensors() {
  if (PotatoIoT_interpreter->inputs_size() != 1 || PotatoIoT_interpreter->outputs_size() != 1)
    PotatoIoT_stop("Expected one input and one output.");
  PotatoIoT_input = PotatoIoT_interpreter->input(0);
  PotatoIoT_output = PotatoIoT_interpreter->output(0);
  if (!PotatoIoT_input || !PotatoIoT_output || !PotatoIoT_input->dims || !PotatoIoT_output->dims)
    PotatoIoT_stop("Missing tensors.");
  if (PotatoIoT_input->type != kTfLiteInt8 || PotatoIoT_output->type != kTfLiteInt8)
    PotatoIoT_stop("Input and output must be INT8.");
  const int shape[] = {1, 64, 64, 3};
  if (PotatoIoT_input->dims->size != 4) PotatoIoT_stop("Input rank is not four.");
  for (int i = 0; i < 4; ++i)
    if (PotatoIoT_input->dims->data[i] != shape[i]) PotatoIoT_stop("Input shape mismatch.");
  if (PotatoIoT_output->dims->size != 2 || PotatoIoT_output->dims->data[0] != 1 ||
      PotatoIoT_output->dims->data[1] != 3) PotatoIoT_stop("Output shape mismatch.");
  if (PotatoIoT_input->bytes != PotatoIoT_test_image_len || PotatoIoT_output->bytes != 3)
    PotatoIoT_stop("Tensor byte count mismatch.");
  if (!PotatoIoT_scale_matches(PotatoIoT_input->params.scale, PotatoIoT_input_scale) ||
      PotatoIoT_input->params.zero_point != PotatoIoT_input_zero_point ||
      !PotatoIoT_scale_matches(PotatoIoT_output->params.scale, PotatoIoT_output_scale) ||
      PotatoIoT_output->params.zero_point != PotatoIoT_output_zero_point)
    PotatoIoT_stop("Quantization differs from the desktop fixture.");
  Serial.printf("PotatoIoT input: INT8 [1,64,64,3], scale=%.12f, zero=%d\n",
      PotatoIoT_input->params.scale, PotatoIoT_input->params.zero_point);
  Serial.printf("PotatoIoT output: INT8 [1,3], scale=%.12f, zero=%d\n",
      PotatoIoT_output->params.scale, PotatoIoT_output->params.zero_point);
}

void PotatoIoT_run_test() {
  Serial.println("\nPotatoIoT FIXED TEST: built-in held-out image, not a CAM frame.");
  // Already RGB resized, normalized and quantized on desktop; do not quantize again.
  memcpy(PotatoIoT_input->data.int8, PotatoIoT_test_image, PotatoIoT_test_image_len);
  if (memcmp(PotatoIoT_input->data.int8, PotatoIoT_test_image, PotatoIoT_test_image_len) != 0)
    PotatoIoT_stop("Fixed input copy failed.");
  const int64_t start = esp_timer_get_time();
  const TfLiteStatus status = PotatoIoT_interpreter->Invoke();
  const int64_t elapsed = esp_timer_get_time() - start;
  if (status != kTfLiteOk) PotatoIoT_stop("Invoke() failed.");
  int predicted = 0;
  int max_delta = 0;
  for (int i = 0; i < 3; ++i) {
    const int raw = PotatoIoT_output->data.int8[i];
    const int expected = PotatoIoT_expected_output[i];
    const float score = (raw - PotatoIoT_output->params.zero_point) * PotatoIoT_output->params.scale;
    const float desktop = (expected - PotatoIoT_output_zero_point) * PotatoIoT_output_scale;
    const int delta = abs(raw - expected);
    if (delta > max_delta) max_delta = delta;
    if (raw > PotatoIoT_output->data.int8[predicted]) predicted = i;
    Serial.printf("PotatoIoT [%d] %s: score=%.6f (%.2f%%), int8=%d, desktop=%.6f (int8=%d)\n",
        i, PotatoIoT_classes[i], score, score * 100.0f, raw, desktop, expected);
  }
  Serial.printf("PotatoIoT prediction: %s; ground truth: %s; desktop: %s\n",
      PotatoIoT_classes[predicted], PotatoIoT_classes[PotatoIoT_true_index],
      PotatoIoT_classes[PotatoIoT_expected_index]);
  Serial.printf("PotatoIoT desktop class comparison: %s; output bytes: %s; max delta=%d LSB\n",
      predicted == PotatoIoT_expected_index ? "MATCH" : "DIFFERENT",
      max_delta == 0 ? "EXACT MATCH" : "DIFFERENT", max_delta);
  Serial.printf("PotatoIoT inference: %.3f ms (Invoke only)\n", elapsed / 1000.0);
  Serial.printf("PotatoIoT arena: used=%u / reserved=%u bytes\n",
      (unsigned)PotatoIoT_interpreter->arena_used_bytes(), (unsigned)PotatoIoT_arena_bytes);
  PotatoIoT_print_memory("after inference");
  Serial.println("PotatoIoT fixed-image test finished. Send r to repeat when UART is idle.");
}

void PotatoIoT_classify_camera(uint32_t sequence, size_t length, bool imported) {
  Serial.printf("PotatoIoT image source: %s\n", imported ? "import" : "camera");
  PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Analyzing, PotatoIoT_accepted, PotatoIoT_rejected);
  const int64_t start = esp_timer_get_time();
  esp_jpeg_image_cfg_t config = {};
  config.indata = PotatoIoT_jpeg;
  config.indata_size = length;
  config.out_format = JPEG_IMAGE_FORMAT_RGB888;
  config.out_scale = JPEG_IMAGE_SCALE_0;
  config.flags.swap_color_bytes = 0;  // RGB, not BGR.
  esp_jpeg_image_output_t info = {};
  if (PotatoIoT_jpeg[0] != 0xFF || PotatoIoT_jpeg[1] != 0xD8 ||
      esp_jpeg_get_image_info(&config, &info) != ESP_OK ||
      info.width != PotatoIoT_camera_width || info.height != PotatoIoT_camera_height ||
      info.output_len != PotatoIoT_rgb_bytes) {
    ++PotatoIoT_rejected;
    PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "JPEG invalide : derniere photo conservee.");
    Serial.printf("PotatoIoT CAM #%lu: JPEG rejected; expected valid 320x240 RGB image.\n", (unsigned long)sequence);
    return;
  }
  config.outbuf = PotatoIoT_rgb;
  config.outbuf_size = PotatoIoT_rgb_bytes;
  // get_image_info may consume decoder state; start the decode from the beginning.
  config.priv.read = 0;
  if (esp_jpeg_decode(&config, &info) != ESP_OK) {
    ++PotatoIoT_rejected;
    PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "Decodage JPEG impossible : derniere photo conservee.");
    Serial.printf("PotatoIoT CAM #%lu: JPEG decode failed.\n", (unsigned long)sequence);
    return;
  }
  if (!PotatoIoT::prepareRgb(PotatoIoT_rgb, info.width, info.height,
      PotatoIoT_input->params.scale, PotatoIoT_input->params.zero_point, PotatoIoT_input->data.int8))
    PotatoIoT_stop("RGB preprocessing failed.");
  const int64_t prepared = esp_timer_get_time();
  if (PotatoIoT_interpreter->Invoke() != kTfLiteOk) {
    ++PotatoIoT_rejected;
    PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "Analyse impossible : derniere photo conservee.");
    Serial.printf("PotatoIoT CAM #%lu: inference failed.\n", (unsigned long)sequence);
    return;
  }
  const int64_t finished = esp_timer_get_time();
  ++PotatoIoT_accepted;
  if (!PotatoIoTWeb::publish(PotatoIoT_jpeg, length, sequence, PotatoIoT_output->data.int8,
      PotatoIoT_output->params.scale, PotatoIoT_output->params.zero_point,
      (finished - prepared) / 1000.0f, (finished - start) / 1000.0f, PotatoIoT_accepted, PotatoIoT_rejected, imported))
    Serial.println("PotatoIoT WEB: could not publish CAM result.");
  int predicted = 0;
  Serial.printf("\nPotatoIoT CAM #%lu: %u bytes, CRC OK, JPEG decoded %ux%u\n",
      (unsigned long)sequence, (unsigned)length, info.width, info.height);
  for (int i = 0; i < 3; ++i) {
    const int raw = PotatoIoT_output->data.int8[i];
    const float score = (raw - PotatoIoT_output->params.zero_point) * PotatoIoT_output->params.scale;
    if (raw > PotatoIoT_output->data.int8[predicted]) predicted = i;
    Serial.printf("PotatoIoT CAM [%d] %s: %.2f%% (int8=%d)\n", i, PotatoIoT_classes[i], score * 100, raw);
  }
  Serial.printf("PotatoIoT CAM prediction: %s\n", PotatoIoT_classes[predicted]);
  Serial.printf("PotatoIoT CAM decode+prepare=%.3f ms; inference=%.3f ms; total=%.3f ms (excluding UART transfer)\n",
      (prepared - start) / 1000.0, (finished - prepared) / 1000.0, (finished - start) / 1000.0);
  PotatoIoT_print_memory("after CAM inference");
}

void PotatoIoT_poll_camera() {
  static char controlLine[80];
  static size_t controlLength = 0;
  if (PotatoIoT_receiver->expire(millis())) {
    ++PotatoIoT_rejected;
    PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "Photo incomplete : en attente du prochain envoi.");
    Serial.println("PotatoIoT CAM: incomplete frame timed out; resynchronizing.");
  }
  // Keep draining RX without a blocking read; a partial frame never locks the loop.
  uint8_t incoming[512];
  size_t budget = 8192;
  if (PotatoIoT_camera_uart.available())
    PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Receiving, PotatoIoT_accepted, PotatoIoT_rejected);
  while (PotatoIoT_camera_uart.available() && budget) {
    const size_t available = static_cast<size_t>(PotatoIoT_camera_uart.available());
    size_t count = available < sizeof(incoming) ? available : sizeof(incoming);
    if (count > budget) count = budget;
    const size_t read = PotatoIoT_camera_uart.read(incoming, count);
    if (!read) break;
    if (PotatoIoT_uart_bytes == 0) {
      Serial.print("PotatoIoT CAM first UART bytes (expected AA 55 C3 3C at frame start):");
      for (size_t i = 0; i < read && i < 16; ++i) Serial.printf(" %02X", incoming[i]);
      Serial.println();
    }
    PotatoIoT_uart_bytes += read;
    for (size_t i = 0; i < read; ++i) {
      if (!PotatoIoT_receiver->busy()) {
        const uint8_t byte = incoming[i];
        if (byte == '\n') {
          controlLine[controlLength] = 0;
          if (strncmp(controlLine, "POTATOIOT ", 10) == 0)
            Serial.printf("PotatoIoT UART RX18 text: %s\n", controlLine);
          PotatoIoTWeb::cameraLine(controlLine);
          controlLength = 0;
        } else if (byte >= 32 && byte <= 126 && controlLength < sizeof(controlLine)-1) {
          controlLine[controlLength++] = char(byte);
        } else if (byte != '\r') controlLength = 0;
      }
      const auto event = PotatoIoT_receiver->feed(incoming[i], millis());
      if (event == PotatoIoT::CameraReceiver::Event::Ready) {
        PotatoIoT_classify_camera(PotatoIoT_receiver->sequence, PotatoIoT_receiver->length, false);
        PotatoIoTWeb::finishFrame(PotatoIoT_receiver->sequence, false);
      } else if (event == PotatoIoT::CameraReceiver::Event::BadCrc) {
        PotatoIoTWeb::finishFrame(PotatoIoT_receiver->sequence, false);
        ++PotatoIoT_rejected;
        PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "Photo corrompue : derniere photo valide conservee.");
        Serial.printf("PotatoIoT CAM #%lu: CRC mismatch (received=%08lx calculated=%08lx), discarded.\n",
            (unsigned long)PotatoIoT_receiver->sequence, (unsigned long)PotatoIoT_receiver->receivedCrc,
            (unsigned long)PotatoIoT_receiver->computedCrc);
      } else if (event == PotatoIoT::CameraReceiver::Event::InvalidLength) {
        PotatoIoTWeb::finishFrame(PotatoIoT_receiver->sequence, false);
        ++PotatoIoT_rejected;
        PotatoIoTWeb::setActivity(PotatoIoTWeb::Activity::Error, PotatoIoT_accepted, PotatoIoT_rejected, "Taille de photo invalide : en attente du prochain envoi.");
        Serial.printf("PotatoIoT CAM: invalid JPEG length=%lu (maximum %u), discarded.\n",
            (unsigned long)PotatoIoT_receiver->length, (unsigned)PotatoIoT_max_jpeg);
      }
    }
    budget -= read;
  }
  if (!PotatoIoT_receiver->busy()) PotatoIoTWeb::settle();
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  Serial.println("POTATOIOT SETUP STARTED!");
  Serial.flush();

  const uint32_t serial_start = millis();
  while (!Serial && millis() - serial_start < 5000) { delay(10); }
  delay(200);
  Serial.println("\nPotatoIoT V2 - ESP32-S3 Wi-Fi camera, soil monitoring and inference");
  Serial.printf("PotatoIoT flash: %u bytes; model: %u bytes\n",
      (unsigned)ESP.getFlashChipSize(), PotatoIoT_model_len);
  Serial.printf("PotatoIoT held-out image: %s\n", PotatoIoT_test_path);
  Serial.printf("PotatoIoT quantized input SHA256: %s\n", PotatoIoT_input_sha256);
  PotatoIoT_print_memory("before allocation");
  const tflite::Model* model = tflite::GetModel(PotatoIoT_model);
  if (model->version() != TFLITE_SCHEMA_VERSION) PotatoIoT_stop("Model schema mismatch.");
  if (PotatoIoT_resolver.AddConv2D() != kTfLiteOk ||
      PotatoIoT_resolver.AddDepthwiseConv2D() != kTfLiteOk ||
      PotatoIoT_resolver.AddFullyConnected() != kTfLiteOk ||
      PotatoIoT_resolver.AddMean() != kTfLiteOk ||
      PotatoIoT_resolver.AddSoftmax() != kTfLiteOk)
    PotatoIoT_stop("Could not register the five operators.");
  if (psramFound()) {
    PotatoIoT_arena = static_cast<uint8_t*>(heap_caps_aligned_alloc(
        16, PotatoIoT_arena_bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (PotatoIoT_arena) Serial.println("PotatoIoT arena allocated in PSRAM.");
  }
  if (!PotatoIoT_arena) {
    Serial.println("PotatoIoT: PSRAM unavailable/allocation failed; trying internal RAM.");
    PotatoIoT_arena = static_cast<uint8_t*>(heap_caps_aligned_alloc(
        16, PotatoIoT_arena_bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  }
  if (!PotatoIoT_arena) PotatoIoT_stop("Arena allocation failed. Check Tools > PSRAM > OPI PSRAM.");
  static tflite::MicroInterpreter interpreter(model, PotatoIoT_resolver, PotatoIoT_arena, PotatoIoT_arena_bytes);
  PotatoIoT_interpreter = &interpreter;
  if (PotatoIoT_interpreter->AllocateTensors() != kTfLiteOk)
    PotatoIoT_stop("AllocateTensors failed. Inspect TFLM log and arena capacity.");
  PotatoIoT_check_tensors();
  PotatoIoT_run_test();
  if (!PotatoIoTWeb::begin(PotatoIoT_classes)) PotatoIoT_stop("Could not start PotatoIoT Wi-Fi/web dashboard.");
  // The sensor/flash and JPEG capture remain exclusively on the ESP32-CAM.
  PotatoIoT_jpeg = static_cast<uint8_t*>(heap_caps_malloc(PotatoIoT_max_jpeg, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  PotatoIoT_rgb = static_cast<uint8_t*>(heap_caps_malloc(PotatoIoT_rgb_bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
  if (!PotatoIoT_jpeg || !PotatoIoT_rgb) PotatoIoT_stop("CAM buffers need PSRAM. Enable OPI PSRAM.");
  static PotatoIoT::CameraReceiver receiver(PotatoIoT_jpeg, PotatoIoT_max_jpeg);
  PotatoIoT_receiver = &receiver;
  Serial.println("PotatoIoT CAM ready: Wi-Fi HTTP JPEG upload, <=61440 bytes, CRC32 required; UART disabled.");
  Serial.println("PotatoIoT: waiting for the next CAM photo. Send r for fixed test.");
  PotatoIoT_last_status = millis();
}

void loop() {
  PotatoIoTWeb::processActions(true,
      PotatoIoT_jpeg, PotatoIoT_max_jpeg, PotatoIoT_classify_camera);
  if (Serial.available() && Serial.read() == 'r') {
    PotatoIoT_run_test();
  }
  if (millis() - PotatoIoT_last_status >= 15000 && !PotatoIoT_receiver->busy()) {
    Serial.printf("PotatoIoT Wi-Fi camera: classified=%lu, rejected=%lu.\n",
        (unsigned long)PotatoIoT_accepted, (unsigned long)PotatoIoT_rejected);
    PotatoIoT_last_status = millis();
  }
  delay(1);
}
