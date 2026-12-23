// Clock and quiet hours.
//
// The board has no battery-backed clock. It learns the time two ways:
//  - from the internet (NTP) once it has joined home Wi-Fi, and
//  - from the phone or computer that opens the page: the page sends its clock
//    and its time zone (as a POSIX TZ string) every time it loads.
// The time survives a restart (the RTC keeps running) but not switching off.
// Quiet hours only apply while the time is known.
#include "astrocore.h"
#include <time.h>
#include <sys/time.h>
#include "esp_sntp.h"

namespace clk {
namespace {
volatile bool ntpOk = false;
bool ntpStarted = false;
volatile bool phoneSet = false;
volatile int cacheState = 0;
volatile uint32_t cacheSec = 0xFFFFFFFF;

void onSync(struct timeval *) {
  if (!ntpOk) logf("Clock set from the internet (home Wi-Fi): %s", hhmm().c_str());
  ntpOk = true;
}
}  // namespace

void applyTz() {
  setenv("TZ", S.tz[0] ? S.tz : "UTC0", 1);
  tzset();
  cacheSec = 0xFFFFFFFF;
}

void begin() { applyTz(); }

bool valid() { return time(nullptr) > 1700000000; }   // after Nov 2023: the clock has been set

void fromPhone(int64_t ms, const String &tz) {
  if (tz.length() && tz.length() < sizeof(S.tz) && tz != S.tz) {
    String err;
    if (settingsSet("tz", tz.c_str(), &err)) {
      settingsSave();
      applyTz();
      logf("Time zone set from the phone: %s", S.tz);
    }
  }
  if (ms < 1700000000000LL) return;
  int64_t diff = ms / 1000 - (int64_t)time(nullptr);
  if (ntpOk && llabs(diff) < 300) return;             // the internet time wins over a phone that's a little off
  if (valid() && llabs(diff) <= 2) return;
  struct timeval tv;
  tv.tv_sec = (time_t)(ms / 1000);
  tv.tv_usec = (suseconds_t)((ms % 1000) * 1000);
  settimeofday(&tv, nullptr);
  cacheSec = 0xFFFFFFFF;
  if (!phoneSet) logf("Clock set from the phone: %s", hhmm().c_str());
  phoneSet = true;
}

void ntpStart() {
  if (ntpStarted) return;
  ntpStarted = true;
  sntp_set_time_sync_notification_cb(onSync);
  configTzTime(S.tz[0] ? S.tz : "UTC0", "pool.ntp.org", "time.google.com");
}

int quietState() {
  if (!S.quietOn) return 0;
  time_t now = time(nullptr);
  if (now <= 1700000000) return -1;
  if ((uint32_t)now == cacheSec) return cacheState;   // the control loop asks often: work it out once a second
  struct tm t;
  localtime_r(&now, &t);
  int h = t.tm_hour, f = S.quietFrom, u = S.quietUntil, st;
  if (f == u) st = 0;
  else if (f < u) st = (h >= f && h < u) ? 1 : 0;
  else st = (h >= f || h < u) ? 1 : 0;                // across midnight, e.g. 22 to 7
  cacheState = st;
  cacheSec = (uint32_t)now;
  return st;
}

String hhmm() {
  if (!valid()) return String();
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", t.tm_hour, t.tm_min);
  return String(b);
}

const char *source() { return ntpOk ? "home Wi-Fi" : (phoneSet ? "phone" : (valid() ? "before the restart" : "")); }

}  // namespace clk
