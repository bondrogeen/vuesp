#include "./zigbee_service.h"
#include "./zigbee_pure.h"

#include "../const/features.h"

#if VUESP_ZIGBEE

#include <Arduino.h>
#include <ColorFormat.h>
#include <freertos/FreeRTOS.h>
#include <math.h>
#include <string.h>

#if !defined(ZIGBEE_MODE_ZCZR)
#error "VUESP_ZIGBEE requires native Zigbee router mode: enable -D ZIGBEE_MODE_ZCZR in the esp32-c6 env."
#endif

#define NO_GLOBAL_ZIGBEE
#include <Zigbee.h>
#include <esp_coexist.h>
#include <esp_zigbee_core.h>
#undef NO_GLOBAL_ZIGBEE

// The protocol struct is named Zigbee; refer to the library singleton by an
// assembler alias so both identifiers can live in the same translation unit.
extern ZigbeeCore ZigbeeLib __asm__("Zigbee");

#include "../config/ConfigStore.h"
#include "../init/init.h"
#include "../system/RestartService.h"
#include "../tasks/tasks.h"
#include "../utils/log.h"
#include "../webserver/webserver.h"
#if VUESP_SCRIPT
#include "../runner/bytecode/BytecodeService.h"
#include "./zigbee_script.h"
#endif

#ifndef VUESP_ZIGBEE_BUTTON_GPIO
#define VUESP_ZIGBEE_BUTTON_GPIO 9
#endif
#ifndef VUESP_ZIGBEE_ADC_GPIO
#define VUESP_ZIGBEE_ADC_GPIO 0
#endif
#ifndef VUESP_ZIGBEE_LED_GPIO
#define VUESP_ZIGBEE_LED_GPIO 8
#endif
#ifdef RGB_BUILTIN
#define ZIGBEE_LED_PIN RGB_BUILTIN
#else
#define ZIGBEE_LED_PIN VUESP_ZIGBEE_LED_GPIO
#endif

#define ZIGBEE_LOCK() portENTER_CRITICAL(&zigbeeMux)
#define ZIGBEE_UNLOCK() portEXIT_CRITICAL(&zigbeeMux)

portMUX_TYPE zigbeeMux = portMUX_INITIALIZER_UNLOCKED;

