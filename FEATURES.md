# Features and module configuration

The template ships the full feature set. Features are enabled or disabled in
[`vuesp.config.yaml`](./vuesp.config.yaml); the generator derives firmware build
filters, web pages, menu, locales and protocol-facing config from it.

The module registry is [`config/modules/*.yaml`](./config/modules);
`config/modules.generated.json` is its generated mirror for the generators. A
module declares its protocol structs in its own manifest
(`firmware.protocol { file, structs }`), and the generator includes them into
`src/generated/protocol.modules.h` for the enabled modules only. Firmware
lifecycle hooks are declared in `firmware.lifecycle` (`order`, `include`,
`first`/`setup`/`loop`/`time` stages); the generator writes
`src/generated/moduleLifecycle.h`, and `main.cpp` calls those stages at fixed
points behind `#if VUESP_*` guards.

## Base

Always present:

```text
firmware  main, config/ConfigStore, const, data, device, diag, eeprom, files,
          gpio, init, libs, pages, setup, system (RestartService), tasks,
          utils, webserver
web       app shell, router, stores, composables, base pages
          (home, device settings/storage/gpio)
```

## Modules

There are exactly ten modules: `script`, `i2c`, `modbus`, `serial`, `usb`,
`zigbee`, `discovery`, `dashboard`, `ethernet` and `storage`.

| Module | Firmware | Web | Default |
| --- | --- | --- | --- |
| `script` | `src/runner` | `/script/` studio, compiler, script composables | on |
| `i2c` | `src/i2c` | `/device/i2c/` bus page, scan and transfers | off |
| `serial` | `src/serial` | `/device/serial/` UART console | off |
| `modbus` | `src/modbus` | Modbus service page, register map, frame helpers | off |
| `usb` | `src/usb` | `/device/usb/` USB OTG device modes | off |
| `zigbee` | `src/zigbee` | `/device/zigbee/` Zigbee RGB light + analog input | off |
| `discovery` | `src/discovery` | Discovery settings card | on |
| `dashboard` | — | `/dashboard/` cards and editor | on |
| `ethernet` | `src/init` | Settings → Ethernet card | off |
| `storage` | `src/storage` | Optional SD card on `/device/storage/` | on |

The LittleFS file manager is **base**, not a module: `/device/storage/` is
registered through `web.pages.storage` (on by default), the `storage.*` locales
always ship, and the `/api/fs` routes are compiled in regardless of `features`. The
`storage` module covers **SD-card support only** — `src/storage`
(`sd_manager`, `storage_web`), `/api/sd/*`, the SD card on the page, `sd.*` locales
and `VUESP_STORAGE_SD`; see [`config/modules/storage.yaml`](./config/modules/storage.yaml).

The file manager supports multi-select (checkbox, select-all, desktop
Shift/Ctrl/Cmd, mobile selection mode), bulk delete and move, ZIP download of
selected files (up to 64 MiB), inline preview in a new tab and a fixed-height
scrollable list (`60dvh`, min `260px`).

Disable a module in YAML:

```yaml
features:
  i2c: false
  modbus: false
  serial: false
  usb: false
  zigbee: false
  discovery: false
  dashboard: false
```

Then regenerate:

```bash
cd vue
npm run config
npm run build-web
cd ..
pio run
```

What happens:

- disabled firmware modules are excluded from `build_src_filter`;
- guarded includes/calls are compiled out with `#if VUESP_*`;
- disabled top-level pages are excluded from the router;
- disabled service pages are removed from `servicePages.ts`;
- disabled menu items and locale sections disappear;
- disabled dashboard card types are filtered out of `default.json`.

Menu composition: `dashboard`, `script`, `i2c`, `serial`, `usb` and `zigbee` add
menu items; `modbus` adds a service page only and is not a menu item.

Source files are **not deleted**. The module simply leaves the build and the web
composition. A separate export/prune mode can produce a physically trimmed
project later.

## Enabling Modbus

Modbus is off by default because the profile and receive buffers take about
21 KB of static RAM, which is too much for ESP8266.

```yaml
project:
  board: esp32

features:
  modbus: true
```

Then:

```bash
cd vue
npm run config
cd ..
pio run
```

Rules:

