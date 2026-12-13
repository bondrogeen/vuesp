# Design

## Context

See `proposal.md` — Why. The firmware (`src/`, ESP8266/ESP32) and the web UI
(`vue/`, Vue 3 + Vite) share one protocol definition. Today that definition
is a single header plus one generated TS/JSON pair:

- `src/const/protocol.h` — 400 lines, 23 `struct`s. `#pragma pack(push, 1)`
  opens at line 97, `#pragma pack(pop)` closes at line 396, and
  `#include "protocol.generated.h"` sits after the pop at line 398.
- `vue/src/generated/protocol.ts` and `vue/public/default.json` are produced
  by `vue/scripts/protocol-and-json.js`, which calls `parseProtocol` from
  `vuesp-struct@^2.0.1`. The parser treats `#` lines as comments and does
  **not** expand `#include`, so it sees only the text it is given.
- `config/modules/*.yaml` is the working module registry (id,
  `firmware.files`, `firmware.srcFilter.exclude`, `firmware.defines`,
  `web.servicePages`, `web.locales`, `script.events/functions`), validated in
  `scripts/generators/config.mjs`. That file already renders
  `build_src_filter` (`disabledSrcExcludes`), `config/modules.generated.json`
  and headers through `writeOrCheck`.
- `vue/public/default.json` is 37 323 B; the `struct` block is 16 696 B, its
  `structs` block 15 581 B, and the module-owned structs
  (`SerialPort`, six `Modbus*`, `ScriptCmd`, `ScriptStatus`, `Discovery`)
  are 7 331 B of that.
- `src/discovery/protocol/` already exists and holds `DeviceProtocol.*`, so
  the discovery struct cannot live at `src/discovery/protocol.h`.
- CI builds four environments: `esp32`, `esp32-c3-devkitm-1`, `esp8266`,
  `pico32`.
- `features.json` is dead: its only live references are the generated
  `graphify-out/*/manifest.json` files and prose in `FEATURES.md`.

The change has no spec deltas (`skip_specs: true`), so this design carries the
contract: enabled modules must stay bit-identical, disabled modules must
contribute nothing.

## Goals / Non-Goals

**Goals:**

- A disabled module contributes no struct to `protocol.generated.h`,
  `protocol.ts` or `default.json`.
- An enabled module keeps a byte-identical layout: same sizes, offsets and
  `static_assert` checks.
- Struct ownership is declared once, in the module manifest, and generation is
  deterministic and covered by `--check`.
- The web detects a module-mask mismatch and warns visibly instead of
  silently dropping frames.

**Non-Goals:**

- Changing any wire format, struct field, offset, enum value or `KEY_*`.
- Filtering `KEY_*`/enums by enabled modules (see decision 1).
- Conditional fields inside global structs such as `Settings.eth*` or
  `Device.sd*` (decision 2, Phase 2).
- Moving structs that are not owned by a module.
- Changing `ConfigStore`, scripts, bytecode or rolling out to device repos.

## Decisions

### Decision log

1. **`KEY_*` are not filtered.** Every key and enum stays in `protocol.h`
   regardless of enabled modules. The key space is the protocol contract; a
   missing key would make frame routing ambiguous. Only struct definitions are
   module-gated.
2. **Conditional fields inside global structs are Phase 2.** `Settings.eth*`
   and `Device.sd*` stay unconditional in this change. Gating fields changes
   offsets of a struct that is always present, which is a protocol migration,
   not a build-shape change.
3. **`default.json`/`protocol.ts` carry the sorted enabled-module list.** The
   web compares that mask and shows a warning instead of silently ignoring
   frames.
4. **`features.json` is deleted.** It is not the source of truth and nothing
   in the build reads it.
5. **Module order is sorted by module `id`.** The generated include list and
   the module mask use the same lexicographic `id` order, so output is stable
   across filesystems and checkouts.

### 1. Module manifests own struct names and the header path

