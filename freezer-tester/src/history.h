// One history record a minute. No Arduino code here, so it can be tested on a computer.
#pragma once
#include "logic.h"

struct Rec {
  uint16_t session;  // goes up by one each time the tool is switched on and records something
  uint8_t fault;
  uint8_t check;
  uint32_t sec;      // since switch-on: the board has no clock
  int16_t battery, controller, lost;  // lowest, lowest, highest in the minute, 0.01 V
  int16_t temp;      // average, 0.1 C
};
static_assert(sizeof(Rec) == 16, "record size");
const int16_t MISSING = INT16_MIN;

inline int16_t packed(float v, float scale) {
  if (isnan(v)) return MISSING;
  v = roundf(v * scale);
  return v > 32767 ? 32767 : v < -32767 ? -32767 : (int16_t)v;
}
inline float unpacked(int16_t v, float scale) { return v == MISSING ? NAN : v / scale; }
inline uint8_t checksum(Rec r) {
  r.check = 0;
  uint8_t c = 0xA5;
  for (size_t i = 0; i < sizeof r; i++) c = (uint8_t)((c << 1 | c >> 7) ^ ((const uint8_t *)&r)[i]);
  return c;
}
inline bool valid(const Rec &r) { return r.check == checksum(r); }

inline int csv(const Rec &r, char *out, size_t size) {
  int n = snprintf(out, size, "%u,%lu,%u", r.session, (unsigned long)r.sec, r.fault);
  const int16_t v[4] = {r.battery, r.controller, r.lost, r.temp};
  for (int i = 0; i < 4; i++)
    n += v[i] == MISSING ? snprintf(out + n, size - n, ",") : snprintf(out + n, size - n, i < 3 ? ",%.2f" : ",%.1f", v[i] / (i < 3 ? 100.0f : 10.0f));
  return n;
}

// Collects a minute of readings and keeps the worst of them.
class Minute {
 public:
  Minute() { reset(); }
  void add(const Volts &v, float temp, int code) {
    if (code) fault_ = code;
    if (!isnan(temp)) { tempSum_ += temp; temps_++; }
    if (!v.ok() || v.battery < 5) return;  // battery lead not clipped on
    volts_++;
    if (isnan(battery_) || v.battery < battery_) battery_ = v.battery;
    if (v.controller() > 5) {
      if (isnan(controller_) || v.controller() < controller_) controller_ = v.controller();
      if (isnan(lost_) || v.lost() > lost_) lost_ = v.lost();
    } else {
      dead_++; deadV_ = v.controller(); deadLost_ = v.lost();
    }
  }
  bool empty() const { return !fault_ && !temps_ && !volts_; }
  Rec finish(uint16_t session, uint32_t sec) {
    // No supply for a sixth of the minute is a fault. Less is probably a clip being moved.
    if (dead_ && dead_ * 6 >= volts_) { controller_ = deadV_; lost_ = deadLost_; }
    Rec r;
    r.session = session; r.fault = (uint8_t)fault_; r.check = 0; r.sec = sec;
    r.battery = packed(battery_, 100); r.controller = packed(controller_, 100); r.lost = packed(lost_, 100);
    r.temp = packed(temps_ ? tempSum_ / temps_ : NAN, 10);
    r.check = checksum(r);
    reset();
    return r;
  }

 private:
  int fault_, temps_, volts_, dead_;
  float tempSum_, battery_, controller_, lost_, deadV_, deadLost_;
  void reset() { fault_ = temps_ = volts_ = dead_ = 0; tempSum_ = deadV_ = deadLost_ = 0; battery_ = controller_ = lost_ = NAN; }
};
