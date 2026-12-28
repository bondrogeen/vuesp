# Spec Delta

## Purpose

Defines the bytecode-based ScriptRunner: the device stores each script as a
VSF3 file (VBC2 bytecode plus the original UTF-8 source) and executes only
verified bytecode, while the web compiles a JavaScript-like source, restores
the saved source, and decompiles bytecode for inspection and canonical
representation.

## ADDED Requirements

### Requirement: Bytecode container contract

The device SHALL accept a versioned bytecode container identified by magic
`VBC1` and version byte `2` (VBC2). Containers with `version = 1` (VBC1) or any
other version SHALL be rejected; there is no backward compatibility. The
container SHALL contain code, a typed constant pool, a block table, a handler
table and a CRC. The web SHALL produce and consume the same container.

#### Scenario: Valid container is accepted

- **WHEN** the web uploads a VBC2 container with a valid CRC
- **THEN** the device stores it and reports success

#### Scenario: Unsupported version is rejected

- **WHEN** the container version is not 2, including a VBC1 container with
  `version = 1`
- **THEN** the device rejects it with a version error and stores nothing

#### Scenario: Corrupted container is rejected

- **WHEN** the CRC or a section size does not match the payload
- **THEN** the device rejects it with a corruption error before execution

### Requirement: Pre-execution verification

Before executing bytecode, the device SHALL verify jump targets, block and
handler offsets, constant indices, variable ids, stack depth, external function
ids and event ids. Invalid bytecode MUST be rejected without execution and
without crashing the firmware.

#### Scenario: Out-of-range jump is rejected

- **WHEN** a jump target points outside the code section or into the middle of
  an instruction
- **THEN** the verifier rejects the container

#### Scenario: Stack underflow is rejected

- **WHEN** an instruction consumes more values than the stack contains
- **THEN** the verifier rejects the container

#### Scenario: Unknown external function is rejected

- **WHEN** the code references a function id absent from the capability manifest
- **THEN** the verifier rejects the container

### Requirement: Language feature parity

The bytecode engine SHALL support the current language features: fixed slots
`$uN`, `$iN`, `$fN`, `$sN`, `$aN`, `$pN`, `$cN`; `$name` through the
data provider; arithmetic, bitwise, comparison, logical and ternary
expressions; parentheses; `if/else`; `while`; `wait`; `log`; `call`; `set`,
`get`, `len`, `chr`, `ord`; external functions with parameters; event handlers
with named parameters; and `return`.

#### Scenario: Port write and read

- **WHEN** a script assigns to `$pN` and later reads it
- **THEN** the port provider receives the write and returns the stored value

#### Scenario: Data provider write

- **WHEN** a script assigns a uint to `$info.date`
- **THEN** the data provider receives the value with the correct kind

#### Scenario: External function with parameters

- **WHEN** a script calls a registered external function with arguments
- **THEN** the function receives the arguments and its return value is available
  to the script

#### Scenario: Event parameters

- **WHEN** an event with parameters fires and a handler is registered
- **THEN** the handler observes the parameters through its named parameters
  (stored in internal slots `$e0…$e3`)

#### Scenario: Call by name

- **WHEN** a script executes `call('blink', 1, 2)`
- **THEN** `blink` is loaded on demand from `/scripts/blink.bc` (header and
  VBC2 bytecode only) and observes `$c0 == 1`, `$c1 == 2`; the caller does not
  wait for a return value

#### Scenario: Recursive call is rejected

- **WHEN** `a` calls `b` and `b` calls `a`
- **THEN** the VM reports a recursion error and stops only the offending context

#### Scenario: Non-blocking wait

- **WHEN** a script executes `wait(100)`
- **THEN** the context suspends and the main loop continues serving other work

### Requirement: Compile-time diagnostics

The web compiler SHALL reject invalid source with a stable error code and a
line/column position. It SHALL detect syntax errors, unbalanced blocks,
out-of-range slots, wrong arity, unknown functions or events, and code/stack
limit violations. For the same source and capability profile, compilation SHALL
be deterministic and byte-identical.

#### Scenario: Unknown function

- **WHEN** the source calls a function absent from the manifest
- **THEN** compilation fails with an unknown-function error and its position

#### Scenario: Wrong arity

- **WHEN** the source calls a function with fewer or more arguments than allowed
- **THEN** compilation fails with an arity error and its position

#### Scenario: Unbalanced block

- **WHEN** an `if`, `while` or `on` block is not closed
- **THEN** compilation fails with a block error and its position

#### Scenario: Deterministic compile

- **WHEN** the same source and capability profile are compiled twice
- **THEN** the two containers are byte-identical

### Requirement: Source ↔ bytecode round-trip