namespace {

constexpr uint8_t kZigbeeStatusOk = 0;
constexpr uint8_t kZigbeeStatusInvalid = 1;
constexpr uint8_t kZigbeeStatusNotReady = 2;
constexpr uint8_t kZigbeeStatusError = 3;

constexpr uint8_t kZigbeeRoleRouter = 1;
constexpr uint8_t kZigbeeRoleEndDevice = 2;

constexpr uint32_t kZigbeePublishIntervalMs = 1000;
constexpr uint32_t kZigbeeJoinTimeoutMs = 10000;
constexpr uint32_t kZigbeeJoinCheckMs = 200;
constexpr uint32_t kZigbeeAdcIntervalMs = 1000;
constexpr uint32_t kZigbeeAdcReportIntervalMs = 5000;
constexpr float kZigbeeAdcDeltaPercent = 1.0f;
constexpr float kZigbeeAdcMaxRaw = 4095.0f;
constexpr uint8_t kZigbeeLevelMax = 254;
constexpr uint32_t kZigbeeLockTimeoutMs = 100;

bool lockZigbee(uint32_t timeoutMs = kZigbeeLockTimeoutMs) {
  return esp_zb_lock_acquire(pdMS_TO_TICKS(timeoutMs));
}

ZigbeeColorDimmableLight g_light(1);
ZigbeeAnalog g_analog(2);
Zigbee g_zigbeeState = {};
uint8_t g_baseStatus = kZigbeeStatusOk;
uint8_t g_roleSetting = kZigbeeRoleRouter;
bool g_wifiEnabled = true;

struct ZigbeeStoreRecord {
  uint8_t paired;
};
bool g_paired = false;
bool g_autoStartPending = false;
uint32_t g_autoStartAt = 0;

bool shouldStartZigbeeNow(uint32_t now) {
  return zigbee_pure::shouldStartZigbeeNow(
      now, g_autoStartAt, g_autoStartPending, zigbeeWifiEnabled(),
      isConnected != 0);
}

bool loadZigbeePaired() {
  ZigbeeStoreRecord rec = {};
  return configStore.read("zigbee", &rec, sizeof(rec), CONFIG_ZIGBEE_VERSION) ==
             TConfigStatus::Ok &&
         rec.paired == 1;
}

bool saveZigbeePaired(bool paired) {
  ZigbeeStoreRecord rec = {};
  rec.paired = paired ? 1 : 0;
  return configStore.write("zigbee", &rec, sizeof(rec), CONFIG_ZIGBEE_VERSION) ==
         TConfigStatus::Ok;
}

bool saveZigbeeCfg(uint8_t role, bool wifiEnabled) {
  ZigbeeCfgRecord rec = {};
  rec.role = role;
  rec.wifiEnabled = wifiEnabled ? 1 : 0;
  return configStore.write("zigbee_cfg", &rec, sizeof(rec),
                           CONFIG_ZIGBEE_CFG_VERSION) == TConfigStatus::Ok;
}

void enableWifiI154Coex() {
#if CONFIG_ESP_COEX_SW_COEXIST_ENABLE && CONFIG_SOC_IEEE802154_SUPPORTED
  const esp_err_t err = esp_coex_wifi_i154_enable();
  if (err != ESP_OK) {
    VUESP_LOG(2, "[zigbee] coex wifi/i154 enable failed: %d\n", err);
  }
#endif
}

void preferWifiCoex() {
  const esp_err_t err = esp_coex_preference_set(ESP_COEX_PREFER_WIFI);
  if (err != ESP_OK) VUESP_LOG(2, "[zigbee] coex prefer wifi failed: %d\n", err);
}

bool startZigbeeStack(bool eraseNvs) {
  const bool sleepy = g_roleSetting == kZigbeeRoleEndDevice;
  ZigbeeLib.setRxOnWhenIdle(!sleepy);
  const zigbee_role_t role = sleepy ? ZIGBEE_END_DEVICE : ZIGBEE_ROUTER;
  if (g_wifiEnabled) {
    enableWifiI154Coex();
    preferWifiCoex();
  }
  if (!ZigbeeLib.begin(role, eraseNvs)) {
    // begin() can time out waiting for the lock after the stack has already
    // initialized and started (notably on End Device); treat that as success.
    if (!ZigbeeLib.initialized() || !ZigbeeLib.started()) {
      VUESP_LOG(1, "[zigbee] begin failed\n");
      return false;
    }
    VUESP_LOG(2, "[zigbee] begin returned false, stack is initialized and started\n");
  }
  // Stack init may reset the coexistence preference; reapply after begin.
  if (g_wifiEnabled) {
    preferWifiCoex();
  }
  return true;
}

Zigbee g_pendingRequest = {};
volatile bool g_pendingRequestFlag = false;

struct ZigbeeLightPending {
  bool flag;
  bool state;
  uint8_t red;
  uint8_t green;
  uint8_t blue;
  uint8_t level;
  uint8_t hue;
  uint8_t saturation;
  uint8_t source;
};
ZigbeeLightPending g_pendingLight = {};
volatile uint8_t g_lightSource = ZIGBEE_SOURCE_ZIGBEE;
volatile uint8_t g_lightReportMask = 0;

bool g_publish = false;
bool g_steering = false;
uint32_t g_steerDeadline = 0;
bool g_joined = false;
bool g_analogReportingSet = false;
bool g_lightReportingSet = false;
bool g_lightInitialized = false;

uint8_t g_ledR = 0;
uint8_t g_ledG = 0;
uint8_t g_ledB = 0;

uint32_t g_lastPublish = 0;
uint32_t g_lastJoinCheck = 0;
uint32_t g_lastAdcSample = 0;
uint32_t g_lastAdcReport = 0;
float g_lastAdcReportedPercent = 0.0f;
bool g_adcHasReported = false;

uint32_t g_lastButtonPoll = 0;
zigbee_pure::ButtonState g_buttonState = {};

void emitStateEvent(uint8_t source, bool value) {
#if VUESP_SCRIPT
  bytecodeService.vm().emitEvent("zigbee_state", 2, (int)source,
                                 (int)(value ? 1 : 0));
#else
  (void)source;
  (void)value;
#endif
}

void writeLed(uint8_t red, uint8_t green, uint8_t blue) {
  rgbLedWrite(ZIGBEE_LED_PIN, red, green, blue);
}

void updateLed() {
  uint8_t red = 0;
  uint8_t green = 0;
  uint8_t blue = 0;
  const uint8_t level =
      g_zigbeeState.level > kZigbeeLevelMax ? kZigbeeLevelMax : g_zigbeeState.level;
  if (g_zigbeeState.onOff && level != 0) {
    red = (uint8_t)((uint16_t)g_zigbeeState.colorR * level / kZigbeeLevelMax);
    green = (uint8_t)((uint16_t)g_zigbeeState.colorG * level / kZigbeeLevelMax);
    blue = (uint8_t)((uint16_t)g_zigbeeState.colorB * level / kZigbeeLevelMax);
  }
  if (red == g_ledR && green == g_ledG && blue == g_ledB) return;
  g_ledR = red;
  g_ledG = green;
  g_ledB = blue;
  writeLed(red, green, blue);
}

// Runs in the Zigbee task: never call WebSocket, script VM or LED here.
void onLightChangeRgb(bool state, uint8_t red, uint8_t green, uint8_t blue,
                      uint8_t level) {
  uint8_t hue = 0;
  uint8_t saturation = 0;
  zigbee_pure::rgbToHueSat254(red, green, blue, hue, saturation);
  ZIGBEE_LOCK();
  g_pendingLight.state = state;
  g_pendingLight.red = red;
  g_pendingLight.green = green;
  g_pendingLight.blue = blue;
  g_pendingLight.level = level;
  g_pendingLight.hue = hue;
  g_pendingLight.saturation = saturation;
  g_pendingLight.source = g_lightSource;
  g_pendingLight.flag = true;
  ZIGBEE_UNLOCK();
}

void onLightChangeHsv(bool state, uint8_t hue, uint8_t saturation,
                      uint8_t value) {
  const espHsvColor_t hsv = {hue, saturation, value};
  const espRgbColor_t rgb = espHsvColorToRgbColor(hsv);
  ZIGBEE_LOCK();
  g_pendingLight.state = state;
  g_pendingLight.red = rgb.r;
  g_pendingLight.green = rgb.g;
  g_pendingLight.blue = rgb.b;
  g_pendingLight.level = value;
  g_pendingLight.hue = hue;
  g_pendingLight.saturation = saturation;
  g_pendingLight.source = g_lightSource;
  g_pendingLight.flag = true;
  ZIGBEE_UNLOCK();
}

void clearPendingLight() {
  ZIGBEE_LOCK();
  g_pendingLight.flag = false;
  ZIGBEE_UNLOCK();
}

bool reportLightAttr(uint16_t clusterId, uint16_t attrId) {
  if (!ZigbeeLib.started() || !ZigbeeLib.connected()) return false;
  if (!lockZigbee()) {
    VUESP_LOG(2, "[zigbee] report lock timeout\n");
    return false;
  }
  esp_zb_zcl_report_attr_cmd_t report = {};
  report.address_mode = ESP_ZB_APS_ADDR_MODE_16_ENDP_PRESENT;
  report.attributeID = attrId;
  report.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_CLI;
  report.clusterID = clusterId;
  report.zcl_basic_cmd.src_endpoint = 1;
  report.zcl_basic_cmd.dst_endpoint = 1;
  report.zcl_basic_cmd.dst_addr_u.addr_short = 0x0000;
  report.manuf_specific = 0;
  report.dis_default_resp = 0;
  const esp_err_t err = esp_zb_zcl_report_attr_cmd_req(&report);
  esp_zb_lock_release();
  if (err != ESP_OK) {
    VUESP_LOG(2, "[zigbee] report attr %u/%u failed: %d\n", clusterId,
              attrId, err);
    return false;
  }
  return true;
}

bool configureLightReportingAttr(uint16_t clusterId, uint16_t attrId) {
  esp_zb_zcl_reporting_info_t info;
  memset(&info, 0, sizeof(info));
  info.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_SRV;
  info.ep = 1;
  info.cluster_id = clusterId;
  info.cluster_role = ESP_ZB_ZCL_CLUSTER_SERVER_ROLE;
  info.attr_id = attrId;
  info.u.send_info.min_interval = 0;
  info.u.send_info.max_interval = 3600;
  info.u.send_info.def_min_interval = info.u.send_info.min_interval;
  info.u.send_info.def_max_interval = info.u.send_info.max_interval;
  info.u.send_info.delta.u8 = 1;
  info.dst.profile_id = ESP_ZB_AF_HA_PROFILE_ID;
  info.manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC;

  if (!lockZigbee()) {
    VUESP_LOG(2, "[zigbee] reporting lock timeout\n");
    return false;
  }
  const esp_err_t err = esp_zb_zcl_update_reporting_info(&info);
  esp_zb_lock_release();
  if (err != ESP_OK) {
    VUESP_LOG(2, "[zigbee] reporting info %u/%u failed: %d\n", clusterId,
              attrId, err);
    return false;
  }
  return true;
}

void configureLightReporting() {
  if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) return;
  configureLightReportingAttr(ESP_ZB_ZCL_CLUSTER_ID_ON_OFF,
                              ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID);
  configureLightReportingAttr(ESP_ZB_ZCL_CLUSTER_ID_LEVEL_CONTROL,
                              ESP_ZB_ZCL_ATTR_LEVEL_CONTROL_CURRENT_LEVEL_ID);
}