Each module gains an optional block:

```yaml
firmware:
  protocol:
    file: src/modbus/protocol.h
    structs: [ModbusDevice, ModbusPoint, ModbusProfile, ModbusBank, ModbusRaw, Modbus]
```

`loadModules()` in `config.mjs` validates that `file` is a non-empty `src/`
path that exists and that `structs` is a non-empty array of non-empty strings.
A second pass builds a `struct → module` owner map and fails on a duplicate
name, so a struct can never be defined twice in one build.

The same pass produces the enabled set: `FEATURES.filter(flag => features[flag])`.

### 2. `protocol.modules.h` is generated and included inside the packed region

`renderProtocolModulesHeader()` emits, in sorted module-`id` order:

```c
// AUTO-GENERATED from vuesp.config.yaml — do not edit by hand.
// Run: node scripts/generators/config.mjs
#pragma once
#include "../modbus/protocol.h"
```

It is written through `writeOrCheck`, so `npm run config` (or `config:check`)
fails on drift, exactly like the other generated headers.

`src/const/protocol.h` includes it **before** `#pragma pack(pop)`:

```c
#pragma pack(push, 1)
...global structs...
#include "generated/protocol.modules.h"   // module structs stay 1-byte packed
#pragma pack(pop)
#include "protocol.generated.h"
```

Placement is the critical constraint. After the pop the module structs would
fall back to the target ABI's natural alignment, changing `sizeof`/`offsetof`
and breaking the wire layout. The `static_assert` size/offset checks that
`protocol.generated.h` emits are the guard: a wrong placement fails the build
instead of shipping.

### 3. The TS/JSON generator parses base + enabled module headers

`parseProtocol` sees `#` lines as comments and does not expand `#include`.
`vue/scripts/protocol-and-json.js` therefore reads `src/const/protocol.h`,
strips nothing, and concatenates the enabled modules' `protocol.file` contents
(in the same sorted `id` order) before calling `parseProtocol`. The base file's
`#include "generated/protocol.modules.h"` line is a comment to the parser, so
no duplicate definitions are produced. Which module files are concatenated is
derived from the same enabled set that `config.mjs` uses, so C++ and TS stay
synchronised by construction.

`npm run protocol:check`, `data-schema:check` and the existing schema gates
run on the concatenated result: when a module is disabled its structs vanish
from `protocol.ts` and `default.json`, and when enabled they reappear
byte-identically.

### 4. Struct placement per module

| Module | Count | File |
| --- | --- | --- |
| modbus | 6 | `src/modbus/protocol.h` |
| script | 2 | `src/runner/protocol.h` |
| serial | 1 | `src/serial/protocol.h` |
| discovery | 1 | `src/discovery/protocol/structs.h` |

Discovery needs `src/discovery/protocol/structs.h` because
`src/discovery/protocol/` is already a unit directory (`DeviceProtocol.*`);
a sibling `src/discovery/protocol.h` would sit beside a directory of the same
base name and confuse include resolution. Structs that are not module-owned
(`Init`, `Settings`, `Info`, `Ping`, `Scan`, `Progress`, `Files`, `Event`,
`Port`, `Message`, `Dallas`, `Buffer`, `Device`) stay in `protocol.h`.

Consumers keep including `protocol.h` only; the module header is pulled in by
the generated include, so no call site changes.

### 5. Module mask and the visible warning

`protocol.ts` exports the enabled module list and `default.json` stores it
under a top-level `modules` key (sorted by `id`):

```ts
export const MODULES = ["discovery", "dashboard", "script", "storage"] as const;
```

`WebSocket.ts` keeps the generated mask. In `onmessage`, the current
`catch { return; }` becomes a decision point:

