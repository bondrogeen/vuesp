# Design

## Context

See `proposal.md` — Why. The web UI (`vue/`, Vue 3 + Vite) and the firmware
(`src/`, ESP8266/ESP32, cooperative `loop()`, `ESPAsyncWebServer`,
LittleFS) share two artifacts that must stay bit-compatible while the
internals move: the binary protocol and the bytecode container.

Constraints that shape every decision:

- **Frozen layouts.** `src/const/protocol.h` structure layout and the
  `KEY_*` / `CMD_*` enum values, `Settings`, `ModbusProfile`,
  `src/modbus/map.h` addresses, the `ConfigStore` record format and the
  bytecode opcodes in `src/runner/bytecode/opcodes.yaml` are not touched.
  The refactor may move code between files, never change what crosses the
  wire or lands in flash.
- The firmware targets ESP8266 with ~80 KB RAM and 4 MB flash, so every
  structural change must be checked for static RAM and flash growth.
- `vuesp-components` is consumed as a versioned package (`6.6.0`), and the
  web app already imports `vuesp-components/script/core`; only the tests and
  the fixture generator still use the local copy.
- The change has no spec deltas (`skip_specs: true`), so the design carries
  the whole contract: any behavior difference is a regression, not a spec
  update.

## Goals / Non-Goals

**Goals:**

- One TypeScript bytecode compiler in the ecosystem, one test command, one
  way to build the C++ host tests.
- CI that fails for the same reasons the local gate fails.
- A firmware layout where `tasks` and `webserver` do not include each other,
  script transport is isolated behind `VUESP_SCRIPT`, and logging goes
  through one interface.
- No regression in RAM, flash, HTTP/WebSocket behavior or bytecode vectors.

**Non-Goals:**

- Adding, renaming or removing protocol fields, HTTP routes, WebSocket
  message types, Modbus functions, script opcodes or config keys.
- Rewriting the VM, the compiler, the UI or the build system beyond what the
  extraction and deduplication require.
- Migrating any on-device data; existing `ConfigStore` and `scripts.bc`
  contents must load unchanged.
- Changing the public API of `vuesp-components` beyond what the package
  repository already ships.

## Decisions

### 1. `vuesp-components/script/core` is the only TypeScript compiler

The local tree `vue/src/lib/script/*` duplicates
`vuesp-components/script/core` (same file set: lexer, parser, compiler,
decompiler, container, disassembler, opcodes, types, editor, printer,
examples). App code already imports the package, so the local copy exists
only for two unit tests and `scripts/generators/bytecode-vectors.mjs`.

- Point `vue/src/lib/script/*.test.ts` (moved next to the package consumer
  tests or rewritten as `vuesp-components`-importing tests) and the vector
  generator at `vuesp-components/script/core`.
- Delete `vue/src/lib/script/*` and keep `npm run test:script` as the single
  entry point; it now exercises the packaged compiler.
- Keep C++/TS parity anchored on `src/tests/fixtures/bytecode_vectors.h`:
  the generator runs the packaged compiler, and the `bytecode:check` gate
  fails when the fixtures drift, so a package bump that changes codegen is
  caught before flashing.

Alternatives considered: keep a vendored copy synchronized by script
(rejected — that is the current drift), or move the compiler into this repo
and publish from here (rejected — the package is the shared home for both
the site and other consumers).

### 2. CI mirrors the local gate

The frontend job currently runs `npm install` and a subset of checks; the
local gate in `AGENTS.md` is stricter. CI becomes:

- `npm ci` (lockfile-exact, fails on lock drift) instead of `npm install`.
- One frontend step running `config:check`, `manifest:check`,
  `default-scripts:check`, `data-schema:check`, `bytecode:check`,
  `test:script`, `tests`, `typecheck`, `lint`, `build-web` — the same
  commands a developer runs.
- The backend job and the bytecode job call `make -C src/tests` instead of
  repeating compiler command lines, so a new test source is added in one
  place.

Rationale: the current split lets a green PR skip `bytecode:check` and
`test:script`; parity removes the "works locally" class of failures. No
alternative (separate jobs per check) is needed: each step is fast and the
artifact upload still depends on the same job.

### 3. `src/tests/Makefile` as the test entry point

`npm run tests` and the CI matrix currently embed three `g++` invocations
with the same flags and source list. A `Makefile` with targets
`test_bytecode`, `test_bytecode_pack`, `test_data`, `run` and `clean`
declares the flags (`-std=c++11 -DVUESP_LOG_LEVEL=3 -I.. -I.`) and source
dependencies once; `CC` stays overridable so CI can run both `g++` and
`clang++`.

Host tests for Modbus and `ConfigStore` are added later on the same
infrastructure. `ConfigStore` touches LittleFS through `File`, so the test
provides a thin in-memory `File` interface rather than a filesystem fake at
the Arduino layer; production code keeps using the real `File`.

### 4. Firmware structure: `ws.h`, script units, one logger

- **Include cycle.** `src/tasks/tasks.h:8` includes
  `./webserver/webserver.h` and `src/webserver/webserver.h:9` includes
  `./tasks/tasks.h`. Extract the WebSocket declarations the task layer
  needs (`wsSendAll`, `wsClientCount`, `ws.h`) into a header with no
  dependency on either module; both sides include `ws.h`, and the cycle
  disappears without moving the WebSocket instance.