- Modbus is allowed only on `esp32`, `pico32`, `esp32-c3-devkitm-1` and `esp32-s3`;
- `features.modbus: true` on `esp8266` or `esp32-c6` is a generation error;
- ESP8266 can be forced for debugging with `VUESP_MODBUS_ALLOW_ESP8266=1`
  (`src/const/features.h`); this is a debug override, not a supported release
  configuration;
- the generated `build_src_filter` includes `src/modbus` only when enabled;
- TX/RX/DE come from a UART channel: assign channels in the GPIO service
  section, then choose one (not used by Serial) on the Modbus page; the choice
  is stored in `Modbus.channel` and `txPin`/`rxPin`/`dePin` are synced from the
  channel (defaults on first boot depend on the board: `esp32`/`pico32`
  use `rx: 27`, `tx: 14`; `esp32-s3` uses `rx: 16`, `tx: 17`); `DE = -1` means
  auto-direction; `CONFIG_MODBUS_VERSION` is 6; changes apply after save + reboot;
- reserved GPIOs (see [Pins](#pins)) are validated conditionally: `hardware.pins` always, `storage.sd` when SD is enabled, `hardware.serial.rx`/`tx` only when `features.serial` is enabled, and `usb.uartBridge` only when `features.usb` is enabled (USB exists only on `esp32-s3`); on `esp32-s3` `adc` is limited to GPIO 1–18, and `dac` is not supported (only `esp32`/`pico32`);
- two modules cannot share one UART channel; the selected RX/TX must be supported by the board map (ESP32 has UART1/UART2, ESP32-C3 and ESP32-C6 only UART1, ESP8266 has UART1 TX-only).

### Modbus map

The fixed slave map is generated from `config/modbus/map.yaml`:

```yaml
hardware:
  role: slave          # off | slave | master (default for a fresh config)
  rx: 27               # esp32/pico32: 27; esp32-s3: 16
  tx: 14               # esp32/pico32: 14; esp32-s3: 17
  de: -1
  coils:    { count: 6, source: output, invert: true, label: modbus.kcRelays }
  discretes: { count: 6, source: input,  invert: true, label: modbus.kcInputs }
  adc: [{ gpio: 36, register: 2 }]
  dac: [{ gpio: 25, register: 3 }]
  system:
    - { register: 0, source: inputMask, label: modbus.inputMask }
    - { register: 3, source: dac, index: 0, access: rw, label: modbus.dac }

bank:
  start: 100
  count: 128
```

`npm run config` writes `src/generated/modbusMap.h` (firmware tables),
`src/generated/modbusMapConfig.h` (default role/pins) and
`vue/src/generated/modbusMap.json` (web bundle). `config:check` verifies all
three.

Rules:

- hardware `coils`/`discretes` are exposed as FC `01`/`02` and appear in the
  register map; `label` is optional and falls back to `modbus.coils` /
  `modbus.discretes`;
- `system` sources: `firmware`, `uptime`, `address`, `baud`, `role`,
  `lastError`, `requests`, `errors`, `rtc`, `inputMask`, `outputMask`,
  `input`, `output`, `inputRaw`, `outputRaw`, `adc`, `dac`, `port`;
- `access: rw` is supported for `system` entries with source `dac` or `port`;
- `system` entries may span several registers with `count > 1`; for `adc`/`dac`,
  `index` is the first element of the block;
- `bank` is the universal raw 16-bit register bank shared by slave and master:
  only `start` and `count` live in YAML; value types are chosen by the script
  with `DEF_MB_*`;
- all bank cells are read-only for Modbus until the script calls
  `mbWritable(start, count)` (or `mbWritable(start, count, false)`);
- script functions: `mbRead(address, type, count?)`,
  `mbWrite(address, type, value, count?)`, `mbWritable(start, count,
  enabled?)`, `mbQuality(address)`; `STR` and `RAW` require an explicit
  `count`; addresses below `bank.start` read system registers;
- events `modbus_read(address, count, fc)` and `modbus_write(address, count,
  fc)` are emitted for both roles; `modbus_error(address, error)` for master
  failures;
- the runtime master profile has devices and points only; each point stores
  its cached value in the bank at `local`;
- `ModbusVar`/`ModbusVarValue` and the `var()`/`modbus()` script functions are
  gone;
- board-specific PCF/relay/DAC code lives in the device project behind
  `modbusBoardReadInput`, `modbusBoardReadOutput`, `modbusBoardWriteOutput`,
  `modbusBoardRead*Raw` and `modbusBoardWriteAnalog`;
- the runtime master profile stays editable and is not stored in `map.yaml`.

Example: expose a temperature and let the script update it every second, then
accept a setpoint write from Modbus:

```js
// 100..115 read-only; 116..227 writable by Modbus.
mbWritable(116, 16);

$u0 = 0;
on('time', () => {
  $u0 = $u0 + 1;
  mbWrite(100, DEF_MB_U16, $u0);
  log('modbus bank', 100, $u0);
});

on('modbus_read', (address, count, fc) => {
  log('modbus read', address, count, fc);
});

on('modbus_write', (address, count, fc) => {
  log('modbus write', address, count, fc);
});
```

## Enabling I2C

I2C is an optional module for ESP8266 (software/bit-banged bus) and
ESP32/ESP32-C3/ESP32-C6/ESP32-S3 (hardware Wire). It is off by default.

```yaml
features:
  i2c: true
```

Rules:

- `features.i2c` works on all supported boards and adds `src/i2c`, the
  `/device/i2c/` page, the `I2c` protocol struct (`KEY_I2C`), the `i2c` locale
  section and the `I2C` menu item;
- SDA/SCL pins are not configured in YAML: assign them in the GPIO page
  (**Service interfaces → I2C**); the frequency is configured on the I2C page,
  values are 100/400/1000 kHz (default 400; the board map lists the presets
  offered by the UI, currently 100/400 kHz for all boards);
- the frequency is stored only in `ConfigStore` under the `i2c` key
  (`CONFIG_I2C_VERSION` 1) and applied immediately via `i2cBusSetClock`;
  `PortsBlob` does not store it and the old value there is not read;
- the `I2c` protocol struct is 124 bytes (`frequencyKhz` at the end) with
  `CMD.GET`/`CMD.SET` for the frequency plus `SCAN`/`READ`/`WRITE`;
- SDA and SCL must be a pair on different bidirectional pins supported by the
  board map; on ESP32-C6 there is one hardware I2C controller with default SDA
  GPIO23 and SCL GPIO22; pin changes are applied after saving the GPIO settings
  and rebooting;
- addresses `0x08…0x77`, transfers up to 32 bytes, optional register byte
  (flag bit 0);
- script functions `i2cScan()`, `i2cRead(address, register, count?)`,
  `i2cWrite(address, register, value|array)` (ids 23–25).

## Enabling the serial console

The serial module is a real UART console (not the old demo page). It is off by
default and available on `esp32`/`pico32`/`esp32-s3`. By default it uses UART2;
the controller and RX/TX pins are assigned in the GPIO page as a shared UART
channel, and the Serial page selects one of the assigned channels and stores it
in `channel`.

```yaml
project:
  board: esp32

features:
  serial: true

hardware:
  serial:
    rx: 16
    tx: 17
```

Rules:

- `hardware.serial.rx` and `tx` are required when the module is enabled and seed
  the default UART channel on first boot or when the saved config is reset to
  board defaults (missing or mismatched version/size); afterwards the channel and
  pins are stored in the port configuration and edited in GPIO;
- `SerialPort` is 281 bytes (`channel` at the end) and `CONFIG_SERIAL_VERSION` is
  2; old configs are ignored: on a version mismatch the default UART channel is
  used;
- RX/TX on the Serial page are read-only and come from the selected channel; DE
  is taken from the channel when present; two modules cannot share one UART
  channel;
- reserved GPIOs (see [Pins](#pins)) are rejected in `hardware.serial.rx`/`tx` when `features.serial` is enabled;
- available UART controllers depend on the board map: ESP32 UART1/UART2,
  ESP32-C3 and ESP32-C6 UART1 only (no UART2), ESP32-S3 UART1/UART2; ESP8266
  has only a TX-only UART1 and is not supported by the serial module;
- `features.serial: false` excludes `src/serial`, the service page, the menu
  item and the `serial` locale section;
- the `SerialPort` key/struct stay in the protocol even when the module is off,
  so the binary layout is stable;
- the console is available in the menu as `/device/serial/` when enabled;
- serial commands run over the assigned UART channel and the USB serial port:
  `VUESP:PING`, `VUESP:INFO`, `VUESP:SCAN`, `VUESP:SET`, `VUESP:ETH*`,
  `VUESP:ZIGBEE:WIFI` (enables Wi-Fi in Zigbee-only mode and restarts; replies
  `@VUESP:ZIGBEE:WIFI:OK` or `@VUESP:ZIGBEE:ERROR`);
- channel, pins and baud/parity/stop bits are changed in the UI and applied
  after saving and rebooting.

## Enabling USB OTG

USB OTG is an ESP32-S3 device-mode module: CDC, HID keyboard/mouse, Mass Storage
(RAM disk or LittleFS), Vendor/WebUSB, composite and USB-UART bridge. It is off
by default.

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

Rules:

- `features.usb` is allowed only on `esp32-s3`; `features.usb: true` with
  another board is a generation error;
- `web.pages.usb` controls the `/device/usb/` service page (enable it together
  with `features.usb`); the menu item is added when `features.usb` is enabled;
- `usb.uartBridge` pins default to `tx: 17`, `rx: 18`, `en: 4`, `boot: 5`;
  reserved ESP32-S3 GPIOs (see [Pins](#pins)) are rejected by the generator;
  when USB is enabled, RX/TX (UART1) and EN/BOOT are marked in the port table as
  owned by the USB bridge, shown read-only in GPIO and unavailable to other
  functions;
- `npm run config` writes `ARDUINO_USB_MODE=0`,
  `ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0` and
  `ARDUINO_USB_DFU_ON_BOOT=0` into `platformio.generated.ini` when enabled
  (1/1/0/0 when disabled), and `platformio.ini` removes the board default
  `-DARDUINO_USB_MODE=1`;
- `src/usb` is excluded from `build_src_filter` when the feature is off, and
  `src/const/features.h` rejects `VUESP_USB` on non-S3 boards or with
  `ARDUINO_USB_MODE != 0`;
- the MSC LittleFS mode needs PSRAM and copies `/` into a 4 MiB RAM disk;
- USB Host is not supported; ESP32-S3 does not supply VBUS, so OTG host use
  would need external 5 V;
- HID modes control a real PC keyboard/mouse; use them on a test machine;
- script functions `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`
  (ids 16–19), suggestions, `usb_demo` example and the `usb` locale section are
  provided by the module.

## Enabling Zigbee

Zigbee is an ESP32-C6-only module for native Zigbee operation: a Router
(default) or End Device with an RGB light and an analog input. It is off by
default.

```yaml
project:
  board: esp32-c6

features:
  zigbee: true
```

Rules:

- `features.zigbee` is allowed only on `esp32-c6`; `features.zigbee: true` with
  another board is a generation error;
- enables `src/zigbee`, the `/device/zigbee/` service page (status, light, ADC,
  rejoin and reset), menu item, `zigbee` locale, `Zigbee` protocol struct
  (`KEY_ZIGBEE`) and the script API;
- endpoint 1 is a `ZigbeeColorDimmableLight` on the onboard RGB LED (GPIO8 on
  ESP32-C6-DevKitC-1): On/Off, level 0–254 and XY/HS color; OnOff/Level changes
  are sent to the coordinator as Zigbee attribute reports, so the hub stays in
  sync with button, UI and script changes;
- endpoint 2 is a `ZigbeeAnalog` on ADC GPIO0 (0–3.3 V, 12-bit 0–4095) exposed
  as 0–100 % with reporting;
- the canonical level format is raw ZCL 0–254 in the protocol, attributes and
  scripts (`zigbeeLevel`); percent 0–100 is shown and accepted only in the UI
  (local C6 UI and hub UI), converted at the UI boundary;
- role (Router `1`, End Device `2`) and radio mode (Wi-Fi + Zigbee or
  Zigbee-only) are edited in the Zigbee settings card on `/device/settings/`
  (`ServiceSettings`), stored in `ConfigStore` under `zigbee_cfg`
  (`CONFIG_ZIGBEE_CFG_VERSION` 1) and applied after reboot;
- a short BOOT press (GPIO9) toggles the light; holding BOOT for ≥5 s enables
  Wi-Fi and reboots; in Zigbee-only mode the web UI is unavailable — restore
  Wi-Fi with BOOT or the serial command `VUESP:ZIGBEE:WIFI`
  (`@VUESP:ZIGBEE:WIFI:OK`; `@VUESP:ZIGBEE:ERROR` when the module is off);
- script functions `zigbeeOn`, `zigbeeOff`, `zigbeeToggle`, `zigbeeRejoin`,
  `zigbeeReset`, `zigbeeConnected`, `zigbeeLevel(level)`,
  `zigbeeColor(r, g, b)` and `zigbeeAdc` (ids 26–34); event
  `zigbee_state(source, value)` (id 32);
- changing the role performs a graceful leave and requires re-pairing;
  `zigbeeReset`/`CMD.RESTORE` leaves the network so the hub drops the old TC
  link key;
- when flashing manually, write `firmware.bin` at `0x10000`: it preserves
  NVS/Wi-Fi, ConfigStore pairing/role/Wi-Fi mode lives in LittleFS, and Zigbee
  network data lives in `zb_storage`. A `0x0` factory image overwrites NVS/Wi-Fi
  (not LittleFS or `zb_storage` unless erased separately).

## Enabling Ethernet

Ethernet is an optional ESP32/PICO32 module (LAN8720). It is off by default.

```yaml
project:
  board: esp32

features:
  ethernet: true

hardware:
  ethernet:
    phy: LAN8720
    addr: 0
    mdc: 23
    mdio: 18
    power: -1
    clock: gpio17_out

network:
  ethernet:
    enabled: true
    dhcp: true
    ip: 192.168.1.13
    subnet: 255.255.255.0
    gateway: 192.168.1.1
    dns: 8.8.8.8
```

Rules:

- allowed only on `esp32` and `pico32`; on `esp8266`/`esp32-c3-devkitm-1`/`esp32-c6`/`esp32-s3`
  generation fails;
- `hardware.ethernet.mdc` and `mdio` are required when the module is enabled;
- `network.ethernet` only supplies `Settings` defaults; runtime state lives in
  **Settings → Ethernet** (`settings.ethEnabled`);
- `Settings` and `Info` always carry Ethernet fields, so the web/firmware binary
  layout stays stable even when the module is off;
- the firmware code is guarded by `#if VUESP_ETHERNET`, so a disabled module
  adds no flash;
- serial commands: `VUESP:ETH`, `VUESP:ETHSET<TAB>ip<TAB>gateway<TAB>mask`,
  `VUESP:ETHDHCP`.

## Pins

The board pin source of truth is [`config/boards/*.yaml`](./config/boards/README.md)
(ESP8266, ESP32/PICO32, ESP32-C3, ESP32-C6, ESP32-S3). `npm run board-pins` generates
`src/generated/boardPins.h`, `vue/src/generated/boardPins.ts` and
[`github/docs/boards/pins.md`](./github/docs/boards/pins.md). The maps define
available GPIOs, capabilities (input/output/ADC/DAC/PWM/OneWire/IRQ/UART/I2C),
occupied pins (flash, PSRAM, USB, system UART, RTC, unavailable) and board UART
controllers.

`Port` records now carry service assignment fields and per-port debounce:

| Field | Meaning |
| --- | --- |
| `role` | `0` GPIO, `1` UART RX, `2` UART TX, `3` UART DE, `4` I2C SDA, `5` I2C SCL |
| `channel` | UART controller (`1`, `2`), I2C `0`; USB bridge control uses `1` |
| `owner` | `0` free (regular GPIO / shared UART channel), `3` usb bridge, `4` i2c |
| `debounce` | `1` debounce enabled (default), `0` disabled; applies to inputs with `CHANGE` interrupt |

There are no `serial` / `modbus` owners in ports: a UART client (serial/Modbus)
is a runtime notion and is not stored in a port.

`Port` is 23 bytes (`key`, `gpio`, `value`, `mode`, `interrupt`, `list`,
`disabled`, `isButton`, `command`, ..., `debounce`, `role`, `channel`, `owner`;
no I2C frequency field). `PortsBlob` in `ConfigStore` stores only the persisted
`PortConfig` fields (`gpio`, `value`, `mode`, `interrupt`, `list`, `disabled`,
`isButton`, `debounce`, `role`, `channel`, `owner`), without runtime fields
(`command`, `isPressed`, `count`, `valueOld`, `pressStart`) and without the I2C
frequency; `CONFIG_PORTS_VERSION` is 5. Old tables (including v4) are not read
or converted: on a missing, mismatched version/size/count or corrupt config the
board defaults are used. `ConfigStore` exposes explicit states `Empty`, `Ready`,
`Corrupt` and `IoError`; reads fail with `NotFound`/`Corrupt`/`IoError` without
converting old data. `debounce` applies only to inputs with the `CHANGE`
interrupt: enabled (`1`) confirms the new level after 20 ms
(`GPIO_DEBOUNCE_MS`) with the window restarted on every edge; `0` processes the
change on the first main-loop pass; `RISING`/`FALLING` interrupts have no
debounce. `CMD.CHANGE` edits a pending draft without live application;
`CMD.SAVE` validates the draft, persists it, and the device reboots itself after
the durable flush (`rebootAfterSave`). The GPIO page provides the **Service
interfaces** section: select I2C SDA/SCL pins and add UART channels (controller,
RX/TX and optional DE). The I2C page sets the frequency; the Serial page selects
an assigned UART channel and stores it in `SerialPort.channel` (RX/TX read-only);
the Modbus page selects a channel not used by Serial and stores it in
`Modbus.channel` (`txPin`/`rxPin`/`dePin` synced from the channel). Two modules
cannot share one UART channel; RX/TX must be paired on different pins; system
UART0 cannot be assigned; service pins are disabled for regular GPIO use. Pins
of `usb.uartBridge` are fixed with `owner` `3` and shown read-only. Changes are
saved as a draft and take effect after save and reboot (the device reboots itself
after a successful write; I2C frequency applies immediately).

Use `hardware.pins` for overrides of the board port table:

```yaml
hardware:
  pins:
    - id: led
      gpio: 13
      mode: pwm
      value: 255
      interrupt: change
      button: true
```

Overrides are applied at boot before `ConfigStore` is read. Saved port settings
on the device win. If a GPIO is not present in the board table, the override is
ignored.

On `esp32-s3` these GPIOs are reserved and unavailable: 19, 20 (fixed native USB
OTG), 22–25 (no GPIO), 26–37 (SPI flash and OPI PSRAM), 43 and 44 (UART0/console).
The config generator rejects them in `hardware.pins` (always), `storage.sd`
(when SD is enabled), `hardware.serial.rx`/`tx` (only when `features.serial` is
enabled) and `usb.uartBridge` (only when `features.usb` is enabled).
DAC is available only on `esp32`/`pico32`; ESP32-S3 ADC pins are GPIO 1–18.

On `esp32-c6`, GPIO 12 and 13 (native USB Serial/JTAG), 16 and 17 (UART0) and
24–30 (SPI flash) are reserved; GPIO numbers above 30 are rejected; GPIO 14 is
unavailable; GPIO 4, 5, 8, 9 and 15 are strapping pins; GPIO 8 is the onboard
RGB LED and GPIO 9 is the BOOT button on ESP32-C6-DevKitC-1. ADC is GPIO 0–6
(ADC mode outside this range is rejected) and there is no DAC. The config
generator rejects reserved pins conditionally: `hardware.pins` always,
`storage.sd` when SD is enabled, `hardware.serial.rx`/`tx` only when
`features.serial` is enabled, and `usb.uartBridge` only when `features.usb` is
enabled (USB exists only on `esp32-s3`); `storage.sd.bus: mmc` is not supported
on ESP32-C6.

## ScriptRunner

Scripts can use shared variables `$vars.uN/iN/fN/sN` (RAM only, shared across
scripts and the web panel via `KEY_VARS`) and the new `wait()` form:
`wait(1000)` in milliseconds or `wait(2, 's')` with an optional string unit
(`ms`, `s`, `m`, `h`). The old suffix syntax without quotes is rejected.

## Module registry

`config/modules/*.yaml` is the only module registry. `config/modules.generated.json`
is a generated mirror that the generators read. A module's protocol structs live
in its own directory and are declared in its manifest
(`firmware.protocol { file, structs }`); the generator collects them into
`src/generated/protocol.modules.h` for enabled modules only.

## Known issues

- `vuesp-create` does not read `config/modules/*.yaml` yet;
- `platformio.ini` is a shell; generated values live in `platformio.generated.ini`;
- `dashboard.json` instances remain content; YAML controls available card types;
- `hardware.pins` is an override list; the full board pin table lives in `config/boards/*.yaml`.
