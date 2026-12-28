#include <stdio.h>
#include <string.h>

#include <map>
#include <set>
#include <string>
#include <vector>

#include <LittleFS.h>

#include "../runner/bytecode/BytecodeService.h"
#include "../runner/bytecode/ScriptFiles.h"
#include "arduino_stub.h"
#include "fixtures/bytecode_vectors.h"

using namespace vuesp::bytecode;

// Host-side tests for per-script LittleFS storage through the real
// BytecodeService and ScriptFiles. The stub FS keeps the on-disk bytes visible
// so moves, failures and reboot rescans are checked directly.

std::map<std::string, std::vector<uint8_t>> stubFsFiles;
std::set<std::string> stubFsDirs;
unsigned stubFsFailOpen = 0;
unsigned stubFsFailReads = 0;
unsigned stubFsFailRename = 0;
unsigned stubFsFailRemove = 0;
unsigned stubFsRenameCalls = 0;
StubLittleFS LittleFS;

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static void expectStatus(uint8_t actual, uint8_t wanted, const char* message) {
  if (actual != wanted) {
    printf("FAIL: %s (got %u, want %u)\n", message, actual, wanted);
    failures++;
  }
}

static void resetFs() {
  stubFsFiles.clear();
  stubFsDirs.clear();
  stubFsFailOpen = 0;
  stubFsFailReads = 0;
  stubFsFailRename = 0;
  stubFsFailRemove = 0;
  stubFsRenameCalls = 0;
  stub_millis = 0;
  stub_micros_offset = 0;
}

static const fixtures::Vector* fixture(const char* name) {
  for (uint16_t i = 0; i < fixtures::kAllCount; i++) {
    if (strcmp(fixtures::kAll[i].name, name) == 0) return &fixtures::kAll[i];
  }
  return nullptr;
}

static void seed(const char* path, const uint8_t* data, uint16_t size) {
  stubFsFiles[path].assign(data, data + size);
}

static void seedFixture(const char* path, const char* name) {
  const fixtures::Vector* vec = fixture(name);
  seed(path, vec->data, vec->size);
}

static void seedUpload(const char* name) {
  seedFixture("/tmp/upload.vbc", name);
}

static void pump(BytecodeService& service, uint8_t updates = 8) {
  for (uint8_t i = 0; i < updates; i++) service.loop(stub_millis);
}

// ------------------------------------------------------------------ boot

static void testBootRunsFromFs() {
  resetFs();
  seedFixture("/scripts/boot.bc", "simple");

  BytecodeService service;
  service.begin();
  expect(service.savedCount() == 1, "boot script is discovered");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 5, "boot autorun executed");
  // The script may already have finished: it stays LOADED even when the
  // context completed within the pump window.
  expect((service.scriptState("boot") & SCRIPT_STATE_LOADED) != 0,
         "boot script is loaded");
  expect((service.scriptState("boot") & SCRIPT_STATE_BOOT) != 0,
         "boot flag reported");
}

static void testMissingBootStaysAbsent() {
  resetFs();
  BytecodeService service;
  service.begin();
  expect(service.savedCount() == 0, "empty fs gives no scripts");
  pump(service);
  expect(!LittleFS.exists("/scripts/boot.bc"), "no default boot written");

  BytecodeService second;
  second.begin();
  expect(second.savedCount() == 0, "still empty after restart");
  expect(!LittleFS.exists("/scripts/boot.bc"), "boot absent after restart");
}

// ------------------------------------------------------------------ save/run

static void testSaveRunReopen() {
  resetFs();
  BytecodeService service;
  service.begin();

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "save ok");
  expect(LittleFS.exists("/scripts/demo.bc"), "demo file exists");
  expect(!LittleFS.exists("/tmp/upload.vbc"), "upload moved, not copied");
  const std::vector<uint8_t> stored = stubFsFiles["/scripts/demo.bc"];
  const fixtures::Vector* simple = fixture("simple");
  expect(stored.size() == simple->size &&
             memcmp(stored.data(), simple->data, simple->size) == 0,
         "stored bytes equal uploaded container");

  expect(service.runScript("demo"), "demo runs");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 5, "demo executed");

  BytecodeService reopened;
  reopened.begin();
  expect(reopened.savedCount() == 1, "script survives reopen");
  expect(reopened.runScript("demo"), "demo runs after reopen");
  pump(reopened);
  expect(reopened.vm().getUintVar(1, 0) == 5, "demo runs from disk copy");
}

