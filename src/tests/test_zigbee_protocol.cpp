#include <stddef.h>
#include <stdio.h>

#include "../const/protocol.h"
#include "../zigbee/protocol.h"
#include "../zigbee/zigbee_service.h"

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static void expectOffset(size_t actual, size_t expected, const char* message) {
  if (actual != expected) {
    printf("FAIL: %s (got %lu, expected %lu)\n", message,
           (unsigned long)actual, (unsigned long)expected);
    failures++;
  }
}

static void testZigbeeLayout() {
  expectOffset(sizeof(Zigbee), 36, "sizeof Zigbee");
  expectOffset(offsetof(Zigbee, key), 0, "offsetof key");
  expectOffset(offsetof(Zigbee, command), 1, "offsetof command");
  expectOffset(offsetof(Zigbee, status), 2, "offsetof status");
  expectOffset(offsetof(Zigbee, role), 3, "offsetof role");
  expectOffset(offsetof(Zigbee, connected), 4, "offsetof connected");
  expectOffset(offsetof(Zigbee, onOff), 5, "offsetof onOff");
  expectOffset(offsetof(Zigbee, channel), 6, "offsetof channel");
  expectOffset(offsetof(Zigbee, flags), 7, "offsetof flags");
  expectOffset(offsetof(Zigbee, panId), 8, "offsetof panId");
  expectOffset(offsetof(Zigbee, shortAddr), 10, "offsetof shortAddr");
  expectOffset(offsetof(Zigbee, ieee), 12, "offsetof ieee");
  expectOffset(offsetof(Zigbee, level), 20, "offsetof level");
  expectOffset(offsetof(Zigbee, hue), 21, "offsetof hue");
  expectOffset(offsetof(Zigbee, saturation), 22, "offsetof saturation");
  expectOffset(offsetof(Zigbee, colorR), 23, "offsetof colorR");
  expectOffset(offsetof(Zigbee, colorG), 24, "offsetof colorG");
  expectOffset(offsetof(Zigbee, colorB), 25, "offsetof colorB");
  expectOffset(offsetof(Zigbee, adcRaw), 26, "offsetof adcRaw");
  expectOffset(offsetof(Zigbee, roleSetting), 28, "offsetof roleSetting");
  expectOffset(offsetof(Zigbee, wifiSetting), 29, "offsetof wifiSetting");
  expectOffset(offsetof(Zigbee, reserved), 30, "offsetof reserved");
  expectOffset(offsetof(Zigbee, updated), 32, "offsetof updated");
}

static void testZigbeeProtocolConstants() {
  expect(KEY_ZIGBEE == 24, "KEY_ZIGBEE == 24");
  expect(CMD_GET == 1, "CMD_GET == 1");
  expect(CMD_SET == 2, "CMD_SET == 2");
  expect(CMD_CHANGE == 4, "CMD_CHANGE == 4");
  expect(CMD_RESTORE == 5, "CMD_RESTORE == 5");
  expect(CMD_WRITE == 7, "CMD_WRITE == 7");
  expect(CMD_LEVEL == 9, "CMD_LEVEL == 9");
  expect(CMD_COLOR == 10, "CMD_COLOR == 10");
  expect(CMD_CONFIG == 11, "CMD_CONFIG == 11");
}

static void testZigbeeCfgRecord() {
  expectOffset(sizeof(ZigbeeCfgRecord), 4, "sizeof ZigbeeCfgRecord");
  expectOffset(offsetof(ZigbeeCfgRecord, role), 0, "offsetof cfg role");
  expectOffset(offsetof(ZigbeeCfgRecord, wifiEnabled), 1,
               "offsetof cfg wifiEnabled");
  expect(ZIGBEE_SOURCE_BUTTON == 0, "ZIGBEE_SOURCE_BUTTON == 0");
  expect(ZIGBEE_SOURCE_ZIGBEE == 1, "ZIGBEE_SOURCE_ZIGBEE == 1");
  expect(ZIGBEE_SOURCE_API == 2, "ZIGBEE_SOURCE_API == 2");
}

int main() {
  testZigbeeLayout();
  testZigbeeProtocolConstants();
  testZigbeeCfgRecord();

  if (failures == 0) {
    printf("All zigbee protocol tests passed\n");
    return 0;
  }
  printf("%d zigbee protocol test(s) failed\n", failures);
  return 1;
}