- **Script Modbus handlers.** `src/modbus/modbus.cpp` carries a
  `#if VUESP_SCRIPT` block (script parameter helpers and script commands,
  roughly lines 633–894). Move it to `src/modbus/modbus_script.cpp`, keep
  the same `registerScriptCommands()`/registration call sites, and build the
  file only under the flag. `modbus.cpp` keeps transport, frames and
  registers.
- **Bytecode HTTP handlers.** `src/webserver/webserver.cpp` carries the
  bytecode upload/list/download/capabilities block (roughly lines 291–519,
  `#if VUESP_SCRIPT`). Move it to `src/webserver/BytecodeHttp.cpp` with the
  route registration function `setupServer()` calls; `webserver.cpp` keeps
  static files, auth, CORS, OTA and generic routes.
- **Logging.** Logging today is 42 direct `Serial.*` calls, `sendLog()` in
  `src/tasks/tasks.cpp` and the VM's `LogProvider`. Add `src/utils/log.h`
  with leveled macros (`LOG_ERROR/WARN/INFO/DEBUG`) that forward to
  `Serial` when `VUESP_LOG_LEVEL` allows and optionally to the WebSocket log
  sink. Migrate call sites file by file; the VM keeps `setLogProvider`, now
  implemented on top of the same logger. No new log levels are exposed on
  the wire.

Alternatives considered: a full event-bus rewrite of `webserver`
(rejected — far larger than the debt), or moving script routes into
`ScriptProtocol.cpp` (rejected — that class is the protocol service, not
the HTTP surface).

### 5. Web cleanup

- Remove the orphan `useScriptStudioLogs.ts` — already done; lint and
  typecheck are clean without it.
- Replace locally re-declared storage types with the `vuesp-components`
  exports so a package type change surfaces as a compile error instead of a
  silent shape mismatch.
- Make `useSocket` the single WebSocket owner: one connection, one message
  bus, one reconnect policy. `useConnection`/`useQueue` paths that duplicate
  ownership are removed, and `stores/WebSocket*.ts` keep only the state the
  owner needs.

### 6. Generators and build flags

`scripts/generators/script-manifest.mjs` compiles a host generator with
`-DESP32`, which makes the manifest depend on a board define that has no
meaning on the host. Drop the define (or replace it with an explicit host
define), share `printString`/escaping helpers through a common generator
module, and have the firmware CI verify `src/const/protocol.generated.h` is
current with `protocol:check` semantics so a stale generated header fails
the job instead of the device.

## Risks / Trade-offs

- **[Behavior drift while moving code]** → No logic edits inside moved
  blocks; move-then-verify per task with `npm run check`, `bytecode:check`,
  `test:script`, `tests`, `build-web`, `make -C src/tests run` and
  `pio run` for the touched environments.
- **[Layout or enum change by accident]** → Moved blocks are diffed for
  struct/`enum`/literal edits; `protocol.h`, `opcodes.yaml` and
  `ConfigStore` headers are review-blocking files in this change.
- **[`vuesp-components` release lag]** → W1 is coordinated with the package
  repository: the package version with the final `script/core` must be
  published and pinned before the local copy is deleted; until then the
  tests keep running against the pinned package version.
- **[Static RAM growth from `ws.h`/logger]** → Header split plus inline
  macros; measured with `pio run` and the existing size output on ESP8266.
- **[CI runtime increase]** → Keep one frontend job with sequential steps;
  the added checks are seconds, and `npm ci` caching matches the existing
  lockfile cache.
- **[Host `ConfigStore` tests diverge from LittleFS]** → Test through the
  same `File`-shaped interface production uses; no `#ifdef UNIT_TEST` branch
  inside the store.
- **[Fixture drift after deleting the local compiler]** → `bytecode:check`
  regenerates and diffs fixtures in CI, so a package bump cannot silently
  change bytecode.

## Migration Plan

1. **Phase 1 — safety net.** CI parity (`npm ci` + full check set),
   `src/tests/Makefile`, dead code removal (`CircularBuffer`, commented
   blocks, unused `Event event`), one logger, Modbus frame/codec and
   `WebSocketStore` reducer tests. No file moves.
2. **Phase 2 — shared compiler and generators.** W1: pin the package,
   retarget tests and `bytecode-vectors.mjs`, delete `vue/src/lib/script/*`.
   F5: host generator flags, shared `printString`, generated-header check in
   CI.
3. **Phase 3 — firmware structure.** `ws.h` cycle break, `modbus_script.cpp`,
   `BytecodeHttp.cpp`, one WebSocket owner in the web UI. Each extraction is
   a separate commit-sized task with a build of all environments.
4. **Phase 4 — cleanup and hardening.** Demo chunking, `String`-free JSON in
   `BytecodeService.cpp` and `webserver.cpp`, Modbus/`ConfigStore` host
   tests, credential-bearing `console.log` removal, `tsconfig.strict.json`,
   widgets cleanup, `ConfigStore::forEachRecord`, VM split into
   `VariablePool`/`OpMath`, `gpio.cpp` under `VUESP_SCRIPT`.

Rollback: phases are independent; reverting a phase restores the previous
file layout. No data migration exists, so rolling back never requires
touching `ConfigStore` or `scripts.bc` on a device.

## Open Questions

- Whether the `vuesp-components` release with the final `script/core` ships
  before or together with this change — affects ordering of W1 only.
- Whether `ConfigStore::forEachRecord` belongs in phase 4 or in the Modbus
  host-test work if the tests need iteration sooner.
