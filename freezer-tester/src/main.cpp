// Boat freezer tester: Danfoss 101N0210 + ESP32-2432S028R. It only listens; it never drives the freezer.
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <Wire.h>
#include <XPT2046_Touchscreen.h>
#include "store.h"

const int PIN_FLASH = 35;              // optocoupler collector, 10k to 3.3 V, low = LED lit
const int PIN_SDA = 27, PIN_SCL = 22;  // CN1
const int PIN_RED = 4, PIN_GREEN = 16, PIN_BLUE = 17;  // on-board LED, low = on
const uint8_t ADS = 0x48;              // ADS1115 with ADDR tied to GND
const float DIVIDER = 11.0f;           // 100k over 10k

TFT_eSPI tft;
SPIClass touchSpi(VSPI);
XPT2046_Touchscreen touch(33, 36);
Preferences prefs;

// The decoder runs in its own task so that drawing the screen never makes it miss a flash.
FlashDecoder decoder;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
void flashTask(void *) {
  for (;;) {
    bool lit = digitalRead(PIN_FLASH) == LOW;
    portENTER_CRITICAL(&mux);
    decoder.update(millis(), lit);
    portEXIT_CRITICAL(&mux);
    digitalWrite(PIN_RED, lit ? LOW : HIGH);
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

float calBattery = 1, calPlus = 1;
Volts now;
float rawBattery = NAN, rawPlus = NAN, temperature = NAN;
bool adsOk = false;
float lowBattery, lowController, highLost, lowTemp, highTemp;
int page = 0;
const int PAGES = 4;

#ifdef STORAGE_TEST
const uint32_t RECORD_MS = 100;
#else
const uint32_t RECORD_MS = 60000;
#endif
Store store;
Minute minute;
const int RECENT = 1440;  // the last 24 hours of running, for the graph
Rec recent[RECENT];
int recentCount = 0, recentNext = 0;
uint16_t session = 0;     // 0 until something is recorded since switch-on
bool graphStale = true;

void remember(const Rec &r) {
  recent[recentNext] = r;
  recentNext = (recentNext + 1) % RECENT;
  if (recentCount < RECENT) recentCount++;
  graphStale = true;
}
const Rec &recentAt(int i) { return recent[(recentNext - recentCount + i + RECENT) % RECENT]; }

void record() {
  if (minute.empty()) return;
  if (!session) { session = prefs.getUShort("s", 0) + 1; prefs.putUShort("s", session); }
  Rec r = minute.finish(session, millis() / 1000);
  remember(r);
  if (!store.append(r)) Serial.println("# history could not be saved");
}
bool redraw = true;

void resetRecords() { lowBattery = lowController = highLost = lowTemp = highTemp = NAN; }
void keepLow(float &r, float v) { if (!isnan(v) && (isnan(r) || v < r)) r = v; }
void keepHigh(float &r, float v) { if (!isnan(v) && (isnan(r) || v > r)) r = v; }

// One single-ended reading, +/-4.096 V range, 860 samples a second.
bool adsRead(uint8_t ch, float &volts) {
  Wire.beginTransmission(ADS);
  Wire.write(0x01); Wire.write(0xC3 | (ch << 4)); Wire.write(0xE3);
  if (Wire.endTransmission()) return false;
  delay(2);
  Wire.beginTransmission(ADS);
  Wire.write(0x00);
  if (Wire.endTransmission() || Wire.requestFrom(ADS, (uint8_t)2) != 2) return false;
  int hi = Wire.read(), lo = Wire.read();
  volts = (int16_t)((hi << 8) | lo) * 4.096f / 32768.0f;
  return true;
}

void measure() {
  // Interleave the channels so a sagging supply is seen by all of them together.
  float sum[4] = {0, 0, 0, 0};
  adsOk = true;
  for (int i = 0; i < 4 && adsOk; i++)
    for (int ch = 0; ch < 4 && adsOk; ch++) {
      float v = 0;
      adsOk = adsRead(ch, v);
      sum[ch] += v / 4;
    }
  if (!adsOk) { now = Volts(); rawBattery = rawPlus = temperature = NAN; return; }
  rawBattery = sum[0] * DIVIDER;
  rawPlus = sum[1] * DIVIDER;
  now.battery = rawBattery * calBattery;
  now.plus = rawPlus * calPlus;
  now.minus = sum[2];
  temperature = ntcCelsius(sum[3]);
  // Clipping on leads would otherwise be recorded as a voltage dip.
  if (now.battery > 5 && now.controller() > 5) {
    keepLow(lowBattery, now.battery);
    keepLow(lowController, now.controller());
    keepHigh(highLost, now.lost());
  }
  keepLow(lowTemp, temperature);
  keepHigh(highTemp, temperature);
}

FlashDecoder flashes() {
  portENTER_CRITICAL(&mux);
  FlashDecoder d = decoder;
  portEXIT_CRITICAL(&mux);
  return d;
}

String num(float v, const char *unit) { return isnan(v) ? String("--") : String(v, 1) + unit; }
String temp(float c) { return isnan(c) ? String("no probe") : String(c, 1) + " C  " + String(c * 1.8f + 32, 0) + " F"; }

void row(int y, const char *label, const String &value, uint16_t colour = TFT_WHITE) {
  tft.setTextDatum(TL_DATUM);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString(label, 10, y + 5, 2);
  tft.setTextDatum(TR_DATUM);
  tft.setTextPadding(185);
  tft.setTextColor(colour, TFT_BLACK);
  tft.drawString(value, 310, y, 4);
}

void wrap(const char *text, int y) {
  tft.setTextDatum(TL_DATUM);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  String line, word;
  for (const char *p = text;; p++) {
    if (*p && *p != ' ') { word += *p; continue; }
    String joined = line.length() ? line + " " + word : word;
    if (tft.textWidth(joined, 2) > 300) { tft.drawString(line, 10, y, 2); y += 19; line = word; }
    else line = joined;
    word = "";
    if (!*p) break;
  }
  tft.drawString(line, 10, y, 2);
}

// Each column is the worst of six records. Grey line = tool switched on, red tick = fault flashed.
void graph(int top, const char *label, bool volts) {
  const int X = 45, PER = 6, W = RECENT / PER, H = 62;
  float col[W], lo = NAN, hi = NAN;
  int cols = (recentCount + PER - 1) / PER;
  for (int c = 0; c < cols; c++) {
    col[c] = NAN;
    for (int i = c * PER; i < c * PER + PER && i < recentCount; i++) {
      float v = volts ? unpacked(recentAt(i).controller, 100) : unpacked(recentAt(i).temp, 10);
      if (volts) keepLow(col[c], v); else keepHigh(col[c], v);
    }
    keepLow(lo, col[c]); keepHigh(hi, col[c]);
  }
  tft.setTextDatum(TL_DATUM);
  tft.setTextPadding(0);
  tft.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  tft.drawString(label, 10, top, 2);
  int y0 = top + 18;
  tft.drawRect(X - 1, y0 - 1, W + 2, H + 2, TFT_DARKGREY);
  if (isnan(lo)) { tft.drawString("no readings", X + 10, y0 + 22, 2); return; }
  float cut = hi > 18 ? 22.8f : 10.4f;
  if (volts) { keepLow(lo, cut); keepHigh(hi, cut); }
  float pad = (hi - lo) * 0.08f + 0.3f;
  lo -= pad; hi += pad;
  auto yAt = [&](float v) { return y0 + H - 1 - (int)((v - lo) / (hi - lo) * (H - 1)); };
  tft.setTextDatum(TR_DATUM);
  tft.drawString(String(hi, 0), X - 5, y0 - 2, 2);
  tft.drawString(String(lo, 0), X - 5, y0 + H - 14, 2);
  if (volts) for (int x = 0; x < W; x += 6) tft.drawFastHLine(X + x, yAt(cut), 3, TFT_ORANGE);
  int prev = -1;
  for (int c = 0; c < cols; c++) {
    int x = X + c;
    bool fault = false, started = false;
    for (int i = c * PER; i < c * PER + PER && i < recentCount; i++) {
      if (recentAt(i).fault) fault = true;
      if (i && recentAt(i).session != recentAt(i - 1).session) started = true;
    }
    if (started) { tft.drawFastVLine(x, y0, H, TFT_DARKGREY); prev = -1; }
    if (fault) tft.drawFastVLine(x, y0, 7, TFT_RED);
    if (isnan(col[c])) { prev = -1; continue; }
    int y = yAt(col[c]);
    if (prev < 0) tft.drawPixel(x, y, TFT_CYAN); else tft.drawLine(x - 1, prev, x, y, TFT_CYAN);
    prev = y;
  }
}

void draw() {
  static char shownTitle[40] = "";
  static char shownDetail[260] = "";
  static int shownBar = -1;
  FlashDecoder d = flashes();
  Advice a = advise(now, d.code, d.steady);
  if (redraw) { tft.fillScreen(TFT_BLACK); shownTitle[0] = shownDetail[0] = 0; shownBar = -1; }

  if (strcmp(a.title, shownTitle) || shownBar != a.alert) {
    uint16_t bg = a.alert ? TFT_RED : TFT_DARKGREEN;
    tft.fillRect(0, 0, 320, 38, bg);
    tft.setTextDatum(ML_DATUM);
    tft.setTextPadding(0);
    tft.setTextColor(TFT_WHITE, bg);
    tft.drawString(a.title, 10, 20, 4);
    strcpy(shownTitle, a.title);
    shownBar = a.alert;
  }

  if (page == 0) {
    String f = d.code ? String(d.code) + (d.code == 1 ? " flash" : " flashes") : d.steady ? "on steady" : d.checking ? "counting" : "none";
    row(50, "Fault code", f, d.code ? TFT_ORANGE : TFT_WHITE);
    row(82, "Battery", num(now.battery, " V"));
    row(114, "Controller", num(now.controller(), " V"));
    row(146, "Lost in cables", num(now.lost(), " V"), now.ok() && now.lost() > now.nominal() * 0.03f ? TFT_ORANGE : TFT_WHITE);
    row(178, "Temperature", temp(temperature));
  } else if (page == 1) {
    if (strcmp(a.detail, shownDetail)) {
      tft.fillRect(0, 40, 320, 175, TFT_BLACK);
      wrap(a.detail, 52);
      strcpy(shownDetail, a.detail);
    }
  } else if (page == 3) {
    if (redraw || graphStale) {
      tft.fillRect(0, 40, 320, 175, TFT_BLACK);
      graph(42, "Lowest controller voltage, last 24 h of running", true);
      graph(128, "Temperature, C", false);
      graphStale = false;
    }
  } else {
    row(50, "Last fault", d.last ? String(d.last) + ", " + String((millis() - d.lastAt) / 60000) + " min ago" : String("none"));
    row(82, "Lowest battery", num(lowBattery, " V"));
    row(114, "Lowest controller", num(lowController, " V"));
    row(146, "Most lost", num(highLost, " V"));
    row(178, "Temp low / high", isnan(lowTemp) ? String("no probe") : String(lowTemp, 1) + " / " + String(highTemp, 1) + " C");
  }
  if (redraw) {
    const char *foot[] = {"Tap: what to do", "Tap: lows and highs", "Tap: history   Hold 2 s: clear", "Tap: live readings"};
    tft.setTextDatum(TL_DATUM);
    tft.setTextPadding(0);
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(foot[page], 10, 218, 2);
    redraw = false;
  }
}

void clearRecords() {
  resetRecords();
  portENTER_CRITICAL(&mux);
  decoder.forget();
  portEXIT_CRITICAL(&mux);
  redraw = true;
}

void checkTouch() {
  static uint32_t downAt = 0, seenAt = 0;
  static bool down = false, held = false;
  uint32_t t = millis();
  if (touch.touched()) {
    seenAt = t;
    if (!down) { down = true; held = false; downAt = t; }
    if (!held && page == 2 && t - downAt > 2000) { held = true; clearRecords(); }
  } else if (down && t - seenAt > 60) {
    down = false;
    if (!held) { page = (page + 1) % PAGES; redraw = true; }
  }
}

void dump(uint32_t skip) {
  uint32_t n = 0;
  char line[96];
  Serial.println("# history begin");
  Serial.println("session,seconds,fault,battery_low_V,controller_low_V,lost_high_V,temp_C");
  store.each(skip, [&](const Rec &r) { csv(r, line, sizeof line); Serial.println(line); n++; });
  Serial.printf("# history end %lu\n", (unsigned long)n);
}

// "cal 12.65": both + leads on the same point, value from a trusted multimeter.
void checkSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { if (line.length() < 40) line += c; continue; }
    line.trim();
    if (line == "clear") { clearRecords(); Serial.println("# cleared"); }
    else if (line == "dump") dump(0);
    else if (line == "erase history") {
      store.erase(); recentCount = recentNext = 0; graphStale = true;
      Serial.println("# history erased");
    } else if (line == "cal reset") {
      calBattery = calPlus = 1; prefs.remove("b"); prefs.remove("p"); Serial.println("# calibration removed");
    } else if (line.startsWith("cal ")) {
      float v = line.substring(4).toFloat(), b = v / rawBattery, p = v / rawPlus;
      if (v > 5 && fabsf(b - 1) < 0.1f && fabsf(p - 1) < 0.1f) {
        calBattery = b; calPlus = p;
        prefs.putFloat("b", b); prefs.putFloat("p", p);
        clearRecords();
        Serial.printf("# calibrated: battery x%.4f, controller x%.4f\n", b, p);
      } else Serial.println("# refused: more than 10% out. Check the leads and resistors first.");
    } else if (line.length()) Serial.println("# commands: dump, erase history, cal <volts>, cal reset, clear");
    line = "";
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_FLASH, INPUT);
  for (int p : {PIN_RED, PIN_GREEN, PIN_BLUE}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  resetRecords();
  prefs.begin("tester");
  if (prefs.isKey("b")) calBattery = prefs.getFloat("b", 1);
  if (prefs.isKey("p")) calPlus = prefs.getFloat("p", 1);
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  touchSpi.begin(25, 39, 32, 33);
  touch.begin(touchSpi);
  touch.setRotation(1);
  Wire.begin(PIN_SDA, PIN_SCL, 100000);
  Wire.setTimeOut(20);
  xTaskCreatePinnedToCore(flashTask, "flash", 2048, nullptr, 3, nullptr, 0);
  store.begin();
  store.each(store.count() > RECENT ? store.count() - RECENT : 0, remember);
  Serial.printf("# history: %s, %lu records\n", store.ok ? "ready" : "NOT AVAILABLE", (unsigned long)store.count());
  Serial.println("seconds,fault,battery_V,controller_V,lost_plus_V,lost_minus_V,temp_C");
}

void loop() {
  static uint32_t measuredAt = 0, drawnAt = 0, loggedAt = 0, recordedAt = 0;
  uint32_t t = millis();
  checkTouch();
  checkSerial();
  if (t - measuredAt >= 100) { measuredAt = t; measure(); minute.add(now, temperature, flashes().code); }
#ifdef STORAGE_TEST
  static uint32_t made = 0;  // made-up readings, to fill the storage quickly
  if (made < 300) { Volts v; v.battery = 12.6f; v.plus = 12.5f - made % 20 * 0.1f; v.minus = 0.05f; minute.add(v, -18.0f + (int)(made % 7), made % 50 == 0); }
#endif
  if (t - recordedAt >= RECORD_MS) {
    recordedAt = t;
    record();
#ifdef STORAGE_TEST
    if (++made == 300) Serial.printf("# test done, %lu kept\n", (unsigned long)store.count());
#endif
  }
  if (redraw || t - drawnAt >= 300) { drawnAt = t; draw(); }
  if (t - loggedAt >= 1000) {
    loggedAt = t;
    Serial.printf("%lu,%d,%.2f,%.2f,%.2f,%.2f,%.1f\n", (unsigned long)(t / 1000), flashes().code, now.battery, now.controller(), now.lostPlus(), now.lostMinus(), temperature);
  }
  delay(5);
}
