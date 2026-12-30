# Vuesp — documentation

This file contains the detailed documentation for the project. The catalog on
[vuesp.ru](https://vuesp.ru) renders it separately from the short description
and the README. Replace the examples below with the details of your device.

## Overview

Vuesp is firmware and a local web interface for ESP32, ESP32-S3, ESP32-C3, ESP32-C6, ESP32-PICO and ESP8266.
The device serves the interface itself, so an account, cloud and permanent
internet connection are not required.

## Features

- GPIO inputs and outputs, PWM, inverted signals and safe values;
- optional wired Ethernet (LAN8720, ESP32/PICO32 only) with DHCP/static IP and a runtime toggle;
- optional UART serial console with a web terminal (channel, pins, section, parity, stop bits);
- optional I2C bus module with scan and read/write from the UI and scripts;
- optional USB OTG device modes on ESP32-S3 (CDC, HID, MSC, Vendor, composite, UART bridge);
- optional native Zigbee on ESP32-C6 (light endpoint, analog ADC endpoint, Router/End Device, Wi-Fi + Zigbee or Zigbee-only);
- configurable service pins: I2C SDA/SCL pins in GPIO and shared UART channels (chosen by serial/Modbus pages and USB bridge);
- Dallas temperature sensors, analog inputs and value history;
- real-time dashboard over WebSocket;
- bytecode scripts, events, shared `$vars` and device-side actions;
- LittleFS storage for configuration, dashboard and user files, with a file manager (multi-select, bulk delete/move, ZIP download, inline preview, drag & drop);
- OTA updates over Wi-Fi;
- optional HTTP Basic Authentication;
- light and dark themes based on `vuesp-components`.

## Board pin map

The single source of truth for available GPIOs and peripheral capabilities is
[`config/boards/*.yaml`](./config/boards/README.md). The generator
`scripts/generators/board-pins.mjs` produces:

- `src/generated/boardPins.h` — C++ tables for firmware validation;
- `vue/src/generated/boardPins.ts` — typed map and filtering helpers for web pin
  selection (I2C/UART/ADC/PWM/OneWire);
- [`github/docs/boards/pins.md`](./github/docs/boards/pins.md) — the readable
  reference.

Edit the YAML and run:

```bash
cd vue
npm run board-pins
npm run board-pins:check
```

The same maps drive the GPIO page: it offers only pins that exist on the
selected board, hides reserved pins, checks I2C/UART/ADC/PWM/OneWire
capabilities and marks system UART0, flash/PSRAM, native USB and RTC pins as
unavailable. ESP32 has UART1 and UART2, ESP32-C3 and ESP32-C6 have only UART1,
ESP8266 has UART1 as TX-only (not usable as an RX/TX pair). On ESP32-S3 GPIO19/20
are fixed for native USB OTG and are always reserved. ESP32-C6 default I2C pins
are SDA GPIO23 / SCL GPIO22 (one hardware controller, routable via the GPIO
matrix); GPIO12/13 are native USB Serial/JTAG, GPIO16/17 are UART0, GPIO14 is
not exposed on common modules and GPIO24–30 are SPI flash. ADC1 is on GPIO0–6
and there is no DAC; GPIO8 is the onboard RGB LED and GPIO9 the BOOT button on
ESP32-C6-DevKitC-1.

## Service pins and UART channels

Port assignments live in the same port table as regular GPIOs. Every `Port`
carries `role`, `channel`, `owner` and `debounce` (no I2C frequency field;
`Port` is 23 bytes). The `PortsBlob` ConfigStore record
(`CONFIG_PORTS_VERSION` 5) stores only the persisted `PortConfig` fields
(`gpio`, `value`, `mode`, `interrupt`, `list`, `disabled`, `isButton`,
`debounce`, `role`, `channel`, `owner`), without runtime fields (`command`,
`isPressed`, `count`, `valueOld`, `pressStart`) and without the I2C frequency.
`debounce`: `1` enables debounce, `0` disables it (default `1`); configured in
GPIO for an input with `CHANGE` interrupt; with `debounce = 0` a change is
processed on the first main-loop pass after the interrupt, with `1` a sampled
change is confirmed after 20 ms of silence after the last edge (the window
restarts on every edge). Old port tables are not read or
converted: on a missing, previous (including version 4) or incompatible config
version the board defaults are used (default service pins for ports; default
settings and default UART channel for Serial/Modbus):

| Field | Values |
| --- | --- |
| `role` | `0` GPIO, `1` UART RX, `2` UART TX, `3` UART DE, `4` I2C SDA, `5` I2C SCL |
| `channel` | UART controller (`1`, `2`), I2C `0`; USB bridge control pins use channel `1` |
| `owner` | `0` free, `3` usb bridge, `4` i2c |

There are no `serial` / `modbus` owners in ports: a UART client (serial/Modbus)
is a runtime notion and is not stored in a port. Serial and Modbus configs
also do not read or convert previous versions (serial v1, Modbus v5): on a version mismatch
the defaults are used, and `channel` is chosen from the assigned UART channels
(Serial: channel 2, otherwise the first; Modbus: channel 1, otherwise the
first).

The GPIO page assigns only pins/roles and shared UART channels: choose I2C
SDA/SCL pins and add UART channels (controller, RX/TX, optional DE); channels
have no module owner. The Serial page selects one of the assigned UART channels
(stored in `SerialPort.channel`, RX/TX read-only, DE taken from the channel);
the Modbus page selects a UART channel not used by Serial (stored in
`Modbus.channel`, `txPin`/`rxPin`/`dePin` synced from the channel). Two modules
cannot share one UART channel, RX and TX must be paired on different pins, I2C
SDA/SCL must be a pair and system UART0 cannot be assigned. Pins of
`usb.uartBridge` (RX/TX on UART1, EN and BOOT as GPIOs) are fixed with `owner`
`3` and shown read-only. Service pins are normalized to `PORT_NONE`/disabled and
cannot be driven as regular GPIOs.

Pin changes are saved with the port configuration and take effect after a
reboot: `CMD.CHANGE` edits a draft without live application, `CMD.SAVE`
validates and persists it, and the device reboots itself after a successful
write. On boot firmware reconfigures the I2C bus and starts the assigned UART
controllers from the ports table. The I2C frequency is configured on the I2C
page, stored only in `ConfigStore` under the `i2c` key (`CONFIG_I2C_VERSION` 1)
and applied immediately via `i2cBusSetClock`; `PortsBlob` does not store the
frequency and the previous value there is not read. In `config/boards/*.yaml` the board
lists its I2C frequency presets (currently 100/400 kHz for all boards); the
firmware and UI accept 100/400/1000 kHz.

## I2C

The optional `i2c` module (`features.i2c`, descriptor
[`config/modules/i2c.yaml`](./config/modules/i2c.yaml)) provides a shared bus
for the web page, scripts and other firmware code. It is available on ESP8266
(bit-banged I2C) and ESP32/ESP32-C3/ESP32-C6/ESP32-S3 (hardware Wire; default
ESP32-C6 SDA GPIO23 / SCL GPIO22). Pins are assigned
in the GPIO page and the frequency on the I2C page, so there is no separate I2C
section in `vuesp.config.yaml`.

```yaml
features:
  i2c: true
```

- Service page `/device/i2c/`: bus status, scan and device/register transfers.
- Protocol struct `I2c` (`KEY_I2C`, 124 bytes, `frequencyKhz` at the end);
  commands `CMD.GET`/`CMD.SET` for the frequency plus `SCAN`/`READ`/`WRITE`,
  7-bit addresses `0x08…0x77`, up to 32 bytes per transfer, optional register
  byte, elapsed time and status (`0` ok, `1` invalid, `2` busy, `3` NACK,
  `4` I/O error).
- Script functions: `i2cScan()` returns an array of addresses,
  `i2cRead(address, register, count?)` returns bytes (register `-1` reads
  without a register), `i2cWrite(address, value|array)` or
  `i2cWrite(address, register, value|array)` returns `1` on success.
- The bus pins must be configured in GPIO; before configuration operations
  report invalid/unconfigured. Changing pins requires save + reboot (the device
  reboots itself after the save); the frequency is changed on the I2C page and
  applied immediately.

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

## Typed data, getData and emit

`getData(type)` reads the typed payload of the current event. It works in a
UDP handler and in a remote typed event handler; `type` and `size` are event
arguments, so the payload is not duplicated:

```js
on('udp', (peer, type, size) => {
  log(peer, type, size, getData(type));
});

subscribe(12882553, 'temperature', (type, size) => {
  if (type == DEF_UDP_FLOAT) log(getData(type)); // read only inside handler
});
```

Type codes (one shared set for UDP and remote payloads):

| `type` | result |
| --- | --- |
| `0` | text, up to 31 characters |
| `1` | `int` |
| `2` | `uint` |
| `3` | `float` |
| `4` | byte array, up to 64 items |

`getData` returns zero or an empty value on a type mismatch. The payload is
readable only while the active event handler runs (UDP receive pauses during
that handler). Use the `DEF_UDP_*` constants instead of magic numbers:

```js
if (type == DEF_UDP_FLOAT) log(getData(DEF_UDP_FLOAT));
if (type == DEF_UDP_BYTES) {
  $a0 = getData(DEF_UDP_BYTES);
  log(len($a0), $a0[0]);
}
```

`emit(name, value)` publishes a typed value to subscribers of the named event.
The event name is the data key, lowercase 1..16 characters
(`[a-z_][a-z0-9_-]*`); `udp` and `remote` are rejected. Supported values are
text (up to 31 characters), `int32`, `uint32`, `float32` and a byte array (up to
64 items). It returns the number of deliveries (`0` when there are no
subscribers or the arguments are invalid):

```js
emit('temperature', $f0);     // float32 -> (type, size) in subscriber
emit('mode', 'auto');         // text
emit('levels', [1, 2, 3]);    // bytes

subscribe(12882553, 'temperature', (type, size) => {
  if (type == DEF_UDP_FLOAT) log(getData(type));
});
```

Delivery is unicast to devices with an active `SUBSCRIBE` entry only (no
broadcast), lease 30 s renewed about every 10 s, with a shared outgoing rate
limit of 10 sends/s per peer. Subscription tables are RAM only: incoming 16,
outgoing 8 (4/4 on ESP8266).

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

## Shared variables and wait

`$vars.u0…$vars.u9`, `$vars.i0…$vars.i9`, `$vars.f0…$vars.f4` and
`$vars.s0…$vars.s1` are shared by all scripts and the web panel. They live in
RAM only (not persisted across reboots) and are exposed via `DataRegistry` and
the `KEY_VARS` WebSocket message:

```js
$vars.u0 = $vars.u0 + 1;
$vars.s0 = 'ready';
```

`wait()` uses milliseconds by default: `wait(1000)`. The optional second
argument is a string unit: `wait(2, 's')`, `wait(500, 'ms')`, `wait(5, 'm')`,
`wait(1, 'h')`; the value must be an integer in `0..0xffffffff`. The old
suffix form (`wait(1s)`) is rejected by the compiler. `wait()` pauses only the
current script and does not block `loop()`.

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

## Zigbee

The optional `zigbee` module (`features.zigbee`) enables native Zigbee on
ESP32-C6; on any other board `features.zigbee: true` is a generator error.
It adds `src/zigbee`, the service page `/device/zigbee/` (status, light, ADC,
rejoin and reset), the Zigbee settings card on `/device/settings/`, the
`Zigbee` protocol (`KEY_ZIGBEE`) and the script API.

- Endpoint 1 — `ZigbeeColorDimmableLight` on the onboard RGB LED (GPIO8 on
  ESP32-C6-DevKitC-1): On/Off, Level (0–254), XY color and Hue/Saturation.
  OnOff/Level changes are sent to the hub as Zigbee attribute reports, keeping
  the hub in sync with button, UI and script changes.
- Endpoint 2 — `ZigbeeAnalog` on ADC GPIO0 (0–3.3 V, 12-bit, 0–4095): value
  0–100 % with reporting (5–60 s interval, on change ≥1 %).
- The module implements Router and End Device roles only (it has no
  coordinator role). Settings `role` (Router `1`, End Device `2`, default
  Router) and `wifiEnabled` (Wi-Fi + Zigbee or Zigbee-only), exposed in the
  `Zigbee` protocol as `roleSetting`/`wifiSetting`, are edited in the Zigbee
  settings card on `/device/settings/` (`ServiceSettings`), stored in
  `ConfigStore` under `zigbee_cfg` and applied after a reboot. Changing the role performs a
  graceful leave of the current network, clears the saved pairing and restarts
  the device; re-pairing is required. In Zigbee-only mode the web interface is
  unavailable; Wi-Fi can be restored by holding BOOT or with the serial command
  `VUESP:ZIGBEE:WIFI` (the device reboots).
- Short BOOT press (GPIO9) toggles the light; holding it for ≥5 s enables
  Wi-Fi and reboots the device.
- `zigbeeRejoin`/`CMD.WRITE` starts network steering and `zigbeeConnected`
  reports the network state; `zigbeeReset`/`CMD.RESTORE` performs a graceful
  leave, clears pairing and restarts so the hub drops the device and its old TC
  link key.
- Script functions (ids 26–34): `zigbeeOn`, `zigbeeOff`, `zigbeeToggle`,
  `zigbeeRejoin`, `zigbeeReset`, `zigbeeConnected`, `zigbeeLevel(level)`,
  `zigbeeColor(r, g, b)`, `zigbeeAdc`; event `zigbee_state(source, value)`
  (id 32, `source`: `0` button, `1` Zigbee, `2` API).
- Canonical level format is raw ZCL 0–254 everywhere in the protocol, attributes
  and scripts (`zigbeeLevel`); the local UI only shows and accepts percent
  0–100 and converts at the UI boundary (`round(level * 100 / 254)` and back).
  OnOff/Level attribute reports go directly to the coordinator, so the hub
  stays in sync.

See [CONFIGURATION.md](./CONFIGURATION.md) §5.6 for the protocol commands and
status codes. When flashing manually, write `firmware.bin` at `0x10000` so the
NVS partition and the saved Wi-Fi/Zigbee settings are preserved; do not flash
the factory image at `0x0`.

## Supported boards

| Board | PlatformIO env | Flash | Filesystem offset |
| --- | --- | --- | --- |
| ESP32 | `esp32` | 4 MB | `0x290000` |
| ESP32-S3 | `esp32-s3` | 16 MB | `0xC90000` |
| ESP32-C3 | `esp32-c3-devkitm-1` | 4 MB | `0x290000` |
| ESP32-C6 | `esp32-c6` | 16 MB | `0xBF0000` |
| ESP8266 | `esp8266` | 4 MB | `0x300000` |

`pico32` is the ESP32-PICO environment and uses the same ESP32 (espressif32)
settings.

`esp32-s3` targets the ESP32-S3-DevKitC-1 with the N16R8 module (16 MB flash,
8 MB OPI PSRAM); its filesystem partition `spiffs` starts at `0xC90000` and is
`0x360000` bytes.

`esp32-c6` targets the ESP32-C6-DevKitC-1 on the pioarduino platform with
Arduino core 3.3.11 (ESP-IDF 5.5) and 16 MB flash; its partition table is
`partitions/esp32-c6-16MB.csv`, where the `spiffs` filesystem partition starts
at `0xBF0000` (`0x3FB000` bytes) and Zigbee keeps `zb_storage`/`zb_fct` near
the end of flash. Flash `firmware.bin` at `0x10000` to keep NVS with Wi-Fi and
Zigbee settings intact.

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

`npm run build` runs the generator (`scripts`), builds the web UI
(`build:web:only`) and builds firmware for the selected board
(`build:firmware:only`). `npm run build-web` and `npm run firmware` are public
wrappers for those two steps.

## API

The device exposes:

- HTTP endpoints: `/` (SPA, static files served from `/www`), `/api/fs`
  (`?file=…` downloads, `&inline=1` serves the file inline for preview),
  `/api/update`, `/recovery`, when the `script` feature is enabled
  `/api/vm/bytecode`, `/api/vm/capabilities` and `/api/vm/list`, and when the
  `usb` feature is enabled `/api/usb`, `/api/usb/mode`, `/api/usb/msc/sync`,
  `/api/usb/hid/type`, `/api/usb/hid/mouse` and `/api/usb/hid/click`;
  dashboard and settings work over WebSocket;
- a binary WebSocket for device state and commands (`KEY_PORT`, `KEY_I2C`,
  `KEY_VARS`, `KEY_ZIGBEE`, ...);
- a serial setup protocol (`VUESP:PING`, `VUESP:SCAN`, `VUESP:SET`) used by the
  browser flasher to configure Wi-Fi over USB; with the `zigbee` feature,
  `VUESP:ZIGBEE:WIFI` enables Wi-Fi again and reboots the device
  (`@VUESP:ZIGBEE:WIFI:OK`; `@VUESP:ZIGBEE:ERROR` when the module is disabled).

See the [API documentation](https://docs.vuesp.ru/api) for the message layout.

## Filesystem

LittleFS stores:

- `default.json` — web profile (struct, dashboard, menu, locales, constants,
  suggestions), not device configuration;
- `dashboard.json` — runtime dashboard file at `/tmp/dashboard.json`;
- `/tmp/config.bin` — `ConfigStore` data (ports, device, profiles); it keeps an
  explicit state (`Empty`, `Ready`, `Corrupt`, `IoError`) and does not convert
  old formats;
- `/scripts/<name>.bc` — script files (VSF3, one per script);
- `www/` — the built web interface.

The file manager on `/device/storage/` works with LittleFS and the optional SD
card. It supports multi-select (checkbox, select all, Shift/Ctrl/Cmd on
desktop, selection mode on mobile), bulk delete and move (folder picker skips
the selected folders and their descendants), ZIP download of selected files
(store-only archive up to 64 MiB), inline file preview in a new tab and a
fixed-height (`60dvh`, min `260px`) scrollable list that resets to the top when
the folder changes.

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
