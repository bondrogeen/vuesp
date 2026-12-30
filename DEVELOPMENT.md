# Vuesp Development Guide

Complete guide for developing and contributing to the Vuesp project.

For creating a new device project, porting a board to the current template and
documenting hardware, see [CREATING_PROJECTS.md](./CREATING_PROJECTS.md).

## Prerequisites

- Node.js >= 22.18.0 and npm >= 10
- Python 3.8+
- PlatformIO Core
- Git

## Project Structure

```
vuesp/
├── vuesp.config.yaml       # single user-facing project configuration
├── config/
│   ├── boards/             # per-board pin maps (see config/boards/README.md)
│   └── modules/            # module descriptors and generated catalog
├── partitions/             # board partition tables (esp32-c6-16MB.csv)
├── src/                    # C++ firmware source
│   ├── const/              # constants and wire protocol
│   ├── generated/          # generated C++ config/manifests
│   └── *.cpp               # implementation files
├── vue/                    # Vue 3 web frontend
│   ├── src/
│   │   ├── pages/          # page components
│   │   ├── components/
│   │   ├── stores/         # Pinia state management
│   │   ├── composables/
│   │   ├── generated/      # generated web config/manifests
│   │   └── assets/
│   └── public/             # static assets (default.json)
├── data/
│   └── www/                # built web files (LittleFS)
├── firmware/               # compiled firmware binaries
├── platformio.ini          # PlatformIO shell
├── platformio.generated.ini # generated default env and build filter
└── vue/vite.config.ts      # Vite build configuration
```

## Frontend Development

### Setup

```bash
cd vue
npm install
```

### Project Configuration

Edit [`vuesp.config.yaml`](./vuesp.config.yaml), then regenerate:

```bash
npm run config
npm run config:check
npm run config:preview
```

`npm run dev` runs `config` automatically. Do not edit files under
`src/generated` or `vue/src/generated`; they are overwritten by the generator.
See [CONFIGURATION.md](./CONFIGURATION.md) for the full reference.

### Environment Configuration

Create `.env` file:

```bash
cp .env.example .env
```

Edit `.env` to set your device IP:

```env
VITE_IP=192.168.1.100
```

### Development Server

```bash
npm run dev
```

Access at http://localhost:3000/

### Code Quality

**TypeScript checking**:
```bash
npm run typecheck
```

**ESLint**:
```bash
npm run lint        # Show violations
npm run lint:fix    # Fix automatically
```

**Prettier formatting**:
```bash
npm run format
```

**Run all checks** (repo hygiene, generated files including `bytecode:check`, typecheck, lint):
```bash
npm run check
```

### Building

**Web only**:
```bash
npm run build-web    # wrapper for build:web:only
```

**Firmware only**:
```bash
npm run firmware     # wrapper for build:firmware:only
```

**Full build with firmware**:
```bash
npm run build        # scripts -> build:web:only -> build:firmware:only
```

**Resource report** (Flash, static RAM, LittleFS, Web gzip):
```bash
npm run resources:report
# or a specific PlatformIO environment
npm run resources:report -- --env esp32
```

### Screenshots

Screenshots for the README live in `github/images/screen`. Regenerate them
without a device:

```bash
npm run screen:install   # once: downloads the Playwright Chromium build
npm run screen           # all screens, dark theme, English UI
```

The command starts a mock device (binary WebSocket protocol + `/api/fs` endpoints),
starts Vite in `screen` mode and captures the main pages:

```bash
npm run screen -- dashboard gpio         # only selected screens
npm run screen -- --theme=light          # light theme
npm run screen -- --locale=ru            # Russian UI
npm run screen -- --width=1440 --height=900 --scale=2
npm run screen -- --out=/tmp/screens     # custom output directory
```

To capture the real device UI instead of the mock:

```bash
npm run screen -- --base-url=http://192.168.1.100
```

The mock data is generated from `public/default.json`, so run
`npm run config && npm run protocol` first if the project config or firmware
struct changed.

The same tool can capture screenshots for a device project. Run it from the
device's `vue/` directory and point `VUESP_SCREEN_ROOT` at that directory:

```bash
cd ../vuesp-devices/vuesp.cam/vue
VUESP_SCREEN_ROOT="$PWD" \
  node ../../../vuesp/vue/scripts/screen/capture.mjs --out=../github/images/screen
```

The mock reads the firmware version from the project's `vuesp.config.yaml`, so
the captured status panel matches the device version. For BMS projects it also
fills realistic voltage, cell, temperature and capacity values.

The mock can also be started standalone for UI work:

```bash
npm run screen:mock   # only the mock device
npm run dev:mock      # mock device + Vite dev server, no hardware needed
```

### Public demo

The site demo is a static build of this UI with a browser-side device mock:

```bash
npm run demo
```

The command regenerates `public/default.json` from `src/const/protocol.h` with
`vue/scripts/protocol-and-json.js`, builds
with `--mode demo`, and copies the result to
`../vuesp.ru/public/demo-app`. It reads the dashboard, scripts and firmware
version from the current repository, so rebuild the demo after changing the
firmware struct or dashboard.

## Backend Development

### PlatformIO Setup

```bash
# Do not run `pio project init --ide vscode` in an existing project:
# PlatformIO overwrites the root .gitignore with the VS Code template.
# The root .gitignore is protected by the CI check `npm run repo:check`;
# if it was overwritten, restore it from the `vuesp` repository.
pio run -e esp32 -t build
```

