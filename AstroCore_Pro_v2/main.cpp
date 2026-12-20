// AstroCore Pro v2 - startup and main loop
#include "astrocore.h"
#include <stdarg.h>

volatile bool g_sdOk = false;
extern String g_loaderMessage;

// ---- small log: USB serial + last lines kept for the web page ----
static char logRing[3072];
static size_t logLen = 0;
static portMUX_TYPE logMux = portMUX_INITIALIZER_UNLOCKED;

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
  Serial.print(stamped);
  portENTER_CRITICAL(&logMux);
  if (logLen + m >= sizeof(logRing)) {           // drop the oldest half
    size_t keep = logLen / 2;
    memmove(logRing, logRing + (logLen - keep), keep);
    logLen = keep;
  }
  memcpy(logRing + logLen, stamped, m);
  logLen += m;
  portEXIT_CRITICAL(&logMux);
}

String g_logText() {
  portENTER_CRITICAL(&logMux);
  String s;
  s.concat(logRing, logLen);
  portEXIT_CRITICAL(&logMux);
  return s;
}

void acSetup() {
  Serial.begin(115200);
  delay(300);                                    // let USB serial connect (does not wait if no computer)
  logf("AstroCore Pro v2 firmware %s", AC_FW_VERSION);
  logf("SD firmware loader: %s", g_loaderMessage.c_str());

  bool stored = settingsLoad();
  logf("Settings: %s", stored ? "loaded from flash" : "defaults");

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
