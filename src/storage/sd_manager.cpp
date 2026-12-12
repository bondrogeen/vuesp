#include "./sd_manager.h"

#include <SD.h>
#include <SPI.h>

#include "../const/features.h"
#include "../files/storage.h"

#if VUESP_STORAGE_SD

namespace {

bool mounted = false;

bool mount() {
  if (mounted) return true;
#if defined(ESP8266)
  mounted = SD.begin((uint8_t)VUESP_SD_CS, SD_SCK_MHZ(4));
#else
  mounted = SD.begin((uint8_t)VUESP_SD_CS, SPI, 4000000);
#endif
#if VUESP_LOG_LEVEL >= 2
  Serial.printf("[sd] mount cs=%u: %s\n", (unsigned)VUESP_SD_CS, mounted ? "ok" : "failed");
#endif
  return mounted;
}

}  // namespace

#else

namespace {

bool mounted = false;

bool mount() {
  return false;
}

}  // namespace

#endif

void setupStorage() {
#if VUESP_STORAGE_SD
  mount();
#endif
}

bool sdReady() {
  return mounted;
}

fs::FS& sdFs() {
#if defined(ESP8266)
  return SDFS;
#else
  return SD;
#endif
}

bool sdInfo(uint64_t& total, uint64_t& used) {
#if VUESP_STORAGE_SD
  if (!mount()) return false;

  total = 0;
  used = 0;
#if defined(ESP8266)
  fs::FSInfo64 info;
  if (SDFS.info64(info) && info.usedBytes <= info.totalBytes) {
    total = info.totalBytes;
    used = info.usedBytes;
  } else {
    // freeClusterCount() fails on some cards; fall back to the directory walk.
    total = SD.size64();
    used = storage::dirSize(SDFS, "/");
  }
#else
  total = SD.totalBytes();
  used = SD.usedBytes();
#endif
  return true;
#else
  (void)total;
  (void)used;
  return false;
#endif
}

bool sdFormatSupported() {
#if defined(ESP8266) && VUESP_STORAGE_SD_FORMAT
  return true;
#else
  return false;
#endif
}

bool sdFormat(uint8_t fatType) {
#if defined(ESP8266) && VUESP_STORAGE_SD_FORMAT
  if (!mount()) return false;

  uint64_t total = 0;
  uint64_t used = 0;
  if (!sdInfo(total, used)) return false;

  // SdFat chooses FAT16 below 2 GiB and FAT32 at/above it; refuse a mismatched
  // request before touching the card.
  const bool wantsFat32 = total >= (uint64_t)0x400000 * 512;
  if ((fatType == 32) != wantsFat32) return false;

  SD.end();
  mounted = false;
  const bool ok = SDFS.format();
  total = 0;
  used = 0;
  mount();
#if VUESP_LOG_LEVEL >= 2
  Serial.printf("[sd] format: %s\n", ok ? "ok" : "failed");
#endif
  return ok;
#else
  (void)fatType;
  return false;
#endif
}
