#include "./gpio.h"

#include "../config/ConfigStore.h"
#include "../const/features.h"
#include "../generated/gpioConfig.h"
#include "../tasks/tasks.h"
#include "../utils/log.h"
#include "./servicePins.h"
#if VUESP_MODBUS
#include "../generated/modbusMapConfig.h"
#include "../modbus/modbus_config.h"
#include "../modbus/protocol.h"
#endif
#if VUESP_I2C
#include "../i2c/i2c_config.h"
#include "../i2c/i2c_parse.h"
#endif
#if VUESP_SCRIPT
#include "../runner/bytecode/BytecodeService.h"
#endif

#if defined(ESP8266)
// Usable pins from config/boards/esp8266.yaml; fixed system pins are listed
// disabled (mode=PORT_NONE, list=role=channel=owner=0) and cannot be edited.
Port ports[12] = {
    {KEY_PORT, 4, 0, PORT_INPUT_PULLUP, GPIO_INTERRUPT_CHANGE, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF, GPIO_EVENT_ON},
    {KEY_PORT, 5, 0, PORT_INPUT_PULLUP, GPIO_INTERRUPT_CHANGE, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF, GPIO_EVENT_ON},
    {KEY_PORT, 12, 0, PORT_OUTPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 13, 255, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 14, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 17, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ADC, GPIO_DISABLED_ON},
    {KEY_PORT, 0, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 2, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 15, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    // Fixed system pins: UART0 TX, UART0 RX, RTC.
    {KEY_PORT, 1, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 3, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 16, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
};
#elif defined(ARDUINO_ESP32C3_DEV)
// Usable pins from config/boards/esp32-c3.yaml; fixed system pins are listed
// disabled (mode=PORT_NONE, list=role=channel=owner=0) and cannot be edited.
Port ports[15] = {
    {KEY_PORT, 0, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_ON},
    {KEY_PORT, 1, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_ON},
    {KEY_PORT, 2, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_ON},
    {KEY_PORT, 3, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_ON},
    {KEY_PORT, 4, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_ON},
    {KEY_PORT, 5, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 6, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 7, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 8, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 9, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 10, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    // Fixed system pins: USB D-/D+, UART0 RX, UART0 TX.
    {KEY_PORT, 18, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 19, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 20, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 21, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
};
#elif defined(ARDUINO_ESP32S3_DEV)
// Usable pins from config/boards/esp32-s3.yaml; strapping, flash and PSRAM
// pins are omitted and fixed system pins are listed disabled. No DAC on S3;
// GPIO21/47 have no ADC either.
Port ports[33] = {
    {KEY_PORT, 13, 0, PORT_INPUT_PULLUP, GPIO_INTERRUPT_CHANGE, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF, GPIO_EVENT_ON},
    {KEY_PORT, 14, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 6, 0, PORT_OUTPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 18, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 21, 0, PORT_PWM, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 47, 0, PORT_ONEWIRE, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 1, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 2, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 4, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 5, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 0, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 3, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 7, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 8, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 9, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 10, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 11, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 12, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 15, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 16, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 17, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 38, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 39, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 40, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 41, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 42, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 45, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 46, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 48, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    // Fixed system pins: USB D-/D+, UART0 TX, UART0 RX.
    {KEY_PORT, 19, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 20, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 43, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 44, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
};
#elif defined(ESP32)
// Usable pins from config/boards/esp32.yaml; fixed system pins are listed
// disabled (mode=PORT_NONE, list=role=channel=owner=0) and cannot be edited.
Port ports[29] = {
    {KEY_PORT, 13, 0, PORT_INPUT_PULLUP, GPIO_INTERRUPT_CHANGE, PORT_INPUT_PULLUP, GPIO_DISABLED_ON},
    {KEY_PORT, 12, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 25, 0, PORT_DAC, GPIO_INTERRUPT_OFF, PORT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 26, 0, PORT_DAC, GPIO_INTERRUPT_OFF, PORT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 32, 0, PORT_ONEWIRE, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 33, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 34, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 35, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 36, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 39, 0, PORT_ADC, GPIO_INTERRUPT_OFF, PORT_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 0, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 2, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 4, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 5, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 14, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 15, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 16, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 17, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 18, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 19, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 20, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 21, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 22, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 23, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC_AND_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 27, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_ALL_NOT_DAC, GPIO_DISABLED_OFF},
    {KEY_PORT, 37, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_INPUT | PORT_ADC, GPIO_DISABLED_OFF},
    {KEY_PORT, 38, 0, PORT_INPUT, GPIO_INTERRUPT_OFF, PORT_INPUT | PORT_ADC, GPIO_DISABLED_OFF},
    // Fixed system pins: UART0 TX, UART0 RX.
    {KEY_PORT, 1, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
    {KEY_PORT, 3, 0, PORT_NONE, GPIO_INTERRUPT_OFF, 0, GPIO_DISABLED_ON},
};
#endif

struct OneWireBus {
  OneWire* wire;
  uint8_t gpio;
};

OneWireBus oneWireBuses[MAX_ONEWIRE_BUSES];
uint8_t oneWireCount = 0;
uint16_t dallasCount = 0;
Fade fade;

// Future OneWire expansion: keep temperature in ds(), but add a driver
// registry by family code for other devices (DS2438 humidity, DS2408/DS2413
// PIO, DS2450 ADC). Planned API: ow(id, field) / owSet(id, field, value).
// See DOCS.md and the OneWire discussion in the workspace.

int ports_len = sizeof(ports) / sizeof(ports[0]);

static constexpr size_t PORTS_MAX = sizeof(ports) / sizeof(ports[0]);

struct PortsBlob {
  uint8_t count;
  Port ports[PORTS_MAX];
} __attribute__((packed));

static PortsBlob portsBlob;

static uint8_t legacySerialChannel = 0;
static uint8_t legacyModbusChannel = 0;

// Version 1 layout: no i2cKhz and no role/channel/owner fields. Kept only to
// migrate already saved ports; the largest old table (ESP32/S3) had 10 pins.
struct LegacyPort {
  uint8_t key;
  uint8_t gpio;
  uint16_t value;
  uint8_t mode;
  uint8_t interrupt;
  uint16_t list;
  uint8_t disabled;
  uint8_t isButton;
  uint8_t command;
  uint8_t isPressed;
  uint8_t count;
  uint8_t empty;
  uint16_t valueOld;
  uint32_t pressStart;
} __attribute__((packed));

static_assert(sizeof(LegacyPort) == 20, "legacy Port layout");

struct LegacyPortsBlob {
  uint8_t count;
  LegacyPort ports[10];
} __attribute__((packed));

// Version 2 layout: Port already had role/channel/owner and i2cKhz; the blob
// also carried i2cKhz at the front. Kept only to migrate saved ports to v3.
struct LegacyPortV2 {
  uint8_t key;
  uint8_t gpio;
  uint16_t value;
  uint8_t mode;
  uint8_t interrupt;
  uint16_t list;
  uint8_t disabled;
  uint8_t isButton;
  uint8_t command;
  uint8_t isPressed;
  uint8_t count;
  uint8_t empty;
  uint16_t valueOld;
  uint32_t pressStart;
  uint8_t role;
  uint8_t channel;
  uint8_t owner;
  uint16_t i2cKhz;
} __attribute__((packed));

static_assert(sizeof(LegacyPortV2) == 25, "legacy v2 Port layout");

struct LegacyPortsBlobV2 {
  uint16_t i2cKhz;
  uint8_t count;
  LegacyPortV2 ports[10];
} __attribute__((packed));

static_assert(sizeof(LegacyPortsBlobV2) == 253, "legacy v2 PortsBlob layout");

static void sanitizePort(Port& port) {
  port.command = 0;
  port.isPressed = 0;
  port.count = 0;
  port.empty = 0;
  port.valueOld = 0;
  port.pressStart = 0;
}

static void normalizeFixedPort(Port& port) {
  sanitizePort(port);
  port.value = 0;
  port.mode = PORT_NONE;
  port.interrupt = GPIO_INTERRUPT_OFF;
  port.list = 0;
  port.disabled = GPIO_DISABLED_ON;
  port.isButton = 0;
  const BoardInfo* board = servicePinsCurrentBoard();
  if (servicePinsPinIsFixedI2c(board, port.gpio)) {
    if (servicePinsPinSupportsRole(board, port.gpio, PORT_ROLE_I2C_SDA)) {
      port.role = PORT_ROLE_I2C_SDA;
      port.owner = PORT_OWNER_I2C;
    } else if (servicePinsPinSupportsRole(board, port.gpio, PORT_ROLE_I2C_SCL)) {
      port.role = PORT_ROLE_I2C_SCL;
      port.owner = PORT_OWNER_I2C;
    } else {
      port.role = PORT_ROLE_GPIO;
      port.owner = PORT_OWNER_FREE;
    }
    port.channel = PORT_CHANNEL_I2C;
    return;
  }
  port.role = PORT_ROLE_GPIO;
  port.channel = 0;
  port.owner = PORT_OWNER_FREE;
}

static Port* findPortByGpio(uint8_t gpio) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio == gpio) return &ports[i];
  }
  return nullptr;
}

static bool isFixedGpio(uint8_t gpio) {
  return servicePinsPinIsFixed(servicePinsCurrentBoard(), gpio);
}

static bool isServiceGpio(uint8_t gpio) {
  const Port* portPtr = findPortByGpio(gpio);
  return portPtr != nullptr && servicePinIsService(*portPtr);
}

static bool setPortService(uint8_t gpio, uint8_t role, uint8_t channel, uint8_t owner,
                           bool force) {
  Port* portPtr = findPortByGpio(gpio);
  if (!portPtr) return false;
  if (isFixedGpio(gpio)) {
    const BoardInfo* board = servicePinsCurrentBoard();
    if (!force || !servicePinsPinIsFixedI2c(board, gpio) ||
        (role != PORT_ROLE_I2C_SDA && role != PORT_ROLE_I2C_SCL) ||
        !servicePinsPinSupportsRole(board, gpio, role)) {
      return false;
    }
  }
  if (!force && servicePinIsService(*portPtr)) return false;
  portPtr->role = role;
  portPtr->channel = channel;
  portPtr->owner = owner;
  servicePinNormalize(*portPtr);
  return true;
}

static bool uartChannelFree(uint8_t channel) {
  for (int i = 0; i < ports_len; i++) {
    const Port& p = ports[i];
    if (!servicePinIsService(p)) continue;
    if (p.channel == channel) return false;
  }
  return true;
}

#if VUESP_I2C
static void clearI2cRoles(uint8_t keepSda, uint8_t keepScl) {
  for (int i = 0; i < ports_len; i++) {
    Port& p = ports[i];
    if (p.gpio == keepSda || p.gpio == keepScl) continue;
    if (p.role != PORT_ROLE_I2C_SDA && p.role != PORT_ROLE_I2C_SCL) continue;
    p.role = PORT_ROLE_GPIO;
    p.channel = 0;
    p.owner = PORT_OWNER_FREE;
    if (p.mode == PORT_NONE) p.mode = PORT_INPUT;
    p.disabled = GPIO_DISABLED_OFF;
  }
}

static bool assignDefaultI2c(uint8_t sda, uint8_t scl, bool force = false) {
  const BoardInfo* board = servicePinsCurrentBoard();
  if (!board || !board->i2cSupported) return false;
  if (sda == scl) return false;
  if (!servicePinsPinSupportsRole(board, sda, PORT_ROLE_I2C_SDA)) return false;
  if (!servicePinsPinSupportsRole(board, scl, PORT_ROLE_I2C_SCL)) return false;
  Port* sdaPort = findPortByGpio(sda);
  Port* sclPort = findPortByGpio(scl);
  if (!sdaPort || !sclPort) return false;
  if (!force && (servicePinIsService(*sdaPort) || servicePinIsService(*sclPort))) {
    return false;
  }
  clearI2cRoles(sda, scl);
  if (!setPortService(sda, PORT_ROLE_I2C_SDA, PORT_CHANNEL_I2C, PORT_OWNER_I2C, true)) {
    return false;
  }
  if (!setPortService(scl, PORT_ROLE_I2C_SCL, PORT_CHANNEL_I2C, PORT_OWNER_I2C, true)) {
    return false;
  }
  return true;
}
#endif

static bool assignDefaultUart(uint8_t channel, uint8_t rxPin, uint8_t txPin,
                              int8_t dePin) {
  const BoardInfo* board = servicePinsCurrentBoard();
  if (!board) return false;
  if (rxPin == txPin) return false;
  if (dePin >= 0 && (dePin == rxPin || dePin == txPin)) return false;
  if (!servicePinsPinSupportsRole(board, rxPin, PORT_ROLE_UART_RX)) return false;
  if (!servicePinsPinSupportsRole(board, txPin, PORT_ROLE_UART_TX)) return false;
  if (dePin >= 0 && !servicePinsPinSupportsRole(board, (uint8_t)dePin, PORT_ROLE_UART_DE)) {
    return false;
  }

  const BoardUart* uart = nullptr;
  for (uint8_t i = 0; i < board->uartCount; i++) {
    if (board->uarts[i].id == channel) {
      uart = &board->uarts[i];
      break;
    }
  }
  if (!uart || uart->system || uart->txOnly || !uart->rx || !uart->tx) return false;

  Port* rxPort = findPortByGpio(rxPin);
  Port* txPort = findPortByGpio(txPin);
  Port* dePort = dePin >= 0 ? findPortByGpio((uint8_t)dePin) : nullptr;
  if (!rxPort || !txPort) return false;
  if (dePin >= 0 && !dePort) return false;
  if (servicePinIsService(*rxPort) || servicePinIsService(*txPort) ||
      (dePort && servicePinIsService(*dePort))) {
    return false;
  }
  if (!uartChannelFree(channel)) return false;

  setPortService(rxPin, PORT_ROLE_UART_RX, channel, PORT_OWNER_FREE, true);
  setPortService(txPin, PORT_ROLE_UART_TX, channel, PORT_OWNER_FREE, true);
  if (dePort) setPortService((uint8_t)dePin, PORT_ROLE_UART_DE, channel, PORT_OWNER_FREE, true);
  return true;
}

static void markUsbBridgePins() {
#if VUESP_USB
  setPortService(VUESP_USB_UART_RX, PORT_ROLE_UART_RX, 1, PORT_OWNER_USB_BRIDGE, true);
  setPortService(VUESP_USB_UART_TX, PORT_ROLE_UART_TX, 1, PORT_OWNER_USB_BRIDGE, true);
  setPortService(VUESP_USB_UART_EN, PORT_ROLE_GPIO, 1, PORT_OWNER_USB_BRIDGE, true);
  setPortService(VUESP_USB_UART_BOOT, PORT_ROLE_GPIO, 1, PORT_OWNER_USB_BRIDGE, true);
#endif
}

#if VUESP_MODBUS
static bool modbusPinsValid(uint8_t rxPin, uint8_t txPin, int8_t dePin) {
  const BoardInfo* board = servicePinsCurrentBoard();
  if (!board) return false;
  if (rxPin == txPin) return false;
  if (dePin < -1) return false;
  if (!servicePinsPinSupportsRole(board, rxPin, PORT_ROLE_UART_RX)) return false;
  if (!servicePinsPinSupportsRole(board, txPin, PORT_ROLE_UART_TX)) return false;
  if (dePin >= 0) {
    if (dePin == rxPin || dePin == txPin) return false;
    if (!servicePinsPinSupportsRole(board, (uint8_t)dePin, PORT_ROLE_UART_DE)) return false;
  }
  return true;
}

static bool assignModbusUart(uint8_t rxPin, uint8_t txPin, int8_t dePin) {
  const BoardInfo* board = servicePinsCurrentBoard();
  if (!board) return false;
  if (assignDefaultUart(1, rxPin, txPin, dePin)) return true;
  for (uint8_t i = 0; i < board->uartCount; i++) {
    const BoardUart& uart = board->uarts[i];
    if (uart.id == 0 || uart.id == 1 || uart.system || uart.txOnly || !uart.rx ||
        !uart.tx) {
      continue;
    }
    if (assignDefaultUart(uart.id, rxPin, txPin, dePin)) return true;
  }
  return false;
}
#endif

static void applyDefaultServicePins() {
#if VUESP_SERIAL && defined(SERIAL_RX_PIN) && defined(SERIAL_TX_PIN)
  assignDefaultUart(2, SERIAL_RX_PIN, SERIAL_TX_PIN, -1);
#endif
#if VUESP_MODBUS
  uint8_t rxPin = MODBUS_MAP_DEFAULT_RX;
  uint8_t txPin = MODBUS_MAP_DEFAULT_TX;
  int8_t dePin = (int8_t)MODBUS_MAP_DEFAULT_DE;
  bool savedValid = false;

  // Preserve Modbus pins configured before the ports table migration.
  Modbus saved = {};
  bool haveSaved = false;
  const TConfigStatus status =
      configStore.read("modbus", &saved, sizeof(saved), CONFIG_MODBUS_VERSION);
  if (status == TConfigStatus::Ok) {
    haveSaved = true;
  } else if (status == TConfigStatus::VersionMismatch) {
    ModbusConfigV5 legacy = {};
    if (configStore.read("modbus", &legacy, sizeof(legacy), 5) == TConfigStatus::Ok) {
      saved.rxPin = legacy.rxPin;
      saved.txPin = legacy.txPin;
      saved.dePin = legacy.dePin;
      haveSaved = true;
    }
  }
  if (haveSaved && modbusPinsValid(saved.rxPin, saved.txPin, saved.dePin)) {
    rxPin = saved.rxPin;
    txPin = saved.txPin;
    dePin = saved.dePin;
    savedValid = true;
  }

  bool assigned = assignModbusUart(rxPin, txPin, dePin);
  if (!assigned && savedValid) {
    rxPin = MODBUS_MAP_DEFAULT_RX;
    txPin = MODBUS_MAP_DEFAULT_TX;
    dePin = (int8_t)MODBUS_MAP_DEFAULT_DE;
    assigned = assignModbusUart(rxPin, txPin, dePin);
  }
  if (!assigned) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[ports] modbus uart not assigned (rx %u, tx %u, de %d)\n",
              (unsigned)rxPin, (unsigned)txPin, (int)dePin);
#endif
  }
#endif
#if VUESP_I2C
  const BoardInfo* board = servicePinsCurrentBoard();
  if (board && board->i2cSupported && board->i2cDefaultSda >= 0 &&
      board->i2cDefaultScl >= 0) {
    assignDefaultI2c((uint8_t)board->i2cDefaultSda, (uint8_t)board->i2cDefaultScl);
  }
#endif
}

static void applySavedPort(const Port& saved) {
  Port normalized = saved;
  sanitizePort(normalized);
  for (int j = 0; j < ports_len; j++) {
    if (ports[j].gpio == normalized.gpio) {
      if (isFixedGpio(ports[j].gpio)) break;
      ports[j] = normalized;
      break;
    }
  }
}

void gpioReservePin(uint8_t gpio) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio != gpio) continue;
    const uint8_t mode = ports[i].mode;
    const uint8_t interrupt = ports[i].interrupt;
    sanitizePort(ports[i]);
    ports[i].mode = PORT_NONE;
    ports[i].disabled = GPIO_DISABLED_ON;
    ports[i].interrupt = GPIO_INTERRUPT_OFF;
    ports[i].isButton = 0;
    if ((mode == PORT_INPUT || mode == PORT_INPUT_PULLUP) && interrupt != GPIO_INTERRUPT_OFF) {
      detachInterrupt(digitalPinToInterrupt(gpio));
    }
    return;
  }
}

