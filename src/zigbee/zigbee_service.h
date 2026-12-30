#ifndef ZIGBEE_SERVICE_H
#define ZIGBEE_SERVICE_H

#include <stddef.h>
#include <stdint.h>

#include "../const/protocol.h"
#include "protocol.h"

// zigbee_state event source values.
#define ZIGBEE_SOURCE_BUTTON 0
#define ZIGBEE_SOURCE_ZIGBEE 1
#define ZIGBEE_SOURCE_API 2

// Persisted role/power-mode settings ("zigbee_cfg" record).
struct ZigbeeCfgRecord {
  uint8_t role;         // 1 router, 2 end device
  uint8_t wifiEnabled;  // 1 wifi enabled, 0 zigbee-only
  uint8_t reserved[2];
};

void setupFirstZigbee();
bool zigbeeWifiEnabled();
uint8_t zigbeeRoleSetting();
void zigbeeRequestWifiEnable();

bool zigbeeIsConnected();
bool zigbeeOnOff();
bool zigbeeSetOnOff(bool on, uint8_t source);
bool zigbeeToggle(uint8_t source);
bool zigbeeSetLevel(uint8_t level, uint8_t source);
bool zigbeeSetColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t source);
uint16_t zigbeeAdcRaw();
bool zigbeeRejoin();
bool zigbeeReset();
Zigbee zigbeeState();

void setupZigbeeModule();
void setupZigbeeScriptModule();
void loopZigbee(uint32_t now);
void onWsEventZigbee(void* arg, uint8_t* data, size_t len, uint32_t clientId, uint8_t task);

#endif