void flushLightReports() {
  if (!ZigbeeLib.started() || !ZigbeeLib.connected()) return;
  uint8_t mask = 0;
  ZIGBEE_LOCK();
  mask = g_lightReportMask;
  g_lightReportMask = 0;
  ZIGBEE_UNLOCK();
  if (mask == 0) return;
  if (mask & zigbee_pure::kLightReportOnOff) {
    reportLightAttr(ESP_ZB_ZCL_CLUSTER_ID_ON_OFF,
                    ESP_ZB_ZCL_ATTR_ON_OFF_ON_OFF_ID);
  }
  if (mask & zigbee_pure::kLightReportLevel) {
    reportLightAttr(ESP_ZB_ZCL_CLUSTER_ID_LEVEL_CONTROL,
                    ESP_ZB_ZCL_ATTR_LEVEL_CONTROL_CURRENT_LEVEL_ID);
  }
}

void syncPendingLight() {
  ZigbeeLightPending pending = {};
  bool hasPending = false;
  ZIGBEE_LOCK();
  if (g_pendingLight.flag) {
    pending = g_pendingLight;
    g_pendingLight.flag = false;
    hasPending = true;
  }
  ZIGBEE_UNLOCK();
  if (!hasPending) return;

  const bool on = pending.state;
  const uint8_t level =
      pending.level > kZigbeeLevelMax ? kZigbeeLevelMax : pending.level;
  const uint8_t hue =
      pending.hue > kZigbeeLevelMax ? kZigbeeLevelMax : pending.hue;
  const uint8_t saturation =
      pending.saturation > kZigbeeLevelMax ? kZigbeeLevelMax : pending.saturation;

  const bool onChanged = (g_zigbeeState.onOff != 0) != on;
  const bool levelChanged = g_zigbeeState.level != level;
  const bool changed =
      onChanged || levelChanged || g_zigbeeState.hue != hue ||
      g_zigbeeState.saturation != saturation ||
      g_zigbeeState.colorR != pending.red ||
      g_zigbeeState.colorG != pending.green ||
      g_zigbeeState.colorB != pending.blue;

  g_zigbeeState.onOff = on ? 1 : 0;
  g_zigbeeState.level = level;
  g_zigbeeState.hue = hue;
  g_zigbeeState.saturation = saturation;
  g_zigbeeState.colorR = pending.red;
  g_zigbeeState.colorG = pending.green;
  g_zigbeeState.colorB = pending.blue;

  const uint8_t reportMask =
      zigbee_pure::lightReportMask(onChanged, levelChanged);
  if (reportMask != 0) {
    ZIGBEE_LOCK();
    g_lightReportMask |= reportMask;
    ZIGBEE_UNLOCK();
  }

  if (onChanged) emitStateEvent(pending.source, on);
  if (changed) g_publish = true;
}

