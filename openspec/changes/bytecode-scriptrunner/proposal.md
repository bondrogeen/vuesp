# Proposal

## Why

The current ScriptRunner keeps source text in RAM and re-parses one token per
10 ms on the MCU. This caps script speed, wastes RAM, hides syntax and arity
errors until runtime, and prevents the editor from validating code before
upload. Splitting the work — the web compiles and decompiles, the MCU executes
verified bytecode — removes parsing from the hot path and enables compile-time
diagnostics plus a lossless source ↔ bytecode round-trip.

## What Changes

- Add a `BytecodeRunner` for ESP8266/ESP32 that replaces the text
  `ScriptRunner`; no legacy text engine remains.
- Add a versioned bytecode container (VBC3, magic `VBC3`, `version = 3`,
  24-byte header) with code, constants, block and handler tables, CRC and a
  load-time verifier; containers with another version are rejected.
- Add a stack VM with tagged values, structured control flow, `WAIT`,
  script/external calls, events and the existing providers.
- Add a TypeScript compiler and decompiler for a JavaScript-like language with
  fixed slots (`$uN`, `$iN`, `$fN`, `$sN`, `$aN`, `$pN`, `$cN`) and event
  handlers using named parameters.
- Add a capability manifest so the web compiles against the functions and
  events actually registered on the device.
- Add authenticated HTTP endpoints `/api/vm/list`, `/api/vm/bytecode` and
  `/api/vm/capabilities`, plus WebSocket `SCRIPTCMD`/`SCRIPTSTATUS` control for
  run/stop/remove/status. Binary uploads and downloads bypass
  `Message.text[256]`.
- Store each script as a separate VSF3 file `/scripts/<name>.bc`: a 12-byte
  header (`magic "VSF3"`, `codeSize`, `sourceSize`, source CRC32), the raw VBC3
  container and the original UTF-8 source (up to 2048 bytes). Uploads use
  `/tmp/upload.bc` → `rename`; the device verifies the header, source CRC,
  UTF-8 and container before commit. Execution reads only the header and
  bytecode.
- Add a web studio with editor, compile diagnostics, hex/disassembly,
  upload/run and source restore from VSF3; the decompiler remains for
  inspection/canonical representation, not for replacing the saved source.
- **BREAKING:** only VBC3 bytecode is executed and only VSF3 `/scripts/<name>.bc`
  files are read; `/www/scripts.bc`, `scripts.txt` and containers with other
  versions are not used. There is no backward compatibility, migration path or
  legacy engine.

## Capabilities

### New Capabilities

- `bytecode-scriptrunner`: bytecode format, verifier, VM execution, storage,
  HTTP transport, web compiler/decompiler and round-trip guarantees.

### Modified Capabilities

`firmware-runtime`: the Script HTTP API and storage requirements move to
`/api/vm/*` and per-script VSF3 files; the legacy text engine is removed.

## Impact

- New code: `src/runner/bytecode/` (including `ScriptFiles`),
  `src/tests/test_bytecode.cpp`, `src/tests/test_script_files.cpp`,
  `vue/src/lib/script/`, a new script page/tab.
- New HTTP routes under `/api/vm/*` and WebSocket script control via
  `SCRIPTCMD`/`SCRIPTSTATUS`; legacy `/cmd` is removed; `/api/fs`,
  `/api/update` and `/esp` keep their behaviour.
- New per-script flash files `/scripts/<name>.bc` (VSF3); `/www/scripts.bc`
  and `/www/scripts.txt` are not used.
- CI: new C++ VM/storage tests, TS↔C++ bytecode fixtures and TypeScript
  compiler tests.
- Rollout: single bytecode engine in all builds (no build flag); no migration
  or backward compatibility. A LittleFS image update replaces user scripts, so
  sources must be exported beforehand.
