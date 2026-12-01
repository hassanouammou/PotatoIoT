// PotatoIoT portable UART framing and RGB preprocessing, shared with host tests.
#ifndef POTATOIOT_CAMERA_PIPELINE_H
#define POTATOIOT_CAMERA_PIPELINE_H
#include <cstddef>
#include <cstdint>
#include <cmath>

namespace PotatoIoT {
inline uint32_t readU32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
inline uint32_t crcByte(uint32_t crc, uint8_t byte) {
  crc ^= byte;
  for (int i = 0; i < 8; ++i) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320u : 0u);
  return crc;
}

class CameraReceiver {
 public:
  enum class Event { None, Ready, InvalidLength, BadCrc };
  CameraReceiver(uint8_t* buffer, size_t capacity) : buffer_(buffer), capacity_(capacity) {}
  bool busy() const { return phase_ != Phase::Magic || magicIndex_ != 0; }
  void reset() { phase_ = Phase::Magic; magicIndex_ = 0; offset_ = 0; }
  bool expire(uint32_t now) {
    if (busy() && (uint32_t(now - lastByte_) >= 2000 ||
        (phase_ != Phase::Magic && uint32_t(now - started_) >= 5000))) {
      reset();
      return true;
    }
    return false;
  }
  Event feed(uint8_t byte, uint32_t now) {
    lastByte_ = now;
    if (phase_ == Phase::Magic) {
      const uint8_t magic[] = {0xAA, 0x55, 0xC3, 0x3C};
      if (byte == magic[magicIndex_]) ++magicIndex_;
      else magicIndex_ = byte == magic[0] ? 1 : 0;
      if (magicIndex_ == sizeof(magic)) {
        phase_ = Phase::Header; offset_ = 0; started_ = now;
      }
    } else if (phase_ == Phase::Header) {
      header_[offset_++] = byte;
      if (offset_ == sizeof(header_)) {
        sequence = readU32(header_); length = readU32(header_ + 4);
        if (!buffer_ || length < 4 || length > capacity_) { reset(); return Event::InvalidLength; }
        phase_ = Phase::Payload; offset_ = 0; crc_ = 0xFFFFFFFFu;
      }
    } else if (phase_ == Phase::Payload) {
      buffer_[offset_++] = byte;
      crc_ = crcByte(crc_, byte);
      if (offset_ == length) { phase_ = Phase::Crc; offset_ = 0; }
    } else {
      tail_[offset_++] = byte;
      if (offset_ == sizeof(tail_)) {
        receivedCrc = readU32(tail_); computedCrc = ~crc_;
        reset();
        return receivedCrc == computedCrc ? Event::Ready : Event::BadCrc;
      }
    }
    return Event::None;
  }
  uint32_t sequence = 0, length = 0, receivedCrc = 0, computedCrc = 0;
 private:
  enum class Phase { Magic, Header, Payload, Crc };
  Phase phase_ = Phase::Magic;
  uint8_t* buffer_;
  size_t capacity_, offset_ = 0;
  uint8_t magicIndex_ = 0, header_[8] = {}, tail_[4] = {};
  uint32_t started_ = 0, lastByte_ = 0, crc_ = 0;
};

inline int8_t quantize(float pixel, float scale, int zero) {
  const float value = (pixel / 255.0f) / scale + zero;
  int rounded = static_cast<int>(std::floor(value));
  const float fraction = value - rounded;
  // NumPy rint uses ties-to-even, including for negative input values.
  if (fraction > 0.5f || (fraction == 0.5f && rounded % 2 != 0)) ++rounded;
  if (rounded < -128) rounded = -128;
  if (rounded > 127) rounded = 127;
  return static_cast<int8_t>(rounded);
}

inline bool prepareRgb(const uint8_t* rgb, int width, int height, float scale, int zero, int8_t* output) {
  if (!rgb || !output || width < 1 || height < 1 || !std::isfinite(scale) || scale <= 0) return false;
  const float xs = width / 64.0f, ys = height / 64.0f;
  for (int y = 0; y < 64; ++y) {
    const float sy = std::fmax(0.0f, (y + 0.5f) * ys - 0.5f);
    const int y0 = static_cast<int>(sy), y1 = y0 + 1 < height ? y0 + 1 : y0;
    const float fy = sy - y0;
    for (int x = 0; x < 64; ++x) {
      const float sx = std::fmax(0.0f, (x + 0.5f) * xs - 0.5f);
      const int x0 = static_cast<int>(sx), x1 = x0 + 1 < width ? x0 + 1 : x0;
      const float fx = sx - x0;
      for (int c = 0; c < 3; ++c) {
        const float a = rgb[(size_t(y0) * width + x0) * 3 + c];
        const float b = rgb[(size_t(y0) * width + x1) * 3 + c];
        const float d = rgb[(size_t(y1) * width + x0) * 3 + c];
        const float e = rgb[(size_t(y1) * width + x1) * 3 + c];
        const float top = a + (b - a) * fx, bottom = d + (e - d) * fx;
        output[(y * 64 + x) * 3 + c] = quantize(top + (bottom - top) * fy, scale, zero);
      }
    }
  }
  return true;
}
}  // namespace PotatoIoT
#endif  // POTATOIOT_CAMERA_PIPELINE_H