void setLightSource(uint8_t source) {
  ZIGBEE_LOCK();
  g_lightSource = source;
  ZIGBEE_UNLOCK();
}

bool canControlLight() {
  return ZigbeeLib.started() && ZigbeeLib.initialized();
}

bool applyOnOff(bool on, uint8_t source) {
  if (!canControlLight()) return false;
  setLightSource(source);
  const bool ok = g_light.setLightState(on);
  setLightSource(ZIGBEE_SOURCE_ZIGBEE);
  if (!ok) {
    clearPendingLight();
    return false;
  }
  syncPendingLight();
  return true;
}

bool applyLevel(uint8_t level, uint8_t source) {
  if (!canControlLight()) return false;
  const uint8_t clamped = level > kZigbeeLevelMax ? kZigbeeLevelMax : level;
  setLightSource(source);
  const bool ok = g_light.setLightLevel(clamped);
  setLightSource(ZIGBEE_SOURCE_ZIGBEE);
  if (!ok) {
    clearPendingLight();
    return false;
  }
  syncPendingLight();
  return true;
}

bool applyColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t source) {
  if (!canControlLight()) return false;
  setLightSource(source);
  const bool ok = g_light.setLightColor(red, green, blue);
  setLightSource(ZIGBEE_SOURCE_ZIGBEE);
  if (!ok) {
    clearPendingLight();
    return false;
  }
  syncPendingLight();
  return true;
}

bool isZigbeeJoined() {
  if (!ZigbeeLib.started() || !ZigbeeLib.initialized() || !ZigbeeLib.connected()) {
    return false;
  }
  // esp_zb_bdb_dev_joined() returns false for End Devices; use the library
  // connected flag as primary and confirm via the short address when possible.
  if (!lockZigbee()) {
    VUESP_LOG(2, "[zigbee] join check lock timeout\n");
    // Optimistic: library connected flag already reported joined.
    return true;
  }
  const uint16_t shortAddr = esp_zb_get_short_address();
  const bool joined = (shortAddr != 0xFFFF && shortAddr != 0) ||
                      esp_zb_bdb_dev_joined();
  esp_zb_lock_release();
  return joined;
}

bool startZigbeeSteering() {
  if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) return false;
  if (!lockZigbee()) return false;
  const esp_err_t status = esp_zb_bdb_start_top_level_commissioning(
      ESP_ZB_BDB_MODE_NETWORK_STEERING);
  esp_zb_lock_release();
  return status == ESP_OK;
}

bool refreshJoined() {
  const bool joined = isZigbeeJoined();
  if (joined) {
    if (!g_joined) {
      g_joined = true;
      g_publish = true;
      if (!g_paired) {
        g_paired = true;
        if (!saveZigbeePaired(true)) {
          VUESP_LOG(1, "[zigbee] save paired state failed\n");
        }
      }
    }
    if (g_steering || g_steerDeadline != 0) {
      g_steering = false;
      g_steerDeadline = 0;
      g_publish = true;
    }
    if (!g_analogReportingSet) {
      g_analogReportingSet = true;
      g_analog.setAnalogInputReporting(5, 60, 1.0f);
    }
    if (!g_lightReportingSet) {
      g_lightReportingSet = true;
      configureLightReporting();
    }
    if (!g_lightInitialized) {
      g_lightInitialized = true;
      if (canControlLight()) {
        g_light.setLightState(false);
        g_light.setLightLevel(0);
      }
    }
  } else if (g_joined) {
    g_joined = false;
    g_publish = true;
  }
  return joined;
}

