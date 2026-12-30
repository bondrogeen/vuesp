#ifndef VUESP_SCRIPT_MANIFEST_H
#define VUESP_SCRIPT_MANIFEST_H

#include <stdint.h>

#include "../const/features.h"
#include "../runner/bytecode/BytecodeCapabilities.h"

// AUTO-GENERATED from vuesp.config.yaml — do not edit by hand.
// Run: node scripts/generators/config.mjs

struct ScriptLimits {
  uint8_t maxSavedScripts;
  uint8_t cacheSlots;
  uint8_t maxScripts;
  uint8_t maxContexts;
  uint16_t maxCodeBytes;
  uint16_t stackSize;
  uint16_t scratchBytes;
  uint8_t maxStringLen;
  uint8_t maxArrayLen;
  uint8_t vars[8];  // u, i, f, s, a, p, e, c
  uint8_t maxEventParams;
  uint16_t instrPerTick;
  uint16_t usPerTick;
  uint16_t updateBudgetUs;
};

static const ScriptLimits kScriptLimits = {
    VBC_MAX_SAVED_SCRIPTS,
    VBC_CACHE_SLOTS,
    VBC_MAX_SCRIPTS,
    VBC_MAX_CONTEXTS,
    VBC_MAX_CODE_BYTES,
    VBC_STACK_SIZE,
    VBC_SCRATCH_BYTES,
    MAX_STRING_LEN,
    MAX_ARRAY_SIZE,
    {MAX_UINT_VARS, MAX_INT_VARS, MAX_FLOAT_VARS, MAX_STRING_VARS, MAX_ARRAY_VARS,
     40, 4, 4},
    MAX_EVENT_PARAMS,
    32,
    300,
    3000,
};

static const vuesp::bytecode::EventSpec kScriptEvents[] = {
    {1, "btn", 2, "gpio,value", "button edge", false},
    {2, "btn_c", 3, "gpio,value,count", "button click", false},
    {3, "btn_l", 2, "gpio,value", "button long press", false},
    {4, "btn_r", 2, "gpio,value", "button hold repeat", false},
    {6, "time", 2, "hours,minutes", "uptime clock", false},
    {10, "udp", 3, "peer,type,size", "UDP packet", false},
    {30, "remote", 0, "", "remote event from peer", true},
    {32, "zigbee_state", 2, "source,value", "Zigbee light on/off state change", false},
};

static const vuesp::bytecode::FunctionSpec kScriptFunctions[] = {
    {1, "fade", 3, 3, vuesp::bytecode::VALUE_INT, "PWM fade"},
    {2, "udp", 2, 2, vuesp::bytecode::VALUE_INT, "send UDP data"},
    {3, "subscribe", 2, 3, vuesp::bytecode::VALUE_INT, "subscribe to peer event"},
    {4, "unsubscribe", 1, 2, vuesp::bytecode::VALUE_INT, "unsubscribe from peer event"},
    {5, "emit", 2, 2, vuesp::bytecode::VALUE_INT, "publish typed event"},
    {8, "getData", 1, 1, vuesp::bytecode::VALUE_ANY, "read event payload"},
    {14, "ds", 1, 1, vuesp::bytecode::VALUE_FLOAT, "Dallas temperature"},
    {15, "dsCount", 0, 0, vuesp::bytecode::VALUE_UINT, "Dallas sensor count"},
    {26, "zigbeeOn", 0, 0, vuesp::bytecode::VALUE_INT, "turn Zigbee light on"},
    {27, "zigbeeOff", 0, 0, vuesp::bytecode::VALUE_INT, "turn Zigbee light off"},
    {28, "zigbeeToggle", 0, 0, vuesp::bytecode::VALUE_INT, "toggle Zigbee light"},
    {29, "zigbeeRejoin", 0, 0, vuesp::bytecode::VALUE_INT, "start Zigbee network steering"},
    {30, "zigbeeReset", 0, 0, vuesp::bytecode::VALUE_INT, "reset Zigbee network and restart"},
    {31, "zigbeeConnected", 0, 0, vuesp::bytecode::VALUE_INT, "Zigbee network connection state"},
    {32, "zigbeeLevel", 1, 1, vuesp::bytecode::VALUE_INT, "set Zigbee light brightness (0-254)"},
    {33, "zigbeeColor", 3, 3, vuesp::bytecode::VALUE_INT, "set Zigbee light RGB color (0-255)"},
    {34, "zigbeeAdc", 0, 0, vuesp::bytecode::VALUE_INT, "read ADC GPIO0 raw value (0-4095)"},
};

static const uint8_t kScriptEventCount =
    (uint8_t)(sizeof(kScriptEvents) / sizeof(kScriptEvents[0]));
static const uint8_t kScriptFunctionCount =
    (uint8_t)(sizeof(kScriptFunctions) / sizeof(kScriptFunctions[0]));

#endif
