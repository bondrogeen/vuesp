#pragma once

// Zigbee module protocol struct.
// role: 1 router, 2 end device (zigbee_role_t; coordinator 0 is not used).
// status: 0 ok, 1 invalid, 2 not ready, 3 error.
// flags: bit0 steering, bit1 wifiEnabled, bit2 paired.
// roleSetting: 1 router, 2 end device.
// wifiSetting: 1 wifi enabled, 0 zigbee-only.

#include <stdint.h>

struct Zigbee {
  uint8_t key;          // KEY_ZIGBEE
  uint8_t command;      // GET / SET(onOff) / CHANGE(toggle) / WRITE(join) / RESTORE(reset) / LEVEL / COLOR / CONFIG
  uint8_t status;       // 0 ok, 1 invalid, 2 not ready, 3 error
  uint8_t role;         // runtime: 1 router, 2 end device (0 coordinator unused)
  uint8_t connected;
  uint8_t onOff;
  uint8_t channel;
  uint8_t flags;
  uint16_t panId;
  uint16_t shortAddr;
  uint8_t ieee[8];
  uint8_t level;        // 0..254 brightness
  uint8_t hue;          // 0..254
  uint8_t saturation;   // 0..254
  uint8_t colorR;
  uint8_t colorG;
  uint8_t colorB;
  uint16_t adcRaw;      // 0..4095 ADC GPIO0 raw
  uint8_t roleSetting;  // 1 router, 2 end device
  uint8_t wifiSetting;  // 1 wifi enabled, 0 zigbee-only
  uint16_t reserved;
  uint32_t updated;
};
