// Unit test for zigbee_pure helpers (src/zigbee/zigbee_pure.h).
#include <stdint.h>
#include <stdio.h>

#include "../zigbee/zigbee_pure.h"

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static void expectU8(uint8_t actual, uint8_t expected, const char* message) {
  if (actual != expected) {
    printf("FAIL: %s (got %u, expected %u)\n", message, (unsigned)actual,
           (unsigned)expected);
    failures++;
  }
}

static void testScaleTo254() {
  // Zero numerator and zero denominator always map to 0.
  expectU8(zigbee_pure::scaleTo254(0, 1), 0, "scaleTo254(0, 1)");
  expectU8(zigbee_pure::scaleTo254(0, 360), 0, "scaleTo254(0, 360)");
  expectU8(zigbee_pure::scaleTo254(0, 0), 0, "scaleTo254(0, 0)");
  expectU8(zigbee_pure::scaleTo254(100, 0), 0, "scaleTo254(100, 0)");

  // Round half up.
  expectU8(zigbee_pure::scaleTo254(1, 2), 127, "scaleTo254(1, 2)");
  expectU8(zigbee_pure::scaleTo254(1, 3), 85, "scaleTo254(1, 3)");
  expectU8(zigbee_pure::scaleTo254(120, 360), 85, "scaleTo254(120, 360)");
  expectU8(zigbee_pure::scaleTo254(240, 360), 169, "scaleTo254(240, 360)");

  // Full-scale ratio maps to 254 without exceeding uint8_t.
  expectU8(zigbee_pure::scaleTo254(1, 1), 254, "scaleTo254(1, 1)");
  expectU8(zigbee_pure::scaleTo254(360, 360), 254, "scaleTo254(360, 360)");
  expectU8(zigbee_pure::scaleTo254(255, 255), 254, "scaleTo254(255, 255)");

  // Typical saturation ratios.
  expectU8(zigbee_pure::scaleTo254(127, 255), 127, "scaleTo254(127, 255)");
  expectU8(zigbee_pure::scaleTo254(128, 255), 127, "scaleTo254(128, 255)");

  // Large operands that stay within uint32_t (avoid overflow edge).
  expectU8(zigbee_pure::scaleTo254(1000000, 1000000), 254,
           "scaleTo254(1000000, 1000000)");
  expectU8(zigbee_pure::scaleTo254(4000000, 8000000), 127,
           "scaleTo254(4000000, 8000000)");
}

static void testRgbToHueSat254() {
  uint8_t hue = 0;
  uint8_t saturation = 0;

  // Red: degrees 0, saturation 254.
  zigbee_pure::rgbToHueSat254(255, 0, 0, hue, saturation);
  expectU8(hue, 0, "red hue");
  expectU8(saturation, 254, "red saturation");

  // Green: degrees 120 -> 120*254/360 rounded = 85.
  zigbee_pure::rgbToHueSat254(0, 255, 0, hue, saturation);
  expectU8(hue, 85, "green hue");
  expectU8(saturation, 254, "green saturation");

  // Blue: degrees 240 -> 240*254/360 rounded = 169.
  zigbee_pure::rgbToHueSat254(0, 0, 255, hue, saturation);
  expectU8(hue, 169, "blue hue");
  expectU8(saturation, 254, "blue saturation");

  // Magenta: degrees -60 wrapped to 300 -> hue 212 (negative hue wrap fix).
  zigbee_pure::rgbToHueSat254(255, 0, 255, hue, saturation);
  expectU8(hue, 212, "magenta hue");
  expectU8(saturation, 254, "magenta saturation");

  // Yellow: degrees 60 -> hue 42.
  zigbee_pure::rgbToHueSat254(255, 255, 0, hue, saturation);
  expectU8(hue, 42, "yellow hue");
  expectU8(saturation, 254, "yellow saturation");

  // Cyan: degrees 180 -> 180*254/360 rounded = 127.
  zigbee_pure::rgbToHueSat254(0, 255, 255, hue, saturation);
  expectU8(hue, 127, "cyan hue");
  expectU8(saturation, 254, "cyan saturation");

  // White, gray, black: hue 0, saturation 0.
  zigbee_pure::rgbToHueSat254(255, 255, 255, hue, saturation);
  expectU8(hue, 0, "white hue");
  expectU8(saturation, 0, "white saturation");

  zigbee_pure::rgbToHueSat254(128, 128, 128, hue, saturation);
  expectU8(hue, 0, "gray hue");
  expectU8(saturation, 0, "gray saturation");

  zigbee_pure::rgbToHueSat254(0, 0, 0, hue, saturation);
  expectU8(hue, 0, "black hue");
  expectU8(saturation, 0, "black saturation");

  // Partial saturation: (255, 128, 128) -> delta 127 over max 255 = 127.
  zigbee_pure::rgbToHueSat254(255, 128, 128, hue, saturation);
  expectU8(hue, 0, "dim red hue");
  expectU8(saturation, 127, "dim red saturation");
}

