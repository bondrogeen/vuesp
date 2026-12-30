# Vuesp

Vue + ESP = Vuesp

Template for your arduino projects with a web interface.

[ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer) - Async HTTP and WebSocket Server for ESP Arduino  
[Vue3](https://vuejs.org/) - The Progressive JavaScript Framework
[Tailwindcss](https://tailwindcss.com/) - css
[Vue components](https://github.com/bondrogeen/vuesp-components) - vuesp-components

![Vuesp home](./github/images/screen/home.png)
![Vuesp dashboard](./github/images/screen/dashboard.png)
![Vuesp script](./github/images/screen/script.png)
![Vuesp settings](./github/images/screen/settings.png)
![Vuesp storage](./github/images/screen/storage.png)
![Vuesp gpio](./github/images/screen/gpio.png)

## Create a new project

The fastest way to start your own device project:

```bash
npx vuesp-create@latest my-project
```

The CLI clones this template with its git history, keeps the selected board, sets the project name and optionally installs dependencies. Use `--no-fork` for an independent copy. See [docs.vuesp.ru/vuesp-create](https://docs.vuesp.ru/vuesp-create) for details.

## Features

- 🚀 Full-stack Arduino projects with web UI
- 🎨 Glass UI with light/dark themes and shared `vuesp-components@7`
- 🧠 Bytecode script studio with syntax highlighting, autocomplete and device hints
- ⚙️ YAML project configuration for board, modules, limits, pins and web UI
- 📜 Starter bytecode examples for variables, loops, arrays and button events
- 🖥️ Browser demo with a mock device — no hardware required
- 🔒 Optional HTTP Basic Authentication
- ⚡ Binary WebSocket for efficient communication
- 💾 File manager for LittleFS and optional SD card: multi-select, bulk delete/move, ZIP download, inline preview, drag & drop and recursive delete
- 🔌 Optional I2C module with bus scan and read/write from the web UI and scripts
- 🔌 Optional USB OTG device modes on ESP32-S3 (CDC, HID, MSC, Vendor, composite, UART bridge)
- 📡 Optional Zigbee module on ESP32-C6 (router/end device, RGB light + analog input)
- 📱 Responsive design with Tailwind CSS
- 🔌 Support for ESP32, ESP32-S3, ESP32-C3, ESP32-C6, ESP32-PICO and ESP8266
- 🛠️ Development server with hot reload and mock device
- 🏗️ Automated GitHub Actions CI/CD and firmware releases

## Supported Platforms

- ESP32
- ESP32-S3
- ESP32-C3
- ESP32-C6
- ESP32-PICO (`pico32`)
- ESP8266

## Quick Start

### For Users

1. **Clone the repository**

   ```bash
   git clone https://github.com/bondrogeen/vuesp.git
   cd vuesp
   ```

2. **Setup frontend dependencies**

   ```bash
   cd vue
   npm install
   cp .env.example .env
   # Edit .env to set VITE_IP to your device IP
   ```

3. **Start development**

   ```bash
   npm run dev
   ```

4. **Build firmware**
   ```bash
   npm run build
   ```
   Заливка: `pio run -t upload` (и `-t uploadfs` для LittleFS).

### For Developers

See [DEVELOPMENT.md](./DEVELOPMENT.md) for complete setup and development workflow.

## Project Configuration

All project settings live in [`vuesp.config.yaml`](./vuesp.config.yaml) in the repository root:

- board, firmware version and device name;
- enabled modules (`script`, `i2c`, `modbus`, `serial`, `usb`, `zigbee`, `discovery`, `dashboard`, `ethernet`, `storage`);
- Wi-Fi, auth and discovery defaults;
- script limits, events and external functions;
- pin overrides;
- menu, pages, dashboard card types and locales.

Edit the YAML, then regenerate:

```bash
cd vue
npm run config
npm run config:check
npm run config:preview
```

`npm run build-web` and `npm run build` run the generator automatically. Generated files under `src/generated` and `vue/src/generated` must not be edited by hand.

See [CONFIGURATION.md](./CONFIGURATION.md) for the full reference and step-by-step guide.

## USB OTG (ESP32-S3)

The optional `usb` module exposes native USB device modes on ESP32-S3: `off`,
`cdc`, `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc` (RAM disk),
`vendor` (WebUSB), `composite` (CDC + HID + MSC), `msc_littlefs` and
`uart_bridge`. It is off by default and allowed only on `esp32-s3`.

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

After changing YAML run `cd vue && npm run config` and build with
`pio run -e esp32-s3` (and `-t buildfs` for LittleFS). When USB is enabled the
generator writes `ARDUINO_USB_MODE=0`, `ARDUINO_USB_CDC_ON_BOOT=0`,
`ARDUINO_USB_MSC_ON_BOOT=0` and `ARDUINO_USB_DFU_ON_BOOT=0` into
`platformio.generated.ini`; `build_unflags` receives `-DARDUINO_USB_MODE=1`
from the generated `usb_unflags` so the board default does not duplicate the
flag. With `features.usb: false` the flags stay at `1/1/0/0` and `src/usb` is
excluded from the build.

`usb.uartBridge` pins default to TX 17, RX 18, EN 4, BOOT 5; reserved ESP32-S3
GPIOs are rejected by the generator. `msc_littlefs` requires PSRAM (4 MiB RAM
disk). USB Host is not supported by the Arduino core, and ESP32-S3 does not
supply VBUS, so host use needs external 5 V. HID modes control a real PC — test
on a VM or test machine.

## Zigbee (ESP32-C6)

The optional `zigbee` module enables native Zigbee on ESP32-C6: a color dimmable light on the onboard RGB LED (GPIO8) and an analog input on ADC GPIO0, as a Router (default) or End Device. It is off by default and allowed only on `esp32-c6`.

```yaml
project:
  board: esp32-c6

features:
  zigbee: true
```

After changing YAML run `cd vue && npm run config` and build with `pio run -e esp32-c6` (and `-t buildfs` for LittleFS). Role (Router/End Device) and radio mode (Wi-Fi + Zigbee or Zigbee-only) are set in the Zigbee settings card on `/device/settings/`; the `/device/zigbee/` page shows status/light/ADC and provides rejoin/reset. The level is raw ZCL 0..254 in the protocol, attributes and scripts, while the UI shows percent 0–100; OnOff/Level changes are reported to the coordinator as attribute reports. A short BOOT (GPIO9) press toggles the light; holding it for 5 s enables Wi-Fi and reboots. In Zigbee-only mode the web UI is unavailable — use BOOT or the serial command `VUESP:ZIGBEE:WIFI`. Role changes and `zigbeeReset` require re-pairing. When flashing manually, write `firmware.bin` at `0x10000`: it preserves NVS/Wi-Fi, and ConfigStore pairing/role/Wi-Fi mode lives in LittleFS while Zigbee network data lives in `zb_storage`. A `0x0` factory image overwrites NVS/Wi-Fi (not LittleFS or `zb_storage` unless erased separately).

## Documentation

- **[CONFIGURATION.md](./CONFIGURATION.md)** - Project configuration and module reference
- **[FEATURES.md](./FEATURES.md)** - Feature overview
- **[DOCS.md](./DOCS.md)** - Detailed project documentation for the catalog
- **[CREATING_PROJECTS.md](./CREATING_PROJECTS.md)** - How to create and maintain a device project based on Vuesp
- **[DEVELOPMENT.md](./DEVELOPMENT.md)** - Complete development guide
- **[CONTRIBUTING.md](./CONTRIBUTING.md)** - Contribution guidelines
- **[SECURITY.md](./SECURITY.md)** - Security policies and best practices

## Project Structure

```
vuesp/
├── vuesp.config.yaml       # single user-facing project configuration
├── config/
│   ├── boards/             # board pin maps (source of truth for GPIO/UART/I2C)
│   └── modules/            # module descriptors and generated catalog
├── src/                    # C++ firmware source
│   ├── const/              # constants and wire protocol
│   ├── generated/          # generated C++ config/manifests
│   └── *.cpp               # implementation files
├── vue/                    # Vue 3 web frontend
│   ├── src/                # pages, components, generated web config
│   ├── public/             # static assets
│   └── vite.config.ts      # Vite build configuration
├── data/                   # LittleFS data
│   └── www/                # built web UI
├── firmware/               # compiled firmware binaries (generated при сборке)
├── scripts/                # build, config and utility scripts
├── platformio.ini          # PlatformIO shell
└── platformio.generated.ini # generated default env and build filter
```

## Development

```bash
cd vuesp/vue
npm install
```

Next in [.env](./vue/.env.example) file change proxy to your ip device

```bash
VITE_IP=192.168.1.100  # Change to your ESP device IP
```

```bash
npm run dev
```

Open http://localhost:3000/ in your browser.

### Available npm Scripts

- `npm run dev` - Start development server
- `npm run config` - Generate firmware and web config from `vuesp.config.yaml`
- `npm run config:check` - Verify generated config is up to date
- `npm run config:preview` - Print resolved project configuration
- `npm run manifest` - Generate the web script manifest
- `npm run build-web` - Build web UI (`build:web:only`)
- `npm run typecheck` - Type check TypeScript
- `npm run lint` - Run ESLint
- `npm run format` - Format code with Prettier
- `npm run check` - Run all code quality checks (including `bytecode:check`)
- `npm run screen` - Regenerate README screenshots (mock device, no hardware)
- `npm run demo` - Build the public browser demo with mock device data
- `npm run dev:mock` - Run the UI without a real device
- `npm run firmware` - Build firmware and LittleFS image (без заливки) (`build:firmware:only`)
- `npm run resources:report` - Print firmware/Web resource report (Markdown)
- `npm run build` - Full build (`scripts` → `build:web:only` → `build:firmware:only`)

See [DEVELOPMENT.md](./DEVELOPMENT.md) for more details.

## Building for Production

```bash
npm run build
```

This will:

1. Generate project config and struct/json files
2. Build and optimize Vue web UI
3. Compile firmware for the selected board

## Security

This project has several security features:

- ✅ Optional HTTP Basic Authentication
- ✅ Binary WebSocket protocol
- ✅ Buffer overflow protection

For production deployment, please read [SECURITY.md](./SECURITY.md) for:

- Best practices
- Known limitations
- Recommended improvements

## Architecture

### Frontend (Vue 3)

- **Type-safe** with TypeScript 5.9
- **Reactive state** with Pinia
- **Routing** with Vue Router
- **UI components** from vuesp-components
- **Styling** with Tailwind CSS

### Backend (C++)

- **HTTP Server** - ESPAsyncWebServer
- **WebSocket** - Binary protocol for efficiency
- **File System** - LittleFS support
- **Configuration** — ConfigStore (`/tmp/config.bin`, states `Empty`/`Ready`/`Corrupt`/`IoError`) + Settings (EEPROM)
- **Restart** — RestartService (`src/system/RestartService`): delayed reboot, ConfigStore flush retry and module sync hook

### Communication Protocol

Binary WebSocket messages at `/esp` endpoint:

- First byte: message key (`KEY_*`)
- Remaining bytes: Struct data
- All platform-specific

## Bytecode script studio

The template ships example sources as `BYTECODE_EXAMPLES` from the `vuesp-components/script/core` package. The studio at `/script/` compiles them in the browser and stores them in LittleFS as `/scripts/<name>.bc` files:

- `boot` — logs a message and sets a port;
- `blink` — `while` loop with `wait()`;
- `button` — `on('btn_c', (gpio, value, count) => ...)`;
- `time` — `on('time', (hours, minutes) => ...)`;
- `counter` — counter value and `log()`;
- `expressions` — arithmetic, strings and `len()`;
- `array` — `len()`, `get()` and `set()`;
- `info` — `$info.*` fields;
- `chain` — `call('name')` between scripts;
- `button_toggle` — toggles state on a button event;
- `button_long` — long press handling;
- `thermo_fan` — fan control by temperature;
- `adc_alarm` — threshold on an analog input;
- `pwm_dimmer` — PWM dimmer;
- `heartbeat` — periodic `wait()` and logging.

Device projects add board-specific hints in `vue/json/suggestions.json`. Events, external functions and limits are declared once in [`vuesp.config.yaml`](./vuesp.config.yaml); `npm run config` генерирует C++-заголовки, `npm run manifest` — `vue/src/generated/scriptManifest.ts` для студии; `/api/vm/capabilities` — runtime-авторитет.

## Документация / Documentation ScriptRunner

| Язык / Language | Ссылка / Link |
|-----------------|---------------|
| 🇷🇺 Русский | [Bytecode ScriptRunner v1](./github/docs/scriptrunner/ru.md) |
| 🇬🇧 English | [Bytecode ScriptRunner v1](./github/docs/scriptrunner/en.md) |


## Version History

### 7.3.0 (2026-12-31)

**Zigbee (ESP32-C6)**
- Опциональный нативный модуль `features.zigbee` только для `esp32-c6`: `src/zigbee`, `config/modules/zigbee.yaml`, карта платы `config/boards/esp32-c6.yaml`, таблица разделов `partitions/esp32-c6-16MB.csv`.
- Endpoint 1 — `ZigbeeColorDimmableLight` на встроенном RGB-светодиоде (GPIO8): On/Off, Level 0–254, цвет XY/HS; attribute reports OnOff/Level уходят напрямую координатору.
- Endpoint 2 — `ZigbeeAnalog` на ADC GPIO0 (0–100 %) с reporting.
- Роли Router/End Device и режим Wi-Fi + Zigbee / только Zigbee хранятся в `ConfigStore` (`zigbee_cfg`); graceful leave и повторное сопряжение, BOOT-кнопка и serial-команда `VUESP:ZIGBEE:WIFI`, прошивка `firmware.bin` по `0x10000` сохраняет NVS.
- Канонический формат уровня — raw ZCL 0..254 в протоколе, атрибутах и скриптах; проценты 0–100 только в UI (локальный C6 UI и UI хаба).
- Функции скриптов `zigbeeOn/Off/Toggle/Rejoin/Reset/Connected/Level/Color/Adc` (id 26–34) и событие `zigbee_state` (id 32).

**UI**
- Страница `/device/zigbee/`: статус, свет, ADC, rejoin и reset.
- Карточка настроек Zigbee (роль, режим Wi-Fi) на `/device/settings/` (`ServiceSettings`).
- Синхронизация с хабом/координатором: attribute reports и read-after-command.

**Тесты и CI**
- Тесты `test_zigbee_pure`, `test_zigbee_protocol`, `test_service_pins`; в CI-матрицу добавлен `esp32-c6` и релизный артефакт.

**Документация**
- README, CONFIGURATION, FEATURES, DOCS, CREATING_PROJECTS и карта пинов плат обновлены под Zigbee.

### 7.2.0 (2026-12-29)

**Прошивка**
- ConfigStore с явными состояниями `Empty`/`Ready`/`Corrupt`/`IoError` и восстановлением после `IoError` без перезаписи сохранённого файла до успешного повторного чтения.
- Единый RestartService (`src/system/RestartService`): асинхронная перезагрузка, flush ConfigStore с ретраями и grace-таймаутом, sync-hook USB MSC.
- Декларативный `firmware.lifecycle` в `config/modules/*.yaml` и генерация `src/generated/moduleLifecycle.h`; `main.cpp` вызывает сгенерированные стадии без ручных `#if`.
- Разделение крупных модулей: BytecodeVM на BytecodeVM*/Values/Variables/Calls/Events, GPIO на gpioPorts/gpioAssign/gpioValues, Modbus на transport/slave/map/events, RemoteEvents на Publisher/Subscriber/Script.

**Web UI**
- Явный жизненный цикл WebSocket (`connecting`/`connected`/`stale`/`reconnecting`/`disconnected`), stale-watchdog и переподключение.
- Слой `vue/src/device/`: DeviceClient, protocol (codec/dispatch), transport (WebSocket/Demo/registry); демо без глобального патча `window.WebSocket`.
- Типизированная отправка сообщений из `IMessageMap`; тесты useSocket, DeviceClient и транспорта.

**Генератор и сборка**
- `config.mjs` разделён на `scripts/generators/config/*` (load → normalize/validate → resolve → render → output).
- `--preview` больше не пишет файлы; версия прошивки берётся только из YAML, невалидная — ошибка (fallback `5.0.13` удалён).
- `npm run check` — единый источник проверок (включая `bytecode:check`), CI синхронизирован, убран дублирующий script-compiler.
- `build:web:only`/`build:firmware:only` убрали тройную генерацию; добавлен отчёт ресурсов `npm run resources:report`.

**Тесты**
- Характеризационные тесты генератора (preview, версия, идемпотентность, комбинации модулей, lifecycle) и тесты ConfigStore/RestartService/WebSocket/транспорта; полный локальный CI-гейт пройден.

**Проверка на железе**
- ESP8266 и ESP32-S3: прошивка, HTTP/WebSocket (auth, INFO/SETTINGS/VARS/PORT/SCRIPTCMD/DISCOVERY), ScriptRunner (run/upload/remove), ConfigStore и PORT save+reboot, OTA firmware, UI smoke (Playwright), обрыв сети/reconnect (stale ~30 с, восстановление ~1.6 с).
- Модули modbus/i2c/serial/usb/ethernet остались выключены в конфиге и на железе не проверялись.

**Документация**
- README, DEVELOPMENT, CONFIGURATION, CREATING_PROJECTS, FEATURES, DOCS, `scripts/generators/README.md` и ScriptRunner docs обновлены под новую структуру.

### 7.1.3 (2026-12-28)

**Протокол**
- Удалённые события `EVENT` (`0x0A`) v2: `kind 0` — целочисленные аргументы, `kind 1` — типизированное значение; общий typed codec/guard. Лимиты значения: text до 31 символа, bytes до 64, numeric — 4 байта. Обратной совместимости с `EVENT` v1 нет.
- Имя события — ключ данных (lowercase 1–16 символов); доставка unicast только активным подписчикам, lease 30 с с продлением, лимит 10 событий/с на пира.

**ScriptRunner**
- `emit(name, value)` публикует типизированное значение именованным подписчикам через `subscribe(peer, name, (type, size))`.
- Единый `getData(type)` вместо `udpData`: читает значение текущего события в `on('udp')` и в удалённых типизированных подписках.

**Тесты и документация**
- Тесты удалённых событий, `emit`/`getData`, bytecode и UI обновлены; документация ScriptRunner, `DOCS.md` и конфигурация приведены к новому API.

### 7.1.2 (2026-12-28)

**ScriptRunner**
- Хранилище скриптов — per-script VSF3 (`/scripts/<name>.bc`), байткод — VBC3; контейнеры с неподдерживаемой версией не читаются.
- `vuesp-components@7.1.3` опубликован и используется.

**Проверка**
- Локальный CI, `pio run` для всех 5 env PlatformIO и `pio run -t buildfs` — PASS.
- E2E 100/100 на ESP8266 и ESP32-S3, UI `/script/` 15/15 на каждом, демо 5/5.

### 7.1.1 (2026-12-28)

**ScriptRunner**
- Per-script хранилище `/scripts/<name>.bc` формата VSF3: 12-байтовый заголовок `VSF3` (`codeSize`, `sourceSize`, `sourceCrc`), затем VBC3-контейнер и оригинальный UTF-8 исходник до 2048 байт.
- Загрузка через `/tmp/upload.bc` с атомарным `rename`; перед сохранением проверяются заголовок, CRC32 исходника, строгий UTF-8 и контейнер.
- Исполнение читает только заголовок и байткод — исходник в RAM не загружается; редактор восстанавливает сохранённый исходник без декомпиляции и предупреждает при несовпадении исходника с байткодом.
- Старые `/www/scripts.bc`, `/www/scripts.txt` и неподдерживаемые версии контейнеров не поддерживаются.

**VM**
- Исправлен сброс scratch-арены при вытеснении контекста посреди выражения: временные строки `chr()` и конкатенаций больше не теряются.

**Web и демо**
- `scriptFile`/`scriptStore`: скрипты демо сохраняются в `localStorage` между перезагрузками, в демо-ФС используются `.bc` вместо `.vsp`.
- Локали ошибок и лимита размера исходника.
- Единый `vue/src/lib/script/profile.ts` (`DEFAULT_MANIFEST`, `EVENT_ARG_NAMES`, `getEventArgNames`, `getRemoteEvent`); дублирующий `types.ts` удалён, типы — из `vuesp-components/script/core`.

**Генераторы, тесты и CLI**
- `compile-script` и `default-scripts` пишут VSF3; фикстуры TS→C++ (`script_files.h`).
- Тесты UTF-8, повреждений, цикла save-reload-edit-save-run, UI и E2E.
- Фикстуры и default scripts перегенерированы под VBC3.

**Очистка legacy-модели**
- Убраны неиспользуемые данные старой модели: `IScriptPayload.disassembly` (не считается на `load`), `IDemoScript.source` и дублирование в демо (используется `file` VSF3), лишние `bytes/source` при decode в `scriptStore`; обновлены метрика и справка `Pack`.
- Из `ScriptStatus` удалено legacy-поле `packError` — структура 24 байта, протокол перегенерирован.
- Временный upload-файл переименован `/tmp/upload.vbc` → `/tmp/upload.bc`; локали `deleteHint` обновлены («с устройства»).
- Удалены мёртвые реэкспорты, `getSourceLines` и `EDITOR_*`; путь временного upload вынесен в единый `kScriptUploadPath`, `.vbc`-упоминания актуализированы.
- Из протокола удалены `SCRIPTACT_SAVE`, `ScriptCmd.flags` и `SCRIPT_FLAG_RUN`: save только через HTTP upload, `ScriptCmd` — `key/action/requestId/name`.
- В `vuesp-components` удалена мёртвая опция `includeSourceMap`; декомпилятор оставлен для тестов и инспекции. Формат контейнера обновлён до VBC3 (magic `VBC3`, `version = 3`, заголовок 24 байта, `source_hash` удалён, CRC по offset 20); VBC1/VBC2 не читаются.
- `vuesp-components@7.1.3` опубликован, `vuesp` использует опубликованную зависимость 7.1.3 (VBC3).

**Проверка**
- Финально проверено на ESP8266 и ESP32-S3: E2E 100/100, UI `/script/` 15/15 на каждом, демо 5/5.
- Локальный CI и `pio run` для всех 5 env — PASS.

**Документация**
- OpenSpec, ScriptRunner docs, `CONFIGURATION.md`, `DOCS.md` и `README.md` обновлены под VSF3.

### 7.0.1 (2026-12-25)

**Интерфейс**
- Новый логотип (V-марка и wordmark `vuesp.`) и встроенный favicon.
- Обновлён `vuesp-components` до `7.0.2`.
- Порядок меню: «Скрипты» после «Файловой системы».
- Уведомления: «Удалить все» вместо «Отметить все».
- Дашборд: предупреждение и подсветка плиток с дублирующимися ID.

**Discovery**
- 8-байтный broadcast announce `0x07`: ID устройства, тип устройства и HTTP-порт.

**ScriptRunner**
- События объявляются только стрелочными функциями с именованными параметрами; удалён старый вид `$e0`/`on(name){}`.

### 7.0.0 (2026-12-23)

**Файловый менеджер**
- Мультивыбор файлов и каталогов (чекбоксы, «выбрать все», Shift/Ctrl/Cmd на десктопе, режим выбора на мобильных).
- Массовые операции: удаление и перемещение выбранных элементов, скачивание выбранных файлов одним ZIP-архивом (без сжатия, лимит 64 МиБ).
- Фиксированная высота списка (`60dvh`, минимум 260 px) с внутренним скроллом и сбросом к началу при смене каталога; диалог выбора папки для перемещения.
- Inline-просмотр файлов в новой вкладке (`/api/fs?...&inline=1`, `/api/sd?...&inline=1`) вместо принудительного скачивания.
- Обновлён `vuesp-components` до `7.0.0` (новые `StorageCard`/`StorageMoveDialog` и типы выбора).

**ScriptRunner**
- Новый синтаксис `wait()`: по умолчанию миллисекунды (`wait(1000)`), единица — необязательный строковый второй аргумент (`wait(2, 's')`, `wait(500, 'ms')`, `wait(5, 'm')`, `wait(1, 'h')`); старый суффикс без кавычек больше не принимается.
- Глобальные переменные `$vars.uN/iN/fN/sN` — общие для всех скриптов и веб-панели (RAM, без сохранения между перезагрузками); доступны через `DataRegistry` и WebSocket `KEY_VARS`.

**I2C**
- Новый модуль `features.i2c` и описатель `config/modules/i2c.yaml`: шина I2C, страница `/device/i2c/`, протокол `I2c` (`KEY_I2C`), локали `i2c`.
- Сканирование и обмен: адреса `0x08…0x77`, до 32 байт за передачу, чтение/запись с регистром и без; функции ScriptRunner `i2cScan()`, `i2cRead(address, register?, count?)`, `i2cWrite(address, register?, value|array)`.
- Поддержка ESP8266 (программная шина) и ESP32/ESP32-C3/ESP32-S3; допустимые частоты 100/400/1000 кГц (по умолчанию 400), пины SDA/SCL назначаются в разделе GPIO, частота — на странице I2C (хранится в `ConfigStore` ключ `i2c`, `CONFIG_I2C_VERSION=1`, применяется сразу через `i2cBusSetClock`).
- Протокол `I2c` — 124 байта (`frequencyKhz` в конце), команды `CMD.GET`/`CMD.SET` для частоты и `SCAN`/`READ`/`WRITE`; частота хранится только в ключе `i2c` (`CONFIG_I2C_VERSION=1`), `PortsBlob` её не хранит и старое значение оттуда не читается.

**Карта пинов и служебные интерфейсы**
- Декларативные карты пинов плат `config/boards/*.yaml` (UART, I2C, ADC/PWM/OneWire, занятые/зарезервированные GPIO) и генератор `scripts/generators/board-pins.mjs`: `src/generated/boardPins.h`, `vue/src/generated/boardPins.ts`, `github/docs/boards/pins.md`.
- Новые поля `Port`: `role`, `channel`, `owner`, а также `debounce` (`Port` — 23 байта, без частоты I2C); `PortsBlob` в `ConfigStore` хранит только сохраняемые поля `PortConfig` (`gpio`, `value`, `mode`, `interrupt`, `list`, `disabled`, `isButton`, `debounce`, `role`, `channel`, `owner`), без runtime-полей (`command`, `isPressed`, `count`, `valueOld`, `pressStart`), `CONFIG_PORTS_VERSION=5`. `debounce`: `1` — антидребезг включён, `0` — выключен (по умолчанию `1`); настраивается в GPIO для input с interrupt `CHANGE`; при `debounce = 0` изменение обрабатывается на первом проходе основного цикла после прерывания, при `1` — выборка изменения подтверждается через 20 мс тишины после последнего фронта (окно перезапускается на каждом фронте). Старые таблицы портов не читаются: при отсутствующей, старой (включая версию 4) или несовместимой версии берутся дефолтные service pins платы. `owner`: `0` free, `3` usb_bridge, `4` i2c; владельцев `serial`/`modbus` нет — клиент UART (serial/modbus) это runtime-понятие и в порте не хранится.
- В разделе GPIO назначаются пины I2C (SDA/SCL) и общие UART-каналы (контроллер UART1/UART2 + RX/TX + опциональный DE): ESP32 — UART1/UART2, ESP8266 — только UART1 TX (TX-only, для пары RX/TX не подходит), ESP32-C3 — без UART2. `CMD.CHANGE` правит черновик без live-применения; `CMD.SAVE` валидирует и сохраняет черновик, после успешной записи устройство само перезагружается, и изменения вступают в силу (частота I2C применяется сразу).
- Serial выбирает UART-канал на своей странице (`channel`, `SerialPort` — 281 байт, `CONFIG_SERIAL_VERSION=2`, RX/TX read-only, DE из канала); Modbus выбирает канал, не занятый Serial (`Modbus.channel`, `CONFIG_MODBUS_VERSION=6`, `txPin`/`rxPin`/`dePin` синхронизируются из канала); два модуля не могут использовать один канал.
- Пины USB-моста (`usb.uartBridge`) закреплены с `owner=3` и нативный USB OTG ESP32-S3 (GPIO19/20) заняты и недоступны для назначения (read-only/зарезервированы).

### 6.11.0 (2026-12-22)

**USB OTG (ESP32-S3)**
- Новый модуль `features.usb`: native USB device-режимы на ESP32-S3 (`off` по умолчанию, `cdc`, `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc`, `vendor`, `composite`, `msc_littlefs`, `uart_bridge`); на других платах модуль запрещён.
- Секция `usb.uartBridge` в `vuesp.config.yaml`: пины моста `tx`/`rx`/`en`/`boot` (по умолчанию TX 17, RX 18, EN 4, BOOT 5), генератор отклоняет зарезервированные GPIO.
- Страница `/device/usb/`, HTTP API `/api/usb`, `/api/usb/mode`, `/api/usb/msc/sync`, `/api/usb/hid/{type,mouse,click}`.
- Функции ScriptRunner id 16–19: `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`; пример `usb_demo` и подсказки модуля.
- Сборка OTG: `ARDUINO_USB_MODE=0`, `ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0`, `ARDUINO_USB_DFU_ON_BOOT=0` и `build_unflags` с `-DARDUINO_USB_MODE=1`; генератор выводит USB-флаги и исключает `src/usb` при выключенном модуле.
- Module suggestions/examples, обновлённая документация (`README.md`, `DOCS.md`, `FEATURES.md`, `CONFIGURATION.md`, `CREATING_PROJECTS.md`).

### 6.10.0 (2026-12-13)

**Протокол и модули**
- Структуры протокола принадлежат модулю: в `config/modules/*.yaml` появилась секция `firmware.protocol { file, structs }`, генератор пишет `src/generated/protocol.modules.h` только для включённых модулей.
- `Modbus*`, `ScriptCmd`/`ScriptStatus`, `SerialPort` и `Discovery` переехали в каталоги своих модулей; `src/const/protocol.h` подключает их внутри `#pragma pack(push, 1)` после глобальных структур.
- Выключенный модуль больше не оставляет структур в `src/const/protocol.generated.h` и `vue/public/default.json`: на текущем профиле схема занимает 31 375 B вместо 37 323 B (16 структур вместо 23).
- `KEY_*` и enum-ы не фильтруются: пространство ключей — контракт маршрутизации.

**Web**
- В `default.json` и `protocol.ts` появилась маска включённых модулей; при рассинхроне схемы `WebSocket` пишет одноразовое предупреждение вместо молчаливого пропуска кадров (`compareSchemaMask` + 7 тестов).
- `vue/src/generated/protocol.ts` намеренно остаётся полным: изоляция веб-модулей — отдельная задача.
- HTTP API переехал под `/api` (`/api/fs`, `/api/sd/*`, `/api/update`, `/api/vm/*`), WebSocket остался `/esp`; неизвестный `/api/*` отвечает 404 JSON, а не SPA-страницей.
- Файлы сборки лежат в корне `/www` без каталога `assets`; хешированные js/css отдаются с `Cache-Control: immutable`, `index.html` и `default.json` — `no-store`.

**Чистка**
- Удалён `features.json`; единственный реестр модулей — `config/modules/*.yaml` (сгенерированное зеркало — `config/modules.generated.json`).
- `data-schema` компилирует host-код с `-I src`; восстановлен пропущенный `#include "../webserver/webserver.h"` в `src/tasks/tasks.cpp`.

**Сборка и релиз**
- Файловый менеджер LittleFS стал базой, модуль `storage` теперь означает только SD-карту (`src/storage`, `/api/sd/*`, блок SD); страница `/device/storage/` и `/api/fs` есть всегда.
- Новые эндпоинты добавляются только под `/api` и больше не требуют правки Vite-прокси (в конфиге две записи: `/esp` и `/api`).
- `scripts/script.sh` собирает все env из `platformio.ini` (firmware и buildfs для каждого) и падает при ошибке вместо копирования того, что нашлось.
- CI: frontend на Node 24, `engines.node >=22.18.0` — иначе `default-scripts:check` и `test:script` падают на импорте `.ts`.

### 6.9.0 (2026-12-13)

**Прошивка и web**
- Рефакторинг: единый логгер, разрыв цикла `tasks` ↔ `webserver`, вынос Modbus script-хендлеров и bytecode-HTTP, JSON без `String`-конкатенаций, `ConfigStore` → `ConfigFormat`, разбивка `BytecodeVM` на `VariablePool`/`OpMath`.
- Компилятор bytecode унифицирован на `vuesp-components/script/core`; локальный дубль `vue/src/lib/script/*` удалён.
- Полный CI: `npm ci` и все генераторные проверки (`config`, `manifest`, `default-scripts`, `data-schema`, `protocol`, `bytecode`).
- Тесты: 212 web-тестов и 6 C++-сьютов (`test_bytecode`, `test_bytecode_pack`, `test_data`, `test_bytecode_json`, `test_modbus`, `test_config_format`).
- Фикс `mbEncode`: `BYTE_LITTLE`/`WORD_LITTLE` для 2- и 4-регистровых значений.
- Проверка на живом железе: KC868-A6 (полный цикл) и Modbus A6 ↔ relay-x2 (U32 `0x12345678` → `305419896`).

### 6.8.0 (2026-12-05)

**Web**
- Общий device-слой `vuesp-components/device`: GPIO, serial, storage, settings, Modbus.
- Общий `vuesp-components/script`: core компилятора и `BytecodeEditor`.
- `modbusMap` добавлен в `default.json` при `features.modbus: true`.
- Hub и device-проекты используют те же компоненты и профиль скриптов.

### 6.7.2 (2026-12-03)

**Fix**
- Сохранение скриптов на ESP32: байткод собирается в памяти, без промежуточного файла (`BytecodeService`).
- Генератор script-манифеста собирается с `-DESP32`, чтобы Ethernet-конфиги (A2/A16) проходили `npm run config`.

### 6.7.1 (2026-12-03)

**Fix**
- Возвращено событие `udp` в script-манифест: `on('udp', ...)` снова доступно в редакторе и на устройстве.
- Перегенерированы `scriptManifest.h/.ts` и `vuespConfig` от актуального `vuesp.config.yaml`.

### 6.7.0 (2026-12-03)

**Modbus**
- Одна универсальная куча регистров для slave и master: `bank: { start, count }`.
- Master-профиль без переменных: точки пишутся в кучу по `local`.
- Script: `mbRead`, `mbWrite`, `mbWritable`, `mbQuality` (числовые адреса, `DEF_MB_*`).
- События: `modbus_read`, `modbus_write`, `modbus_error` — общие для обеих ролей.
- Удалены `ModbusVar`, `ModbusVarValue`, `var()`, `modbus()`.
- Общий codec `mbEncode`/`mbDecode`; слои codec/bank/master/profile.
- Web получает изменения кучи по `ModbusBank` и декодирует значения по профилю.
- Ошибки master не обнуляют значения; запись ждёт ACK.

### 6.6.0 (2026-12-03)

**Modbus**
- Slave-банк `100–131` стал универсальным: в `map.yaml` только `start/count`, тип выбирает скрипт через `DEF_MB_*`.
- Скриптовые функции `slaveRead`, `slaveWrite`, `slaveWritable`; по умолчанию банк read-only, запись включается скриптом.
- События `modbus_slave_read` и `modbus_slave_write` с аргументами `address, count, fc`.
- Удалён старый runtime-slave-профиль и мёртвый slave-UI.

**Scripts**
- Функции/события и ресурсы модулей вынесены в `config/modules/<id>/`.
- Модульные `constants.json`, `suggestions.json` и `examples/` подключаются только для включённых модулей.
- Стартовый пак получает пример `modbus_slave`; при выключенном Modbus его нет.
- Генератор предупреждает, если у скриптового модуля нет примеров.

### 6.5.1 (2026-12-02)

**Modbus**
- Строки coils/discretes в Register map строятся из `hardware.coils/discretes`; `label` задаёт подпись.
- Источники `inputRaw`/`outputRaw` для сырых PCF/GPIO-битов.
- `system[].access: rw` разрешает запись `dac`/`port`; для плат добавлен hook `modbusBoardWriteAnalog`.
- Валидация `FC 10` больше не допускает частичную запись незамапленных регистров.

### 6.5.0 (2026-12-02)

**Modbus**
- Единый источник карты — `config/modbus/map.yaml`.
- Генератор создаёт `src/generated/modbusMap.h` (const-таблицы для прошивки) и `vue/src/generated/modbusMap.json` (JSON в web bundle).
- Универсальный `modbus.cpp`: coils/discretes/ADC/DAC/system-регистры из дескриптора; платовые особенности — через weak-hooks `modbusBoard*`.
- `hardware.coils/discretes.label` задаёт подписи строк карты; `system[].access: rw` разрешает запись DAC/port.
- Источники `inputRaw`/`outputRaw` отдают сырые PCF/GPIO-биты для диагностики.
- Slave-карта статическая, read-only в UI; master-профиль остаётся runtime-редактируемым.
- `modbusMapConfig.h` задаёт дефолтные role/RX/TX/DE из YAML.
- `config:check` проверяет актуальность `modbusMap.h`, `modbusMapConfig.h` и `modbusMap.json`.

### 6.4.0 (2026-12-01)

**Прошивка**
- Serial-консоль вынесена в общий модуль: `src/serial`, `KEY_SERIALPORT`, `SerialPort`, `CONFIG_SERIAL_VERSION`.
- `src/serial` и WS-обработчики включаются только при `features.serial`; выключение убирает код из сборки.
- Пины UART2 задаются в `hardware.serial.rx/tx`, а не в `define.h` платы.
- `serialSetup` получил `Print& out` и `handleVuespCommand`; общие команды `PING/INFO/SCAN/SET/ETH*` работают и на USB, и на UART2.
- Старые текстовые `/www/scripts.txt` больше не используются bytecode-сервисом.

**Web UI**
- Страница `/device/serial/` с реальным UART-транспортом вместо demo-страницы.
- Модуль отключается целиком: нет страницы, пункта меню и локали `serial`.
- Serial добавлен в общий генератор service-страниц.

### 6.3.1 (2026-12-01)

**Прошивка**
- `initFS`: после форматирования файловая система монтируется повторно, каталог `/tmp` создаётся при загрузке (нужен `ConfigStore`).

**Web UI**
- Сборка: `terser` + `@gfx/zopfli` вместо `vite-plugin-compression2`; production-артефакты по-прежнему один `.gz` на файл.
- Удалены неиспользуемые ключи локалей (старые `error.*`, `modbus.*`, `homePage.*`, `scriptStudio.*`): `default.json` меньше примерно на 4 KB gz.
- Runtime использует `struct` из `default.json` вместо дублирующего `STRUCTS` в JS.
- `useProjectConfig` отдаёт только реально используемые `features` и лимиты скриптов.

### 6.3.0 (2026-12-01)

**Прошивка**
- Добавлен модуль `ethernet` (ESP32/PICO32, LAN8720): DHCP/static IP, `Settings`, `Info` (link, speed, IP), runtime-выключатель в Settings и serial-команды `VUESP:ETH*`.
- `Settings` расширен полями Ethernet (`SETTINGS_VERSION 1236`); поля остаются в структуре при выключенном модуле, чтобы web и прошивка имели одинаковую раскладку. Обновление с 6.2.x один раз сбрасывает `Settings` в дефолты.
- PHY и пины задаются в `vuesp.config.yaml` (`hardware.ethernet`), дефолты сети — в `network.ethernet`.

**Web UI**
- Карточка Ethernet в Settings под `features.ethernet`: включение, DHCP, статический IP, link/speed/current IP.
- `vuesp-components` обновлён до `6.2.3`.

### 6.2.0 (2026-11-29)

**Web UI**
- Переработана служебная страница GPIO: строка порта разложена на `GpioPortRow`, `GpioPortValue` и `GpioModeBadges`.
- Режимы, прерывания и значения портов сгруппированы; добавлены состояние «есть несохранённые изменения» и сброс к настройкам по умолчанию.
- Для `VSlider` в строке GPIO добавлен собственный трек, корректный в светлой и тёмной теме.
- Добавлены локали `gpio` для новой страницы.

### 6.1.0 (2026-11-29)

**Прошивка и скрипты**
- `getData(type)` заменил `udpText/udpInt/udpUint/udpFloat/udpByte/udpPeer`.
- Добавлены константы `DEF_` и `vue/json/constants.json`.
- `DataRegistry` перенесён внутрь `BytecodeService`; `device.cpp` больше не содержит `dataProvider`.
- Добавлено writable-поле `Info.date` и `$info.date`.
- Удалены `/cmd` и функция `http()`.

**Web UI**
- Автодополнение `getData` и констант `DEF_`.
- Декомпилятор подставляет имена констант.
- Общая страница документации `/vuesp/dev/`, компоненты `VNote` и `VCodeBlock`.

### 6.0.0 (2026-11-28)

**Web UI**
- Компоненты Script Studio и Modbus вынесены в `vuesp-components@6.0.0`.
- Студия скриптов: локальные переменные на скрипт, импорт/экспорт исходника и статусы на вкладках.
- Прошивка и Web UI переведены на общую версию `6.0.0`.

### 5.0.12 (2026-11-21)

**Web UI**
- `vuesp-components@5.0.0`: новый API `VButton` — `solid`, `soft`, `outline`, `ghost`, `muted`, `none`; добавлен размер `xs`; удалены `invert`, `variant="default"`, `variant="white"` и `color="transparent"`.
- `vuesp-components@5.0.1`: исправлена реактивность dashboard-карточек, если данные (порты, поля устройства) приходят после первого рендера.
- Для глобальных компонентов кита включены типы и `strictTemplates`: `vue-tsc` проверяет props прямо в шаблонах.
- Лёгкий анимированный фон в общем layout (CSS, без JS и изображений).

**Прошивка**
- `ConfigStore` для Device и Ports (`/tmp/config.bin`): атомарная запись через temp+rename, CRC, статусы и троттлинг.
- Асинхронный скан Wi-Fi и батчи результатов; бюджет обновления скриптов.
- Уровень логов `VUESP_LOG_LEVEL`, boot/OTA-логи и отложенный рестарт.
- UDP-буферы 576 B, тюнинг WebSocket, пиры discovery в статической таблице.

**Совместимость**
- Бинарный протокол не изменялся.
- Web-пакет `4.1.0`, прошивка `5.0.12`.
- Шаблон использует `vuesp-components@6.2.5`; device-проекты обновляются отдельно и могут отставать.

### 4.0.1 (2026-11-08)

- Текущая сборка прошивки V4.0; web-пакет — 4.0.0.
- Стабильный релиз нового интерфейса и общей дизайн-системы.
- Добавлены browser demo, mock-устройство, вложенная файловая система и периодический keepalive.
- Скриптовый редактор и mock-сценарии используют общую логику `vuesp-components`.

### 4.0.0 (2026-11-08)

Крупное обновление Vuesp: новый встроенный web-интерфейс, общая дизайн-система и обновлённый ScriptRunner.

**Web UI**
- Полностью обновлён интерфейс: glass-панели, мягкие градиенты, светлая и тёмная темы, сетчатый фон.
- Новый app shell: сайдбар, шапка, навигация, уведомления, progress и мобильное меню.
- Dashboard, Script, Settings, Files и GPIO переведены на общие компоненты и адаптивную вёрстку.
- Единые радиусы, акценты, типографика и состояния контролов во всех экранах.
- Интерфейс использует `vuesp-components`; тема и примитивы общие с сайтом, документацией, ЛК и hub.

**ScriptRunner**
- Новый редактор сценариев с подсветкой синтаксиса, автодополнением, историей, автоточкой с запятой и сохранением отступов.
- Подсветка ScriptRunner используется и в редакторе, и в примерах документации.
- Добавлены mock-слоты и логи для browser demo, поэтому сценарии можно запускать без реальной платы.

**Прошивка**
- Поддержка ESP32, ESP32-C3 и ESP8266.
- Бинарный WebSocket, LittleFS, `default.json`, `dashboard.json` и `/scripts/<name>.bc`.
- Обновлены зависимости, PlatformIO-сборка, CI и release-артефакты.
- Добавлена сборка demo-бандла из актуальных данных прошивки.

**Документация и демо**
- Документация перестроена по проектам: Vuesp, Vuesp Hub и UI-библиотека.
- Добавлена витрина компонентов с живыми примерами кнопок, полей, карточек, табов и диалогов.
- Добавлена подсветка кода и кнопки копирования терминальных команд.
- Browser demo показывает реальный web UI прошивки без подключения к устройству.

**Совместимость**
- Сохранены бинарный протокол, структуры и существующие device-проекты.
- Web-пакет обновлён до `4.0.0`, прошивка — до `4.0.1`.

### 3.4.0 (2026-07-24)

- Update Web
- Add example components
- Update ESPAsyncWebServer

### 3.2.0 (2025-07-03)

- Minor improvements to documentation
- Add comprehensive development guide
- Add CI/CD GitHub Actions workflow
- Improve frontend error handling

### 3.1.0 (2025-07-03)

- Minor changes

### 3.0.0 (2025-04-03)

- Migrate from Vue CLI to Vite
- Update dependencies to latest versions

### 2.0.0 (2023-06-05)

- Add Tailwind CSS

### 1.3.0 (2023-06-05)

- Add example project

### 1.2.1 (2023-06-04)

- Minor bug fixes

## Contributing

Contributions are welcome! Please read [CONTRIBUTING.md](./CONTRIBUTING.md) for details on our code of conduct and the process for submitting pull requests.

### Before Contributing

1. Read the [Security Policy](./SECURITY.md)
2. Check [existing issues](https://github.com/bondrogeen/vuesp/issues)
3. Follow the [Development Guide](./DEVELOPMENT.md)

## Support

- 📖 Read documentation in [DEVELOPMENT.md](./DEVELOPMENT.md)
- 🐛 Report bugs via [GitHub Issues](https://github.com/bondrogeen/vuesp/issues)
- 💬 Ask questions via [GitHub Discussions](https://github.com/bondrogeen/vuesp/discussions)

## Acknowledgments

- [ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer) - Async HTTP/WebSocket
- [Vue 3](https://vuejs.org/) - Progressive framework
- [PlatformIO](https://platformio.org/) - Embedded development platform
- [Tailwind CSS](https://tailwindcss.com/) - Utility-first CSS

## Related Projects

- [vuesp-components](https://github.com/bondrogeen/vuesp-components) - Vue component library
- [vuesp-struct](https://github.com/bondrogeen/vuesp-struct) - Struct parser and encoder

### 1.2.0 (2023-05-28)

- (bondrogeen) Add GPIO

### 1.1.0 (2022-11-7)

- (bondrogeen) Changed lib struct
- (bondrogeen) Add structure initialization events

### 1.0.0 (2022-10-23)

- (bondrogeen) Changed project structure
- (bondrogeen) Changed web interface
- (bondrogeen) Added build scripts

### 0.1.0 (2022-10-16)

- (bondrogeen) Migrate from Vue2 to Vue3
- (bondrogeen) Changed project structure
- (bondrogeen) Adding a dark theme

### 0.0.3 (2022-01-30)

- (bondrogeen) add read FS

### 0.0.2 (2022-01-15)

- (bondrogeen) update firmware

### 0.0.1 (2022-01-07)

- (bondrogeen) init

## License

The MIT License (MIT)

Copyright (c) 2021-2026, bondrogeen

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