volatile uint8_t btnStatus = 0;
uint8_t timeDebounce = 0;
uint32_t debounce = 0;
uint32_t lastLoopInterrupt = 0;
uint32_t lastTimeGPIO = 0;
uint32_t lastTimeADC = 0;
uint32_t isADC = 0;

void ICACHE_RAM_ATTR btnIsr() {
  btnStatus = 1;
}

uint8_t pinModeOf(uint8_t mode) {
  switch (mode) {
    case PORT_OUTPUT:
      return OUTPUT;
    case PORT_INPUT_PULLUP:
      return INPUT_PULLUP;
    case PORT_OUTPUT_OPEN_DRAIN:
      return OUTPUT_OPEN_DRAIN;
    default:
      return INPUT;
  }
}

void initGPIO() {
  for (uint8_t i = 0; i < oneWireCount; i++) {
    delete oneWireBuses[i].wire;
    oneWireBuses[i].wire = nullptr;
  }
  oneWireCount = 0;
  dallasCount = 0;

  for (uint8_t i = 0; i < ports_len; i++) {
    if (servicePinIsService(ports[i]) || isFixedGpio(ports[i].gpio)) continue;
    if (ports[i].mode == PORT_NONE) continue;
    if (ports[i].mode == PORT_ONEWIRE) {
      if (oneWireCount >= MAX_ONEWIRE_BUSES) {
#if VUESP_LOG_LEVEL >= 1
        VUESP_LOG(1, "[onewire] too many buses, skip gpio %u\n", (unsigned)ports[i].gpio);
#endif
        continue;
      }
      oneWireBuses[oneWireCount].wire = new OneWire(ports[i].gpio);
      oneWireBuses[oneWireCount].gpio = ports[i].gpio;
      oneWireCount++;
      continue;
    }
    if (ports[i].mode == PORT_PWM) {
      pinMode(ports[i].gpio, OUTPUT);
      analogWrite(ports[i].gpio, ports[i].value);
    } else if (ports[i].mode == PORT_ADC) {
      pinMode(ports[i].gpio, INPUT);
      ports[i].value = analogRead(ports[i].gpio);
      isADC = 1;
    } else if (ports[i].mode == PORT_DAC) {
#if defined(ESP32) && !defined(ARDUINO_ESP32C3_DEV) && !defined(ARDUINO_ESP32S3_DEV)
      dacWrite(ports[i].gpio, ports[i].value);
#endif
    } else {
      pinMode(ports[i].gpio, pinModeOf(ports[i].mode));
      if (ports[i].mode == PORT_OUTPUT || ports[i].mode == PORT_OUTPUT_OPEN_DRAIN) digitalWrite(ports[i].gpio, ports[i].value);

      ports[i].value = digitalRead(ports[i].gpio);
      ports[i].valueOld = ports[i].value;
      if ((ports[i].mode == PORT_INPUT || ports[i].mode == PORT_INPUT_PULLUP) && ports[i].interrupt) {
        attachInterrupt(digitalPinToInterrupt(ports[i].gpio), btnIsr, ports[i].interrupt);
      }
    }
  }
}

