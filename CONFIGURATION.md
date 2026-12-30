# Vuesp project configuration — спецификация

Статус: implemented (phase 1–3 + constructor preview). Документ описывает текущую архитектуру и границы следующих этапов.

Реализовано: `vuesp.config.yaml`, модульные дескрипторы, генерация C++/TS, web-композиция, firmware `build_src_filter`, `default_envs`, `[common]`, overrides пинов, `config/modules.generated.json`, `config/project.resolved.json` и `config:preview`.

Не реализовано: web-конструктор, чтение модульных дескрипторов внешним `vuesp-create`, полная генерация `platformio.ini`, генерация экземпляров `dashboard.json`.

## Практическая инструкция

### Главное правило

Все пользовательские настройки живут в одном файле в корне проекта:

```text
vuesp.config.yaml
```

Порядок работы:

```bash
cd vue

npm run config         # сгенерировать C++/TS/меню/фильтры из YAML
npm run config:check   # проверить, что generated-файлы актуальны
npm run config:preview # посмотреть итоговый resolved JSON
```

Дальше — сборка:

```bash
npm run build-web      # только web UI (обёртка над build:web:only)
npm run firmware       # только прошивка (обёртка над build:firmware:only)
npm run build          # scripts → build:web:only → build:firmware:only
```

Или только прошивка напрямую:

```bash
cd ..
pio run
```

`pio run` без `-e` собирает плату, выбранную в `project.board`. Другой env можно указать явно:

```bash
pio run -e esp32
```

### 1. Что где менять

| Что нужно | Где менять |
|---|---|
| Плата | `project.board` |
| Версия прошивки | `project.firmwareVersion` |
| Имя устройства | `project.deviceName` |
| Включить/выключить модуль | `features.*` |
| Wi-Fi, IP, auth | `network.*` |
| Уровень логов | `logging.level` |
| Лимиты скриптов | `script.*` |
| События скриптов | `script.events` |
| Внешние функции скриптов | `script.functions` |
| Переопределить пин | `hardware.pins` |
| Пункты меню | `web.menu` |
| Базовые страницы | `web.pages` |
| Типы dashboard-карточек | `web.dashboard.cards` |
| Языки | `web.locales` |

### 2. Сменить плату

```yaml
project:
  board: esp32
```

Допустимые значения:

```text
esp8266
esp32
pico32
esp32-c3-devkitm-1
esp32-c6
esp32-s3
```

После изменения:

```bash
cd vue
npm run config
cd ..
pio run
```

Что произойдёт:

- `platformio.generated.ini` получит `default_envs = esp32`;
- `pio run` без `-e` соберёт ESP32;
- `pio run -e esp8266` всё ещё можно использовать для другой платы.

Если `project.board` — `esp8266` или `esp32-c6`, а `features.modbus: true`, генератор выдаст ошибку: Modbus на этих платах не поддерживается.
Если `project.board` — не `esp32-c6`, а `features.zigbee: true`, генератор выдаст ошибку: Zigbee поддерживается только на ESP32-C6.

### 3. Сменить версию и имя устройства

```yaml
project:
  firmwareVersion: "7.3.0"
  deviceName: "vuesp.device"
```

Что произойдёт:

- `firmwareVersion` попадёт в generated `[common]` и в `DEF_DEVICE_FIRMWARE`;
- `deviceName` попадёт в `DEF_DEVICE_NAME` и в `Info.name` без суффикса;
- chip ID хранится отдельно в `Info.id`;
- setup-AP и hostname получают `<deviceName>-<ID>` (например, `vuesp.device-DA129B`), чтобы несколько плат одной модели различались;
- web UI в demo-режиме тоже возьмёт версию из YAML.

`project.name` — это имя проекта, а не имя устройства. Для прошивки используй `deviceName`.

### 4. Включить или выключить модуль

```yaml
features:
  script: true
  i2c: true
  modbus: false
  serial: true
  usb: false
  discovery: true
  dashboard: true
  storage: true
  zigbee: false     # только ESP32-C6
```

После изменения:

```bash
cd vue
npm run config
npm run build-web
cd ..
pio run
```

| Модуль | Если выключить |
|---|---|
| `script` | `src/runner` не компилируется, `/api/vm/*` отключаются, страница `/script/` и `scriptStudio`-локали исчезают |
| `i2c` | `src/i2c` не компилируется, страница `/device/i2c/`, пункт меню, локаль `i2c` и функции `i2cScan`/`i2cRead`/`i2cWrite` исчезают |
| `modbus` | `src/modbus` не компилируется, `/device/modbus/` исчезает, `modbus`-локаль исчезает |
| `serial` | `src/serial` не компилируется, страница `/device/serial/`, меню и локаль исчезают |
| `usb` | `src/usb` не компилируется, страница `/device/usb/`, меню и локаль исчезают; USB-флаги в `platformio.generated.ini` возвращаются к `1/1/0/0` |
| `discovery` | `src/discovery` не компилируется, `DEF_DISCOVERY=0`, карточка Discovery скрывается в настройках |
| `dashboard` | страница `/dashboard/` и меню исчезают |
| `storage` | `src/storage` не компилируется, SD-блок, `/api/sd/*` и локали `sd` исчезают; файловый менеджер LittleFS остаётся — страница `/device/storage/`, локали `storage.*` и `/api/fs` работают всегда |
| `zigbee` | `src/zigbee` не компилируется, страница `/device/zigbee/`, пункт меню, локаль `zigbee`, функции `zigbee*` и событие `zigbee_state` исчезают; на других платах модуль недоступен |

Файлы физически не удаляются. Модуль просто исключается из сборки и веб-композиции.

### 5. Сменить Wi-Fi, IP, auth, discovery

```yaml
network:
  wifi:
    dhcp: true
    ip: 192.168.1.12
    subnet: 255.255.255.0
    gateway: 192.168.1.1
    dns: 8.8.8.8
    ssid: ""
    password: ""
  ethernet:
    enabled: true
    dhcp: true
    ip: 192.168.1.13
    subnet: 255.255.255.0
    gateway: 192.168.1.1
    dns: 8.8.8.8
  auth:
    enabled: true
    login: admin
    password: admin
  discovery:
    enabled: true
    interval: 5
    port: 12345
```

Это **дефолты для сборки**, а не runtime-настройки. Если на устройстве уже сохранены настройки через UI, они имеют приоритет.

После изменения:

```bash
cd vue
npm run config
cd ..
pio run
```

### 5.1. Ethernet (только ESP32/PICO32 с RMII PHY)

Ethernet — отдельный модуль. На ESP8266, ESP32-C3, ESP32-C6 и ESP32-S3 он не собирается.

```yaml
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
```

- `hardware.ethernet` задаёт PHY и пины; `mdc`/`mdio` обязательны при
  `features.ethernet: true`;
- `network.ethernet` задаёт дефолты `Settings` (enabled, DHCP, IP);
- пользователь может выключить Ethernet в **Settings → Ethernet** без
  пересборки: прошивка не вызывает `ETH.begin`, карточка остаётся доступной;
- при сохранении сетевых настроек устройство перезагружается;
- статус (`link`, скорость, текущий IP) приходит в `Info` и показывается в
  карточке Ethernet;
- для настройки по serial: `VUESP:ETH`, `VUESP:ETHSET<TAB>ip<TAB>gateway<TAB>mask`,
  `VUESP:ETHDHCP`.

Поля `ethEnabled/ethDhcp/ethIp/...` и `Info.ethernet/ethSpeed/ethIp` остаются
в бинарном протоколе даже при выключенном модуле. Это нужно, чтобы прошивка и
web собирались с одинаковой раскладкой структур; сама логика Ethernet под
`#if VUESP_ETHERNET`, поэтому при выключенном модуле код в прошивку не попадает.

При обновлении прошивки с 6.2.x `SETTINGS_VERSION` меняется на `1236`, поэтому
`Settings` (Wi-Fi, auth, discovery, Ethernet) один раз сбрасывается в дефолты.
Настройки портов в `ConfigStore` (`/tmp/config.bin`) это не затрагивает.

### 5.2. I2C (все платы)

Модуль `i2c` добавляет общую шину I2C, страницу `/device/i2c/`, протокол
`I2c` (`KEY_I2C`), локаль `i2c`, пункт меню `I2C` и функции ScriptRunner
`i2cScan()`, `i2cRead(address, register?, count?)`,
`i2cWrite(address, register?, value|array)`.

```yaml
features:
  i2c: true
```

- доступен на `esp8266` (программная шина) и `esp32`/`pico32`/`esp32-c3-devkitm-1`/`esp32-c6`/`esp32-s3` (аппаратный Wire);
- у ESP32-C6 один аппаратный контроллер I2C, пины по умолчанию — SDA GPIO23 / SCL GPIO22 (маршрутизируются через GPIO matrix);
- пины SDA/SCL не задаются в `vuesp.config.yaml` — они выбираются на странице GPIO; частота настраивается на странице I2C;
- частота: `100`, `400` (по умолчанию) или `1000` кГц; список пресетов формы берётся из `config/boards/*.yaml` (в текущих картах плат указаны `100000` и `400000` Гц);
- частота хранится только в `ConfigStore` под ключом `i2c` (`CONFIG_I2C_VERSION` 1) и применяется сразу через `i2cBusSetClock`; `PortsBlob` её не хранит и старое значение оттуда не читается;
- протокол `I2c` (`KEY_I2C`) занимает 124 байта, поле `frequencyKhz` в конце; команды `CMD.GET`/`CMD.SET` для частоты плюс `SCAN`/`READ`/`WRITE`;
- SDA и SCL должны быть парой разных двунаправленных пинов, поддерживаемых картой платы; система не даёт назначить занятый/зарезервированный пин;
- изменения пинов сохраняются вместе с портами и применяются после перезагрузки, которую устройство выполняет само после успешного сохранения; смена частоты применяется сразу;
- адреса `0x08…0x77`, до 32 байт за передачу, необязательный байт регистра (флаг в `flags`);
- до настройки шины операции возвращают статус `invalid`; статусы протокола: `0` ok, `1` invalid, `2` busy, `3` NACK, `4` I/O error.