For every stored script, the editor SHALL restore the original UTF-8 source
from the VSF3 file without decompilation; comments and formatting SHALL be
preserved. For every container produced by the compiler, decompiling it SHALL
produce canonical source that compiles back to a semantically equivalent
container. The decompiler remains available for inspection and canonical
representation but SHALL NOT replace the stored source. Control flow,
expressions, handlers and constants SHALL be preserved.

#### Scenario: Stored source is restored verbatim

- **WHEN** a script with comments, formatting and non-ASCII UTF-8 source is
  saved and reopened
- **THEN** the editor shows the exact stored UTF-8 source, not a decompiled
  version

#### Scenario: Decompiler keeps canonical representation

- **WHEN** stored bytecode is decompiled for inspection
- **THEN** canonical source is produced and compiles back to an equivalent
  container, while the original stored source remains unchanged

#### Scenario: Round-trip control flow

- **WHEN** source with `if/else` and `while` is compiled and decompiled
- **THEN** compiling the decompiled source preserves the same branches and loop

#### Scenario: Round-trip expressions

- **WHEN** source with a ternary, parentheses and string concatenation is
  compiled and decompiled
- **THEN** the decompiled source preserves the expression tree

#### Scenario: Round-trip event handler

- **WHEN** source with `on('btn', (gpio, value) => { ... })` is compiled and
  decompiled
- **THEN** the handler and its event id are preserved

### Requirement: Capability manifest

The device SHALL expose a capability manifest containing the VM version,
limits, variable slot counts, external function ids, names, arity and return
type, and event ids, names and parameter counts. The web compiler SHALL compile
against the manifest and reject unknown symbols.

#### Scenario: Manifest fetch

- **WHEN** the web requests `/api/vm/capabilities`
- **THEN** the device returns the current VM version, limits, functions and
  events

#### Scenario: Compile against device profile

- **WHEN** the web compiles source for a device
- **THEN** it uses that device's function and event ids

#### Scenario: Unknown event is rejected

- **WHEN** the source registers a handler for an event absent from the manifest
- **THEN** compilation fails with an unknown-event error

### Requirement: Flash storage and atomic update

The device SHALL persist each script as a separate LittleFS file
`/scripts/<name>.bc` in VSF3 format, commit uploads atomically by rename from
`/tmp/upload.vbc`, and leave the previous file intact on any failed write or
validation. Script names SHALL match `[a-z_][a-z0-9_-]{0,14}`, be unique, and
`boot` SHALL resolve by exact name; execution MUST NOT load stored source into
RAM.

#### Scenario: Store and reload

- **WHEN** a VSF3 file with a 12-byte header
  `magic "VSF3" | codeSize u16le | sourceSize u16le | sourceCrc u32le`, the raw
  VBC2 container (`codeSize` bytes) and the original UTF-8 source
  (`sourceSize` bytes, not normalized) is uploaded and the device restarts
- **THEN** the script is still available for download and execution from
  `/scripts/<name>.bc`

#### Scenario: Failed write keeps previous content

- **WHEN** an upload is interrupted, the commit rename fails or verification
  fails
- **THEN** the previous `/scripts/<name>.bc` content remains readable and
  runnable

#### Scenario: Corrupt or truncated file is rejected

- **WHEN** the VSF3 header has a bad magic, wrong sizes, trailing bytes, a code
  size below the VBC2 header or above the configured limit
- **THEN** the device rejects the file and stores nothing

#### Scenario: Invalid source CRC is rejected

- **WHEN** the stored number of source bytes does not match `sourceCrc`
- **THEN** the device rejects the file with a CRC error and keeps the previous
  script intact

#### Scenario: Invalid UTF-8 source is rejected

- **WHEN** the source block is not valid UTF-8 even with a matching CRC
- **THEN** the device rejects the file as invalid and keeps the previous script
  intact

#### Scenario: Maximum source size

- **WHEN** the source is 2048 UTF-8 bytes
- **THEN** the file is accepted; a 2049-byte source is rejected

#### Scenario: Only bytecode is loaded on run

- **WHEN** a stored script with a large source is executed or reloaded after
  reboot
- **THEN** the device reads only the 12-byte header and `codeSize` bytes of
  VBC2 bytecode; the source is not read or loaded into RAM

#### Scenario: Legacy files are not used

- **WHEN** `/www/scripts.bc` or `/www/scripts.txt` exists on the device
- **THEN** the firmware does not read or modify it as script storage

### Requirement: HTTP bytecode transport