void getAll() {
  for (int i = 0; i < ports_len; i++) {
    if (isFixedGpio(ports[i].gpio) || ports[i].mode == PORT_NONE) {
      wsSendAll((uint8_t*)&ports[i], sizeof(ports[i]));
      continue;
    }
    if (ports[i].mode == PORT_PWM || ports[i].mode == PORT_ONEWIRE || ports[i].mode == PORT_DAC) {
    } else if (ports[i].mode == PORT_ADC) {
      ports[i].value = analogRead(ports[i].gpio);
    } else {
      ports[i].value = digitalRead(ports[i].gpio);
    }
    wsSendAll((uint8_t*)&ports[i], sizeof(ports[i]));
  }
}

void getADC() {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].mode == PORT_ADC) {
      ports[i].value = analogRead(ports[i].gpio);
      wsSendAll((uint8_t*)&ports[i], sizeof(ports[i]));
    }
  }
}

void updatePort() {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio != port.gpio) continue;
    Port& target = ports[i];
    if (isFixedGpio(target.gpio)) {
      port = target;
      wsSendAll((uint8_t*)&port, sizeof(port));
      return;
    }
    const uint8_t oldMode = target.mode;
    const uint8_t oldInterrupt = target.interrupt;
    const bool wasService = servicePinIsService(target);
    target.role = port.role;
    target.channel = port.channel;
    target.owner = port.owner;
    target.mode = port.mode;
    target.interrupt = port.interrupt;
    target.isButton = port.isButton;
    target.disabled = port.disabled;
    if (servicePinIsService(target)) {
      if ((oldMode == PORT_INPUT || oldMode == PORT_INPUT_PULLUP) &&
          oldInterrupt != GPIO_INTERRUPT_OFF) {
        detachInterrupt(digitalPinToInterrupt(target.gpio));
      }
      servicePinNormalize(target);
    } else if (wasService) {
      if (target.mode == PORT_NONE) target.mode = PORT_INPUT;
      target.disabled = 0;
    }
    port = target;
    wsSendAll((uint8_t*)&port, sizeof(port));
    return;
  }
  wsSendAll((uint8_t*)&port, sizeof(port));
}