static void testCacheRefreshOnOverwrite() {
  resetFs();
  BytecodeService service;
  service.begin();

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", true),
               SCRIPTRES_OK, "first save runs");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 5, "simple result");

  seedUpload("ternary");
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", true),
               SCRIPTRES_OK, "overwrite ok");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 20, "cache holds the new container");
}

// ------------------------------------------------------------------ failures

static void testCorruptUploadKeepsFiles() {
  resetFs();
  BytecodeService service;
  service.begin();
  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "seed save ok");
  const std::vector<uint8_t> before = stubFsFiles["/scripts/demo.bc"];

  // Same container with a broken code CRC must be rejected before commit.
  seedUpload("simple");
  std::vector<uint8_t>& upload = stubFsFiles["/tmp/upload.vbc"];
  upload.back() ^= 0x5A;
  expectStatus(service.saveScriptFromFile("bad", "/tmp/upload.vbc", false),
               SCRIPTRES_VERIFY, "corrupt container rejected");
  expect(!LittleFS.exists("/scripts/bad.bc"), "corrupt script not stored");
  expect(stubFsFiles["/scripts/demo.bc"] == before, "existing file untouched");
}

static void testRenameFailureKeepsFiles() {
  resetFs();
  BytecodeService service;
  service.begin();
  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "seed save ok");
  const std::vector<uint8_t> before = stubFsFiles["/scripts/demo.bc"];

  seedUpload("ternary");
  stubFsFailRename = 1;
  expectStatus(service.saveScriptFromFile("demo", "/tmp/upload.vbc", false),
               SCRIPTRES_IO, "rename failure reported");
  expect(stubFsFiles["/scripts/demo.bc"] == before, "old file untouched");
  expect(LittleFS.exists("/tmp/upload.vbc"), "upload kept for retry");
  expect(service.runScript("demo"), "old script still runs");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 5, "old version runs");
}

// ------------------------------------------------------------------ slots

static void testSlotIdsStableAcrossHoles() {
  resetFs();
  BytecodeService service;
  service.begin();

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("a", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "a saved");
  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("b", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "b saved");
  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("c", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "c saved");

  char name[kMaxScriptNameLen];
  expectStatus(service.removeScript("b"), SCRIPTRES_OK, "b removed");
  expect(!LittleFS.exists("/scripts/b.bc"), "b file gone");
  expect(service.scriptName(1, name) && strcmp(name, "a") == 0, "a keeps id 1");
  expect(service.scriptName(3, name) && strcmp(name, "c") == 0, "c keeps id 3");
  expect(!service.scriptName(2, name), "id 2 is a hole");

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("d", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "d saved into the hole");
  expect(service.scriptName(2, name) && strcmp(name, "d") == 0,
         "d takes the freed slot id");

  const char* list = service.listJson();
  expect(list && strstr(list, "\"a\"") && strstr(list, "\"c\"") &&
             strstr(list, "\"d\"") && !strstr(list, "\"b\""),
         "list reflects sparse slots");
}

static void testLimitAndReplacementAtFull() {
  resetFs();
  for (uint8_t i = 0; i < kMaxSavedScripts; i++) {
    char path[kScriptPathSize];
    char name[kMaxScriptNameLen];
    snprintf(name, sizeof(name), "s%02u", i);
    scriptPath(name, path);
    seedFixture(path, "simple");
  }

  BytecodeService service;
  service.begin();
  expect(service.savedCount() == kMaxSavedScripts, "all slots discovered");

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("extra", "/tmp/upload.vbc", false),
               SCRIPTRES_NO_SPACE, "new script rejected at limit");
  expect(!LittleFS.exists("/scripts/extra.bc"), "no file created");

  seedUpload("ternary");
  expectStatus(service.saveScriptFromFile("s00", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "overwrite allowed at limit");
  expect(service.savedCount() == kMaxSavedScripts, "count unchanged");
}

