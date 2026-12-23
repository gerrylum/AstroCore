// AstroCore Pro v2 - startup and main loop
#include "astrocore.h"
#include <stdarg.h>

volatile bool g_sdOk = false;
extern String g_loaderMessage;

// ---- log: USB serial + the diagnostics log (kept through restarts, see diag.cpp) ----
void logf(const char *fmt, ...) {
  char line[200];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(line, sizeof(line) - 2, fmt, ap);
  va_end(ap);
  if (n < 0) return;
  n = min(n, (int)sizeof(line) - 2);
  char stamped[224];
  int m = snprintf(stamped, sizeof(stamped), "[%7.1f] %s\n", millis() / 1000.0f, line);
  if (Serial) Serial.print(stamped);
  diag::addLog(stamped, min(m, (int)sizeof(stamped) - 1));
}

void acSetup() {
  diag::begin();                                 // before any logging: keeps the log from before this start
  Serial.begin(115200);
  delay(300);                                    // let USB serial connect (does not wait if no computer)
  logf("AstroCore Pro v2 firmware %s (released %s)", AC_FW_VERSION, AC_FW_DATE);
  logf("SD firmware loader: %s", g_loaderMessage.c_str());

  bool stored = settingsLoad();
  clk::begin();
  logf("Settings: %s", stored ? "loaded from flash" : "defaults");
  if (updater::bootJobPending()) updater::runBootJob();   // update mode: nothing else starts; restarts when done

  storage::begin();                              // SD card
  settingsImportFromSd();
  favorites::load();
  anim::begin();

  audio::begin();
  controlBegin();
  updater::begin();
  web::begin();
  logf("Ready. Type help for USB commands.");
}

void acLoop() {
  controlLoop();
  delay(1);                                      // yield; the control loop runs ~1 kHz
}

// Arduino entry points
void setup() { acSetup(); }
void loop() { acLoop(); }
