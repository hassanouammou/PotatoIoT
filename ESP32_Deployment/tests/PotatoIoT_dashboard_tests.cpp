// PotatoIoT: a rejected or newer frame must never mix photo and prediction.
#include "../PotatoIoT_ESP32/PotatoIoT_dashboard_state.h"
#include <cassert>
#include <limits>
#include <iostream>
int main() {
  PotatoIoTWeb::SoilState soil;
  assert(!soil.calibrated() && std::isnan(soil.percent(2048)));
  soil.dry = 3500; soil.wet = 1000;
  assert(soil.calibrated() && soil.percent(3500) == 0 && soil.percent(1000) == 100);
  assert(soil.percent(2250) == 50 && soil.percent(4000) == 0 && soil.percent(0) == 100);
  soil.dry = 1000; soil.wet = 3500;
  assert(soil.percent(2250) == 50); // Support either sensor polarity.
  soil.wet = 1030; assert(!soil.calibrated());
  for (uint32_t i=0;i<75;++i) soil.sample(1000+i, i%2, i*5000);
  assert(soil.count == 60 && soil.samples == 75 && soil.raw == 1074);
  assert(soil.point(0).raw == 1015 && soil.point(59).raw == 1074);
  soil.sample(1800,0,375000); assert(soil.count == 60 && soil.samples == 76);
  soil.sample(1850,1,375999); assert(soil.point(59).raw == 1800 && soil.raw == 1850);
  PotatoIoTWeb::SoilState rollover;
  rollover.sample(10,0,UINT32_MAX-1000); rollover.sample(20,1,4500);
  assert(rollover.count == 2 && rollover.point(1).raw == 20);
  uint8_t storage[8] = {}, destination[10];
  std::memset(destination, 0xA5, sizeof(destination));
  PotatoIoTWeb::DashboardState state(storage, sizeof(storage));
  const uint8_t first[] = {0xFF,0xD8,1,0xFF,0xD9}, second[] = {0xFF,0xD8,2,0xFF,0xD9};
  const int8_t healthy[] = {127,-128,-128}, blight[] = {-128,127,-128};
  size_t length = 0;
  assert(!state.snapshot.hasResult && !state.copyPhoto(0, destination, 10, length));
  assert(state.publish(first, 5, 42, healthy, 1.f/256, -128, 165, 180, 100, 1, 0));
  assert(state.snapshot.version == 1 && state.snapshot.sequence == 42 && state.snapshot.predicted == 0);
  assert(state.snapshot.probabilities[0] == 255.f/256);
  assert(state.copyPhoto(1, destination+1, 8, length) && length == 5);
  assert(destination[0] == 0xA5 && destination[6] == 0xA5 && std::memcmp(first,destination+1,5) == 0);
  assert(!state.copyPhoto(2, destination, 10, length));
  assert(!state.copyPhoto(1, destination, 4, length));
  assert(!state.publish(second, 9, 43, blight, 1.f/256, -128, 165, 180, 200, 2, 0));
  assert(!state.publish(second, 5, 43, blight, std::numeric_limits<float>::quiet_NaN(), -128, 165, 180, 200, 2, 0));
  state.activity(PotatoIoTWeb::Activity::Error, 1, 1, "CRC rejected"); state.settle();
  assert(state.snapshot.activity == PotatoIoTWeb::Activity::Error);
  assert(state.snapshot.version == 1 && state.copyPhoto(1, destination, 10, length));
  assert(std::memcmp(destination, first, 5) == 0 && state.snapshot.predicted == 0);
  assert(state.publish(second, 5, 1, blight, 1.f/256, -128, 160, 175, 300, 2, 1));
  assert(state.snapshot.version == 2 && state.snapshot.sequence == 1 && state.snapshot.predicted == 1);
  assert(!state.copyPhoto(1, destination, 10, length));
  assert(state.copyPhoto(2, destination, 10, length) && std::memcmp(destination,second,5) == 0);
  state.snapshot.version = UINT32_MAX;
  assert(state.publish(first,5,2,healthy,1.f/256,-128,165,180,400,3,1) && state.snapshot.version == 1);
  assert(state.publish(second,5,9,blight,1.f/256,-128,160,170,500,4,1,true));
  assert(state.snapshot.imported);
  PotatoIoTWeb::ActionInbox inbox(storage, sizeof(storage));
  assert(inbox.beginUpload(100) && !inbox.queueCapture(100));
  assert(inbox.append(first, 5) && !inbox.append(first,5) && inbox.length == 5);
  assert(inbox.finishUpload());
  uint32_t request = 0;
  assert(!inbox.takeImport(destination, 4, length, request));
  assert(inbox.takeImport(destination, 10, length, request) && length == 5);
  assert(std::memcmp(destination,first,5) == 0 && inbox.busy());
  inbox.clear();
  assert(inbox.queueCapture(UINT32_MAX-5));
  assert(!inbox.beginUpload(10));
  assert(inbox.takeCapture(UINT32_MAX-5,request));
  inbox.acknowledge(request+1, 42); assert(!inbox.requestedFrame(42));
  inbox.acknowledge(request, 42); assert(inbox.requestedFrame(42) && !inbox.requestedFrame(43));
  assert(!inbox.timedOut(5) && !inbox.timedOut(20000) && inbox.timedOut(45000));
  inbox.clear();
  assert(inbox.beginUpload(100) && !inbox.finishUpload());
  assert(inbox.timedOut(20100)); inbox.clear();
  std::cout << "PotatoIoT dashboard state: PASS\n";
}