### 5.3. Serial-консоль (UART-канал, только ESP32/PICO32/ESP32-S3)

Serial — это реальная консоль UART с web-терминалом, а не demo-страница. По
умолчанию используется UART2; контроллер и пины RX/TX назначаются в разделе
GPIO как общий UART-канал, а на странице Serial выбирается один из назначенных
UART-каналов и хранится в поле `channel`.

```yaml
features:
  serial: true

hardware:
  serial:
    rx: 16
    tx: 17
```

- `rx`/`tx` обязательны при `features.serial: true` и задают стартовый
  UART-канал при первом запуске; дальше канал и пины хранятся в
  конфигурации портов и меняются в UI;
- `SerialPort` занимает 281 байт (поле `channel` в конце), `CONFIG_SERIAL_VERSION` 2;
  при несовпадении версии конфига применяются дефолтные настройки и канал по
  умолчанию (канал 2 из назначенных UART-каналов, иначе первый назначенный);
  старые конфиги не читаются и не конвертируются;
- RX/TX на странице Serial только для чтения и берутся из выбранного канала;
  DE берётся из канала, если он задан;
- два модуля не могут использовать один UART-канал;
- на ESP32-S3 зарезервированные GPIO (см. §10) отклоняются генератором;
- доступные UART-контроллеры зависят от карты платы: ESP32 — UART1/UART2,
  ESP32-C3 и ESP32-C6 — только UART1 (UART2 нет), ESP32-S3 — UART1/UART2,
  ESP8266 — только UART1 TX (модуль serial на ESP8266 не поддерживается);
  модуль serial на ESP32-C3/ESP32-C6 не поддерживается;
- при выключении модуля `src/serial`, страница `/device/serial/`, пункт меню и
  секция локали `serial` исключаются;
- `KEY_SERIALPORT`/`SerialPort` остаются в протоколе для стабильной раскладки;
- команды по назначенному UART-каналу и USB: `VUESP:PING`, `VUESP:INFO`,
  `VUESP:SCAN`, `VUESP:SET`, `VUESP:ETH*`, `VUESP:ZIGBEE:WIFI` (включает Wi-Fi
  в режиме «только Zigbee» и перезагружает устройство; ответы
  `@VUESP:ZIGBEE:WIFI:OK` / `@VUESP:ZIGBEE:ERROR`);
- канал, пины, скорость, чётность и стоп-биты настраиваются в UI, сохраняются в
  `ConfigStore` и применяются после перезагрузки.

### 5.4. Файловый менеджер и SD-карта

Модуль `storage` включает SD-карту на аппаратном SPI. Файловый менеджер
LittleFS — базовая страница (по `web.pages.storage`): его настройка `storage.fs`
от фичи не зависит и по умолчанию включена.

```yaml
features:
  storage: true

storage:
  fs: true
  sd:
    enabled: true
    bus: spi        # spi | mmc (SD_MMC, только ESP32-семейство)
    cs: 4           # для spi
    # clk: 14       # для mmc
    # cmd: 15
    # d0: 2
    # frequency: 4000
```

- `fs` — карточка LittleFS (работает и без фичи `storage`, по умолчанию `true`);
  `sd.enabled` — карточка SD-карты (требует `features.storage: true`);
- `sd.bus` — `spi` (CS) или `mmc` (SD_MMC 1-bit, только ESP32-семейство: `esp32`, `pico32`, `esp32-c3-devkitm-1`, `esp32-s3`; пины `clk`/`cmd`/`d0`); на ESP32-C6 доступен только `spi`, `mmc` отклоняется генератором;
- `sd.frequency` — частота SD_MMC в кГц, по умолчанию 4000;
- на ESP32-S3 и ESP32-C6 зарезервированные GPIO (см. §10) отклоняются в `storage.sd` (`cs`/`clk`/`cmd`/`d0`);
- `storage.sd.enabled: true` при `features.storage: false` — ошибка конфигурации;
  при включённой фиче нужно включить хотя бы `storage.fs` или `storage.sd.enabled`;
- при `features.storage: false` не компилируется `src/storage`, исчезают SD-блок
  и локали `sd`; файловый менеджер LittleFS остаётся — страница, локали
  `storage.*` и `/api/fs` работают всегда;
- базовый endpoint `/api/fs` остаётся всегда: его используют загрузка dashboard и
  файлы GPIO;
- SD-адаптер берёт состояние из `/api/sd/info`, поэтому общая структура `Device`
  не меняется;
- форматирование SD доступно на ESP8266 (SdFat, SPI); на ESP32-семействе и SD_MMC кнопка скрыта;
- drag & drop переносит файлы между внутренней памятью и SD-картой, `/api/copy`
  копирует каталоги рекурсивно;
- файловый менеджер поддерживает мультивыбор (чекбоксы, «выбрать все»,
  Shift/Ctrl/Cmd на десктопе, режим выбора на мобильных), массовые удаление и
  перемещение (выбор папки исключает вложенные в выбранные каталоги),
  скачивание выбранных файлов одним ZIP-архивом (store-only, лимит 64 МиБ),
  inline-просмотр файла в новой вкладке (`&inline=1`) и список фиксированной
  высоты `60dvh` (минимум `260px`) с внутренним скроллом.

### 5.5. USB OTG (только ESP32-S3)

Модуль `usb` включает native USB device-режимы на ESP32-S3: `off`, `cdc`,
`hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc` (RAM-диск),
`vendor` (WebUSB), `composite` (CDC + HID + MSC), `msc_littlefs` и
`uart_bridge`.

```yaml
project:
  board: esp32-s3

features:
  usb: true

usb:
  uartBridge:
    tx: 17
    rx: 18
    en: 4
    boot: 5

web:
  pages:
    usb: true
```

- `features.usb` доступен только на `esp32-s3`; на других платах генератор
  выдаёт ошибку;
- `web.pages.usb` управляет service-страницей `/device/usb/` (включайте вместе
  с `features.usb`); пункт меню `menu.usb` добавляется при `features.usb`;
- `usb.uartBridge.{tx,rx,en,boot}` — пины USB-UART моста, по умолчанию
  17/18/4/5; на ESP32-S3 зарезервированные GPIO (см. §10) отклоняются
  генератором, а при включённом `features.usb` эти пины помечаются в таблице
  портов владельцем `usb_bridge` (RX/TX на UART1, EN/BOOT как GPIO), показываются
  в GPIO только для чтения и недоступны другим функциям;
- при включении `features.usb` генератор пишет в `platformio.generated.ini`
  `usb_mode = 0`, `usb_cdc_on_boot = 0`, `usb_msc_on_boot = 0`,
  `usb_dfu_on_boot = 0` (`1/1/0/0` при выключенном модуле).
  `platformio.ini` для `esp32-s3` берёт `build_unflags` из
  `${common.usb_unflags}` (при включённом USB это `-DARDUINO_USB_MODE=1`),
  чтобы убрать board default и не получить дубль флага; при выключенном USB
  остаётся board default `-DARDUINO_USB_MODE=1`;
- при `features.usb: true` генерируются `VUESP_USB_UART_TX/RX/EN/BOOT`,
  функции скриптов `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`
  (id 16–19), пример `usb_demo`, подсказки и локаль `usb`;
- при `features.usb: false` каталог `src/usb` исключается из
  `build_src_filter`, `VUESP_USB=0`, а UI-компоненты и API не попадают в
  сборку;
- `src/const/features.h` проверяет, что `VUESP_USB` используется только на
  ESP32-S3 и только с `ARDUINO_USB_MODE=0` (TinyUSB device);
- режим `msc_littlefs` требует PSRAM: создаётся FAT-диск 4 MiB в PSRAM и
  синхронизация с LittleFS; настройка режима сохраняется в `ConfigStore`
  (`CONFIG_USB_VERSION 1`) и применяется после перезагрузки;
- USB Host не поддерживается; ESP32-S3 не выдаёт питание на VBUS, поэтому для
  OTG-host понадобится внешний 5 В и отдельный стек;
- HID-режимы управляют реальным ПК — проверяйте на тестовой машине.

### 5.6. Zigbee (только ESP32-C6)

Модуль `zigbee` включает нативный Zigbee на ESP32-C6. На других платах
`features.zigbee: true` — ошибка генерации.

```yaml
project:
  board: esp32-c6

features:
  zigbee: true
```

- добавляет `src/zigbee`, service-страницу `/device/zigbee/` (статус, свет,
  ADC, rejoin и reset), карточку настроек Zigbee на `/device/settings/`,
  пункт меню, локаль `zigbee`, протокол `Zigbee` (`KEY_ZIGBEE`) и скриптовый API;
- endpoint 1 — `ZigbeeColorDimmableLight` на встроенном RGB-светодиоде
  (GPIO8 на ESP32-C6-DevKitC-1): On/Off, Level (0–254), цвет XY + Hue/Saturation;
  изменения OnOff/Level отправляются в хаб attribute reports, поэтому хаб
  остаётся синхронизированным с кнопкой, веб-интерфейсом и скриптами;