void applyEndpointPowerSource(ZigbeeEP& ep) {
  bool ok = false;
  if (g_roleSetting == kZigbeeRoleEndDevice) {
    ok = ep.setPowerSource(ZB_POWER_SOURCE_BATTERY, 100, 33);
  } else {
    ok = ep.setPowerSource(ZB_POWER_SOURCE_MAINS);
  }
  if (!ok) VUESP_LOG(1, "[zigbee] set power source failed\n");
}

void buildState(uint32_t now) {
  const bool connected = refreshJoined();
  uint8_t runtimeRole = g_roleSetting;
  if (ZigbeeLib.initialized()) runtimeRole = (uint8_t)ZigbeeLib.getRole();

  g_zigbeeState.key = KEY_ZIGBEE;
  g_zigbeeState.role = runtimeRole;
  g_zigbeeState.connected = connected ? 1 : 0;
  g_zigbeeState.channel = 0;
  g_zigbeeState.panId = 0;
  g_zigbeeState.shortAddr = 0;
  memset(g_zigbeeState.ieee, 0, sizeof(g_zigbeeState.ieee));

  if (ZigbeeLib.started() && ZigbeeLib.initialized() && lockZigbee()) {
    esp_zb_ieee_addr_t ieee = {0};
    esp_zb_get_long_address(ieee);
    memcpy(g_zigbeeState.ieee, ieee, sizeof(g_zigbeeState.ieee));
    if (connected) {
      g_zigbeeState.channel = esp_zb_get_current_channel();
      g_zigbeeState.panId = esp_zb_get_pan_id();
      g_zigbeeState.shortAddr = esp_zb_get_short_address();
    }
    esp_zb_lock_release();
  }

  g_zigbeeState.flags = (g_steering ? 1 : 0) |
                        (g_wifiEnabled ? (1 << 1) : 0) |
                        (g_paired ? (1 << 2) : 0);
  g_zigbeeState.roleSetting = g_roleSetting;
  g_zigbeeState.wifiSetting = g_wifiEnabled ? 1 : 0;
  if (g_zigbeeState.level > kZigbeeLevelMax) {
    g_zigbeeState.level = kZigbeeLevelMax;
  }
  if (g_zigbeeState.hue > kZigbeeLevelMax) {
    g_zigbeeState.hue = kZigbeeLevelMax;
  }
  if (g_zigbeeState.saturation > kZigbeeLevelMax) {
    g_zigbeeState.saturation = kZigbeeLevelMax;
  }
  g_zigbeeState.reserved = 0;
  g_zigbeeState.updated = now;
}

void pollButton(uint32_t now) {
  if ((uint32_t)(now - g_lastButtonPoll) < zigbee_pure::kButtonPollMs) return;
  g_lastButtonPoll = now;

  const bool pressed = digitalRead(VUESP_ZIGBEE_BUTTON_GPIO) == LOW;
  const zigbee_pure::ButtonEvent event =
      zigbee_pure::buttonStep(g_buttonState, pressed, now);
  if (event == zigbee_pure::ButtonEvent::Toggle) {
    applyOnOff(!zigbeeOnOff(), ZIGBEE_SOURCE_BUTTON);
  } else if (event == zigbee_pure::ButtonEvent::LongPress) {
    zigbeeRequestWifiEnable();
  }
}

void sampleAdc(uint32_t now) {
  if ((uint32_t)(now - g_lastAdcSample) < kZigbeeAdcIntervalMs) return;
  g_lastAdcSample = now;

  int raw = analogRead(VUESP_ZIGBEE_ADC_GPIO);
  if (raw < 0) raw = 0;
  if (raw > (int)kZigbeeAdcMaxRaw) raw = (int)kZigbeeAdcMaxRaw;
  g_zigbeeState.adcRaw = (uint16_t)raw;

  if (!g_joined || !ZigbeeLib.started() || !ZigbeeLib.initialized()) return;
  const float percent = (float)raw * 100.0f / kZigbeeAdcMaxRaw;
  g_analog.setAnalogInput(percent);

  const bool due = !g_adcHasReported ||
                   (uint32_t)(now - g_lastAdcReport) >= kZigbeeAdcReportIntervalMs;
  const bool delta =
      fabsf(percent - g_lastAdcReportedPercent) >= kZigbeeAdcDeltaPercent;
  if (due || delta) {
    g_analog.reportAnalogInput();
    g_lastAdcReportedPercent = percent;
    g_lastAdcReport = now;
    g_adcHasReported = true;
  }
}