static void testShouldStartZigbeeNow() {
  const uint32_t autoStartAt = 10000;

  // pending=false wins regardless of Wi-Fi state and time.
  expect(!zigbee_pure::shouldStartZigbeeNow(0, autoStartAt, false, false,
                                            false),
         "pending false, wifi disabled");
  expect(!zigbee_pure::shouldStartZigbeeNow(20000, autoStartAt, false, true,
                                            true),
         "pending false, wifi connected");
  expect(!zigbee_pure::shouldStartZigbeeNow(999999, 0, false, true, false),
         "pending false, stale now");

  // Wi-Fi disabled starts immediately when pending.
  expect(zigbee_pure::shouldStartZigbeeNow(0, autoStartAt, true, false,
                                           false),
         "wifi disabled starts immediately");
  expect(zigbee_pure::shouldStartZigbeeNow(5000, autoStartAt, true, false,
                                           false),
         "wifi disabled starts before autoStartAt");

  // Stale now before autoStartAt is ignored.
  expect(!zigbee_pure::shouldStartZigbeeNow(9999, autoStartAt, true, true,
                                            true),
         "now < autoStartAt");

  // Grace window: 2999ms false, 3000ms depends on Wi-Fi connection.
  expect(!zigbee_pure::shouldStartZigbeeNow(autoStartAt + 2999, autoStartAt,
                                            true, true, true),
         "elapsed 2999 wifi connected");
  expect(!zigbee_pure::shouldStartZigbeeNow(autoStartAt + 2999, autoStartAt,
                                            true, true, false),
         "elapsed 2999 wifi disconnected");
  expect(zigbee_pure::shouldStartZigbeeNow(autoStartAt + 3000, autoStartAt,
                                           true, true, true),
         "elapsed 3000 wifi connected");
  expect(!zigbee_pure::shouldStartZigbeeNow(autoStartAt + 3000, autoStartAt,
                                            true, true, false),
         "elapsed 3000 wifi disconnected");

  // Max wait window: 7999ms false when disconnected, 8000ms true.
  expect(!zigbee_pure::shouldStartZigbeeNow(autoStartAt + 7999, autoStartAt,
                                            true, true, false),
         "elapsed 7999 wifi disconnected");
  expect(zigbee_pure::shouldStartZigbeeNow(autoStartAt + 8000, autoStartAt,
                                           true, true, false),
         "elapsed 8000 wifi disconnected");
  expect(zigbee_pure::shouldStartZigbeeNow(autoStartAt + 8000, autoStartAt,
                                           true, true, true),
         "elapsed 8000 wifi connected");
}

static void testButtonShortBounceIgnored() {
  using namespace zigbee_pure;
  ButtonState state = {};

  // A press shorter than debounce never becomes stable.
  expect(buttonStep(state, true, 100) == ButtonEvent::None,
         "short bounce press start");
  expect(buttonStep(state, true, 129) == ButtonEvent::None,
         "short bounce press before debounce");
  expect(!state.stable, "short bounce still unstable");
  expect(buttonStep(state, false, 130) == ButtonEvent::None,
         "short bounce release");
  expect(buttonStep(state, false, 200) == ButtonEvent::None,
         "short bounce release settled");
  expect(!state.stable, "short bounce stays released");
}