- endpoint 2 — `ZigbeeAnalog` на ADC GPIO0 (0–3.3 В, 12 бит, 0–4095): значение
  0–100 % и reporting (интервал 5–60 с, по изменению ≥1 %);
- настройки `role` (Router `1`, End Device `2`; по умолчанию Router) и
  `wifiEnabled` (Wi-Fi + Zigbee или только Zigbee) задаются в карточке
  настроек Zigbee на странице `/device/settings/` (`ServiceSettings`),
  хранятся в `ConfigStore` под ключом `zigbee_cfg`
  (`CONFIG_ZIGBEE_CFG_VERSION` 1) и применяются после перезагрузки;
- короткое нажатие BOOT (GPIO9) переключает свет, удержание ≥5 с включает
  Wi-Fi и перезагружает устройство; в режиме «только Zigbee» веб-интерфейс
  недоступен, вернуть Wi-Fi можно удержанием BOOT или serial-командой
  `VUESP:ZIGBEE:WIFI` (ответ `@VUESP:ZIGBEE:WIFI:OK`; при выключенном модуле —
  `@VUESP:ZIGBEE:ERROR`);
- совместимость Wi-Fi STA и Zigbee включается через
  `esp_coex_wifi_i154_enable()` и `esp_coex_preference_set(ESP_COEX_PREFER_WIFI)`
  (при `wifiEnabled`); в режиме «только Zigbee» Wi-Fi-радио не стартует, но
  lwIP/сеть инициализируются для веб-сервера;
- протокол `KEY_ZIGBEE` (24), структура `Zigbee` (36 байт): команды
  `CMD.GET`/`CMD.SET` (onOff)/`CMD.CHANGE` (toggle), `CMD.LEVEL` (0–254),
  `CMD.COLOR` (RGB 0–255), `CMD.CONFIG` (roleSetting/wifiSetting),
  `CMD.WRITE` (rejoin), `CMD.RESTORE` (reset); статусы `0` ok, `1` invalid,
  `2` not ready, `3` error; `flags`: bit0 steering, bit1 wifiEnabled, bit2 paired;
- функции скриптов: `zigbeeOn()`, `zigbeeOff()`, `zigbeeToggle()`,
  `zigbeeRejoin()`, `zigbeeReset()`, `zigbeeConnected()`, `zigbeeAdc()` — без
  аргументов, возвращают `int`; `zigbeeLevel(level)` (`level` 0–254, возвращает
  `int`), `zigbeeColor(r, g, b)` (`r`/`g`/`b` 0–255, возвращает `int`); id 26–34;
  событие `zigbee_state(source, value)` (id 32), где `source`: `0` — кнопка,
  `1` — Zigbee, `2` — API;
- канонический формат уровня в протоколе (`CMD.LEVEL`), атрибутах и скриптах
  (`zigbeeLevel`) — raw ZCL 0–254; локальный UI показывает и принимает только
  проценты 0–100 с пересчётом на границе UI (`round(level * 100 / 254)` и
  обратно); отчёты атрибутов OnOff/Level уходят напрямую координатору, поэтому
  хаб остаётся синхронизированным;
- смена роли выполняет graceful leave и требует повторного сопряжения;
  `CMD.RESTORE`/`zigbeeReset` отключает устройство от сети, чтобы хаб удалил
  старый TC link key (параметры сети Zigbee хранятся в `zb_storage`, данные
  сопряжения — в `ConfigStore` под ключом `zigbee`);
- при ручной прошивке заливайте `firmware.bin` по адресу `0x10000`: это
  сохраняет NVS и Wi-Fi-настройки; `ConfigStore` (`zigbee_cfg`, данные
  сопряжения под ключом `zigbee`) хранится в LittleFS, параметры сети Zigbee —
  в `zb_storage`; factory-образ по адресу `0x0` перезаписывает NVS/Wi-Fi, но не
  LittleFS и не `zb_storage`, если их не стереть отдельно.

### 6. Сменить уровень логов

```yaml
logging:
  level: 2
```

| Уровень | Что пишет |
|---|---|
| `0` | тихо |
| `1` | ошибки и boot |
| `2` | события и жизненный цикл скриптов |
| `3` | подробно, включая порты и data |

Для CI можно переопределить флагом:

```bash
pio run -e esp8266 -D VUESP_LOG_LEVEL=0
```

### 7. Сменить профиль и лимиты скриптов

```yaml
project:
  buildProfile: standard
```

| Профиль | `maxCodeBytes` | `cacheSlots` |
|---|---|---|
| `basic` | 256 | 12 |
| `standard` | 512 | 6 |
| `pro` | 1024 | 3 |

Лимиты можно задать явно:

```yaml
script:
  maxCodeBytes: 512
  cacheSlots: 6
  stackSize: 64
  scratchBytes: 256
  maxStringLen: 32
  maxArrayLen: 64
  maxEventParams: 4
  varPoolBytes: 3072
```

Важно:

- `maxCodeBytes` — только `256`, `512` или `1024`;
- `cacheSlots` — от 1 до 15;
- `cacheSlots * maxCodeBytes` не больше 12 КиБ;
- `varPoolBytes` — минимум 2048, по умолчанию 3072, кратно 8. Пул делится
  между загруженными скриптами.

Если в `script` заданы явные `maxCodeBytes`/`cacheSlots`, они переопределяют профиль. Если хочешь чистые значения профиля — удали эти два поля из `script`.

Полный список лимитов:

```yaml
script:
  maxCodeBytes: 512
  cacheSlots: 6
  maxSavedScripts: 15
  maxScripts: 15
  maxContexts: 15
  stackSize: 64
  scratchBytes: 256
  maxCallDepth: 4
  vars:
    u: 10
    i: 10
    f: 5
    s: 2
    a: 5
    p: 40
    e: 4
    c: 4
  maxStringLen: 32
  maxArrayLen: 64
  maxPwmValue: 255
  maxExternalFunctions: 20
  maxFunctionParams: 5
  maxCallParams: 4
  maxEventParams: 4
  varPoolBytes: 3072
  instrPerTick: 32
  usPerTick: 300
  updateBudgetUs: 3000
```

После изменения:

```bash
cd vue
npm run config
cd ..
pio run
```

### 8. Добавить событие скрипта

Пример: событие `time` с двумя аргументами.

```yaml
script:
  events:
    - id: 6
      name: time
      args: [hours, minutes]
      description: "device uptime clock"
```

Правила:

- `id` уникален и не меняется после публикации;
- `name` — lowercase, стабильное имя;
- `args` — до 4 аргументов;
- `requires: modbus` — если событие относится к Modbus.

После изменения:

```bash
cd vue
npm run config
npm run build-web
cd ..
pio run
```

В студии появится:

```js
on('time', (hours, minutes) => {
  log('time', hours, minutes);
});
```

Но **эмиттер события всё равно пишется в C++**. Например, в `loop()`:

```cpp
bytecodeService.vm().emitEvent("time", 2, hours, minutes);
```

Не вызывай эмиттер из ISR.

Для удалённых подписчиков предназначена внешняя функция `emit(name, value)`:
она публикует типизированное значение по имени события, а подписчик читает
его через `getData(type)` в обработчике `subscribe(peerId, 'event', (type, size) => ...)`.

### 9. Добавить внешнюю функцию скрипта

```yaml
script:
  functions:
    - id: 6
      name: temp
      minArgs: 0
      maxArgs: 0
      ret: float
      description: "read temperature"
```

Правила:

- `id` уникален и стабилен;
- `minArgs <= maxArgs`;
- `ret` — `int`, `uint`, `float`, `string`, `array`, `none` или `any`;
- `ret: any` — для функций с динамическим типом, например `getData(type)`;
- `requires: modbus` — для Modbus-функций.

Обработчик получает аргументы и заполняет `result`:

```cpp
bool tempHandler(uint8_t paramCount, const Value* params, Value& result, void*) {
  if (paramCount != 1) return false;
  if (params[0].type != VAL_UINT) return false;
  if (params[0].uintVal > 39) return false;

  result.type = VAL_FLOAT;
  result.floatVal = readTemperature(params[0].uintVal);
  return true;
}
```

Проверяйте `paramCount`, тип аргумента и границы. `return false` — ошибка
времени выполнения. Не блокируйте loop и не делайте тяжёлых аллокаций.

После изменения:

```bash
cd vue
npm run config
npm run build-web
cd ..
pio run
```

Саму функцию и её регистрацию всё равно нужно написать в прошивке, например:

```cpp
bytecodeService.vm().registerFunction(6, tempHandler);
```

Проверка: `/api/vm/capabilities` показывает функцию, редактор подсказывает её,
скрипт компилируется и запускается.

### 9.1. Константы скриптов

Константы для редактора и декомпилятора лежат в `vue/json/constants.json`.
Файл автоматически объединяется в `default.json`, отдельный запрос к прошивке
не нужен.

```json
{
  "items": {
    "DEF_MODE_AUTO": { "value": "auto" },
    "DEF_UDP_UINT": { "value": 2, "group": "udp", "description": "uint32" }
  },
  "args": {
    "getData": ["udp"]
  }
}
```

- имя начинается с `DEF_`;
- `value` — число, строка или boolean;
- `type` можно указать явно: `int`, `uint`, `float`, `string`, `bool`;
- `result` — `number`, `string` или `array`; используется для проверки результата `getData(<константа>)`;
- `group` связывает константу с аргументом функции;
- `args` задаёт группу для аргумента: `"getData": ["udp"]`;
- `description` — необязательный короткий текст.

После изменения:

