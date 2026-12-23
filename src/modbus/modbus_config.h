#ifndef MODBUS_CONFIG_H
#define MODBUS_CONFIG_H

#include <stdint.h>

// Saved Modbus config layout up to CONFIG_MODBUS_VERSION 5 (no channel field).
// Kept only for migration in src/modbus/modbus.cpp and src/gpio/gpio.cpp.
struct ModbusConfigV5 {
  uint8_t key;
  uint8_t command;
  uint8_t role;
  uint8_t address;
  uint32_t baud;
  uint8_t dataBits;
  uint8_t parity;
  uint8_t stopBits;
  uint8_t txPin;
  uint8_t rxPin;
  int8_t dePin;
  uint8_t status;
  uint8_t lastFunction;
  uint8_t lastAddress;
  uint8_t lastError;
  uint32_t requests;
  uint32_t errors;
  uint8_t point;
  uint8_t ok;
  uint8_t pad[2];
  double value;
  char text[16];
} __attribute__((packed));

static_assert(sizeof(ModbusConfigV5) == 54, "legacy Modbus v5 layout");

#endif