void onRequestCommand(const Zigbee& request, bool& restorePending) {
  g_zigbeeState.command = request.command;
  uint8_t status = kZigbeeStatusOk;
  switch (request.command) {
    case CMD_GET:
      status = g_baseStatus;
      break;
    case CMD_SET:
      if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) {
        status = kZigbeeStatusNotReady;
      } else if (!applyOnOff(request.onOff != 0, ZIGBEE_SOURCE_API)) {
        status = kZigbeeStatusError;
      }
      break;
    case CMD_CHANGE:
      if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) {
        status = kZigbeeStatusNotReady;
      } else if (!zigbeeToggle(ZIGBEE_SOURCE_API)) {
        status = kZigbeeStatusError;
      }
      break;
    case CMD_LEVEL:
      if (request.level > kZigbeeLevelMax) {
        status = kZigbeeStatusInvalid;
      } else if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) {
        status = kZigbeeStatusNotReady;
      } else if (!zigbeeSetLevel(request.level, ZIGBEE_SOURCE_API)) {
        status = kZigbeeStatusError;
      }
      break;
    case CMD_COLOR:
      if (!ZigbeeLib.started() || !ZigbeeLib.initialized()) {
        status = kZigbeeStatusNotReady;
      } else if (!zigbeeSetColor(request.colorR, request.colorG, request.colorB,
                                 ZIGBEE_SOURCE_API)) {
        status = kZigbeeStatusError;
      }
      break;
    case CMD_CONFIG: {
      const uint8_t previousRole = g_roleSetting;
      const bool roleChanged = request.roleSetting != previousRole;
      if ((request.roleSetting != kZigbeeRoleRouter &&
           request.roleSetting != kZigbeeRoleEndDevice) ||
          request.wifiSetting > 1) {
        status = kZigbeeStatusInvalid;
      } else if (!saveZigbeeCfg(request.roleSetting,
                                request.wifiSetting != 0)) {
        status = kZigbeeStatusError;
      } else {
        g_roleSetting = request.roleSetting;
        g_wifiEnabled = request.wifiSetting != 0;
        g_zigbeeState.roleSetting = g_roleSetting;
        g_zigbeeState.wifiSetting = g_wifiEnabled ? 1 : 0;
        if (roleChanged) {
          g_paired = false;
          configStore.remove("zigbee");
          configStore.flush();
          VUESP_LOG(2, "[zigbee] role changed, leaving network\n");
          bool leaving = false;
          const bool joined = isZigbeeJoined();
          if (joined && lockZigbee()) {
            esp_zb_bdb_reset_via_local_action();
            esp_zb_lock_release();
            leaving = true;
          }
          // The leave handler owns the reboot when leaving the network.
          if (!leaving) requestRestart(1000);
        } else {
          VUESP_LOG(2, "[zigbee] config saved, restarting\n");
          requestRestart(1000);
        }
      }
      break;
    }
    case CMD_WRITE:
      if (!zigbeeRejoin()) {
        status = kZigbeeStatusError;
      }
      break;
    case CMD_RESTORE:
      status = kZigbeeStatusOk;
      restorePending = true;
      break;
    default:
      status = kZigbeeStatusInvalid;
      break;
  }
  g_zigbeeState.status = status;
  g_publish = true;
}

}  // namespace

void setupFirstZigbee() {
  ZigbeeCfgRecord rec = {};
  g_roleSetting = kZigbeeRoleRouter;
  g_wifiEnabled = true;
  if (configStore.read("zigbee_cfg", &rec, sizeof(rec),
                       CONFIG_ZIGBEE_CFG_VERSION) == TConfigStatus::Ok) {
    if (rec.role == kZigbeeRoleRouter || rec.role == kZigbeeRoleEndDevice) {
      g_roleSetting = rec.role;
    }
    if (rec.wifiEnabled <= 1) g_wifiEnabled = rec.wifiEnabled != 0;
  }
}

bool zigbeeWifiEnabled() { return g_wifiEnabled; }

uint8_t zigbeeRoleSetting() { return g_roleSetting; }

void zigbeeRequestWifiEnable() {
  g_wifiEnabled = true;
  g_zigbeeState.wifiSetting = 1;
  if (!saveZigbeeCfg(g_roleSetting, true)) {
    VUESP_LOG(1, "[zigbee] save wifi setting failed\n");
  }
  VUESP_LOG(2, "[zigbee] wifi enabled, restarting\n");
  requestRestart(300);
}

bool zigbeeIsConnected() { return isZigbeeJoined(); }

bool zigbeeOnOff() { return g_zigbeeState.onOff != 0; }

bool zigbeeSetOnOff(bool on, uint8_t source) { return applyOnOff(on, source); }

bool zigbeeToggle(uint8_t source) { return applyOnOff(!zigbeeOnOff(), source); }

bool zigbeeSetLevel(uint8_t level, uint8_t source) {
  return applyLevel(level, source);
}

bool zigbeeSetColor(uint8_t red, uint8_t green, uint8_t blue, uint8_t source) {
  return applyColor(red, green, blue, source);
}

uint16_t zigbeeAdcRaw() { return g_zigbeeState.adcRaw; }