```bash
cd vue
npm run config
npm run protocol
```

### 9.2. Data provider

`DataRegistry` находится внутри `BytecodeService`. Прошивка регистрирует
структуры, а VM читает и пишет поля через внутренний provider:

```cpp
bytecodeService.addData("device", &device, kDeviceFields, kDeviceFieldCount);
bytecodeService.addData("info", &infoFS, kInfoFields, kInfoFieldCount);
```

Своя структура:

```cpp
struct SensorData {
  uint16_t value;
  float temperature;
};

static const DataField kSensorFields[] = {
    DATA_FIELD(SensorData, value, DATA_RW),
    DATA_FIELD(SensorData, temperature, DATA_R),
};

SensorData sensorData = {};
bytecodeService.addData("sensor", &sensorData, kSensorFields, 2);
```

В скрипте:

```js
$u0 = $sensor.value;
$sensor.value = 42;
$f0 = $sensor.temperature;
```

Поля и доступ задаются в `src/data/DataSchema.h`. После изменения:

```bash
cd vue
npm run data-schema
```

`$info.date` — writable `uint32`; остальные поля `$info` read-only.

### 10. Переопределить пин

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

| Поле | Значение |
|---|---|
| `id` | человекочитаемое имя |
| `gpio` | номер GPIO |
| `mode` | `input`, `input_pullup`, `output`, `output_open_drain`, `pwm`, `onewire`, `adc`, `dac` |
| `value` | начальное значение, необязательно |
| `interrupt` | `off`, `rising`, `falling`, `change` |
| `disabled` | `true/false` |
| `button` | `true/false`, включает обработку кнопки |

Важно:

- это **overrides** поверх штатной таблицы портов платы;
- применяются при старте **до** чтения `ConfigStore`;
- сохранённые на устройстве настройки портов имеют приоритет;
- если такого GPIO нет в таблице платы, override игнорируется;
- на ESP32-S3 зарезервированы/недоступны GPIO 19, 20 (фиксированный нативный USB OTG), 22–25 (нет GPIO), 26–37 (SPI flash + OPI PSRAM), 43, 44 (UART0/консоль): генератор всегда отклоняет их в `hardware.pins`, в `storage.sd` — при включённой SD (`storage.sd.enabled`), в `hardware.serial.rx/tx` — только при `features.serial`, в `usb.uartBridge` — только при `features.usb` (USB только на ESP32-S3);
- на ESP32-C6 зарезервированы/недоступны GPIO 12, 13 (USB Serial/JTAG), 14 (не выведен), 16, 17 (UART0/консоль), 24–30 (SPI flash), а также номера >30: генератор всегда отклоняет их в `hardware.pins`, в `storage.sd` — при включённой SD (`storage.sd.enabled`); `hardware.serial` на ESP32-C6 не поддерживается, `usb.uartBridge` не применяется (USB только на ESP32-S3); ADC1 только GPIO 0–6, DAC нет; GPIO8 — встроенный RGB-светодиод, GPIO9 — кнопка BOOT (на ESP32-C6-DevKitC-1), GPIO4/5/8/9/15 — strapping;
- режим `dac` доступен только на `esp32`/`pico32`; ADC на ESP32-S3 — GPIO 1–18, на ESP32-C6 — GPIO 0–6.

Если на устройстве уже сохранены порты, YAML-изменение может не проявиться. Тогда нужно сбросить конфигурацию портов или изменить их через UI.


### 10.1. Карта пинов, служебные интерфейсы и UART-каналы

Единый источник истины по пинам плат — `config/boards/*.yaml` (ESP8266,
ESP32/PICO32, ESP32-C3, ESP32-C6, ESP32-S3). Генератор `npm run board-pins` создаёт
`src/generated/boardPins.h`, `vue/src/generated/boardPins.ts` и
`github/docs/boards/pins.md`; карты задают доступные GPIO, возможности
(ADC/PWM/OneWire/UART/I2C), занятые пины и набор UART-контроллеров платы.
Форма GPIO фильтрует выбор пинов по карте и не предлагает зарезервированные.

Служебные назначения хранятся в той же таблице портов. `Port` занимает 23
байта; поле `debounce`. `PortsBlob` в `ConfigStore`
(`CONFIG_PORTS_VERSION` 5) хранит в чистом виде только сохраняемые поля
`PortConfig` — `gpio`, `value`, `mode`, `interrupt`, `list`, `disabled`,
`isButton`, `debounce`, `role`, `channel`, `owner` — без runtime-полей
(`command`, `isPressed`, `count`, `valueOld`, `pressStart`) и без частоты
I2C. `debounce`: `1` — антидребезг включён, `0` — выключен (по умолчанию
`1`); настраивается в GPIO для input с interrupt `CHANGE`; при `debounce = 0`
изменение обрабатывается на первом проходе основного цикла после прерывания,
при `1` — выборка изменения подтверждается через 20 мс тишины после последнего
фронта (окно перезапускается на каждом фронте). Старые
таблицы портов не читаются и не конвертируются: при отсутствующей, старой
(включая версию 4) или несовместимой версии конфига берутся дефолтные service
pins платы. `Modbus` (`CONFIG_MODBUS_VERSION` 6) и
`Serial` (`CONFIG_SERIAL_VERSION` 2) старые конфиги (v5/v1) не читают: при
несовпадении версии применяются дефолтные настройки и канал по умолчанию
(Serial — канал `2` из назначенных UART-каналов, иначе первый; Modbus — канал
`1`, иначе первый). Владельцев `serial`/`modbus` в портах нет: клиент UART
(serial/modbus) — runtime-понятие и в порте не хранится.

| Поле | Значения |
|---|---|
| `role` | `0` GPIO, `1` UART RX, `2` UART TX, `3` UART DE, `4` I2C SDA, `5` I2C SCL |
| `channel` | UART-контроллер (`1`, `2`), I2C `0`; управляющие пины USB-моста — канал `1` |
| `owner` | `0` free (свободный GPIO / общий UART-канал), `3` usb bridge, `4` i2c |

В разделе GPIO есть блок «Служебные интерфейсы»:

- I2C: выбор только пинов SDA и SCL; частота (`100/400/1000` кГц; пресеты формы
  берутся из `config/boards/*.yaml`, в текущих картах — 100 и 400 кГц)
  настраивается на странице I2C;
- UART-каналы: контроллер (`UART1`/`UART2`), RX/TX и опциональный DE; каналы
  общие (owner `0`), без привязки к модулю; RX и TX должны быть парой
  на разных пинах;
- страница Serial выбирает один из назначенных UART-каналов и хранит его в
  `SerialPort.channel`, RX/TX только для чтения; страница Modbus выбирает
  UART-канал, не занятый Serial, и хранит его в `Modbus.channel`, а
  `txPin`/`rxPin`/`dePin` синхронизируются из канала; два модуля не могут
  использовать один UART-канал;
- системный UART0 назначить нельзя; служебные пины переводятся в `PORT_NONE` и
  отключаются для обычного GPIO;
- доступные UART-контроллеры: ESP32 — UART1/UART2, ESP32-C3 и ESP32-C6 — только
  UART1 (UART2 нет), ESP32-S3 — UART1/UART2, ESP8266 — только UART1 TX-only (не
  подходит для пары RX/TX);
- пины `usb.uartBridge` при включённом USB заняты владельцем `usb_bridge` (`3`)
  и показываются в GPIO только для чтения; на ESP32-S3 GPIO19/20 фиксированно
  отведены под нативный USB OTG и всегда зарезервированы;
- изменения сохраняются вместе с конфигурацией портов: `CMD.CHANGE` правит
  черновик, `CMD.SAVE` валидирует и сохраняет его, после успешной записи
  устройство само перезагружается и применяет настройки (частота I2C — сразу).

### 11. Меню, страницы, dashboard, языки

```yaml
web:
  menu:
    auto: true
    extra:
      - name: menu.custom
        icon: star
        path: /custom/
  pages:
    gpio: true
    settings: true
    storage: true
    usb: false
  dashboard:
    cards:
      - button
      - date
      - dimmer
      - info
      - input
      - list
      - chart
  locales:
    - ru
    - en
```

Что происходит:

- `menu.auto: true` собирает базовое меню из включённых модулей;
- `menu.extra` добавляет свои пункты;
- `pages` управляет базовыми service-страницами;
- `dashboard.cards` задаёт доступные типы карточек;
- выключенные типы карточек вырезаются из `default.json`;
- `locales` задаёт языки.

Сами экземпляры dashboard-карточек остаются в `vue/json/dashboard.json`. YAML управляет только доступными типами.

### 12. Что генерируется и что нельзя править руками

После `npm run config` появляются/обновляются:

```text
src/generated/vuespConfig.h
src/generated/moduleLifecycle.h
src/generated/scriptManifest.h
src/generated/scriptEventsText.h
src/generated/gpioConfig.h
src/generated/protocol.modules.h
src/generated/boardPins.h
config/modules.generated.json
config/project.resolved.json
platformio.generated.ini
vue/src/generated/vuespConfig.ts
vue/src/generated/boardPins.ts
vue/src/generated/modules.ts
vue/src/generated/servicePages.ts
vue/src/generated/dashboardCards.ts
vue/src/generated/dashboardTypes.json
vue/src/generated/pages.json
vue/src/generated/localeSections.json
vue/json/menu.json
vuesp.config.schema.json
github/docs/boards/pins.md   # npm run board-pins
```

Эти файлы **не редактируются вручную**. Их перезапишет генератор.

Менять нужно только:

```text
vuesp.config.yaml
config/modules/*.yaml        # если добавляешь новый модуль
config/boards/*.yaml         # карта пинов платы
config/modbus/map.yaml       # карта Modbus slave/system
vue/json/dashboard.json      # контент карточек
vue/json/locales/*.json      # тексты локалей
```

### 13. Быстрая шпаргалка

| Хочу | Меняю | Запускаю |
|---|---|---|
| Другую плату | `project.board` | `npm run config`, `pio run` |
| Другой IP | `network.wifi.ip` | `npm run config`, `pio run` |
| Выключить Modbus | `features.modbus: false` | `npm run config`, `npm run build-web`, `pio run` |
| Включить I2C | `features.i2c: true` + пины SDA/SCL в GPIO, частота на странице I2C | `npm run config`, `npm run build-web`, `pio run` |
| Назначить UART-канал | блок «Служебные интерфейсы» на странице GPIO (контроллер, RX/TX, DE) | сохранение портов + перезагрузка |
| Изменить карту пинов платы | `config/boards/*.yaml` | `npm run board-pins`, `npm run board-pins:check` |
| Изменить карту Modbus | `config/modbus/map.yaml` | `npm run config`, `npm run build-web`, `pio run` |
| Включить USB OTG на ESP32-S3 | `project.board: esp32-s3`, `features.usb: true`, `web.pages.usb: true`, `usb.uartBridge` | `npm run config`, `npm run build-web`, `pio run`, `pio run -t buildfs` |
| Включить Zigbee на ESP32-C6 | `project.board: esp32-c6`, `features.zigbee: true` | `npm run config`, `npm run build-web`, `pio run`, `pio run -t buildfs` |
| Включить Ethernet | `features.ethernet`, `hardware.ethernet`, `network.ethernet` | `npm run config`, `npm run build-web`, `pio run` |
| Добавить событие | `script.events` | `npm run config`, `npm run build-web` |
| Добавить функцию | `script.functions` | `npm run config`, `npm run build-web` |
| Изменить лимит кэша | `script.cacheSlots` | `npm run config`, `pio run` |
| Переопределить пин | `hardware.pins` | `npm run config`, `pio run` |
| Добавить пункт меню | `web.menu.extra` | `npm run config`, `npm run build-web` |
| Убрать тип карточки | `web.dashboard.cards` | `npm run config`, `npm run build-web` |
| Посмотреть итоговый конфиг | — | `npm run config:preview` |

### 14. Частые ошибки

**Изменил YAML, а ничего не поменялось.**
Нужно запустить `cd vue && npm run config`. `pio run` сам YAML не читает.

**`config:check` говорит, что файлы устарели.**
Запусти `npm run config`.

**Modbus не включается на ESP8266 и ESP32-C6.**
Это запрещено. Выбери `esp32`, `pico32`, `esp32-c3-devkitm-1` или `esp32-s3`.

**Ethernet не включается на ESP8266/ESP32-C3/ESP32-C6/ESP32-S3.**
Это запрещено: нужен ESP32 или PICO32 с RMII PHY и явные `mdc`/`mdio` в
`hardware.ethernet`.

**Serial не включается на ESP8266/ESP32-C3/ESP32-C6.**
Модуль доступен только на `esp32`/`pico32`/`esp32-s3`; нужны
`hardware.serial.rx/tx` для стартового канала (по умолчанию UART2). На
ESP8266 есть только TX-only UART1, на ESP32-C3 и ESP32-C6 нет UART2.

**I2C не работает после смены пинов или частоты.**
Пины SDA/SCL задаются в разделе GPIO («Служебные интерфейсы»), частота — на
странице I2C (хранится в `ConfigStore` под ключом `i2c`, `CONFIG_I2C_VERSION` 1;
частота применяется сразу, пины — после сохранения портов и автоматической
перезагрузки устройства).
Нужна пара разных двунаправленных пинов, поддерживаемых картой платы. Допустимые
частоты — 100/400/1000 кГц.

**USB OTG не включается на ESP8266/ESP32/ESP32-C3/ESP32-C6.**
Модуль `usb` доступен только на `esp32-s3`. Для сборки нужен
`project.board: esp32-s3`, сгенерированные OTG-флаги (`ARDUINO_USB_MODE=0` и
`CDC/MSC/DFU_ON_BOOT=0`) и сгенерированный `usb_unflags` с
`-DARDUINO_USB_MODE=1` в `build_unflags` env.

**Zigbee не включается на других платах.**
Модуль `zigbee` доступен только на `esp32-c6`; `features.zigbee: true` на
другой плате — ошибка генерации. Смена роли требует повторного сопряжения, а
`CMD.RESTORE`/`zigbeeReset` отключает устройство от сети (хаб удаляет старый TC
link key).

**Пин не применился.**
Скорее всего, на устройстве уже сохранены порты в `ConfigStore`. Сохранённые настройки имеют приоритет. Сбрось порты или измени их через UI. Служебные
назначения (I2C, UART-каналы, USB-мост) также сохраняются с портами и
применяются после перезагрузки.

**Страница выключенного модуля всё ещё открывается.**
Для верхнеуровневых страниц (`/script/`, `/dashboard/`) route исключается. Для service-страниц (`/device/modbus/`, `/device/serial/`) показывается `pageNotFound`.

**Изменил generated-файл, и изменения пропали.**
Так и должно быть. Правь `vuesp.config.yaml` и запускай `npm run config`.

### 15. Скрипты: сохранение и запуск

- **Save** сохраняет только активный скрипт в `/scripts/<name>.bc`; остальные
  файлы скриптов не затрагиваются. Файл VSF3 хранит байткод и исходник:
  при загрузке студия показывает сохранённый UTF-8 с комментариями и
  исходным форматированием, без декомпиляции.
- Несохранённые изменения видны по янтарной левой точке вкладки; статус
  вкладки доступен по наведению мыши. В шапке статусы скрипта не дублируются.
- При переключении вкладки, reload, создании нового скрипта или загрузке
  примера с несохранёнными изменениями открывается диалог «Внимание» с
  выбором «Сохранить» или «Не сохранять».
- Кнопка **Save** неактивна, если изменений нет.
- В тулбаре доступны **Import** (`.js`, `.txt`, `.vjs`) и **Download**
  (экспорт текущего исходника в `.js`). Рядом с деталями есть иконка-ссылка
  на `https://docs.vuesp.ru/vuesp/scripts/`.
- Если нажать play на вкладке с несохранёнными изменениями, студия сначала
  сохранит скрипт и затем запустит его.
- Состояния вкладки: `Running` — VM реально выполняет скрипт, `Loaded` —
  скрипт в кэше и ждёт событий, `Completed` — короткий зелёный индикатор после
  успешного запуска мгновенного скрипта.
- После завершения скрипта прошивка сама отправляет `ScriptStatus` по
  WebSocket (`requestId = 0`), поэтому кнопка play/stop и цвет вкладки
  обновляются без ручного refresh.
- Логи по умолчанию свёрнуты. Если панель закрыта и приходит новый лог,
  иконка `Logs` становится циановой и коротко дёргается; при открытии панели
  индикатор сбрасывается.
- Количество сохранённых скриптов и число слотов кэша показывается в
  метриках настроек. Значения берутся из `/api/vm/capabilities`, fallback — из
  `script.maxSavedScripts` и `script.cacheSlots` в YAML.
- Максимальная длина имени скрипта — 15 символов; вкладки сохраняют
  гибкую ширину, а тулбар использует фиксированную, чтобы заголовок не «прыгал».
- Переменные `$u/$i/$f/$s/$a` локальны для загруженного скрипта; одинаковые
  имена в разных скриптах — разные переменные. `$p` остаются общими.
- Глобальные `$vars.uN/iN/fN/sN` доступны всем скриптам и веб-панели (RAM, без
  сохранения между перезагрузками, структура `Vars` и WebSocket `KEY_VARS`).
- Память под локальные переменные ограничена `script.varPoolBytes` (по
  умолчанию 3072 B, минимум 2048 B).
- `wait()` по умолчанию считает миллисекунды (`wait(1000)`); единица — второй
  строковый аргумент (`wait(2, 's')`, `wait(500, 'ms')`, `wait(5, 'm')`,
  `wait(1, 'h')`), значение — целое `0..0xffffffff`; старый суффикс без кавычек
  не принимается.
- Компоненты студии скриптов (`ScriptStudio*`, диалоги) и Modbus
  (`Modbus*`) лежат в `vuesp-components@7`; приложение содержит только
  состояние, WebSocket и бизнес-логику.
- Перед обновлением прошивки или файловой системы студия предупреждает:
  сохраните скрипты через **Download**, иначе при обновлении LittleFS они
  могут быть потеряны.


### 15.1. Скрипты по умолчанию

Исходники лежат в `scripts/defaults/*.js`. Сборка файлов:

```bash
cd vue
npm run default-scripts
```

Генератор компилирует скрипты и пишет VSF3-файлы `data/scripts/*.bc`
(один файл на скрипт, включая `boot`) и манифест
`scripts/defaults/files.generated.json`. Каталог `data/` попадает в образ
LittleFS (`buildfs`), поэтому прошивка и файловая система должны
устанавливаться вместе — обновление FS затирает пользовательские скрипты,
экспортируйте исходники заранее. Удалённый `boot` не восстанавливается
автоматически. `boot` запускается автоматически; он загружает
`gpio_events` с обработчиками `btn_c/btn_l/btn_r`, а `gpio_demo` можно
запустить вручную из студии. В примерах используется GPIO13; замените его
на выходной GPIO своей платы.

