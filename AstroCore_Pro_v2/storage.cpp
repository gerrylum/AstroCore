// AstroCore Pro v2 - sound storage: the microSD card.
// (Internal flash storage was tried for Rev 2.0 boards and removed once the SD
// card was confirmed working; sounds live on the SD card only.)
#include "astrocore.h"
#include <SD_MMC.h>

namespace storage {
namespace {
// SD space is slow to measure on big FAT32 cards, so it's cached for a while
uint64_t sdTotal = 0, sdUsed = 0;
unsigned long sdSpaceMs = 0;
bool sdSpaceValid = false;

void measure() {
  if (sdSpaceValid && millis() - sdSpaceMs <= 10000) return;
  sdTotal = SD_MMC.totalBytes(); sdUsed = SD_MMC.usedBytes();
  sdSpaceMs = millis(); sdSpaceValid = true;
}
}  // namespace

void begin() {
  SD_MMC.setPins(pins::SD_CLK, pins::SD_CMD, pins::SD_D0, pins::SD_D1, pins::SD_D2, pins::SD_D3);
  g_sdOk = SD_MMC.begin("/sdcard", false);                       // 4-bit
  if (!g_sdOk) {
    SD_MMC.end();
    SD_MMC.setPins(pins::SD_CLK, pins::SD_CMD, pins::SD_D0);
    g_sdOk = SD_MMC.begin("/sdcard", true);                       // 1-bit fallback
  }
  if (g_sdOk) logf("SD card: %llu MB", SD_MMC.cardSize() / (1024ULL * 1024ULL));
  else logf("SD card: not found");
}

fs::FS *sounds() { return g_sdOk ? &SD_MMC : nullptr; }
bool soundsOk() { return g_sdOk; }

uint64_t totalBytes() { if (!g_sdOk) return 0; measure(); return sdTotal; }
uint64_t usedBytes() { if (!g_sdOk) return 0; measure(); return sdUsed; }
void spaceChanged() { sdSpaceValid = false; }

void makeParents(fs::FS &fs, const String &path) {
  for (int i = path.indexOf('/', 1); i > 0; i = path.indexOf('/', i + 1)) {
    String d = path.substring(0, i);
    if (!fs.exists(d)) fs.mkdir(d);
  }
}

}  // namespace storage