static void testUppercaseNormalized() {
  resetFs();
  BytecodeService service;
  service.begin();

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("DeMo", "/tmp/upload.vbc", false),
               SCRIPTRES_OK, "mixed case accepted");
  expect(LittleFS.exists("/scripts/demo.bc"), "stored under lowercase name");
  char name[kMaxScriptNameLen];
  expect(service.scriptName(1, name) && strcmp(name, "demo") == 0,
         "reported name is normalized");
}

static void testInvalidNamesRejected() {
  resetFs();
  BytecodeService service;
  service.begin();

  static const char* bad[] = {"", "bad name", "a/b", ".bc", "9lives",
                              "aaaaaaaaaaaaaaaa", "demo.bc", "UPPER.CASE"};
  for (uint8_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
    seedUpload("simple");
    expectStatus(service.saveScriptFromFile(bad[i], "/tmp/upload.vbc", false),
                 SCRIPTRES_INVALID, "invalid name rejected");
    expect(LittleFS.exists("/tmp/upload.vbc"), "upload left for inspection");
  }
  expect(service.savedCount() == 0, "nothing stored");
}


// ESP8266 LittleFS auto-removes an emptied parent dir; commit must recreate it.
static void testLastScriptDeleteRecreatesDir() {
  resetFs();
  BytecodeService service;
  service.begin();

  seedUpload("simple");
  expectStatus(service.saveScriptFromFile("boot", "/tmp/upload.vbc", true),
               SCRIPTRES_OK, "boot saved");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 5, "boot ran");

  stubFsFailRemove = 1;
  expectStatus(service.removeScript("boot"), SCRIPTRES_IO,
               "failed remove returns IO");
  expect(service.savedCount() == 1, "name retained after failed remove");
  expect(LittleFS.exists("/scripts/boot.bc"), "file retained after failed remove");

  expectStatus(service.removeScript("boot"), SCRIPTRES_OK, "remove ok");
  expect(service.savedCount() == 0, "empty after remove");
  stubFsDirs.erase("/scripts");  // mimic ESP8266 auto-removing empty parent

  seedUpload("ternary");
  expectStatus(service.saveScriptFromFile("t", "/tmp/upload.vbc", true),
               SCRIPTRES_OK, "save after dir vanished");
  expect(stubFsDirs.count("/scripts") != 0, "scripts dir recreated");
  pump(service);
  expect(service.vm().getUintVar(1, 0) == 20, "new script ran after recreate");

  BytecodeService reopened;
  reopened.begin();
  expect(!LittleFS.exists("/scripts/boot.bc"), "no boot file on disk");
  expect(reopened.savedCount() == 1, "only new script persists");
}

static void testUnrelatedFilesSkipped() {
  resetFs();
  seed("/scripts/evil.txt", (const uint8_t*)"x", 1);
  seed("/scripts/Upper.bc", (const uint8_t*)"x", 1);
  seed("/scripts/sub/x.bc", (const uint8_t*)"x", 1);
  seed("/scripts/ok.bc", fixture("simple")->data, fixture("simple")->size);

  BytecodeService service;
  service.begin();
  expect(service.savedCount() == 1, "only canonical .bc files counted");
  char name[kMaxScriptNameLen];
  expect(service.scriptName(1, name) && strcmp(name, "ok") == 0,
         "canonical file discovered");
}

int main() {
  testBootRunsFromFs();
  testMissingBootStaysAbsent();
  testSaveRunReopen();
  testCacheRefreshOnOverwrite();
  testCorruptUploadKeepsFiles();
  testRenameFailureKeepsFiles();
  testSlotIdsStableAcrossHoles();
  testLimitAndReplacementAtFull();
  testUppercaseNormalized();
  testInvalidNamesRejected();
  testUnrelatedFilesSkipped();
  testLastScriptDeleteRecreatesDir();

  if (failures) {
    printf("%d failure(s)\n", failures);
    return 1;
  }
  printf("OK\n");
  return 0;
}