Лимит исходника — 2048 байт UTF-8; лимит контейнера байткода задаётся
отдельно (по умолчанию 512 байт).

### 16. Границы текущей версии

Пока не реализовано:

- web-конструктор с формой и preview;
- чтение `config/modules/*.yaml` внешним `vuesp-create`;
- полная генерация `platformio.ini`;
- генерация экземпляров `dashboard.json`;
- таблица портов `ports[]` в `src/gpio/gpioPorts.cpp` синхронизируется с `config/boards/*.yaml` вручную: генерации `ports[]` пока нет, `boardPins` используется для фильтрации и валидации.

## 1. Зафиксированные решения

| Решение | Значение |
|---|---|
| Формат пользовательского файла | YAML |
| Объём | все пользовательские настройки проекта |
| Расположение | корень репозитория |
| Generated-файлы | генерируются, вручную не редактируются |
| Режим конструктора | конфигурирует текущий шаблон |

## 2. Цели

1. Один понятный вход для пользователя: `vuesp.config.yaml`.
2. Один источник истины для прошивки, веба, документации и конструктора.
3. Валидация до сборки: диапазоны, зависимости, конфликты пинов, стабильные id.
4. Управление веб-частью: включение/выключение модулей, страниц, пунктов меню, dashboard-карточек и локалей.
5. Основа для веб-конструктора: машиночитаемая схема, каталог модулей и компонентов, preview изменений.
6. Воспроизводимость: одинаковый YAML даёт одинаковые generated-файлы и сборку.
7. Совместимость с текущим шаблоном и device-проектами.

## 3. Границы

### Входит в YAML

- плата, профиль сборки, имя проекта;
- включённые модули;
- пины и шины;
- сетевые дефолты, auth, discovery;
- уровень логов;
- лимиты скриптового движка;
- события и внешние функции скриптов;
- состав web UI: страницы, меню, dashboard-карточки, локали;
- флаги и параметры модулей.

### Не входит в YAML

- wire-структуры и id сообщений из `src/const/protocol.h`;
- размеры массивов внутри wire-структур;
- секреты и реальные IP устройства (только дефолты);
- тексты локалей и содержимое dashboard как контент;
- код Vue-компонентов и C++-модулей;
- SDK- и board-константы.

`protocol.h` остаётся ручным контрактом. Его enum'ы и struct-метаданные могут экспортироваться в TypeScript, но не редактируются из конструктора.

## 4. Термины

- **Модуль** — функциональный блок: `script`, `i2c`, `modbus`, `serial`, `usb`, `zigbee`, `discovery`, `dashboard`, `ethernet`, `storage`.
- **Страница** — route и Vue-страница.
- **Service page** — страница внутри `/device/:page`, например `settings`, `gpio`, `modbus`.
- **Компонент** — элемент каталога: dashboard-карточка, service-блок, widget.
- **Экземпляр** — выбранный пользователем компонент с настройками.
- **Generated** — файл, который создаётся генератором и не редактируется вручную.

## 5. Файлы и каталоги

```text
vuesp.config.yaml              # единственный пользовательский файл
vuesp.config.schema.json       # генерируемая JSON Schema
config/
  boards/
    esp8266.yaml               # карта пинов платы
    esp32.yaml
    esp32-c3.yaml
    esp32-c6.yaml
    esp32-s3.yaml
  modules/
    script.yaml                # дескриптор модуля
    i2c.yaml
    modbus.yaml
    serial.yaml
    usb.yaml
    zigbee.yaml
    discovery.yaml
    dashboard.yaml
config/modules.generated.json  # каталог модулей для конструктора
config/project.resolved.json   # разрешённый проект для preview
platformio.generated.ini       # default_envs и build_src_filter
scripts/
  generators/
    config.mjs                 # CLI: YAML + modules -> generated; --check/--preview
    config/                    # load, normalize, validate, resolve, render, output
src/
  generated/
    vuespConfig.h              # флаги, дефолты, лимиты
    moduleLifecycle.h          # lifecycle-хуки модулей (setup/loop/time)
    scriptManifest.h           # события, функции, лимиты VM
    scriptEventsText.h         # каталог событий для events.list
    gpioConfig.h               # overrides пинов из hardware.pins
    boardPins.h                # карты пинов плат
vue/
  src/generated/
    vuespConfig.ts
    boardPins.ts               # карты пинов и фильтрация для веба
    modules.ts
    servicePages.ts
    dashboardCards.ts
    pages.json                 # список страниц для Vite exclude
    localeSections.json        # какие секции локалей выключены
    dashboardTypes.json        # разрешённые типы dashboard-карточек
    routes.ts                  # (план) если уйдём от auto-routes
  json/
    menu.json                  # генерируется из YAML
    # dashboard.json пока остаётся ручным; генерация instances — позже
```

`src/const/protocol.h`, `src/const/protocol.generated.h`, `vue/src/generated/protocol.ts` остаются как есть.

## 6. `vuesp.config.yaml`

### 6.1. Пример

```yaml
# yaml-language-server: $schema=./vuesp.config.schema.json
version: 1

project:
  name: my-device
  board: esp8266
  buildProfile: standard
  firmwareVersion: "7.3.0"
  deviceName: "vuesp.device"

features:
  script: true
  i2c: true
  modbus: false
  serial: false
  usb: false        # только ESP32-S3
  zigbee: false     # только ESP32-C6
  discovery: true
  dashboard: true
  ethernet: false  # только ESP32/pico32 с RMII PHY

usb:
  uartBridge:      # пины USB-UART моста
    tx: 17
    rx: 18
    en: 4
    boot: 5

hardware:
  pins:
    - id: led
      gpio: 13
      mode: output
  ethernet:          # нужно при features.ethernet: true
    phy: LAN8720
    addr: 0
    mdc: 23
    mdio: 18
    power: -1
    clock: gpio17_out
  serial:            # нужно при features.serial: true
    rx: 16
    tx: 17
  buses:
    modbus:
      tx: 17
      rx: 16
      de: -1

network:
  wifi:
    dhcp: true
    ip: 192.168.1.12
    subnet: 255.255.255.0
    gateway: 192.168.1.1
    dns: 8.8.8.8
    ssid: ""
    password: ""
  ethernet:
    enabled: true
    dhcp: true
    ip: 192.168.1.13
    subnet: 255.255.255.0
    gateway: 192.168.1.1
    dns: 8.8.8.8
  auth:
    enabled: true
    login: admin
    password: admin
  discovery:
    enabled: true
    interval: 5
    port: 12345

logging:
  level: 2

script:
  cacheSlots: 6
  maxCodeBytes: 512
  stackSize: 64
  scratchBytes: 256
  maxEventParams: 4
  events:
    - id: 1
      name: btn
      args: [gpio, value]
      description: button edge
    - id: 6
      name: time
      args: [hours, minutes]
      description: device uptime clock
  functions:
    - id: 1
      name: fade
      minArgs: 3
      maxArgs: 3
      ret: int
      description: PWM fade

web:
  menu:
    auto: true
  pages:
    gpio: true
    settings: true
    storage: true
    usb: false
  dashboard:
    cards:
      - button
      - dimmer
      - info
      - chart
  locales:
    - ru
    - en
```

### 6.2. Типы секций

| Секция | Назначение |
|---|---|
| `version` | версия формата YAML |
| `project` | имя, плата, профиль, версия прошивки |
| `features` | включённые модули |
| `usb` | пины USB-UART моста (`uartBridge.tx/rx/en/boot`) |
| `hardware` | пины и шины |
| `network` | Wi-Fi, auth, discovery |
| `logging` | уровень логов |
| `script` | лимиты, события, функции |
| `web` | меню, страницы, dashboard, локали |

`project.board` валидируется, экспортируется в `VUESP_BOARD` и задаёт
`default_envs` в `platformio.generated.ini`. `project.firmwareVersion` и
`project.deviceName` попадают в generated `[common]` и в `DEF_DEVICE_*`.
Команда `pio run` без `-e` собирает выбранную плату; `pio run -e <env>`
по-прежнему переопределяет выбор.

`features` — основной переключатель модулей. Если модуль выключен, его страницы, меню, локали и компоненты не попадают в сборку, если пользователь явно не переопределил это в `web`.

`web.pages` управляет базовыми страницами (`gpio`, `settings`, `storage`) и видимостью service-страницы `usb` (она дополнительно требует `features.usb`). Остальные страницы модулей включаются и выключаются через `features`.

## 7. Схема модуля

Файл `config/modules/<id>.yaml`:

```yaml
id: modbus
version: 1

label:
  ru: Modbus RTU
  en: Modbus RTU
description:
  ru: Профиль, master/slave и регистры Modbus.
  en: Profile, master/slave and Modbus registers.

category: integration
default: false
removable: true

requires:
  board: [esp32, pico32, esp32-c3-devkitm-1, esp32-s3]

firmware:
  files:
    - src/modbus
  srcFilter:
    exclude:
      - modbus/*
  lifecycle:
    order: 30
    include: src/modbus/modbus.h
    first: setupFirstModbus
    setup: setupModbus
    loop: loopModbus
  protocol:
    # структуры протокола модуля; файл принадлежит только этому модулю
    file: src/modbus/protocol.h
    structs: [ModbusDevice, ModbusPoint, ModbusProfile, ModbusBank, ModbusRaw, Modbus]

web:
  servicePages:
    - modbus
  locales:
    - modbus
```

Макросы фич (`VUESP_<ID>`) генерируются из `features`; отдельного списка определений в дескрипторе модуля нет.

`firmware.protocol` — структуры протокола, которые объявляет модуль:

- `file` начинается с `src/` и существует; `structs` — непустой список имён;
- структуры лежат в каталоге модуля, одна структура — один владелец;
- генератор пишет `src/generated/protocol.modules.h` — по одному `#include` на включённый модуль, сортировка по `id`;
- `src/const/protocol.h` подключает этот файл внутри `#pragma pack(push, 1)`: сначала глобальные структуры, затем модульные по `id`;
- выключенный модуль не оставляет структур в `src/const/protocol.generated.h` и `vue/public/default.json`;
- `KEY_*` и enum-ы не фильтруются: пространство ключей — контракт маршрутизации.

host-сборка `data-schema` компилирует C++ с `-I src`, иначе `protocol.h` не находит сгенерированный модульный заголовок.

`firmware.lifecycle` описывает хуки жизненного цикла модуля:

- `order` — неотрицательный порядок вызова, уникальный в пределах hook/stage;
- `include` — путь или список путей `src/...` для `#include` в generated-заголовке;
- хуки `first`, `setup`, `loop`, `time` — имя C++-функции или список `{ call, stage }`;
- стадии: `first-before-device`/`first`, `setup-before-device`/`setup`/`setup-after-server`,
  `loop-before-server`/`loop`/`loop-after-wifi`, `time`; если `stage` не указан,
  используется стадия с именем хука (`first`, `setup`, `loop`, `time`).

Генератор пишет `src/generated/moduleLifecycle.h`; `main.cpp` вызывает сгенерированные stage-функции в фиксированных точках, каждый вызов обёрнут в `#if VUESP_<ID>`.

### 7.1. Поля модуля

| Поле | Обязательно | Назначение |
|---|---|---|
| `id` | да | стабильный kebab-case id |
| `version` | да | версия дескриптора |
| `label` | да | названия для UI |
| `description` | нет | описание для UI |
| `category` | да | `firmware`, `web`, `integration`, `example` |
| `default` | да | включать по умолчанию |
| `removable` | да | можно ли отключить модуль |
| `requires` | нет | `board`, `features` — ограничения по плате и другим модулям |
| `conflicts.features` | нет | несовместимые модули |
| `firmware` | нет | `files`, `srcFilter.exclude`, `protocol`, `lifecycle` |
| `web` | нет | `pages`, `servicePages`, `locales` |
| `script` | нет | `events`, `functions` для скриптового API модуля |
| `schema` | нет | зарезервировано, не используется |

### 7.2. Правила

- `id` не меняется после публикации.
- Модуль не удаляет файлы и не патчит чужие файлы.
- Пути в `firmware.files` и `firmware.lifecycle.include` проверяются генератором.
- `firmware.lifecycle` требует хотя бы один хук из `first`/`setup`/`loop`/`time`.
- Если модуль выключен, его `firmware` и `web` не применяются.
- `web.servicePages` — id сервисных страниц.
- `requires.features`/`conflicts.features` ссылаются на существующие модули.

### 7.3. Скриптовые ресурсы модуля

Если модуль даёт функции или события скриптам, они описываются в `script`:

```yaml
script:
  events:
    - id: 20
      name: modbus_read
      args: [address, count, fc]
      description: bank read / master poll update
  functions:
    - id: 9
      name: mbRead
      minArgs: 2
      maxArgs: 3
      ret: any
      description: read bank or system register
```

Генератор добавляет их в `scriptManifest.h`/`scriptManifest.ts` только когда модуль включён.

Рядом с дескриптором можно положить папку ресурсов:

```text
config/modules/modbus.yaml
config/modules/modbus/
  constants.json
  suggestions.json
  examples/
    manifest.yaml
    slave_bank.js
```

- `constants.json` — константы `DEF_*` и `args` для подсказок редактора;
- `suggestions.json` — дополнительные подсказки студии;
- `examples/manifest.yaml` — стартовые примеры:

```yaml
examples:
  - file: slave_bank.js
    name: modbus_slave
    default: true
    order: 10
```

- `default: true` — пример попадает в `data/scripts/` образа LittleFS;
- `default: false` — только в репозитории/для будущей студии;
- примеры не запускаются автоматически;
- если модуль выключен, его примеры, константы и подсказки не попадают в сборку;
- если у модуля есть `script`/константы/подсказки, но нет папки `examples`, генератор выдаёт предупреждение.

Старые примеры, уже сохранённые на устройстве, не удаляются при выключении модуля — они исчезнут только после перезаписи файловой системы.

## 8. Dashboard-карточки

Список доступных dashboard-карточек задан встроенным `DASHBOARD_COMPONENTS` в `scripts/generators/config/constants.mjs`. Пользователь выбирает нужные `id` в `web.dashboard.cards`:

```yaml
web:
  dashboard:
    cards:
      - button
      - chart
```

Генератор проверяет `id` по встроенному списку и пишет `dashboardCards.ts` и `dashboardTypes.json`. Сам `dashboard.json` с экземплярами остаётся ручным; его генерация — следующий этап. Отдельного каталога `config/components` нет.

## 9. Генерация

### 9.1. Пайплайн

```text
vuesp.config.yaml
config/modules/*.yaml
        │
        ▼
scripts/generators/config.mjs (scripts/generators/config/*)
        │
        ├── src/generated/vuespConfig.h
        ├── src/generated/moduleLifecycle.h
        ├── src/generated/scriptManifest.h
        ├── src/generated/scriptEventsText.h
        ├── src/generated/gpioConfig.h
        ├── src/generated/protocol.modules.h
        ├── vue/src/generated/vuespConfig.ts
        ├── vue/src/generated/modules.ts
        ├── vue/src/generated/servicePages.ts
        ├── vue/src/generated/dashboardCards.ts
        ├── vue/src/generated/pages.json
        ├── vue/src/generated/localeSections.json
        ├── vue/src/generated/dashboardTypes.json
        ├── vue/json/menu.json
        ├── config/modules.generated.json
        ├── config/project.resolved.json
        ├── platformio.generated.ini
        └── vuesp.config.schema.json
```

CLI поддерживает `--check` (сверка без записи), `--preview` (печать resolved JSON без записи) и `VUESP_CONFIG_ROOT` (подмена корня проекта для фикстур/тестов).

`vuesp.config.schema.json` строится из `vuesp.config.yaml` и дескрипторов `config/modules/*.yaml`. Он же используется редактором YAML и будущим конструктором.

### 9.2. C++

`src/generated/vuespConfig.h` содержит:

- `VUESP_*` feature flags;
- board id;
- сетевые дефолты;
- уровень логов;
- лимиты VM, если модуль `script` включён;
- стабильные id событий и функций, если они вынесены в YAML.

Правило: generated-заголовок использует `#ifndef`, чтобы `build_flags` могли переопределить значение для CI или отладочной сборки.

`src/const/define.h` и `src/const/features.h` включают generated-заголовок; значения берутся из него, а `build_flags` могут переопределить их.

### 9.3. Web

`vue/src/generated/vuespConfig.ts` — типизированный снимок YAML для UI.

`vue/src/generated/modules.ts` — список включённых модулей и их вклад в меню.

`vue/src/generated/servicePages.ts` — только включённые service-страницы.

`vue/src/generated/dashboardCards.ts` — только выбранные dashboard-карточки.

`vue/src/generated/pages.json` — список отключённых страниц для `unplugin-vue-router`:

```ts
VueRouter({
  routesFolder: 'src/pages',
  exclude: disabledPages.map((page) => `src/pages/${page}/**`),
})
```

`vue/json/menu.json` затем мержится в `public/default.json` существующим `protocol-and-json.js`. Dashboard пока остаётся ручным; его генерация — фаза 2.

### 9.4. Что коммитим

Рекомендация: generated-файлы коммитить, как сейчас `protocol.generated.h` и `protocol.ts`.

Причины:

- свежий клон собирается без обязательного шага генерации;
- diff показывает, что изменилось;
- CI может запускать `npm run config:check`.

Если generated-файлы решено не коммитить, `prebuild` обязан запускать генератор, а CI — `--check` после генерации.

### 9.5. Как данные YAML попадают в компоненты

Слои:

1. `vuesp.config.yaml` — единственный источник пользовательских настроек.
2. `vue/src/generated/vuespConfig.ts`, `modules.ts`, `scriptManifest.ts` —
   типизированный build-time снимок YAML.
3. `useProjectConfig()` — единая точка доступа для Vue-кода:
   `features`, `project`, `web`, `script`, `menu`, `pages`, лимиты.
4. Runtime-значения устройства (`/api/vm/capabilities`, `/api/vm/list`) имеют
   приоритет там, где пересекаются с build-time: например,
   `manifest.maxScripts` важнее `SCRIPT_LIMITS.maxSavedScripts`.
5. Презентационные компоненты получают значения через props от страницы,
   а не импортируют YAML/генератор напрямую.

Пример: страница скриптов берёт `maxScripts` из capabilities или YAML и
передаёт его в `ScriptStudioTabs` как prop. Новых полей в бинарный протокол
для этого не добавляется.

Не используем `vite define` для структурированного конфига: он плохо
типизируется и не даёт нормального дерева значений. `define` остаётся только
для простых build-констант вроде версии приложения.

## 10. Композиция web

### 10.1. Страницы и routes

- Включённые страницы попадают в `pages.json`.
- Отключённые страницы исключаются из `unplugin-vue-router`.
- Файлы страниц не удаляются.
- Для полностью управляемых routes предусмотрен будущий переход на generated `routes.ts`; на первом этапе достаточно `exclude`.

### 10.2. Service pages

`device/[page].vue` больше не импортирует все сервисы. Он использует `servicePages.ts`:

```ts
export const SERVICE_PAGES = {
  settings: ServiceSettings,
  gpio: ServiceGPIO,
};
```

Выключенный модуль не попадает в реестр и не попадает в бандл.

### 10.3. Меню

Меню собирается из:

- базовых пунктов (`home`, `settings`, `storage`, `gpio`);
- вкладов включённых модулей (`dashboard`, `script`, `i2c`, `serial`, `usb`, `zigbee`);
- `web.menu.extra` из YAML.

Дубли путей и имён — ошибка генерации. Modbus — service page, не пункт меню.

### 10.4. Dashboard

- `web.dashboard.cards` задаёт доступные типы карточек.
- Генератор собирает `dashboardCards.ts` и `dashboardTypes.json`.
- `dashboard.json` с экземплярами остаётся контентным файлом, но
  `protocol-and-json.js` вырезает из него карточки выключенных типов.
- `id` вне встроенного списка `DASHBOARD_COMPONENTS` — ошибка.
- Runtime-редактирование dashboard остаётся возможным; YAML задаёт доступный набор.

### 10.5. Локали

Генератор пишет `vue/src/generated/localeSections.json` со списком секций,
которые нужно выключить. `protocol-and-json.js` удаляет их из `default.json`.

Сейчас выключаются:

- `script` и `scriptStudio` при `features.script: false`;
- `serial` при `features.serial: false`;
- `modbus` при `features.modbus: false`;
- `usb` при `features.usb: false`;
- `zigbee` при `features.zigbee: false`.

Базовые секции (`menu`, `homePage`, `common` и т.п.) остаются всегда.

### 10.6. Добавление нового компонента

Scaffold — нереализованный будущий сценарий: сейчас каталога `src/modules` и scaffold нет. Планируемый вид:

```text
config/modules/my-widget.yaml
src/modules/my-widget/MyWidget.vue
src/modules/my-widget/index.ts
```

После этого `my-widget: true` в YAML включал бы компонент. Scaffold — отдельный сценарий конструктора.

## 11. Композиция firmware

### 11.1. Флаги

`vuespConfig.h` задаёт `VUESP_*`-флаги, которые используют существующие `#if` в `main.cpp`, `webserver.cpp`, `gpio.cpp` и других файлах.

### 11.2. Файлы

Для выключенных модулей предусмотрены два режима:

- **Обычная сборка:** файлы остаются, каталог исключается через
  `build_src_filter`, а код закрыт `#if VUESP_*`.
- **Prune/export:** файлы выключенных модулей физически удаляются из
  экспортируемого проекта. Пока не реализовано.

`platformio.generated.ini` содержит `build_src_filter`, который исключает
каталоги выключенных модулей. Сейчас это работает для `script`, `i2c`, `modbus`,
`discovery`, `serial`, `usb` и `zigbee`: `runner/*`, `i2c/*`, `modbus/*`,
`discovery/*`, `serial/*`, `usb/*` и `zigbee/*` не компилируются, а
соответствующие include/вызовы закрыты `#if VUESP_*`. Веб-частью (service-страницы,
меню и локали) дополнительно управляют `i2c`, `modbus`, `serial`, `usb` и
`zigbee`; `dashboard` не имеет firmware-файлов.

### 11.3. Скриптовый манифест

Если `script` включён, `src/generated/scriptManifest.h` собирается из
`script.events`, `script.functions` и лимитов.

Если `script` выключен:

- `src/runner` исключается из `build_src_filter`;
- generated `scriptManifest.h` может оставаться на диске, но не компилируется;
- веб-страница, меню и локали скриптов выключаются генератором.

### 11.4. Пины

`hardware.pins` — это overrides поверх штатной таблицы портов платы, а не
полная замена таблицы. Они применяются при старте до чтения `ConfigStore`:
сохранённые на устройстве настройки портов имеют приоритет.

Поля: `id`, `gpio`, `mode`, `value`, `interrupt`, `disabled`, `button`.
Если GPIO нет в таблице платы, override игнорируется.

Для ESP32-S3 зарезервированные GPIO 19, 20, 22–25, 26–37, 43 и 44 отклоняются
генератором всегда в `hardware.pins`, в `storage.sd` — при включённой SD
(`storage.sd.enabled`), в `hardware.serial.rx/tx` — только при `features.serial`,
в `usb.uartBridge` — только при `features.usb` (подробнее — §10). Для ESP32-C6
отклоняются GPIO 12, 13, 14, 16, 17, 24–30 и номера >30 (аналогично:
`hardware.pins` всегда, `storage.sd` при включённой SD; `hardware.serial` на
ESP32-C6 не поддерживается, USB только на ESP32-S3); ADC на ESP32-C6 — GPIO 0–6.
`dac` поддерживается только на `esp32`/`pico32`.

## 12. Валидация

### 12.1. JSON Schema

`vuesp.config.schema.json` проверяет:

- типы и обязательные поля;
- enum-значения;
- диапазоны;
- неизвестные ключи.

### 12.2. Семантические проверки

- `features` ссылается на известные модули;
- обязательные поля module descriptors (`id`, `label`, `category`);
- зависимости и конфликты модулей;
- совместимость модуля с платой;
- зарезервированные GPIO ESP32-S3 и ESP32-C6 в `hardware.pins` (всегда), `storage.sd` (при включённой SD), `hardware.serial.rx/tx` (только при `features.serial`; serial не поддерживается на ESP32-C6), `usb.uartBridge` (только при `features.usb`; USB только на ESP32-S3) и Modbus-карте; ADC на ESP32-C6 — только GPIO 0–6, `dac` на ESP32-C6 запрещён;
- уникальность GPIO и конфликты назначения;
- `hardware.pins` не содержит повторяющихся GPIO;
- `cacheSlots * maxCodeBytes <= 12 КиБ`;
- `maxCodeBytes` ∈ `{256, 512, 1024}`;
- `cacheSlots` ∈ `[1, 15]`;
- уникальные id событий и функций;
- `params <= 4`;
- `minArgs <= maxArgs <= 5`;
- уникальные пути меню и routes;
- наличие файлов локалей; id карточек — по встроенному списку;
- generated-файлы актуальны (`--check`).

### 12.3. Уровни

- **error** — сборка невозможна;
- **warning** — сборка возможна, но есть риск;
- **info** — подсказка конструктору.

## 13. Конструктор

1. Читает `vuesp.config.schema.json`, `config/modules.generated.json` и
   `config/project.resolved.json` (или получает его через `npm run config:preview`).
2. Показывает дерево: плата → модули → страницы → компоненты → пины → лимиты.
3. Валидирует в реальном времени.
4. Показывает preview:
   - какие страницы и меню появятся;
   - какие страницы и карточки попадут в бандл;
   - какие C++-флаги изменятся;
   - какие generated-файлы обновятся;
   - оценка размера и RAM.
5. Пишет `vuesp.config.yaml`.
6. Запускает `npm run config` и сборку.
7. Отдаёт `.bin`, LittleFS или создаёт ветку/PR в текущем шаблоне.

Конструктор не пишет произвольный Vue/C++ код. Он выбирает модули и карточки из доступных списков. Для нового кода используется scaffold-сценарий.

## 14. Экспорт и prune

Обычная сборка не удаляет исходники. Не реализовано. Планируемый режим export/prune — для скачивания «обрезанного» проекта. Prune:

- удаляет файлы выключенных модулей;
- удаляет их routes, меню, локали и компоненты;
- оставляет `vuesp.config.yaml` и generated-файлы;
- формирует standalone-проект для сборки.

Prune — отдельный режим, не часть `build`.

## 15. Переход на config-архитектуру

### Фаза 1. Каркас

- `vuesp.config.yaml`;
- `scripts/generators/config.mjs` + `scripts/generators/config/` с режимом `--check`;
- `src/generated/vuespConfig.h`;
- `vue/src/generated/vuespConfig.ts`, `modules.ts`;
- перенос `define.h`, `features.h`, событий, функций и лимитов VM;
- меню и feature flags для web.

### Фаза 2. Web-композиция — реализовано

- `servicePages.ts`;
- `dashboardCards.ts`;
- `pages.json` + `exclude` в Vite;
- generated menu/dashboard;
- фильтрация локалей.

### Фаза 3. Модули прошивки — реализовано, кроме `vuesp-create`

- `config/modules/*.yaml` для `script`, `i2c`, `modbus`, `serial`, `usb`, `zigbee`, `discovery`, `dashboard`, `ethernet`, `storage`;
- `srcFilter`/prune;
- `#if VUESP_*` вокруг include и вызовов;
- `platformio.generated.ini` с `build_src_filter`;
- `vuesp-create` начинает читать module descriptors (следующий шаг).

### Фаза 4. Конструктор — schema/catalog/preview готовы, UI и сборка нет

- JSON Schema;
- каталог модулей; каталог компонентов не реализован;
- preview;
- сборка и выдача артефактов.

### Фаза 5. Экспорт — не реализовано

- prune;
- standalone ZIP;
- lock-файл версий шаблона.

## 16. Открытые вопросы

1. Генерируем ли `platformio.ini` целиком или только `default_envs`/`[common]`/`build_src_filter`?
2. Коммитим ли generated-файлы или генерируем перед каждой сборкой?
3. Когда переходим от `unplugin-vue-router` + `exclude` к generated `routes.ts`?
4. Нужен ли `vuesp.config.lock` для воспроизводимости версий шаблона и модулей?
5. Когда внешний `vuesp-create` начнёт читать `config/modules/*.yaml`?
6. Делаем ли отдельный export/prune для standalone-проекта?
