// Host tests of the same portable code compiled into the PotatoIoT firmware.
#include "../PotatoIoT_ESP32/PotatoIoT_camera_pipeline.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using Receiver = PotatoIoT::CameraReceiver;
using Bytes = std::vector<uint8_t>;

void putU32(Bytes& out, uint32_t value) {
  for (int i = 0; i < 4; ++i) out.push_back(uint8_t(value >> (8 * i)));
}
Bytes packet(const Bytes& payload, uint32_t sequence) {
  Bytes frame = {0xAA, 0x55, 0xC3, 0x3C};
  putU32(frame, sequence); putU32(frame, payload.size());
  uint32_t crc = 0xFFFFFFFF;
  for (uint8_t b : payload) { frame.push_back(b); crc = PotatoIoT::crcByte(crc, b); }
  putU32(frame, ~crc);
  return frame;
}

void protocolTests() {
  uint32_t crc = 0xFFFFFFFF;
  for (const char* p = "123456789"; *p; ++p) crc = PotatoIoT::crcByte(crc, *p);
  assert(~crc == 0xCBF43926u);  // Standard CRC32 check vector, matches CAM/binascii.
  uint8_t guarded[24]; memset(guarded, 0xA5, sizeof(guarded));
  Receiver receiver(guarded + 4, 16);
  // Framing payload only; no fake JPEG is passed to an inference engine.
  const Bytes payload = {0xFF, 0xD8, 0xAA, 0x55, 0xC3, 0x3C, 0xFF, 0xD9};
  const Bytes frame = packet(payload, 0x12345678);
  uint32_t now = 0;
  int ready = 0, bad = 0, invalid = 0;
  auto feed = [&](uint8_t byte) {
    auto event = receiver.feed(byte, now++);
    if (event == Receiver::Event::Ready) ++ready;
    if (event == Receiver::Event::BadCrc) ++bad;
    if (event == Receiver::Event::InvalidLength) ++invalid;
  };
  // Noise and overlapping magic prefix, then byte-at-a-time fragmented reception.
  for (uint8_t b : Bytes{0x00, 0xAA, 0xAA, 0x00, 0x55, 0xAA}) feed(b);
  for (uint8_t b : frame) feed(b);
  assert(ready == 1 && receiver.sequence == 0x12345678 && receiver.length == payload.size());
  assert(memcmp(guarded + 4, payload.data(), payload.size()) == 0);
  assert(!receiver.busy());
  // Debug text outside a JPEG frame must not alter the payload or CRC.
  const int beforeDebug = ready;
  for (char b : std::string("POTATOIOT READY\nPOTATOIOT DEBUG HELLO from CAM GPIO14\nPOTATOIOT DEBUG PHOTO seq=1 bytes=8 crc=12345678\n")) feed(uint8_t(b));
  for (uint8_t b : frame) feed(b);
  for (char b : std::string("POTATOIOT DEBUG SENT seq=1\n")) feed(uint8_t(b));
  assert(ready == beforeDebug + 1 && bad == 0 && !receiver.busy());
  assert(memcmp(guarded + 4, payload.data(), payload.size()) == 0);
  // CRC failure followed immediately by a valid frame must resynchronize.
  Bytes corrupt = frame; corrupt[12] ^= 1;
  for (uint8_t b : corrupt) feed(b);
  for (uint8_t b : frame) feed(b);
  assert(bad == 1 && ready == beforeDebug + 2);
  // Both zero and enormous advertised lengths are rejected before payload writes.
  for (uint32_t length : {0u, 17u, 0xFFFFFFFFu}) {
    Bytes header = {0xAA, 0x55, 0xC3, 0x3C}; putU32(header, 9); putU32(header, length);
    for (uint8_t b : header) feed(b);
  }
  assert(invalid == 3);
  // Truncation in magic, header, payload, and CRC; subsequent frames still work.
  for (size_t cut : {size_t(2), size_t(7), size_t(15), frame.size() - 1}) {
    for (size_t i = 0; i < cut; ++i) feed(frame[i]);
    assert(receiver.expire(now + 2000)); now += 2001;
    for (uint8_t b : frame) feed(b);
    assert(!receiver.busy());
  }
  // Total-time timeout even when individual bytes keep arriving.
  for (size_t i = 0; i < 13; ++i) { receiver.feed(frame[i], now); now += 500; }
  assert(receiver.expire(now));
  // Unsigned timeout arithmetic must also work through millis() wraparound.
  now = 0xFFFFFF00u;
  for (size_t i = 0; i < 14; ++i) feed(frame[i]);
  assert(receiver.expire(now + 2000));
  for (int i = 0; i < 4; ++i) assert(guarded[i] == 0xA5 && guarded[20 + i] == 0xA5);
  assert(PotatoIoT::quantize(0, 1.0f / 255, 0) == 0);
  assert(PotatoIoT::quantize(255, 1.0f / 255, 0) == 127);
  std::puts("PASS: CRC32, fragmented/noisy UART, length bounds, CRC recovery, truncation, total/idle timeouts, millis rollover, buffer canaries.");
}

int main(int argc, char** argv) {
  if (argc == 1) { protocolTests(); return 0; }
  if (argc != 8 || std::string(argv[1]) != "--rgb") return 2;
  std::ifstream input(argv[2], std::ios::binary);
  Bytes rgb((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
  int width = std::stoi(argv[3]), height = std::stoi(argv[4]);
  if (rgb.size() != size_t(width) * height * 3) return 3;
  int8_t output[64 * 64 * 3];
  if (!PotatoIoT::prepareRgb(rgb.data(), width, height, std::stof(argv[5]), std::stoi(argv[6]), output)) return 4;
  std::ofstream result(argv[7], std::ios::binary);
  result.write(reinterpret_cast<const char*>(output), sizeof(output));
  return result.good() ? 0 : 5;
}