The device SHALL provide authenticated `/api/vm/list`, `/api/vm/bytecode` and
`/api/vm/capabilities` endpoints using binary payloads independent of
`Message.text[256]`; script control SHALL use WebSocket `KEY_SCRIPTCMD`
(`SCRIPTCMD`) and `KEY_SCRIPTSTATUS` (`SCRIPTSTATUS`). Legacy `/cmd` SHALL be
absent, while `/api/fs`, `/api/update` and `/esp` SHALL keep their current
behavior.

#### Scenario: List and capabilities endpoints

- **WHEN** the web requests `GET /api/vm/list` or `GET /api/vm/capabilities`
- **THEN** the device returns saved script names and states, or the capability
  manifest respectively

#### Scenario: Download returns exact bytes

- **WHEN** the web requests `GET /api/vm/bytecode?name=N` for a stored script
- **THEN** the response body is byte-identical to the uploaded VSF3 file

#### Scenario: Upload then run

- **WHEN** the web sends `POST /api/vm/bytecode?name=N&request=1&run=1` with a
  valid VSF3 binary body streamed to `/tmp/upload.vbc`
- **THEN** the device returns `202 Accepted` with the request id, verifies the
  header, source CRC, UTF-8 and VBC2 container, stores and runs it, and reports
  the final save result in `KEY_SCRIPTSTATUS`

#### Scenario: Oversized payload is rejected

- **WHEN** an upload exceeds `12 + codeSize + sourceSize` or the configured
  script limits
- **THEN** the device rejects it without changing the stored script

#### Scenario: Unauthorized request is rejected

- **WHEN** a request arrives without valid credentials while auth is enabled
- **THEN** the device returns 401 and does not modify state

#### Scenario: WebSocket controls scripts

- **WHEN** the web sends a `SCRIPTSTATUS`, `RUN`, `STOP`, `STOP_ALL` or
  `REMOVE` command through `KEY_SCRIPTCMD`
- **THEN** the device applies it and returns the resulting state in
  `KEY_SCRIPTSTATUS`

### Requirement: Cooperative execution budget

The engine SHALL execute at most a configured instruction count or time budget
per context per loop iteration, then yield. `wait` SHALL suspend a context
without blocking. The engine SHALL NOT exceed the global update budget.

#### Scenario: Long loop yields

- **WHEN** a script runs a loop without `wait`
- **THEN** the engine yields after the per-context budget and other contexts run

#### Scenario: Wait resumes after deadline

- **WHEN** the wait deadline has not elapsed
- **THEN** the context is skipped; after the deadline it resumes

#### Scenario: Fair round-robin

- **WHEN** several contexts are runnable
- **THEN** each receives budget in turn without starving the others

### Requirement: Event dispatch and handler replacement

The engine SHALL register handlers from the container's handler table. When an
event fires, it SHALL run the matching handler in a free context, or log and
drop the event when no context is free. Re-uploading a script SHALL replace its
handlers. Duplicate handlers for the same event in one script SHALL be rejected
at compile time.

#### Scenario: Handler runs with parameters

- **WHEN** an event fires and a handler is registered
- **THEN** the handler runs with the event parameters as named parameters
  (stored in internal slots `$e0…$e3`)

#### Scenario: Re-upload replaces handler

- **WHEN** a script is uploaded again with a changed handler for the same event
- **THEN** the new handler body is used

#### Scenario: No free context drops with log

- **WHEN** an event fires and all contexts are busy
- **THEN** the engine logs the drop and does not corrupt any context

### Requirement: Runtime error reporting

A runtime error SHALL stop the current context and report the script id,
instruction offset, source line when available, and a stable error code. Other
contexts SHALL continue running.

#### Scenario: Invalid data write

- **WHEN** an assignment to `$name` fails in the data provider
- **THEN** the context stops with a data-write error and position

#### Scenario: Error does not stop other scripts

- **WHEN** one context reports a runtime error
- **THEN** other active contexts keep running

### Requirement: Bytecode-only execution

The firmware SHALL execute scripts only as verified VBC2 bytecode (magic
`VBC1`, `version = 2`). The legacy text engine, `/cmd`, `/www/scripts.bc` and
`/www/scripts.txt` SHALL NOT be present or used; scripts are stored only as
per-script VSF3 files `/scripts/<name>.bc` and managed through `/api/vm/*` and
the WebSocket script control messages.

#### Scenario: Legacy command is not executed

- **WHEN** `/cmd` is requested
- **THEN** no text script is executed

#### Scenario: Scripts are managed as bytecode

- **WHEN** a script is saved or run
- **THEN** it is stored as a VSF3 file `/scripts/<name>.bc` containing a VBC2
  container plus the original source, and executed as verified VBC2 bytecode
  through `/api/vm/*` or `KEY_SCRIPTCMD`