void updatePort(uint8_t gpio, uint16_t value) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio != gpio) continue;
    if (servicePinIsService(ports[i]) || isFixedGpio(gpio)) return;
    ports[i].value = value;
    port = ports[i];
    wsSendAll((uint8_t*)&port, sizeof(port));
    return;
  }
}

void setValue(uint8_t gpio, uint16_t value, uint8_t mode) {
  if (isServiceGpio(gpio) || isFixedGpio(gpio)) return;
  if (mode == PORT_PWM) {
    analogWrite(gpio, value);
  } else {
    if (!(mode == PORT_INPUT || mode == PORT_INPUT_PULLUP)) digitalWrite(gpio, value);
  }
}

void setValue(uint8_t gpio, uint16_t value) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio == gpio) {
      if (servicePinIsService(ports[i]) || isFixedGpio(gpio)) return;
      setValue(gpio, value, ports[i].mode);
      break;
    }
  }
}

uint16_t getValue(uint8_t gpio, uint16_t& value) {
  for (int i = 0; i < ports_len; i++) {
    if (ports[i].gpio == gpio) {
      if (servicePinIsService(ports[i]) || isFixedGpio(gpio)) return false;
      value = ports[i].value;
      return true;
    }
  }
  return false;
}

void setValueUpdate() {
  Port* target = findPortByGpio(port.gpio);
  if (!target || servicePinIsService(*target) || servicePinIsService(port) ||
      isFixedGpio(target->gpio)) {
    if (target) wsSendAll((uint8_t*)target, sizeof(*target));
    return;
  }
  setValue(port.gpio, port.value, port.mode);
  if (port.mode == PORT_PWM || port.mode == PORT_ONEWIRE) {
  } else if (port.mode == PORT_ADC) {
    port.value = analogRead(port.gpio);
  } else if (port.mode == PORT_DAC) {
#if defined(ARDUINO_ESP32C3_DEV) || defined(ARDUINO_ESP32S3_DEV)
#elif defined(ESP32)
    dacWrite(port.gpio, port.value);
#endif
  } else {
    port.value = digitalRead(port.gpio);
  }
  updatePort();
}

