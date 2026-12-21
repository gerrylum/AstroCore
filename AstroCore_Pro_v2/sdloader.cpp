// AstroCore Pro v2 - SD card firmware loader
// Runs before setup() on every power-up: if /firmware.bin is on the SD card it is
// flashed and the board restarts into it. The file is then renamed to
// /firmware.done (or /firmware.bad with /firmware_error.txt if it was rejected).
// The ESP32 keeps the previous firmware in a second flash slot, so a bad file
// never leaves the board unbootable.
#include "astrocore.h"
#include <SD_MMC.h>
#include <Update.h>

String g_loaderMessage = "not run";

static void ledOn(bool on) { digitalWrite(pins::LED, on ? HIGH : LOW); }
static void blink(int n, int ms) { for (int i = 0; i < n; i++) { ledOn(true); delay(ms); ledOn(false); delay(ms); } }

static void sdFirmwareLoader() {
  pinMode(pins::LED, OUTPUT);
  ledOn(false);
  pinMode(pins::AMP_EN, OUTPUT);
  digitalWrite(pins::AMP_EN, LOW);
  pinMode(pins::OUT1, OUTPUT);   // keep servo signals low while we work
  digitalWrite(pins::OUT1, LOW);

  if (!SD_MMC.setPins(pins::SD_CLK, pins::SD_CMD, pins::SD_D0, pins::SD_D1, pins::SD_D2, pins::SD_D3)) {
    g_loaderMessage = "SD pin setup failed"; return;
  }
  if (!SD_MMC.begin("/sdcard", false)) { g_loaderMessage = "no SD card"; return; }
  if (!SD_MMC.exists("/firmware.bin")) { g_loaderMessage = "no firmware.bin on SD"; SD_MMC.end(); return; }

  File f = SD_MMC.open("/firmware.bin", FILE_READ);
  size_t size = f ? f.size() : 0;
  bool ok = false;
  if (size > 0 && Update.begin(size, U_FLASH)) {
    ledOn(true);
    size_t written = Update.writeStream(f);
    ok = (written == size) && Update.end(true);
    ledOn(false);
  }
  f.close();

  if (ok) {
    SD_MMC.remove("/firmware.done");
    SD_MMC.rename("/firmware.bin", "/firmware.done");
    SD_MMC.remove("/firmware_error.txt");
    SD_MMC.end();
    blink(3, 150);                         // 3 quick blinks = new firmware installed
    diag::noteRestart("firmware update from the SD card");
    ESP.restart();
  }
  g_loaderMessage = String("firmware.bin rejected: ") + Update.errorString();
  Update.abort();
  SD_MMC.remove("/firmware.bad");
  SD_MMC.rename("/firmware.bin", "/firmware.bad");
  File e = SD_MMC.open("/firmware_error.txt", FILE_WRITE);
  if (e) { e.println(g_loaderMessage); e.close(); }
  SD_MMC.end();
  blink(10, 60);                           // fast flicker = rejected, current firmware kept
}

// Called by the ESP32 Arduino core before setup(); overrides its empty default.
extern "C" void initVariant(void) { sdFirmwareLoader(); }