static void testButtonTogglePress() {
  using namespace zigbee_pure;
  ButtonState state = {};

  // Press debounces at 30ms, hold < 5000ms, then release toggles once.
  expect(buttonStep(state, true, 1000) == ButtonEvent::None, "press raw");
  expect(buttonStep(state, true, 1029) == ButtonEvent::None,
         "press before debounce");
  expect(buttonStep(state, true, 1030) == ButtonEvent::None,
         "press debounced");
  expect(state.stable, "press stable");
  expect(state.pressStart == 1030, "pressStart set at debounce");
  expect(!state.longFired, "longFired cleared on press");

  expect(buttonStep(state, true, 6029) == ButtonEvent::None,
         "held 4999ms");
  expect(!state.longFired, "longFired not set at 4999ms");

  expect(buttonStep(state, false, 6100) == ButtonEvent::None,
         "release raw");
  expect(buttonStep(state, false, 6129) == ButtonEvent::None,
         "release before debounce");
  expect(buttonStep(state, false, 6130) == ButtonEvent::Toggle,
         "release toggles");
  expect(!state.stable, "released after toggle");

  // No extra event after release.
  expect(buttonStep(state, false, 6200) == ButtonEvent::None,
         "idle after toggle");
}

static void testButtonLongPress() {
  using namespace zigbee_pure;
  ButtonState state = {};

  expect(buttonStep(state, true, 100) == ButtonEvent::None, "lp press raw");
  expect(buttonStep(state, true, 130) == ButtonEvent::None,
         "lp press debounced");

  // Exactly 5000ms after pressStart triggers LongPress.
  expect(buttonStep(state, true, 5129) == ButtonEvent::None,
         "lp before 5000ms");
  expect(buttonStep(state, true, 5130) == ButtonEvent::LongPress,
         "lp at exactly 5000ms");
  expect(state.longFired, "longFired set");

  // Held further: LongPress fires only once.
  expect(buttonStep(state, true, 5200) == ButtonEvent::None,
         "lp no repeat at 5200");
  expect(buttonStep(state, true, 10000) == ButtonEvent::None,
         "lp no repeat at 10000");

  // Release after long press produces None, not Toggle.
  expect(buttonStep(state, false, 10100) == ButtonEvent::None,
         "lp release raw");
  expect(buttonStep(state, false, 10130) == ButtonEvent::None,
         "lp release debounced");
  expect(!state.stable, "lp released");
  expect(!state.longFired, "longFired reset on release");
}

static void testButtonSecondPressAndShortPress() {
  using namespace zigbee_pure;
  ButtonState state = {};

  // First press toggles.
  expect(buttonStep(state, true, 100) == ButtonEvent::None, "first press");
  expect(buttonStep(state, true, 130) == ButtonEvent::None,
         "first press debounced");
  expect(buttonStep(state, false, 500) == ButtonEvent::None,
         "first release raw");
  expect(buttonStep(state, false, 530) == ButtonEvent::Toggle,
         "first release toggle");

  // Second press after release works again.
  expect(buttonStep(state, true, 1000) == ButtonEvent::None,
         "second press raw");
  expect(buttonStep(state, true, 1030) == ButtonEvent::None,
         "second press debounced");
  expect(state.stable && !state.longFired, "second press state");
  expect(buttonStep(state, false, 1100) == ButtonEvent::None,
         "second release raw");
  expect(buttonStep(state, false, 1130) == ButtonEvent::Toggle,
         "second release toggle");

  // Press shorter than debounce then release is ignored.
  expect(buttonStep(state, true, 2000) == ButtonEvent::None,
         "short press raw");
  expect(buttonStep(state, true, 2010) == ButtonEvent::None,
         "short press still debouncing");
  expect(buttonStep(state, false, 2020) == ButtonEvent::None,
         "short press release raw");
  expect(buttonStep(state, false, 2050) == ButtonEvent::None,
         "short press release settled");
  expect(!state.stable, "short press never stable");
}

static void testLightReportMask() {
  expectU8(zigbee_pure::lightReportMask(false, false), 0,
           "report mask none");
  expectU8(zigbee_pure::lightReportMask(true, false),
           zigbee_pure::kLightReportOnOff, "report mask onOff");
  expectU8(zigbee_pure::lightReportMask(false, true),
           zigbee_pure::kLightReportLevel, "report mask level");
  expectU8(zigbee_pure::lightReportMask(true, true),
           zigbee_pure::kLightReportOnOff | zigbee_pure::kLightReportLevel,
           "report mask both");
}

int main() {
  testScaleTo254();
  testRgbToHueSat254();
  testShouldStartZigbeeNow();
  testButtonShortBounceIgnored();
  testButtonTogglePress();
  testButtonLongPress();
  testButtonSecondPressAndShortPress();
  testLightReportMask();

  if (failures == 0) {
    printf("All zigbee pure tests passed\n");
    return 0;
  }
  printf("%d zigbee pure test(s) failed\n", failures);
  return 1;
}