void loopInterrupt(uint32_t now) {
  for (int i = 0; i < ports_len; i++) {
    if (!(ports[i].mode == PORT_INPUT || ports[i].mode == PORT_INPUT_PULLUP) && !ports[i].interrupt) continue;
    uint32_t time = now - ports[i].pressStart;
    if (time > REPEAT_START_TIME) {
      if (ports[i].isPressed && ports[i].count == 1) {
        if (ports[i].isButton) {
          deviceGPIO(&ports[i], EVENT_REPEAT);
#if VUESP_SCRIPT
          bytecodeService.vm().emitEvent("btn_r", 2, (int)ports[i].gpio, (int)ports[i].value);
#endif
        }
      } else {
        ports[i].count = 0;
      }
    }
    if (time > LONG_PRESS_TIME && time < REPEAT_START_TIME) {
      if (!ports[i].isPressed && ports[i].count == 1) {
        if (ports[i].isButton) {
          deviceGPIO(&ports[i], EVENT_LONG_PRESS);
#if VUESP_SCRIPT
          bytecodeService.vm().emitEvent("btn_l", 2, (int)ports[i].gpio, (int)ports[i].value);
#endif
        }
        ports[i].count = 0;
      }
    }
    if (time > CLICK_WINDOW) {
      if (!ports[i].isPressed && ports[i].count) {
        if (ports[i].isButton) {
          deviceGPIO(&ports[i], EVENT_CLICK);
#if VUESP_SCRIPT
          bytecodeService.vm().emitEvent("btn_c", 3, (int)ports[i].gpio, (int)ports[i].value,
                                         (int)ports[i].count);
#endif
        }
        ports[i].count = 0;
      }
    }
  }
}

