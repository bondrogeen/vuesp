# Proposal

## Why

The December 2026 architecture reviews of the web UI and firmware found
accumulated structural debt rather than missing features: a duplicated
bytecode compiler (about 5000 lines under `vue/src/lib/script/`, already
replaced in the app by `vuesp-components/script/core`), a CI frontend job that
runs `npm install` and only a subset of the available `*:check` gates, a
scattered WebSocket layer, dead code, hand-written `g++` command lines for the
C++ tests, monolithic translation units (`BytecodeVM.cpp` 1921 lines,
`src/modbus/modbus.cpp` 1131, `src/webserver/webserver.cpp` 582), ad-hoc
logging, and `String`-built JSON on the ESP8266 heap. The debt slows reviews,
hides regressions and risks heap fragmentation on the smallest target.

The refactor changes structure, not behavior: the wire protocol, bytecode
container and opcodes, `protocol.h` layout, enum values, `ConfigStore` format
and the public HTTP/WebSocket contract stay byte-identical.

## What Changes

- **Bytecode compiler unification** — remove the local copy in
  `vue/src/lib/script/*`; `npm run test:script` and
  `scripts/generators/bytecode-vectors.mjs` consume
  `vuesp-components/script/core`, which becomes the single TypeScript source.
- **Complete CI** — `npm ci` in the frontend job, and the job runs
  `config:check`, `manifest:check`, `default-scripts:check`,
  `data-schema:check`, `bytecode:check`, `test:script` and `tests`, matching
  the local gate.
- **Test build system** — add `src/tests/Makefile` for `test_bytecode`,
  `test_bytecode_pack` and `test_data`; `npm run tests` and CI call `make`
  instead of duplicating `g++` lines.
- **Firmware structure** — break the `tasks` ↔ `webserver` include cycle via
  `ws.h`; move script Modbus handlers into `modbus_script.cpp` and bytecode
  HTTP handlers into `BytecodeHttp.cpp` (both behind `#if VUESP_SCRIPT`);
  introduce one logger in `src/utils/log.h`.
- **Dead code removal** — `CircularBuffer`, the orphan
  `useScriptStudioLogs.ts`, commented-out blocks, and an unused event.
- **Host tests** — Modbus codec/frame and `ConfigStore` tests (thin `File`
  interface so the store is testable off-device).
- **Web cleanup** — one WebSocket owner, storage types synced with the
  package, `console.log` noise removed, `tsconfig.strict.json` wired into
  checks.
- **Small fixes** — drop the credential-bearing `console.log`, replace
  `String`-built JSON with fixed buffers in hot paths, align `I*`/`T*` naming
  in `event.ts` / `queue.ts`.

## Capabilities

### New Capabilities

None. This is a pure refactor: no requirement in the existing specs changes,
so the change opts out of spec deltas with `skip_specs: true` in
`.openspec.yaml`.

### Modified Capabilities

None. Protocol frames, bytecode format/opcodes, `ConfigStore` layout, HTTP
routes and WebSocket messages keep their current requirements. The guarantees
in `bytecode-scriptrunner` remain valid because the compiler is still the same
package code, now imported instead of copied.

## Impact

- Web: `vue/src/lib/script/` removed, `vue/src/composables/script/`,
  `vue/src/stores/WebSocket*.ts`, `vue/src/assets/js/{event,queue}.ts`,
  `vue/package.json`, `vue/tsconfig.strict.json`.
- Firmware: `src/modbus/`, `src/webserver/`, `src/tasks/`,
  `src/runner/bytecode/`, new `src/utils/log.h`, new
  `src/modbus/modbus_script.cpp`, new `src/webserver/BytecodeHttp.cpp`,
  `src/libs/CircularBuffer.cpp`.
- Tests and generators: `src/tests/` (+ `Makefile`),
  `scripts/generators/bytecode-vectors.mjs`, `src/tests/fixtures/`.
- CI: `.github/workflows/ci.yml`.
- Dependency: `vuesp-components` (`script/core`) becomes the only source of
  the compiler; updating it is coordinated with the package repository.
- Documentation: synchronize with
  `../vuesp-workspace/docs/vuesp-v6-refactor.md`; record shared-contract
  decisions in `../vuesp-workspace/docs/decisions.md`.
