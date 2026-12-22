// Diagnostics: why the board restarted, the log from before the restart, crash
// details, and memory health, for the web page's Diagnostics card.
//
// - The log ring lives in RTC memory that a restart doesn't clear (only
//   switching the power off does), so after a crash, watchdog reset or power dip
//   the lines leading up to it can still be read.
// - The control loop keeps the uptime in that memory too, so the next start
//   knows how long the board had been running.
// - Each start adds a line to a restart history in flash (last 10), with the
//   reason from the ESP32 (power-on, power dip, crash, watchdog, ...) and, for a
//   restart the firmware asked for, its own reason (update, restart button, ...).
// - After a crash the ESP32 saves a core dump to its own flash partition; its
//   summary (task, program counter, backtrace) is copied into the history and
//   the dump erased, so the next crash is recorded too.
#include "astrocore.h"
#include <Preferences.h>
#include <esp_system.h>
#include <esp_core_dump.h>
#include <esp_attr.h>

namespace diag {
namespace {

const uint32_t MAGIC = 0xAC0D1A61;
constexpr size_t LOG_SIZE = 6144;

struct Rtc {
  uint32_t magic;
  uint32_t uptimeMs;              // updated by tick()
  uint32_t logLen;
  char why[64];                   // reason given by the firmware for a restart it asked for
  char log[LOG_SIZE];
};
RTC_NOINIT_ATTR Rtc rtc;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
String prevLog;                   // the log from before this start (copied out of RTC memory at boot)
uint32_t prevUptimeMs = 0;        // how long the board had been running before this start (0 = unknown)
String history;                   // JSON array of restarts, newest first
uint32_t startNo = 0;             // this start's number, for saved events
unsigned long lastHealthMs = 0;

const char *reasonText(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "Power switched on";
    case ESP_RST_EXT: return "Reset button";
    case ESP_RST_SW: return "Restarted by the firmware";
    case ESP_RST_PANIC: return "Crash";
    case ESP_RST_INT_WDT: return "Froze (interrupt watchdog)";
    case ESP_RST_TASK_WDT: return "Froze (task watchdog)";
    case ESP_RST_WDT: return "Froze (watchdog)";
    case ESP_RST_DEEPSLEEP: return "Woke from sleep";
    case ESP_RST_BROWNOUT: return "Power dip (brownout)";
    case ESP_RST_SDIO: return "SDIO reset";
    case ESP_RST_USB: return "USB reset";
    case ESP_RST_JTAG: return "JTAG reset";
    case ESP_RST_EFUSE: return "eFuse error";
    case ESP_RST_PWR_GLITCH: return "Power glitch";
    case ESP_RST_CPU_LOCKUP: return "Crash (CPU lockup)";
    default: return "Unknown";
  }
}

String jsonEsc(const String &s) {
  String o = "\"";
  for (size_t k = 0; k < s.length(); k++) {
    char c = s[k];
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c < 0x20 || (uint8_t)c == 0x7F) o += ' ';
    else o += c;
  }
  return o + "\"";
}

// Keeps text that came through a power dip readable.
String clean(const char *p, size_t n) {
  String s;
  s.reserve(n);
  for (size_t k = 0; k < n; k++) {
    char c = p[k];
    s += (c == '\n' || ((uint8_t)c >= 0x20 && (uint8_t)c != 0x7F)) ? c : '?';
  }
  return s;
}

String crashSummary() {
  if (esp_core_dump_image_check() != ESP_OK) return String();
  esp_core_dump_summary_t *s = (esp_core_dump_summary_t *)calloc(1, sizeof(esp_core_dump_summary_t));
  if (!s) return String();
  String o;
  if (esp_core_dump_get_summary(s) == ESP_OK) {
    char b[48];
    snprintf(b, sizeof b, "task %.16s, PC 0x%08lx", s->exc_task, (unsigned long)s->exc_pc);
    o = b;
    o += ", backtrace";
    for (uint32_t k = 0; k < s->exc_bt_info.depth && k < 16; k++) {
      snprintf(b, sizeof b, " 0x%08lx", (unsigned long)s->exc_bt_info.bt[k]);
      o += b;
    }
    if (s->exc_bt_info.corrupted) o += " (corrupted)";
    o += ", build ";
    o += String((const char *)s->app_elf_sha256);    // a short hex string: which build crashed
  }
  free(s);
  esp_core_dump_image_erase();                 // recorded; make room for the next one
  return o;
}

}  // namespace

