// Fault decoding and diagnosis. No Arduino code here, so it can be tested on a computer.
// Limits and codes are from Danfoss's 101N0210 instruction sheet and BD35F data sheet.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>

// Counts LED flashes on terminal D. The sheet gives 1/4 s flashes, repeating every 4 s.
// It does not give the gap between flashes, so a group ends after GROUP_GAP of darkness.
class FlashDecoder {
 public:
  static const uint32_t DEBOUNCE = 30, MIN_ON = 100, MAX_ON = 600, GROUP_GAP = 700, STEADY = 1500, EXPIRE = 10000;
  int code = 0;           // fault being flashed now, 0 = none
  int last = 0;           // last confirmed fault
  uint32_t lastAt = 0;
  bool steady = false;    // held on: not a fault code
  bool checking = false;  // flashes seen but not yet confirmed

  void update(uint32_t now, bool on) {
    if (on != cand_) { cand_ = on; candAt_ = now; }
    if (cand_ != lit_ && now - candAt_ >= DEBOUNCE) {
      lit_ = cand_;
      if (lit_) {
        onAt_ = candAt_;
        checking = code == 0;
      } else {
        uint32_t len = candAt_ - onAt_;
        offAt_ = candAt_;
        if (len >= MIN_ON && len <= MAX_ON) count_++; else bad_ = true;
        steady = false;
      }
    }
    if (lit_ && now - onAt_ > STEADY) { steady = true; checking = false; code = 0; }
    if (!lit_ && (count_ || bad_) && now - offAt_ >= GROUP_GAP) {
      int n = (!bad_ && count_ <= 5) ? count_ : 0;
      // The first group may have been joined part-way, so two in a row must agree.
      if (n && n == prev_) { code = last = n; lastAt = now; checking = false; }
      prev_ = n; count_ = 0; bad_ = false; groupAt_ = now;
    }
    if (!lit_ && !count_ && now - groupAt_ > EXPIRE) { code = 0; prev_ = 0; checking = false; }
  }
  void forget() { last = 0; }

 private:
  bool cand_ = false, lit_ = false, bad_ = false;
  int count_ = 0, prev_ = 0;
  uint32_t candAt_ = 0, onAt_ = 0, offAt_ = 0, groupAt_ = 0;
};

// NTC from input to ground, fixed resistor from input to the 3.3 V supply. NAN = open or shorted.
inline float ntcCelsius(float volts, float supply = 3.3f, float fixed = 10000, float r25 = 10000, float beta = 3950) {
  if (!(volts > 0.03f) || volts > supply * 0.985f) return NAN;
  float r = fixed * volts / (supply - volts);
  return 1.0f / (1.0f / 298.15f + logf(r / r25) / beta) - 273.15f;
}

// All voltages are relative to battery negative, where the tool's ground is clipped.
struct Volts {
  float battery = NAN, plus = NAN, minus = NAN;
  bool ok() const { return !isnan(battery) && !isnan(plus) && !isnan(minus); }
  float controller() const { return plus - minus; }
  float lostPlus() const { return battery - plus; }
  float lostMinus() const { return minus; }
  float lost() const { return battery - controller(); }
  bool is24() const { return (battery > plus ? battery : plus) > 18.0f; }
  float cutOut() const { return is24() ? 22.8f : 10.4f; }
  float cutIn() const { return is24() ? 24.2f : 11.7f; }
  float maxV() const { return is24() ? 31.5f : 17.0f; }
  float nominal() const { return is24() ? 24.0f : 12.0f; }
};

inline const char *faultName(int c) {
  switch (c) {
    case 1: return "Battery voltage cut-out";
    case 2: return "Fan over-current";
    case 3: return "Motor won't start";
    case 4: return "Motor speed too low";
    case 5: return "Controller too hot";
  }
  return "No fault flashes";
}

struct Advice { char title[40]; char detail[260]; bool alert; };

inline Advice advise(const Volts &v, int code, bool steady) {
  Advice a; a.alert = true;
  #define SAY(t, ...) (snprintf(a.title, sizeof a.title, "%s", t), snprintf(a.detail, sizeof a.detail, __VA_ARGS__))
  // Loose test leads look like faults, so rule them out first.
  if (v.ok() && v.battery < 5) {
    SAY("Check the battery lead", "The tool reads %.1f V at the battery. Check its battery + lead, fuse and ground clip before trusting anything else.", v.battery);
  } else if (v.ok() && v.lost() < -0.3f) {
    SAY("Readings don't add up", "The controller reads higher than the battery. Check the leads are not swapped, then calibrate.");
  } else if (v.ok() && v.controller() < v.nominal() * 0.5f) {
    SAY("No power at controller", "Battery is %.1f V but the controller has %.1f V. Check the tool's lead, then the 15 A fuse (7.5 A on 24 V), breaker and both cables.", v.battery, v.controller());
  } else if (v.ok() && v.controller() > v.maxV()) {
    SAY("Voltage too high", "%.1f V at the controller. Its limit is %.1f V. Check the charger or alternator regulator.", v.controller(), v.maxV());
  } else if (code == 2) {
    SAY(faultName(2), "The fan draws more than 1 A peak. Look for a seized or shorted fan. It must be a 12 V fan, even on 24 V.");
  } else if (code == 3) {
    SAY(faultName(3), "Pressure is too high or the rotor is stuck. Leave it off 30 min and retry. If it starts, check condenser cooling. If not, check the compressor windings: about 2.2 ohm each on a BD35F.");
  } else if (code == 4) {
    SAY(faultName(4), "It can't hold 1,850 rpm: overloaded. Check condenser fan, airflow and a very warm load in the box.");
  } else if (code == 5) {
    SAY(faultName(5), "Clean the condenser, check the fan and give the compartment air. It restarts once it cools.");
  } else if (v.ok() && v.lost() > v.nominal() * 0.03f) {
    SAY("Voltage lost in wiring", "%.1f V lost: %.1f V in the + cable, %.1f V in the - cable. Clean and tighten joints on the worse side, then check cable size.", v.lost(), v.lostPlus(), v.lostMinus());
  } else if (v.ok() && v.controller() <= v.cutOut() + 0.3f) {
    SAY("Battery is low", "%.1f V at the controller; it cuts out near %.1f V and restarts near %.1f V. Charge, then load-test the battery.", v.controller(), v.cutOut(), v.cutIn());
  } else if (code == 1) {
    SAY(faultName(1), "Voltage is outside limits but looks fine now. Watch the lowest reading while it tries to start. It restarts near %.1f V.", v.ok() ? v.cutIn() : 11.7f);
  } else if (steady) {
    SAY("D is on constantly", "This is not a fault code. Check the optocoupler wiring, and that D is not shorted to battery negative.");
  } else {
    a.alert = false;
    if (v.ok()) SAY("No electrical fault seen", "Voltage is good and no fault is flashing. If it is not running, suspect the thermostat. If it runs but stays warm, check frost, condenser and lid seal.");
    else SAY("No voltage readings", "The ADS1115 board is not answering. Fault flashes still work. Check its 3.3 V, GND, SDA (27) and SCL (22).");
  }
  #undef SAY
  return a;
}
