# Vuesp — documentation

This file contains the detailed documentation for the project. The catalog on
[vuesp.ru](https://vuesp.ru) renders it separately from the short description
and the README. Replace the examples below with the details of your device.

## Overview

Vuesp is firmware and a local web interface for ESP32, ESP32-S3, ESP32-C3, ESP32-PICO and ESP8266.
The device serves the interface itself, so an account, cloud and permanent
internet connection are not required.

## Features

- GPIO inputs and outputs, PWM, inverted signals and safe values;
- optional wired Ethernet (LAN8720, ESP32/PICO32 only) with DHCP/static IP and a runtime toggle;
- optional UART2 serial console with a web terminal (section, parity, stop bits);
- optional USB OTG device modes on ESP32-S3 (CDC, HID, MSC, Vendor, composite, UART bridge);
- Dallas temperature sensors, analog inputs and value history;
- real-time dashboard over WebSocket;
- bytecode scripts, events and device-side actions;
- LittleFS storage for configuration, dashboard and user files;
- OTA updates over Wi-Fi;
- optional HTTP Basic Authentication;
- light and dark themes based on `vuesp-components`.

## Dallas and OneWire

Temperature sensors are read from every GPIO pin in `ONEWIRE` mode. Each such pin
is a separate bus; the limit is configured in `vuesp.config.yaml`:

```yaml
hardware:
  oneWireBuses: 2
```

Scripts use:

```js
$f0 = ds('28ff641e0b1601'); // 16-hex address
$f1 = ds(0);                // global temperature-sensor index
$u0 = dsCount();            // sensors found after the last scan
```

- `ds(id)` searches all buses for an address or scans by global index;
- `dsCount()` updates after the 10-second scan and is `0` before the first one;
- a missing sensor or a failed CRC read returns `-127`;
- DS18B20, DS1822, DS1825/MAX31826 and DS18S20 are supported;
- the editor suggests found sensors after `ds(` and inserts the address.

A future universal OneWire layer can add a driver registry by family code for
other devices (DS2438 humidity, DS2408/DS2413 PIO, DS2450 ADC) behind
`ow(id, field)` / `owSet(id, field, value)`, keeping `ds()` as temperature sugar.
This is a design note only; it is not implemented.

## UDP data and constants

`udpData(type)` reads the payload of the last UDP packet. `peer`, `type` and
`size` are event arguments, so they are not duplicated:

```js
on('udp', (peer, type, size) => {
  log(peer, type, size, udpData(type));
});
```

Type codes:

| `type` | result |
| --- | --- |
| `0` | text, up to 31 characters |
| `1` | `int` |
| `2` | `uint` |
| `3` | `float` |
| `4` | byte array, up to 64 items |

Use the `DEF_UDP_*` constants instead of magic numbers:

```js
if (type == DEF_UDP_FLOAT) log(udpData(DEF_UDP_FLOAT));
if (type == DEF_UDP_BYTES) {
  $a0 = udpData(DEF_UDP_BYTES);
  log(len($a0), $a0[0]);
}
```

Constants live in [`vue/json/constants.json`](./vue/json/constants.json), are
merged into `default.json` automatically and are available in the editor by the
`DEF_` prefix. The decompiler maps values back to names when the choice is
unambiguous.

## Script data

Scripts read device fields by path, for example `$device.analog` or
`$info.freeHeap`. Fields are declared in `src/data/DataSchema.h` and registered
with `bytecodeService.addData(...)`; `DataRegistry` is owned by the script
runner. `$info.date` is a writable `uint32` for now; other `$info` fields are
read-only.

Sending uses one function; the type comes from the value:

```js
udp(0x00C49279, 'hello');    // text
udp(0x00C49279, 42);         // int
udp(0x00C49279, 23.5);       // float
udp(0x00C49279, [1, 2, 3]);  // bytes
```

## Project configuration

Project settings live in [`vuesp.config.yaml`](./vuesp.config.yaml): board,
firmware version, modules, network defaults, script limits, pin overrides,
OneWire bus count and web composition. After editing run:

```bash
cd vue
npm run config
npm run config:check
```

Then build the web UI and firmware. Generated files under `src/generated` and
`vue/src/generated` must not be edited by hand. See
[CONFIGURATION.md](./CONFIGURATION.md) for the full reference.

## USB OTG

The optional `usb` module turns the ESP32-S3 native USB port into a device
(TinyUSB). It is available only on `esp32-s3` and is off by default.

```yaml
project:
  board: esp32-s3

features:
  usb: true

web:
  pages:
    usb: true

usb:
  uartBridge:
    tx: 17
    rx: 18
    en: 4
    boot: 5
```

Available modes: `off`, `cdc`, `hid_keyboard`, `hid_mouse`,
`hid_keyboard_mouse`, `msc`, `vendor`, `composite`, `msc_littlefs` and
`uart_bridge`. The mode is stored in `ConfigStore` and applied after reboot.
The page `/device/usb/` also provides HID demo actions, LittleFS sync for the
MSC mode and UART bridge pin hints.

Building for OTG requires the generated flags `ARDUINO_USB_MODE=0`,
`ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0`,
`ARDUINO_USB_DFU_ON_BOOT=0` and `build_unflags` with `-DARDUINO_USB_MODE=1` in
the `esp32-s3` environment (`npm run config` writes them to
`platformio.generated.ini`). When `features.usb: false`, the flags are
`ARDUINO_USB_MODE=1` and `ARDUINO_USB_CDC_ON_BOOT=1` and `src/usb` is excluded
from the build.

`usb.uartBridge` pins default to TX 17, RX 18, EN 4, BOOT 5; reserved ESP32-S3
GPIOs are rejected by the generator. `msc_littlefs` requires PSRAM. USB Host is
not supported by the Arduino core, and ESP32-S3 does not supply VBUS, so host
experiments need external 5 V and a separate USB host stack. HID modes control
a real PC — test on a VM or test machine.

## Supported boards

| Board | PlatformIO env | Flash | Filesystem offset |
| --- | --- | --- | --- |
| ESP32 | `esp32` | 4 MB | `0x290000` |
| ESP32-S3 | `esp32-s3` | 16 MB | `0xC90000` |
| ESP32-C3 | `esp32-c3-devkitm-1` | 4 MB | `0x290000` |
| ESP8266 | `esp8266` | 4 MB | `0x300000` |

`pico32` is the ESP32-PICO environment and uses the same ESP32 (espressif32)
settings.

`esp32-s3` targets the ESP32-S3-DevKitC-1 with the N16R8 module (16 MB flash,
8 MB OPI PSRAM); its filesystem partition `spiffs` starts at `0xC90000` and is
`0x360000` bytes.

## Web interface

The web UI is built with Vue 3, Vite and Tailwind CSS 4. It uses the shared
[`vuesp-components`](https://github.com/bondrogeen/vuesp-components) library
for the theme, buttons, fields, dialogs and the dashboard.

```bash
cd vue
npm install
cp .env.example .env
npm run dev
```

Set `VITE_IP` in `vue/.env` to the device IP. The development server opens at
<http://localhost:3000> and proxies API requests to the board.

## Firmware

```bash
pio run                        # board from vuesp.config.yaml
pio run -e esp32-c3-devkitm-1  # explicit env
pio run -e esp32-c3-devkitm-1 -t upload
```

`npm run build` generates the project config, builds the web UI, updates the
generated structs and builds firmware for the selected board.

## API

The device exposes:

- HTTP endpoints: `/` (SPA, static files served from `/www`), `/api/fs`,
  `/api/update`, `/recovery`, when the `script` feature is enabled
  `/api/vm/bytecode`, `/api/vm/capabilities` and `/api/vm/list`, and when the
  `usb` feature is enabled `/api/usb`, `/api/usb/mode`, `/api/usb/msc/sync`,
  `/api/usb/hid/type`, `/api/usb/hid/mouse` and `/api/usb/hid/click`;
  dashboard and settings work over WebSocket;
- a binary WebSocket for device state and commands;
- a serial setup protocol (`VUESP:PING`, `VUESP:SCAN`, `VUESP:SET`) used by the
  browser flasher to configure Wi-Fi over USB.

See the [API documentation](https://docs.vuesp.ru/api) for the message layout.

## Filesystem

LittleFS stores:

- `default.json` — web profile (struct, dashboard, menu, locales, constants,
  suggestions), not device configuration;
- `dashboard.json` — runtime dashboard file at `/tmp/dashboard.json`;
- `/tmp/config.bin` — `ConfigStore` data (ports, device, profiles);
- `/www/scripts.bc` — script pack;
- `www/` — the built web interface.

## Troubleshooting

- If the board does not appear in the browser, use Chrome, Edge or Opera and a
  data-capable USB cable.
- If flashing fails, hold the BOOT button and retry.
- If the device does not respond after flashing, press RESET and reopen the
  serial port.
- If Wi-Fi setup does not start, check that the firmware includes the serial
  setup protocol.

## Links

- [Project repository](https://github.com/bondrogeen/vuesp)
- [Documentation](https://docs.vuesp.ru)
- [Project catalog](https://vuesp.ru/projects)
- [UI library](https://github.com/bondrogeen/vuesp-components)