bool zigbeeRejoin() {
  g_autoStartPending = false;
  if (isZigbeeJoined()) return true;
  if (!ZigbeeLib.initialized()) {
    if (!startZigbeeStack(!g_paired)) return false;
  } else {
    if (!ZigbeeLib.started()) ZigbeeLib.start();
    if (!ZigbeeLib.started()) return false;
    if (!isZigbeeJoined()) {
      if (!startZigbeeSteering()) {
        VUESP_LOG(2, "[zigbee] steering request deferred\n");
      }
    }
  }
  g_steering = true;
  g_steerDeadline = millis() + kZigbeeJoinTimeoutMs;
  g_publish = true;
  return true;
}

bool zigbeeReset() {
  g_paired = false;
  configStore.remove("zigbee");
  configStore.flush();
  g_autoStartPending = false;
  g_steering = false;
  g_steerDeadline = 0;
  const bool joined = isZigbeeJoined();
  bool restarting = false;
  if (ZigbeeLib.initialized()) {
    if (!ZigbeeLib.started()) ZigbeeLib.start();
    if (ZigbeeLib.started()) {
      if (joined && lockZigbee()) {
        // Leave the network so the hub drops the device and its link key; the
        // library leave handler erases NVRAM and restarts the device.
        esp_zb_bdb_reset_via_local_action();
        esp_zb_lock_release();
        // The library leave handler calls factoryReset(true), erases NVRAM and
        // restarts; no local restart timer needed.
      } else {
        // Not joined or lock failed: erasing zb_storage and restarting is enough.
        ZigbeeLib.factoryReset(true);
      }
      restarting = true;
    }
  }
  if (!restarting) {
    VUESP_LOG(2, "[zigbee] reset without stack, restarting\n");
    requestRestart(1000);
    g_publish = true;
  }
  return true;
}

Zigbee zigbeeState() { return g_zigbeeState; }

void setupZigbeeModule() {
  if (g_wifiEnabled) {
    enableWifiI154Coex();
  }
  memset(&g_zigbeeState, 0, sizeof(g_zigbeeState));
  g_zigbeeState.key = KEY_ZIGBEE;
  g_zigbeeState.command = CMD_NONE;
  g_zigbeeState.status = kZigbeeStatusOk;
  g_zigbeeState.role = g_roleSetting;
  g_zigbeeState.roleSetting = g_roleSetting;
  g_zigbeeState.wifiSetting = g_wifiEnabled ? 1 : 0;
  g_baseStatus = kZigbeeStatusOk;

  ZIGBEE_LOCK();
  g_pendingRequestFlag = false;
  g_pendingLight.flag = false;
  g_lightSource = ZIGBEE_SOURCE_ZIGBEE;
  g_lightReportMask = 0;
  ZIGBEE_UNLOCK();
  tasks[KEY_ZIGBEE] = 0;

  pinMode(VUESP_ZIGBEE_BUTTON_GPIO, INPUT_PULLUP);
  analogReadResolution(12);
  writeLed(0, 0, 0);
  g_ledR = 0;
  g_ledG = 0;
  g_ledB = 0;

  const uint32_t now = millis();
  g_lastPublish = now;
  g_lastJoinCheck = now;
  g_lastButtonPoll = now;
  g_lastAdcSample = now;
  g_lastAdcReport = 0;
  g_lastAdcReportedPercent = 0.0f;
  g_adcHasReported = false;
  const bool pressedAtStart = digitalRead(VUESP_ZIGBEE_BUTTON_GPIO) == LOW;
  g_buttonState.raw = pressedAtStart;
  g_buttonState.stable = pressedAtStart;
  g_buttonState.rawChangedAt = now;
  g_buttonState.pressStart = pressedAtStart ? now : 0;
  g_buttonState.longFired = false;
  g_publish = false;
  g_steering = false;
  g_steerDeadline = 0;
  g_joined = false;
  g_paired = false;
  g_autoStartPending = false;
  g_autoStartAt = 0;
  g_analogReportingSet = false;
  g_lightReportingSet = false;
  g_lightInitialized = false;

  if (!g_light.setManufacturerAndModel("Vuesp", "Zigbee RGB Light")) {
    VUESP_LOG(1, "[zigbee] light manufacturer/model rejected\n");
  }
  if (!g_light.setLightColorCapabilities(
          ZIGBEE_COLOR_CAPABILITY_X_Y |
          ZIGBEE_COLOR_CAPABILITY_HUE_SATURATION)) {
    VUESP_LOG(1, "[zigbee] light color capabilities rejected\n");
  }
  g_light.onLightChangeRgb(onLightChangeRgb);
  g_light.onLightChangeHsv(onLightChangeHsv);
  applyEndpointPowerSource(g_light);
  if (!ZigbeeLib.addEndpoint(&g_light)) {
    g_baseStatus = kZigbeeStatusError;
    g_zigbeeState.status = kZigbeeStatusError;
    VUESP_LOG(1, "[zigbee] add light endpoint failed\n");
    return;
  }

  if (!g_analog.setManufacturerAndModel("Vuesp", "Zigbee Analog")) {
    VUESP_LOG(1, "[zigbee] analog manufacturer/model rejected\n");
  }
  if (!g_analog.addAnalogInput()) {
    VUESP_LOG(1, "[zigbee] analog input cluster failed\n");
  }
  if (!g_analog.setAnalogInputApplication(ESP_ZB_ZCL_AI_PERCENTAGE_OTHER)) {
    VUESP_LOG(1, "[zigbee] analog application rejected\n");
  }
  if (!g_analog.setAnalogInputDescription("ADC GPIO0")) {
    VUESP_LOG(1, "[zigbee] analog description rejected\n");
  }
  if (!g_analog.setAnalogInputResolution(0.01f)) {
    VUESP_LOG(1, "[zigbee] analog resolution rejected\n");
  }
  if (!g_analog.setAnalogInputMinMax(0, 100)) {
    VUESP_LOG(1, "[zigbee] analog min/max rejected\n");
  }
  applyEndpointPowerSource(g_analog);
  if (!ZigbeeLib.addEndpoint(&g_analog)) {
    g_baseStatus = kZigbeeStatusError;
    g_zigbeeState.status = kZigbeeStatusError;
    VUESP_LOG(1, "[zigbee] add analog endpoint failed\n");
    return;
  }

  g_paired = loadZigbeePaired();
  if (g_paired) {
    g_autoStartPending = true;
    g_autoStartAt = now;
    VUESP_LOG(2, "[zigbee] waiting for wifi before connect\n");
  } else {
    VUESP_LOG(2, "[zigbee] waiting for join command\n");
  }
}