- if `struct.get()` succeeds, behaviour is unchanged;
- if it throws for a key that is module-owned and whose module is absent from
  the compiled mask, the store raises a one-time visible warning
  ("firmware sends <module> frames this UI was not built with; rebuild the UI
  with that module enabled");
- any other layout failure is logged once and still does not crash the
  connection.

This turns a silent partial-update failure into an actionable message while
keeping the tolerant reconnect behaviour.

### 6. `features.json` removal

Delete `features.json`, replace the `FEATURES.md` "Legacy `features.json`"
section with a note that `config/modules/*.yaml` is the only module registry,
and correct the `features.json`-as-scaffold wording in
`../vuesp-workspace/docs/vuesp-v6-refactor.md`. Record the module-ownership
contract in `../vuesp-workspace/docs/decisions.md`. Generated
`graphify-out/*/manifest.json` files are regenerated, not edited.

## Risks / Trade-offs

- **[Wrong packing placement]** → The include must be before
  `#pragma pack(pop)`; the generated `static_assert` size/offset checks fail
  the build on drift. Verify `sizeof`/`offsetof` of every enabled module struct
  before and after the move.
- **[Parser misses an include]** → `parseProtocol` does not expand `#include`;
  concatenation is centralised in `protocol-and-json.js` and gated by
  `protocol:check`/`data-schema:check`, so a missing module file fails the
  check instead of shipping a partial `protocol.ts`.
- **[Duplicate struct name across modules]** → `config.mjs` fails on a
  duplicate owner instead of emitting duplicate C++ definitions.
- **[Non-deterministic output]** → Both the include list and the mask sort by
  module `id`; `writeOrCheck` makes a manual edit fail.
- **[False-positive web warning]** → Only keys owned by a module trigger the
  module warning; unknown/other layout failures keep the existing tolerant
  path and log once.
- **[`features.json` still referenced elsewhere]** → Live reads are limited to
  generated graph manifests and `FEATURES.md`; update the prose and regenerate
  the graph. Archive tasks and history are left untouched.
- **[Module `requires.board`]** → `modbus` and `serial` are only buildable on
  ESP32-family boards; matrix checks must respect `requires.board` and skip
  impossible combinations instead of forcing them.

## Migration Plan

1. **Plumbing (no behaviour change).** Manifest schema + validation + the
   `protocol.modules.h` generator + the include inside the packed region.
   No module declares `firmware.protocol` yet, so the header is empty and the
   generated TS/JSON stay byte-identical.
2. **Move module structs one module at a time** — modbus, script, serial,
   discovery. After each move, regenerate and confirm enabled layouts are
   byte-identical and disabled ones disappear.
3. **Module mask and warning** in `default.json`/`protocol.ts`/`WebSocket.ts`.
4. **`features.json` removal and documentation** updates.
5. **Final gate** across all four environments and module on/off combinations.

Rollback is per step: reverting a module move restores its structs in
`protocol.h`. No on-device data migration exists.

## Acceptance Criteria

- A disabled module leaves **no** struct in `protocol.generated.h`,
  `protocol.ts` or `default.json`.
- Enabled modules keep a **byte-identical** layout: the `static_assert`
  size/offset checks in `protocol.generated.h` are unchanged and
  `src/tests/fixtures/bytecode_vectors.h` is untouched.
- Generation is **deterministic** and covered by `--check`: a manual edit to a
  generated file makes the corresponding check fail.
- `pio run` is green for all four environments (`esp32`,
  `esp32-c3-devkitm-1`, `esp8266`, `pico32`) with modules both on and off,
  respecting each module's `requires.board`.
- The web **warns visibly** on a module-mask mismatch.

## Open Questions

- Where the module-mismatch warning surfaces in the UI (notification store vs
  status banner). Recommendation: the notification store, reusing the
  existing `IAppNotification` shape, shown once per connection.
- Whether `src/runner/protocol.h` should instead sit under
  `src/runner/bytecode/`. Recommendation: `src/runner/protocol.h`, because the
  structs belong to the script module as a whole, not the bytecode VM.