### Supported Platforms

- `esp32` - ESP32 (espressif32 7.0.1)
- `esp32-s3` - ESP32-S3-DevKitC-1 (espressif32 7.0.1, 16 MB flash, 8 MB OPI PSRAM)
- `esp32-c3-devkitm-1` - ESP32-C3-DevKitM-1 (espressif32 7.0.1)
- `esp32-c6` - ESP32-C6-DevKitC-1 (pioarduino 55.03.311, Arduino core 3.3.11 / ESP-IDF 5.5, 16 MB flash)
- `esp8266` - ESP8266 (espressif8266 4.2.1)
- `pico32` - ESP32-PICO (espressif32 7.0.1)

`esp32-c6` uses the pioarduino platform 55.03.311 with Arduino core 3.3.11 and
ESP-IDF 5.5; the other ESP32 environments (`esp32`, `pico32`, `esp32-s3`,
`esp32-c3-devkitm-1`) stay on espressif32 7.0.1 (Arduino core 2.0.17), and
`esp8266` uses espressif8266 4.2.1. It is the only board that supports the
`zigbee` module (`features.zigbee`: RGB light and analog ADC endpoints,
Router/End Device, Wi-Fi + Zigbee or Zigbee-only). Its partition table is
`partitions/esp32-c6-16MB.csv` (16 MB, `spiffs` at `0xBF0000`); flash
`firmware.bin` at `0x10000` to keep NVS with saved Wi-Fi/Zigbee settings.

### Building Firmware

```bash
# Build for specific platform
pio run -e esp32

# Build and upload to device
pio run -e esp32 -t upload

# Clean build
pio run -e esp32 -t clean
```

### Debugging

**Serial monitor**:
```bash
pio device monitor -p /dev/ttyUSB0 -b 115200
```

## WebSocket Protocol

Binary protocol over WebSocket at `/esp`:

- First byte: command/task ID
- Remaining bytes: struct data (defined in `src/const/protocol.h`)

### Message Flow

1. Client connects to `ws://device:80/esp`
2. Server sends device info (task ID = 1)
3. Client sends commands (struct-encoded binary)
4. Server responds with updated state

### Authentication

Optional HTTP Basic Auth:
- Control via `settings.authMode` in device
- Middleware applies to all HTTP routes if enabled

## Contributing

### Code Style

**Frontend**:
- Use TypeScript with strict mode
- Vue 3 Composition API
- Tailwind CSS for styling
- Prettier for formatting
- ESLint for linting

**Backend**:
- Use `strncpy()` instead of `strcpy()`
- Validate all inputs
- Use error codes in return values
- Avoid blocking I/O in main loop

### Before Submitting PR

1. Run `npm run check` in frontend
2. Verify TypeScript types: `npm run typecheck`
3. Test on actual device
4. Update documentation if needed

### Commit Message Convention

```
type(scope): description

[optional body]
[optional footer]
```

Types: `feat`, `fix`, `docs`, `style`, `refactor`, `test`, `chore`

Example:
```
feat(webserver): add authentication to update endpoint

- Implement isAuthenticated() helper
- Apply to /api/update, /api/fs, /recovery endpoints
- Respect settings.authMode flag
```

## Testing

### Frontend

```bash
# TypeScript check (no build)
npm run typecheck

# Script compiler tests
npm run test:script

# Build test
npm run build-web
```

### Backend

```bash
# C++ unit tests (make -C src/tests run)
npm run tests

# Compile for all platforms
for platform in esp32 esp32-s3 esp32-c3-devkitm-1 esp32-c6 esp8266 pico32; do
  pio run -e $platform -t build
done
```

## CI/CD Pipeline

GitHub Actions automatically:
- Runs `npm run check`, `npm run test:script` and builds the web UI on every push
- Builds firmware and LittleFS for all platforms and publishes resource reports
- Runs C++ unit tests with g++ and clang++
- Checks README/package.json/platformio.ini exist

See `.github/workflows/ci.yml` for configuration.

## Performance Tips

**Frontend**:
- Use computed properties instead of watchers when possible
- Lazy load pages with Vue Router
- Minimize WebSocket message frequency
- Use `@vueuse/core` composables for common patterns

**Backend**:
- Batch EEPROM commits to reduce writes
- Use async HTTP server for non-blocking I/O
- Limit WebSocket message sizes
- Implement proper task scheduling

## Troubleshooting

### WebSocket Won't Connect

1. Check `VITE_IP` is set to correct device IP
2. Verify device is on network: `ping 192.168.1.100`
3. Check browser console for specific error
4. Ensure device firmware is running and WiFi enabled

### Build Failures

```bash
# Clear build artifacts
rm -rf build data/www

# Reinstall dependencies
cd vue && rm -rf node_modules && npm install

# Verify PlatformIO
pio --version
pio system info
```

### TypeScript Errors

```bash
npm run typecheck
```

Check `tsconfig.app.json` for compiler options.

## Resources

- [Vue 3 Documentation](https://vuejs.org/)
- [PlatformIO Docs](https://docs.platformio.org/)
- [ESPAsyncWebServer](https://github.com/me-no-dev/ESPAsyncWebServer)
- [Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/)
- [Vite Documentation](https://vitejs.dev/)

## Getting Help

- Check existing GitHub issues
- Review code comments and documentation
- Check device serial output for firmware errors
- Run TypeScript checker for frontend issues