void checkInterrupt(uint32_t now) {
  for (int i = 0; i < ports_len; i++) {
    if (!(ports[i].mode == PORT_INPUT || ports[i].mode == PORT_INPUT_PULLUP) && !ports[i].interrupt) continue;

    port = ports[i];
    port.value = digitalRead(port.gpio);
    if (ports[i].interrupt == GPIO_INTERRUPT_CHANGE && ports[i].value != port.value) {
      ports[i].isPressed = ports[i].valueOld != port.value;
      if (ports[i].isPressed) {
        ports[i].count++;
        ports[i].pressStart = now;
      }
      ports[i].value = port.value;
#if VUESP_SCRIPT
      bytecodeService.vm().emitEvent("btn", 2, (int)ports[i].gpio, (int)ports[i].value);
#endif
      deviceGPIO(&ports[i], EVENT_NONE);
    }
    wsSendAll((uint8_t*)&ports[i], sizeof(ports[i]));
  }
}

static float readTemperature(OneWire* wire, const uint8_t address[8]) {
  if (!wire || !wire->reset()) return -127.0f;

  wire->select(address);
  wire->write(0xBE);
  uint8_t data[9];
  for (uint8_t i = 0; i < sizeof(data); i++) {
    data[i] = (uint8_t)wire->read();
  }
  if (OneWire::crc8(data, 8) != data[8]) return -127.0f;

  const int16_t raw = (int16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));

  wire->reset();
  wire->select(address);
  wire->write(0x44, 1);

  // DS18S20 reports 0.5 C steps; DS18B20/DS1822/DS1825 use 1/16 C.
  if (address[0] == 0x10) return (float)raw * 0.5f;
  return (float)raw / 16.0f;
}

void findDallas() {
  if (oneWireCount == 0) {
    dallasCount = 0;
    return;
  }

  uint16_t index = 0;
  Dallas packet = {KEY_DALLAS};
  for (uint8_t bus = 0; bus < oneWireCount; bus++) {
    OneWire* wire = oneWireBuses[bus].wire;
    if (!wire) continue;
    while (wire->search(packet.address) == 1) {
      packet.index = index > 255 ? 255 : (uint8_t)index;
      packet.gpio = oneWireBuses[bus].gpio;
      packet.temp = readTemperature(wire, packet.address);
      wsSendAll((uint8_t*)&packet, sizeof(packet));
      index++;
    }
  }
  dallasCount = index;
}

static int8_t hexNibble(uint8_t value) {
  if (value >= '0' && value <= '9') return (int8_t)(value - '0');
  if (value >= 'a' && value <= 'f') return (int8_t)(value - 'a' + 10);
  if (value >= 'A' && value <= 'F') return (int8_t)(value - 'A' + 10);
  return -1;
}

