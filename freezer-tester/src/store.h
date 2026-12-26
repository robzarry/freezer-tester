// Keeps history records in the board's flash as numbered files. The oldest file is dropped when full.
#pragma once
#include <LittleFS.h>
#include "history.h"

#ifdef STORAGE_TEST
const uint32_t PER_FILE = 40, MAX_FILES = 4;
#else
const uint32_t PER_FILE = 4096, MAX_FILES = 16;  // 65,536 minutes: about 45 days of running
#endif

class Store {
 public:
  bool ok = false;
  bool begin() {
    ok = LittleFS.begin(true);  // formats the space the first time
    if (!ok) return false;
    LittleFS.mkdir("/h");
    first_ = UINT32_MAX; last_ = 0;
    File dir = LittleFS.open("/h");
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
      uint32_t n = strtoul(f.name(), nullptr, 10);
      if (!n) continue;
      if (n < first_) first_ = n;
      if (n > last_) { last_ = n; inLast_ = f.size() / sizeof(Rec); if (f.size() % sizeof(Rec)) inLast_ = PER_FILE; }
    }
    if (!last_) { first_ = last_ = 1; inLast_ = 0; }
    return true;
  }
  bool append(const Rec &r) {
    if (!ok) return false;
    if (inLast_ >= PER_FILE) { last_++; inLast_ = 0; }
    while (last_ - first_ >= MAX_FILES) LittleFS.remove(name(first_++));
    File f = LittleFS.open(name(last_), "a");
    bool done = f && f.write((const uint8_t *)&r, sizeof r) == sizeof r;
    if (f) f.close();
    if (done) inLast_++;
    return done;
  }
  uint32_t count() const { return ok ? (last_ - first_) * PER_FILE + inLast_ : 0; }
  // Calls fn for each good record, leaving out the first `skip`.
  template <class F> void each(uint32_t skip, F fn) {
    if (!ok) return;
    for (uint32_t n = first_ + skip / PER_FILE; n <= last_; n++) {
      File f = LittleFS.open(name(n), "r");
      if (!f) continue;
      if (n == first_ + skip / PER_FILE) f.seek(skip % PER_FILE * sizeof(Rec));
      Rec buf[32];
      size_t got;
      while ((got = f.read((uint8_t *)buf, sizeof buf) / sizeof(Rec)) > 0)
        for (size_t i = 0; i < got; i++) if (valid(buf[i])) fn(buf[i]);
      f.close();
    }
  }
  void erase() {
    if (!ok) return;
    for (; first_ <= last_; first_++) LittleFS.remove(name(first_));
    first_ = last_ = 1; inLast_ = 0;
  }

 private:
  uint32_t first_ = 1, last_ = 1, inLast_ = 0;
  String name(uint32_t n) { char b[16]; snprintf(b, sizeof b, "/h/%06lu", (unsigned long)n); return b; }
};
