#include "../src/history.h"
#include <initializer_list>
#include <string.h>
int fails = 0, runs = 0;
#define CHECK(c, ...) do { runs++; if (!(c)) { fails++; printf("FAIL %s:%d ", #c, __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
static bool led(uint32_t t, int n, uint32_t gap) { t %= 4000; return t < n * (250 + gap) && t % (250 + gap) < 250; }
int main() {
  for (int n = 1; n <= 5; n++) for (uint32_t gap : {150u, 250u, 400u, 500u}) for (uint32_t off = 0; off < 4000; off += 90) {
    FlashDecoder d; int wrong = 0;
    for (uint32_t t = 0; t < 20000; t += 5) { d.update(t, led(t + off, n, gap)); if (d.code && d.code != n) wrong++; }
    CHECK(d.code == n && !wrong, "n=%d gap=%u off=%u got %d wrong %d", n, gap, off, d.code, wrong);
    for (uint32_t t = 20000; t < 36000; t += 5) d.update(t, false);
    CHECK(d.code == 0 && d.last == n, "expiry n=%d code=%d last=%d", n, d.code, d.last);
  }
  { FlashDecoder d; for (uint32_t t = 0; t < 30000; t += 5) d.update(t, t % 700 < 15); CHECK(!d.code && !d.last, "noise"); }
  { FlashDecoder d; for (uint32_t t = 0; t < 9000; t += 5) d.update(t, true); CHECK(d.steady && !d.code, "steady"); }
  { FlashDecoder d; uint32_t s = 0xFFFFFFFFu - 9000; for (uint32_t i = 0; i < 20000; i += 5) d.update(s + i, led(i, 3, 250)); CHECK(d.code == 3, "millis wrap %d", d.code); }
  { FlashDecoder d; for (uint32_t t = 0; t < 40000; t += 5) d.update(t, led(t, t < 20000 ? 1 : 4, 250)); CHECK(d.code == 4, "change %d", d.code); }
  auto near = [](float a, float b) { return fabsf(a - b) < 0.3f; };
  CHECK(near(ntcCelsius(1.65f), 25), "%f", ntcCelsius(1.65f));
  CHECK(near(ntcCelsius(3.3f * 0.7654f), 0.8f) || ntcCelsius(2.526f) < 5, "%f", ntcCelsius(2.526f));
  CHECK(isnan(ntcCelsius(3.3f)) && isnan(ntcCelsius(0)), "open/short");
  CHECK(ntcCelsius(3.05f) < -20 && ntcCelsius(3.05f) > -30, "cold %f", ntcCelsius(3.05f));
  auto A = [](float b, float p, float m, int c, const char *want) { Volts v; v.battery = b; v.plus = p; v.minus = m; Advice a = advise(v, c, false);
    CHECK(!strcmp(a.title, want), "%.1f %.1f %.1f c%d -> %s", b, p, m, c, a.title); CHECK(strlen(a.detail) < sizeof a.detail - 1, "cut off: %s", a.title); };
  A(12.7, 12.6, .05, 0, "No electrical fault seen"); A(12.4, 11.0, .6, 1, "Voltage lost in wiring"); A(10.6, 10.5, .05, 1, "Battery is low");
  A(12.6, 0, 0, 0, "No power at controller"); A(0, 0, 0, 0, "Check the battery lead"); A(12.6, 12.5, .05, 1, "Battery voltage cut-out");
  A(12.6, 12.5, .05, 3, "Motor won't start"); A(25.4, 23.9, .1, 1, "Voltage lost in wiring"); A(25.4, 25.3, .1, 0, "No electrical fault seen");
  A(22.9, 22.8, .05, 1, "Battery is low"); A(17.6, 17.5, .05, 1, "Voltage too high"); A(12.0, 12.9, 0, 0, "Readings don't add up");
  A(NAN, NAN, NAN, 5, "Controller too hot"); A(NAN, NAN, NAN, 0, "No voltage readings"); A(NAN, NAN, NAN, 1, "Battery voltage cut-out");
  A(12.6, 12.5, .05, 2, "Fan over-current"); A(12.6, 12.5, .05, 4, "Motor speed too low");
  { Minute m; CHECK(m.empty(), "new minute"); Volts v; m.add(v, NAN, 0); CHECK(m.empty(), "nothing connected");
    v.battery = 12.6f; v.plus = 12.5f; v.minus = .05f; for (int i = 0; i < 500; i++) m.add(v, -18, 0);
    v.battery = 12.2f; v.plus = 10.6f; v.minus = .3f; m.add(v, -18, 1);          // one short dip
    Volts off; off.battery = 12.6f; off.plus = off.minus = 0; for (int i = 0; i < 20; i++) m.add(off, -18, 0);  // clip moved
    Rec r = m.finish(7, 3600); char s[96]; csv(r, s, sizeof s);
    CHECK(!strcmp(s, "7,3600,1,12.20,10.30,1.90,-18.0"), "%s", s); CHECK(valid(r) && m.empty(), "check/reset");
    for (size_t i = 0; i < sizeof r; i++) for (int b = 0; b < 8; b++) { Rec x = r; ((uint8_t *)&x)[i] ^= 1 << b; CHECK(!valid(x), "damage byte %zu", i); }
    Rec blank; memset(&blank, 0xFF, sizeof blank); CHECK(!valid(blank), "erased flash"); memset(&blank, 0, sizeof blank); CHECK(!valid(blank), "zeros"); }
  { Minute m; Volts off; off.battery = 12.6f; off.plus = off.minus = 0; for (int i = 0; i < 300; i++) m.add(off, NAN, 0);
    char s[96]; csv(m.finish(1, 60), s, sizeof s); CHECK(!strcmp(s, "1,60,0,12.60,0.00,12.60,"), "dead supply %s", s); }
  { Minute m; Volts none; m.add(none, NAN, 3); char s[96]; csv(m.finish(1, 60), s, sizeof s); CHECK(!strcmp(s, "1,60,3,,,,"), "fault only %s", s); }
  printf("%d checks, %d failed\n", runs, fails); return fails > 0;
}