static bool parseDallasAddress(const uint8_t* text, uint8_t len, uint8_t out[8]) {
  if (!text || len != 16) return false;
  for (uint8_t i = 0; i < 8; i++) {
    const int8_t hi = hexNibble(text[i * 2]);
    const int8_t lo = hexNibble(text[i * 2 + 1]);
    if (hi < 0 || lo < 0) return false;
    out[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

static float readDallasByAddress(const uint8_t address[8]) {
  for (uint8_t bus = 0; bus < oneWireCount; bus++) {
    const float value = readTemperature(oneWireBuses[bus].wire, address);
    if (value != -127.0f) return value;
  }
  return -127.0f;
}

static float readDallasByIndex(uint16_t target) {
  uint16_t index = 0;
  for (uint8_t bus = 0; bus < oneWireCount; bus++) {
    OneWire* wire = oneWireBuses[bus].wire;
    if (!wire) continue;
    uint8_t address[8];
    while (wire->search(address) == 1) {
      if (index == target) {
        const float value = readTemperature(wire, address);
        wire->reset_search();
        return value;
      }
      index++;
    }
  }
  return -127.0f;
}

#if VUESP_SCRIPT
bool dsHandler(uint8_t paramCount, const Value* params, Value& result, void*) {
  float value = -127.0f;
  if (paramCount >= 1) {
    if (params[0].type == VAL_STRING) {
      uint8_t address[8];
      if (parseDallasAddress((const uint8_t*)params[0].stringVal.data,
                             params[0].stringVal.len, address)) {
        value = readDallasByAddress(address);
      }
    } else if (params[0].type == VAL_UINT) {
      value = readDallasByIndex((uint16_t)params[0].uintVal);
    } else if (params[0].type == VAL_INT && params[0].intVal >= 0) {
      value = readDallasByIndex((uint16_t)params[0].intVal);
    }
  }
  result.type = VAL_FLOAT;
  result.floatVal = value;
  return true;
}

bool dsCountHandler(uint8_t, const Value*, Value& result, void*) {
  result.type = VAL_UINT;
  result.uintVal = dallasCount;
  return true;
}
#endif

void stateChangeProvider(uint8_t gpio, uint16_t value) {
  updatePort(gpio, value);
}

bool portProvider(uint8_t gpio, uint8_t action, uint16_t& value) {
  switch (action) {
    case PORT_READ:
      return getValue(gpio, value);
    case PORT_WRITE: {
      Port* target = findPortByGpio(gpio);
      if (!target || servicePinIsService(*target) || isFixedGpio(gpio)) return false;
      setValue(gpio, value);
      return true;
    }
  }
  return false;
}

#if VUESP_SCRIPT
bool fadeHandler(uint8_t paramCount, const Value* params, Value& result, void* userData) {
  if (paramCount < 3) return false;
  const uint32_t port = params[0].uintVal;
  const uint32_t value = params[1].uintVal;
  const uint32_t time = params[2].uintVal;
  result.type = VAL_INT;
  result.intVal = fade.start(port, value, time);
  return true;
}
#endif

void setupGPIO() {
#if VUESP_SCRIPT
  bytecodeService.vm().setStateChangeProvider(stateChangeProvider);
  bytecodeService.vm().setPortProvider(portProvider);
  bytecodeService.vm().registerFunction(1, fadeHandler);
  bytecodeService.vm().registerFunction(14, dsHandler);
  bytecodeService.vm().registerFunction(15, dsCountHandler);
#endif

  fade.init(5, 3);
  fade.setDataProvider(portProvider);
  fade.setStateChangeProvider(stateChangeProvider);
}

static void applyPinOverrides() {
  for (uint8_t i = 0; i < kPinOverrideCount; i++) {
    const PinOverride& override = kPinOverrides[i];
    for (int j = 0; j < ports_len; j++) {
      if (ports[j].gpio != override.gpio) continue;
      if (isFixedGpio(ports[j].gpio)) break;
      ports[j].mode = override.mode;
      ports[j].interrupt = override.interrupt;
      ports[j].disabled = override.disabled;
      ports[j].isButton = override.isButton;
      if (override.hasValue) ports[j].value = override.value;
      break;
    }
  }
}

static bool isLegacyUartRole(uint8_t role) {
  return role == PORT_ROLE_UART_RX || role == PORT_ROLE_UART_TX ||
         role == PORT_ROLE_UART_DE;
}

static bool loadLegacyPortsV1() {
  LegacyPortsBlob legacyBlob = {};
  size_t actual = 0;
  const TConfigStatus status =
      configStore.read("ports", &legacyBlob, sizeof(legacyBlob), 1, &actual);
  if (status != TConfigStatus::Ok) {
#if VUESP_LOG_LEVEL >= 2
    VUESP_LOG(2, "[config] legacy ports read: %d\n", (int)status);
#endif
    return false;
  }
  if (legacyBlob.count > 10) return false;
  for (uint8_t i = 0; i < legacyBlob.count; i++) {
    const LegacyPort& legacy = legacyBlob.ports[i];
    Port saved = {};
    saved.key = KEY_PORT;
    saved.gpio = legacy.gpio;
    saved.value = legacy.value;
    saved.mode = legacy.mode;
    saved.interrupt = legacy.interrupt;
    saved.list = legacy.list;
    saved.disabled = legacy.disabled;
    saved.isButton = legacy.isButton;
    saved.role = PORT_ROLE_GPIO;
    saved.channel = 0;
    saved.owner = PORT_OWNER_FREE;
    applySavedPort(saved);
  }
  return true;
}

static bool loadLegacyPortsV2() {
  LegacyPortsBlobV2 legacyBlob = {};
  size_t actual = 0;
  const TConfigStatus status =
      configStore.read("ports", &legacyBlob, sizeof(legacyBlob), 2, &actual);
  if (status != TConfigStatus::Ok) {
#if VUESP_LOG_LEVEL >= 2
    VUESP_LOG(2, "[config] v2 ports read: %d\n", (int)status);
#endif
    return false;
  }
  if (legacyBlob.count > 10) return false;

  for (uint8_t i = 0; i < legacyBlob.count; i++) {
    const LegacyPortV2& legacy = legacyBlob.ports[i];
    Port saved = {};
    saved.key = KEY_PORT;
    saved.gpio = legacy.gpio;
    saved.value = legacy.value;
    saved.mode = legacy.mode;
    saved.interrupt = legacy.interrupt;
    saved.list = legacy.list;
    saved.disabled = legacy.disabled;
    saved.isButton = legacy.isButton;
    saved.role = legacy.role;
    saved.channel = legacy.channel;
    saved.owner = legacy.owner;
    if (saved.owner == PORT_OWNER_SERIAL || saved.owner == PORT_OWNER_MODBUS) {
      if (isLegacyUartRole(saved.role) && saved.channel != 0) {
        if (saved.owner == PORT_OWNER_SERIAL) {
          legacySerialChannel = saved.channel;
        } else {
          legacyModbusChannel = saved.channel;
        }
      }
      saved.owner = PORT_OWNER_FREE;
    }
    applySavedPort(saved);
  }

#if VUESP_I2C
  const uint16_t legacyKhz =
      i2cFrequencyKhzValid(legacyBlob.i2cKhz) ? legacyBlob.i2cKhz
                                              : I2C_FREQUENCY_KHZ_DEFAULT;
  I2cConfig config = {legacyKhz};
  configStore.write("i2c", &config, sizeof(config), CONFIG_I2C_VERSION);
#endif
  return true;
}

void setupFirstGPIO() {
  applyPinOverrides();
  bool applyDefaults = false;
  bool migrated = false;

  const TConfigStatus status =
      configStore.read("ports", &portsBlob, sizeof(portsBlob), CONFIG_PORTS_VERSION);
  if (status == TConfigStatus::Ok && portsBlob.count <= PORTS_MAX) {
    for (uint8_t i = 0; i < portsBlob.count; i++) {
      applySavedPort(portsBlob.ports[i]);
    }
  } else {
    if (status == TConfigStatus::VersionMismatch) {
      migrated = loadLegacyPortsV2() || loadLegacyPortsV1();
    }
    if (!migrated) {
      applyDefaults = true;
    }
#if VUESP_LOG_LEVEL >= 1
    if (!migrated && status != TConfigStatus::NotFound) {
      VUESP_LOG(1, "[config] ports read: %d\n", (int)status);
    }
#endif
  }

  markUsbBridgePins();
  if (applyDefaults) applyDefaultServicePins();

  for (int i = 0; i < ports_len; i++) {
    if (isFixedGpio(ports[i].gpio)) {
      normalizeFixedPort(ports[i]);
    } else if (servicePinIsService(ports[i])) {
      servicePinNormalize(ports[i]);
    }
  }

  const char* error = nullptr;
  if (!servicePinsValidate(ports, (uint8_t)ports_len, servicePinsCurrentBoard(), &error)) {
#if VUESP_LOG_LEVEL >= 1
    VUESP_LOG(1, "[ports] invalid config: %s\n", error ? error : "unknown");
#endif
  } else if (migrated) {
    portsBlob.count = (uint8_t)ports_len;
    for (int i = 0; i < ports_len; i++) {
      portsBlob.ports[i] = ports[i];
      sanitizePort(portsBlob.ports[i]);
    }
    const TConfigStatus writeStatus =
        configStore.write("ports", &portsBlob, sizeof(portsBlob),
                          CONFIG_PORTS_VERSION);
#if VUESP_LOG_LEVEL >= 1
    if (writeStatus != TConfigStatus::Ok) {
      VUESP_LOG(1, "[config] ports write: %d\n", (int)writeStatus);
    }
#endif
  }
  initGPIO();
}

uint8_t gpioLegacySerialChannel() { return legacySerialChannel; }
uint8_t gpioLegacyModbusChannel() { return legacyModbusChannel; }

void loopGPIO(uint32_t now) {
  fade.loop();

  if (btnStatus == 1) {
    btnStatus = 2;
    debounce = now;
  }
  if (btnStatus == 2 && now - debounce > timeDebounce) {
    btnStatus = 0;
    checkInterrupt(now);
  }

  if (now - lastLoopInterrupt > REPEAT_INTERVAL) {
    lastLoopInterrupt = now;
    loopInterrupt(now);
  }

  if (now - lastTimeGPIO > 10000) {
    lastTimeGPIO = now;
    if (oneWireCount) {
      findDallas();
    }
  }

  if (isADC && now - lastTimeADC > 5000) {
    lastTimeADC = now;
    getADC();
  }

  if (tasks[KEY_PORT]) {
    if (port.command == CMD_SAVE) {
      for (int i = 0; i < ports_len; i++) {
        if (isFixedGpio(ports[i].gpio)) {
          normalizeFixedPort(ports[i]);
        } else if (servicePinIsService(ports[i])) {
          servicePinNormalize(ports[i]);
        }
      }
      const char* error = nullptr;
      if (!servicePinsValidate(ports, (uint8_t)ports_len, servicePinsCurrentBoard(),
                               &error)) {
#if VUESP_LOG_LEVEL >= 1
        VUESP_LOG(1, "[ports] save rejected: %s\n", error ? error : "unknown");
#endif
      } else {
        portsBlob.count = (uint8_t)ports_len;
        for (int i = 0; i < ports_len; i++) {
          portsBlob.ports[i] = ports[i];
          sanitizePort(portsBlob.ports[i]);
        }
        const TConfigStatus status =
            configStore.write("ports", &portsBlob, sizeof(portsBlob),
                              CONFIG_PORTS_VERSION);
#if VUESP_LOG_LEVEL >= 1
        if (status != TConfigStatus::Ok) {
          VUESP_LOG(1, "[config] ports write: %d\n", (int)status);
        }
#endif
      }
    }
    if (port.command == CMD_SET) setValueUpdate();

    if (port.command == CMD_GET_ALL) getAll();
    if (port.command == CMD_CHANGE) updatePort();
    port.command = 0;
    tasks[KEY_PORT] = 0;
  };
}