void begin() {
  esp_reset_reason_t r = esp_reset_reason();
  bool kept = rtc.magic == MAGIC && rtc.logLen <= LOG_SIZE;
  String why;
  if (kept) {
    prevLog = clean(rtc.log, rtc.logLen);
    prevUptimeMs = rtc.uptimeMs;
    if (r == ESP_RST_SW) why = clean(rtc.why, strnlen(rtc.why, sizeof rtc.why));
  }
  rtc.magic = MAGIC;
  rtc.logLen = 0;
  rtc.uptimeMs = 0;
  rtc.why[0] = 0;

  String crash = crashSummary();
  // Restart history in flash: one JSON object per start, newest first, at most 10.
  Preferences p;
  p.begin("diag", false);
  uint32_t n = p.getUInt("n", 0) + 1;
  p.putUInt("n", n);
  startNo = n;
  String h = p.getString("h", "");
  String e = "{\"n\":" + String(n) + ",\"reason\":" + jsonEsc(reasonText(r)) + ",\"code\":" + String((int)r) +
             ",\"ranS\":" + String(kept ? (long)(prevUptimeMs / 1000) : -1L) + ",\"why\":" + jsonEsc(why) +
             ",\"crash\":" + jsonEsc(crash) + ",\"fw\":\"" AC_FW_VERSION "\"}";
  int count = 1;
  String keep;
  for (int at = 0, k = 0; at < (int)h.length() && count < 10; k++) {   // h is "{...}\n{...}\n"
    int nl = h.indexOf('\n', at);
    if (nl < 0) break;
    keep += h.substring(at, nl + 1);
    count++;
    at = nl + 1;
  }
  h = e + "\n" + keep;
  p.putString("h", h);
  p.end();
  history = "[" + h + "]";
  history.replace("}\n{", "},{");
  history.replace("\n", "");
  logf("Start #%lu: %s%s%s%s", (unsigned long)n, reasonText(r), why.length() ? " (" : "", why.c_str(), why.length() ? ")" : "");
  if (kept) logf("Had been running for %lu s before this start", (unsigned long)(prevUptimeMs / 1000));
  if (crash.length()) logf("Crash details: %s", crash.c_str());
}

// Saved events: a few lines in flash that survive power-off (the RTC log doesn't). Newest first, at most 12.
// For things worth knowing after a power cycle: Wi-Fi drop-outs, update failures. Not for frequent events
// (flash wear), and never from an interrupt or a Wi-Fi event handler.
void saveEvent(const char *text) {
  char line[200];
  unsigned long s = millis() / 1000;
  snprintf(line, sizeof line, "start #%lu, %lu:%02lu:%02lu in: %s", (unsigned long)startNo, s / 3600, (s / 60) % 60, s % 60, text);
  for (char *c = line; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
  Preferences p;
  if (!p.begin("diag", false)) return;
  String ev = p.getString("ev", "");
  String keep = String(line) + "\n";
  int count = 1;
  for (int at = 0; at < (int)ev.length() && count < 12; count++) {
    int nl = ev.indexOf('\n', at);
    if (nl < 0) break;
    keep += ev.substring(at, nl + 1);
    at = nl + 1;
  }
  p.putString("ev", keep);
  p.end();
}
String events() {
  Preferences p;
  if (!p.begin("diag", true)) return "[]";
  String ev = p.getString("ev", "");
  p.end();
  String o = "[";
  for (int at = 0; at < (int)ev.length();) {
    int nl = ev.indexOf('\n', at);
    if (nl < 0) break;
    if (o.length() > 1) o += ",";
    o += jsonEsc(ev.substring(at, nl));
    at = nl + 1;
  }
  return o + "]";
}

void addLog(const char *line, size_t n) {
  portENTER_CRITICAL(&mux);
  if (rtc.magic == MAGIC) {
    if (n > LOG_SIZE / 2) n = LOG_SIZE / 2;
    if (rtc.logLen + n > LOG_SIZE) {             // drop the oldest lines, whole lines only
      size_t drop = rtc.logLen + n - LOG_SIZE + LOG_SIZE / 4;
      while (drop < rtc.logLen && rtc.log[drop - 1] != '\n') drop++;
      if (drop > rtc.logLen) drop = rtc.logLen;
      memmove(rtc.log, rtc.log + drop, rtc.logLen - drop);
      rtc.logLen -= drop;
    }
    memcpy(rtc.log + rtc.logLen, line, n);
    rtc.logLen += n;
  }
  portEXIT_CRITICAL(&mux);
}

void tick(unsigned long now) {
  rtc.uptimeMs = now;
  if (now - lastHealthMs >= 10UL * 60000UL || !lastHealthMs) {    // every 10 minutes: memory health
    lastHealthMs = now ? now : 1;
    logf("Health: free memory %lu bytes (lowest %lu), largest block %lu", (unsigned long)ESP.getFreeHeap(),
         (unsigned long)ESP.getMinFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
  }
}

void noteRestart(const char *why) { strlcpy(rtc.why, why, sizeof rtc.why); }

String logText() {
  portENTER_CRITICAL(&mux);
  String cur;
  if (rtc.magic == MAGIC) cur.concat(rtc.log, rtc.logLen);
  portEXIT_CRITICAL(&mux);
  return cur;
}

String json() {
  return "{\"uptimeMs\":" + String(millis()) + ",\"prevUptimeMs\":" + String(prevUptimeMs) + ",\"heap\":" + String(ESP.getFreeHeap()) +
         ",\"heapMin\":" + String(ESP.getMinFreeHeap()) + ",\"heapBlock\":" + String(ESP.getMaxAllocHeap()) +
         ",\"restarts\":" + history + ",\"events\":" + events() + ",\"prevLog\":" + jsonEsc(prevLog) + ",\"log\":" + jsonEsc(logText()) + "}";
}

void clearHistory() {
  Preferences p;
  p.begin("diag", false);
  p.remove("h");
  p.remove("ev");
  p.end();
  history = "[]";
  prevLog = String();
  logf("Diagnostics: restart history cleared");
}

}  // namespace diag
