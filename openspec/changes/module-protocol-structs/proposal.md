# Proposal

## Why

`src/const/protocol.h` carries all 23 protocol structs in one 400-line file.
Ten of them belong to optional modules: `ModbusDevice`, `ModbusPoint`,
`ModbusProfile`, `ModbusBank`, `ModbusRaw`, `Modbus` (modbus), `ScriptCmd`,
`ScriptStatus` (script), `SerialPort` (serial) and `Discovery` (discovery).
Disabling a module already drops its C++ sources through
`build_src_filter`, but its structs still exist in the C++ protocol header,
in the generated `vue/src/generated/protocol.ts`, and in
`vue/public/default.json`. A build without Modbus therefore still advertises
the Modbus layout to the web UI, and the web UI decodes frames the firmware
can never produce.

The mismatch is invisible. `vue/src/stores/WebSocket.ts` wraps
`struct.get()` in a bare `catch { return; }`, so a layout drift is silently
dropped instead of reported. The protocol surface also has no single owner:
removing a module does not remove its protocol definitions, which keeps the
"disabled" state only half true.

The module registry and the build wiring already exist
(`config/modules/*.yaml`, `config/modules.generated.json`,
`build_src_filter`, generated headers from `config.mjs`). The missing layer
is the protocol: module-owned structs should live with the module, and only
enabled modules should be assembled into the C++ header, `protocol.ts` and
`default.json`.

## What Changes

- Add `firmware.protocol { file, structs }` to module manifests and validate
  it in `scripts/generators/config.mjs`: `file` must be an existing `src/`
  path, `structs` a non-empty list of unique names.
- Generate `src/generated/protocol.modules.h`, which `#include`s the protocol
  headers of enabled modules in module-`id` order. `src/const/protocol.h`
  includes it **inside** the `#pragma pack(push, 1)` region, before
  `#pragma pack(pop)`.
- Move module-owned structs next to their module:
  - modbus (6) → `src/modbus/protocol.h`;
  - script (2) → `src/runner/protocol.h`;
  - serial (1) → `src/serial/protocol.h`;
  - discovery (1) → `src/discovery/protocol/structs.h` (the existing
    `src/discovery/protocol/` unit already holds `DeviceProtocol.*`, so a
    plain `src/discovery/protocol.h` would collide with that directory).
- Teach `vue/scripts/protocol-and-json.js` to concatenate the base
  `protocol.h` with the enabled module headers before calling
  `parseProtocol`, because `vuesp-struct@^2.0.1` treats `#` lines as comments
  and does not expand `#include`.
- Emit a sorted `modules: [...]` mask into `default.json` and `protocol.ts`;
  `WebSocket.ts` compares it and shows a visible warning on a mismatch
  instead of silently ignoring frames.
- Delete `features.json` (dead: only generated `graphify-out/*/manifest.json`
  and prose in `FEATURES.md` reference it) and update `FEATURES.md`,
  `../vuesp-workspace/docs/vuesp-v6-refactor.md` and
  `../vuesp-workspace/docs/decisions.md`.

## Capabilities

### New Capabilities

None. The wire protocol, struct layouts, offsets, enum values and message
keys are unchanged; only which struct definitions enter a build changes. The
change opts out of spec deltas with `skip_specs: true` in `.openspec.yaml`.

### Modified Capabilities

None. Existing `device-profile` and `firmware-runtime` requirements stay
valid: any enabled module keeps a byte-identical layout, and a disabled
module simply stops contributing definitions it cannot use.

## Impact

- Firmware: `src/const/protocol.h`; new `src/generated/protocol.modules.h`,
  `src/modbus/protocol.h`, `src/runner/protocol.h`, `src/serial/protocol.h`,
  `src/discovery/protocol/structs.h`; include updates in consuming units.
- Generators: `scripts/generators/config.mjs`,
  `vue/scripts/protocol-and-json.js`.
- Web: `vue/src/generated/protocol.ts`, `vue/public/default.json`,
  `vue/src/stores/WebSocket.ts`.
- Module registry: `config/modules/{modbus,script,serial,discovery}.yaml`,
  `config/modules.generated.json`.
- Docs: `FEATURES.md`, `../vuesp-workspace/docs/vuesp-v6-refactor.md`,
  `../vuesp-workspace/docs/decisions.md`.
- Roll-out: propagation to `vuesp-devices/*` only by explicit user command,
  after the head project is verified (repository rule: `vuesp` first).
- Follow-up (Phase 2, out of scope here): conditional fields inside global
  structs (`Settings.eth*`, `Device.sd*`).
