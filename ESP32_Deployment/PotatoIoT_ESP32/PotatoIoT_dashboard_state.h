// PotatoIoT: published photo and inference always describe the same CAM frame.
#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cstdio>
#include <cmath>

namespace PotatoIoTWeb {
// Fixed-size soil history: one averaged ADC sample each second, one point/5 s.
// Percentages are a calibrated relative index, not volumetric water content.
struct SoilPoint { uint32_t ms = 0; uint16_t raw = 0; };
class SoilState {
 public:
  static constexpr size_t capacity = 60;
  SoilPoint history[capacity] = {};
  size_t count = 0, head = 0;
  int raw = -1, digital = -1, dry = -1, wet = -1;
  uint32_t updated = 0, samples = 0, lastHistory = 0;
  bool calibrated() const { return dry >= 0 && wet >= 0 && std::abs(dry-wet) >= 64; }
  float percent(int value) const {
    if (!calibrated()) return NAN;
    const float result = 100.0f * (value-dry) / float(wet-dry);
    return result < 0 ? 0 : result > 100 ? 100 : result;
  }
  void sample(int value, int level, uint32_t now) {
    raw = value; digital = level; updated = now; ++samples;
    if (count == 0 || uint32_t(now-lastHistory) >= 5000) {
      history[head] = {now, uint16_t(value)};
      head = (head+1)%capacity; if (count < capacity) ++count;
      lastHistory = now;
    }
  }
  SoilPoint point(size_t i) const { return history[(head+capacity-count+i)%capacity]; }
};
enum class Activity { Waiting, Capturing, Receiving, Analyzing, Ready, Error };
struct Snapshot {
  bool hasResult = false;
  bool imported = false;
  uint32_t version = 0, sequence = 0, updatedMs = 0, accepted = 0, rejected = 0;
  size_t jpegLength = 0;
  int predicted = 0;
  float probabilities[3] = {}, inferenceMs = 0, totalMs = 0;
  Activity activity = Activity::Waiting;
  char message[112] = {};
};
// Caller holds a mutex for every access, including copying the published JPEG.
class DashboardState {
 public:
  Snapshot snapshot;
  DashboardState(uint8_t* jpeg, size_t capacity) : jpeg_(jpeg), capacity_(capacity) {}
  void activity(Activity state, uint32_t accepted, uint32_t rejected, const char* message = "") {
    snapshot.activity = state; snapshot.accepted = accepted; snapshot.rejected = rejected;
    std::snprintf(snapshot.message, sizeof(snapshot.message), "%s", message);
  }
  void settle() {
    if (snapshot.activity == Activity::Receiving)
      snapshot.activity = snapshot.hasResult ? Activity::Ready : Activity::Waiting;
  }
  bool publish(const uint8_t* jpeg, size_t length, uint32_t sequence, const int8_t* raw,
               float scale, int zero, float inference, float total, uint32_t now,
               uint32_t accepted, uint32_t rejected, bool imported = false) {
    if (!jpeg_ || !jpeg || !raw || length < 4 || length > capacity_ || !std::isfinite(scale) || scale <= 0) return false;
    float scores[3]; int predicted = 0;
    for (int i = 0; i < 3; ++i) {
      scores[i] = (int(raw[i]) - zero) * scale;
      if (!std::isfinite(scores[i]) || scores[i] < 0 || scores[i] > 1) return false;
      if (raw[i] > raw[predicted]) predicted = i;
    }
    std::memcpy(jpeg_, jpeg, length);
    snapshot.hasResult = true;
    snapshot.imported = imported;
    if (++snapshot.version == 0) ++snapshot.version;
    snapshot.sequence = sequence; snapshot.jpegLength = length; snapshot.updatedMs = now;
    snapshot.predicted = predicted; snapshot.inferenceMs = inference; snapshot.totalMs = total;
    std::memcpy(snapshot.probabilities, scores, sizeof(scores));
    activity(Activity::Ready, accepted, rejected);
    return true;
  }
  bool copyPhoto(uint32_t version, uint8_t* destination, size_t capacity, size_t& length) const {
    if (!snapshot.hasResult || version != snapshot.version || !destination || capacity < snapshot.jpegLength) return false;
    std::memcpy(destination, jpeg_, snapshot.jpegLength); length = snapshot.jpegLength;
    return true;
  }
 private:
  uint8_t* jpeg_;
  size_t capacity_;
};

// Single bounded inbox. All operations share the dashboard mutex on the ESP32.
class ActionInbox {
 public:
  enum class Phase { Idle, Uploading, ImportQueued, ImportProcessing, CaptureQueued, CaptureWaiting };
  Phase phase = Phase::Idle;
  uint32_t id = 0, started = 0, expectedSequence = 0;
  bool acknowledged = false;
  size_t length = 0;
  ActionInbox(uint8_t* buffer, size_t capacity) : buffer_(buffer), capacity_(capacity) {}
  bool busy() const { return phase != Phase::Idle; }
  bool beginUpload(uint32_t now) {
    if (busy() || !buffer_) return false;
    next(now); phase = Phase::Uploading; length = 0; return true;
  }
  bool append(const uint8_t* data, size_t count) {
    if (phase != Phase::Uploading || !data || count > capacity_ - length) return false;
    std::memcpy(buffer_ + length, data, count); length += count; return true;
  }
  bool finishUpload() {
    if (phase != Phase::Uploading || length < 4 || buffer_[0] != 0xFF || buffer_[1] != 0xD8) return false;
    phase = Phase::ImportQueued; return true;
  }
  bool takeImport(uint8_t* destination, size_t capacity, size_t& size, uint32_t& request) {
    if (phase != Phase::ImportQueued || !destination || length > capacity) return false;
    std::memcpy(destination, buffer_, length); size = length; request = id;
    phase = Phase::ImportProcessing; return true;
  }
  bool queueCapture(uint32_t now) {
    if (busy()) return false;
    next(now); phase = Phase::CaptureQueued; return true;
  }
  bool takeCapture(uint32_t now, uint32_t& request) {
    if (phase != Phase::CaptureQueued) return false;
    phase = Phase::CaptureWaiting; started = now; request = id; return true;
  }
  void acknowledge(uint32_t request, uint32_t sequence) {
    if (phase == Phase::CaptureWaiting && request == id) { acknowledged = true; expectedSequence = sequence; }
  }
  bool requestedFrame(uint32_t sequence) const {
    return phase == Phase::CaptureWaiting && acknowledged && sequence == expectedSequence;
  }
  bool timedOut(uint32_t now) const {
    const bool capture = phase == Phase::CaptureWaiting || phase == Phase::CaptureQueued;
    return (capture || phase == Phase::Uploading) && uint32_t(now - started) >= (capture ? 45000u : 20000u);
  }
  void clear() { phase = Phase::Idle; length = 0; acknowledged = false; }
 private:
  uint8_t* buffer_;
  size_t capacity_;
  void next(uint32_t now) { if (++id == 0) ++id; started = now; acknowledged = false; expectedSequence = 0; }
};
}  // namespace PotatoIoTWeb
