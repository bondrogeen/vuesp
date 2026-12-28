# Tasks

## 1. Specification and test stand

- [x] 1.1 Create `feature/bytecode-scriptrunner` and the OpenSpec change; verify `openspec validate bytecode-scriptrunner --strict` passes.
- [x] 1.2 Verify `/dev/ttyUSB0`, serial boot logs, `VUESP:PING` and `/api/vm/capabilities` on the ESP8266; verify the device returns `@VUESP:PONG` and a valid capability list.
- [x] 1.3 Write proposal, spec and design; verify `openspec validate bytecode-scriptrunner --strict` and `openspec status --change bytecode-scriptrunner`.
- [x] 1.4 Write `docs/scriptrunner/bytecode-v1.md` and `opcodes.yaml`; verify the documented container and opcode table match the generated C++/TS constants.

## 2. TypeScript compiler and decompiler

- [x] 2.1 Add lexer, parser and AST for the JS-like syntax with fixed slots; verify parser unit tests for expressions, blocks, handlers and comments.
- [x] 2.2 Add semantic checks for blocks, slot bounds, arity, known functions/events and code/stack limits; verify each error has a stable code and `line:column`.
- [x] 2.3 Add codegen, container serializer and CRC; verify deterministic byte-identical output and golden bytecode vectors.
- [x] 2.4 Add disassembler and decompiler with canonical printing; verify compile→decompile→compile and decompile→compile→decompile round-trips.
- [x] 2.5 Add capability-manifest client and profile-aware compilation; verify unknown functions/events are rejected and ids match the manifest.
- [x] 2.6 Add `npm run test:script` using Node's TypeScript support; verify all compiler tests pass with `node --test`.
- [x] 2.7 Add the VSF3 codec `vue/src/lib/script/scriptFile.ts` (12-byte header, source CRC32, strict UTF-8 and 2048-byte source limit) with encode/decode/rejection unit tests.

## 3. C++ format, verifier and VM

- [x] 3.1 Add container reader and verifier (magic, version, CRC, bounds, jumps, stack, ids); verify unit tests and a 10k-input fuzz run that never crashes.
- [x] 3.2 Add VM core for values, slots, expressions, `if/else`, `while`, ternary and `wait`; verify execution against the TS golden vectors.
- [x] 3.3 Add providers, commands, events, `call` and external functions; verify parity scenarios from the spec.
- [x] 3.4 Add per-context and global execution budgets, round-robin, wait resume and runtime error reporting; verify host tests for yielding, fairness and error isolation.
- [x] 3.5 Add a bounded code cache and measure RAM/flash on ESP8266; verify the target build stays within the agreed limits.
- [x] 3.6 Generate C++ bytecode and VSF3 fixtures from the TypeScript compiler (`scripts/generators/bytecode-vectors.mjs` → `src/tests/fixtures/bytecode_vectors.h`, `script_files.h`); drift is checked by `npm run bytecode:check`.

## 4. Firmware storage and transport

- [x] 4.1 Add per-script VSF3 storage at `/scripts/<name>.bc` (12-byte header `VSF3 | codeSize u16le | sourceSize u16le | sourceCrc u32le`, VBC3 container, original UTF-8 source <= 2048) with upload via `/tmp/upload.bc` → `rename`; verify store/reload, failed-write preservation and that `/www/scripts.bc` and `/www/scripts.txt` are not used.
- [x] 4.2 Add `/api/vm/list`, `/api/vm/bytecode`, `/api/vm/capabilities` and WebSocket `SCRIPTCMD`/`SCRIPTSTATUS` commands (status, run, stop, stop-all, remove); save goes through HTTP upload; verify upload/download/run/remove flow.
- [x] 4.3 Wire runtime errors and dropped events to status/log output; verify a failing script stops only its context and reports id/offset/line.
- [x] 4.4 Make the bytecode engine the only ScriptRunner controlled by the `script` feature (`VUESP_SCRIPT`); verify disabled builds drop `src/runner` and `/api/vm/*` and enabled builds use bytecode ids.
- [x] 4.5 Validate the VSF3 header (magic, sizes, exact file length), source CRC32 and UTF-8, and verify the VBC3 container before commit; host tests cover header/CRC rejection and TS codec tests cover strict UTF-8, source CRC and the 2048-byte limit.
- [x] 4.6 Load/execute from VSF3 using only the 12-byte header and `codeSize` bytes of VBC3 bytecode; verify with the host test that stored source bytes are not read on run or reload.

## 5. Web studio

- [x] 5.1 Add the script studio tab with editor, compile diagnostics, hex and disassembly; verify `npm run typecheck`, `npm run lint` and a browser smoke test.
- [x] 5.2 Add source restore from VSF3 on open (without decompilation), save/upload/run, stored-source mismatch warning and `.js` export; verify the save/open round-trip.
- [x] 5.3 Add capability-aware suggestions from `/api/vm/capabilities`; verify unknown symbols are not suggested and known symbols compile.

## 6. Integration and release

- [x] 6.1 Run an end-to-end ESP8266 scenario: upload, run, `wait`, event handler, external function, decompile; verify serial logs and HTTP responses.
- [ ] 6.2 Run the same scenario on an ESP32 board (kc868-a16) when available; verify the same behavior and memory limits.
- [ ] 6.3 Update `github/docs/scriptrunner/` and `vuesp-workspace/docs/decisions.md` if contracts change; verify documented commands run as written.
- [ ] 6.4 Add CI jobs for C++ bytecode tests and TS compiler tests; verify GitHub Actions is green.
- [ ] 6.5 Open a PR to the feature branch, do not merge; verify all PR checks pass.

## Workflow follow-up

- Archive the change after review and merge.
- Roll out the change to device projects from `vuesp` only after an explicit command.