void setupZigbeeScriptModule() {
#if VUESP_SCRIPT
  setupZigbeeScript();
#endif
}

void onWsEventZigbee(void* arg, uint8_t* data, size_t len, uint32_t clientId,
                     uint8_t task) {
  (void)clientId;
  if (!arg || !data || task != KEY_ZIGBEE) return;
  AwsFrameInfo* info = (AwsFrameInfo*)arg;
  if (info->len != sizeof(Zigbee) || len < sizeof(Zigbee)) return;

  ZIGBEE_LOCK();
  memcpy(&g_pendingRequest, data, sizeof(Zigbee));
  g_pendingRequestFlag = true;
  ZIGBEE_UNLOCK();
  tasks[KEY_ZIGBEE] = 1;
}

void loopZigbee(uint32_t now) {
  if (g_autoStartPending && shouldStartZigbeeNow(now)) {
    g_autoStartPending = false;
    if (startZigbeeStack(false)) {
      g_steering = true;
      g_steerDeadline = now + kZigbeeJoinTimeoutMs;
      g_publish = true;
    } else {
      g_baseStatus = kZigbeeStatusError;
      g_zigbeeState.status = kZigbeeStatusError;
    }
  }

  syncPendingLight();

  Zigbee request = {};
  bool hasRequest = false;
  ZIGBEE_LOCK();
  if (g_pendingRequestFlag) {
    request = g_pendingRequest;
    g_pendingRequestFlag = false;
    hasRequest = true;
  }
  ZIGBEE_UNLOCK();
  tasks[KEY_ZIGBEE] = 0;

  bool restorePending = false;
  if (hasRequest) {
    onRequestCommand(request, restorePending);
    syncPendingLight();
  }

  pollButton(now);
  updateLed();
  flushLightReports();
  sampleAdc(now);

  const uint32_t joinCheckInterval =
      g_steering ? kZigbeeJoinCheckMs : kZigbeePublishIntervalMs;
  if ((uint32_t)(now - g_lastJoinCheck) >= joinCheckInterval) {
    g_lastJoinCheck = now;
    refreshJoined();
  }

  if (!g_joined && g_steering && g_steerDeadline != 0 &&
      (int32_t)(now - g_steerDeadline) >= 0) {
    refreshJoined();
    if (!g_joined) {
      bool paused = true;
      if (ZigbeeLib.started()) {
        if (lockZigbee()) {
          // Hold the Zigbee lock while suspending the task so it is not
          // stopped while owning the lock.
          ZigbeeLib.stop();
          esp_zb_lock_release();
        } else {
          paused = false;
        }
      }
      if (paused) {
        g_steering = false;
        g_steerDeadline = 0;
        g_publish = true;
        VUESP_LOG(2, "[zigbee] join timeout, stack paused\n");
      }
    }
  }

  const bool periodic =
      (uint32_t)(now - g_lastPublish) >= kZigbeePublishIntervalMs;
  if (hasRequest || g_publish || periodic) {
    if (!hasRequest) {
      g_zigbeeState.status = g_baseStatus;
      g_zigbeeState.command = CMD_NONE;
    }
    buildState(now);
    wsSendAll((uint8_t*)&g_zigbeeState, sizeof(g_zigbeeState));
    g_lastPublish = now;
    g_publish = false;
    if (hasRequest) {
      g_zigbeeState.status = g_baseStatus;
      g_zigbeeState.command = CMD_NONE;
    }
  }

  if (restorePending) zigbeeReset();
}

#endif
