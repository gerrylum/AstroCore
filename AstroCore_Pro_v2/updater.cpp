// "Check for updates": the board asks GitHub for the latest full release of the
// firmware, and on request downloads its firmware.bin and installs it over the
// air. Needs the home Wi-Fi connection (the droid's own network has no internet).
//
// Releases: https://github.com/gerrylum/AstroCore/releases. The repository must be
// public, a release must not be a draft or pre-release, its tag must be a version
// number higher than AC_FW_VERSION (v1.1, 1.0.1, ...), and it must have an asset
// named exactly "firmware.bin".
//
// Update mode: a secure connection needs ~45-70 KB in one piece, and with both Wi-Fi networks, the web server,
// sound and the SD card running the board has well under that (no PSRAM). So "Check for updates" and "Install"
// save the job in RTC memory and restart the board; the next start runs only home Wi-Fi and the job
// (runBootJob), saves the result in flash, and restarts normally. The job is cleared before it runs, so a
// problem in update mode always leads back to a normal start. Neither restart plays the startup sound.
#include "astrocore.h"
#include <WiFi.h>
#include <Preferences.h>
#include <esp_attr.h>
#include <NetworkClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <Update.h>
#include "rootcerts.h"

namespace updater {
namespace {

const char *API_URL = "https://api.github.com/repos/gerrylum/AstroCore/releases/latest";
const char *ASSET_NAME = "firmware.bin";
const size_t MAX_REPLY = 64 * 1024;          // a release description longer than this is cut off by the board
const size_t MAX_NOTES = 1200;

enum State { S_IDLE, S_CHECKING, S_UPTODATE, S_AVAILABLE, S_INSTALLING, S_DONE, S_FAILED };
volatile State state = S_IDLE;
volatile int pct = 0;
volatile bool running = false;
unsigned long checkedAtMs = 0;
SemaphoreHandle_t mtx;                       // guards the strings below
volatile const char *step = "idle";         // what the job is doing right now (shown if the web watchdog fires)
String latest, latestDate, notes, url, err;
uint32_t binSize = 0;
bool inUpdateMode = false;                   // this start is update mode: nothing else is running
unsigned long restartAtMs = 0;               // normal mode: restart into update mode at this time

// Survives a software restart, not a power cut. magic says the rest is valid.
struct BootJob { uint32_t magic; uint8_t job; uint8_t quiet; };
const uint32_t JOB_MAGIC = 0x55504A42, QUIET_MAGIC = 0x51554954;
RTC_NOINIT_ATTR BootJob bootJob;
bool quietThisBoot = false;

// The result of an update-mode job, kept in flash for the next normal start to show.
void saveResult() {
  Preferences p;
  if (!p.begin("upd", false)) return;
  p.putUChar("st", (uint8_t)state);
  p.putString("lat", latest); p.putString("ld", latestDate); p.putString("notes", notes);
  p.putString("url", url); p.putUInt("size", binSize); p.putString("err", err);
  p.end();
}
void loadResult() {
  Preferences p;
  if (!p.begin("upd", false)) return;
  if (p.isKey("st")) {
    state = (State)p.getUChar("st", S_IDLE);
    latest = p.getString("lat", ""); latestDate = p.getString("ld", ""); notes = p.getString("notes", "");
    url = p.getString("url", ""); binSize = p.getUInt("size", 0); err = p.getString("err", "");
    checkedAtMs = millis();
    if (state == S_CHECKING || state == S_INSTALLING || state == S_DONE) { state = S_FAILED; err = "The update was interrupted. Nothing was changed; try again."; }
    p.clear();                                 // shown once, on this start
  }
  p.end();
}
void leaveUpdateMode(const char *why) {
  saveResult();
  bootJob.magic = QUIET_MAGIC; bootJob.quiet = 1;
  diag::noteRestart(why);
  logf("Update mode: done, restarting normally");
  delay(200);
  ESP.restart();
}

String jsonEscape(const String &s) {
  String o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c >= 0x20) o += c;
  }
  return o + "\"";
}

void setErr(const String &e) {
  xSemaphoreTake(mtx, portMAX_DELAY); err = e; xSemaphoreGive(mtx);
  state = S_FAILED;
  logf("Update: %s", e.c_str());
}

// Finds "key": after `from` and returns the index just past the colon, or -1.
int findKey(const String &s, const char *key, int from) {
  String k = String("\"") + key + "\"";
  int i = s.indexOf(k, from);
  if (i < 0) return -1;
  i += k.length();
  while (i < (int)s.length() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++;
  if (i >= (int)s.length() || s[i] != ':') return -1;
  i++;
  while (i < (int)s.length() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) i++;
  return i;
}

// Reads a JSON string starting at s[i] (must be a quote). Returns the index after it, or -1.
int readStr(const String &s, int i, String &out, size_t maxLen = 4096) {
  out = "";
  if (i < 0 || i >= (int)s.length() || s[i] != '"') return -1;
  for (i++; i < (int)s.length(); i++) {
    char c = s[i];
    if (c == '"') return i + 1;
    if (c == '\\' && i + 1 < (int)s.length()) {
      char e = s[++i];
      if (e == 'n') c = '\n';
      else if (e == 't') c = ' ';
      else if (e == 'r') continue;
      else if (e == 'u' && i + 4 < (int)s.length()) {
        unsigned v = strtoul(s.substring(i + 1, i + 5).c_str(), nullptr, 16);
        i += 4;
        if (v < 0x80) c = (char)v;
        else {                               // re-encode as UTF-8 (surrogate pairs become '?')
          if (out.length() + 3 <= maxLen) {
            if (v >= 0xD800 && v <= 0xDFFF) out += '?';
            else if (v < 0x800) { out += (char)(0xC0 | (v >> 6)); out += (char)(0x80 | (v & 0x3F)); }
            else { out += (char)(0xE0 | (v >> 12)); out += (char)(0x80 | ((v >> 6) & 0x3F)); out += (char)(0x80 | (v & 0x3F)); }
          }
          continue;
        }
      } else c = e;                          // \" \\ \/
    }
    if (out.length() < maxLen) out += c;
  }
  return -1;
}

// Compares version numbers like "1.0", "v1.0.2" part by part. <0: a older, 0: same, >0: a newer.
// Returns false if `a` has no number at all.
bool parseVer(const String &v, int parts[4]) {
  int i = 0, n = 0;
  if (i < (int)v.length() && (v[i] == 'v' || v[i] == 'V')) i++;
  for (int p = 0; p < 4; p++) parts[p] = 0;
  for (int p = 0; p < 4; p++) {
    if (i >= (int)v.length() || !isdigit((unsigned char)v[i])) break;
    while (i < (int)v.length() && isdigit((unsigned char)v[i])) parts[p] = parts[p] * 10 + (v[i++] - '0');
    n++;
    if (i < (int)v.length() && v[i] == '.') i++; else break;
  }
  return n > 0;
}
int cmpVer(const int a[4], const int b[4]) {
  for (int p = 0; p < 4; p++) if (a[p] != b[p]) return a[p] < b[p] ? -1 : 1;
  return 0;
}

// What went wrong on a secure connection, in words: which server, the TLS library's reason, and free memory.
String tlsWhy(NetworkClientSecure &c, const String &host) {
  char buf[120] = {0};
  int e = c.lastError(buf, sizeof buf);
  String w = "server " + host;
  if (e) w += ", " + String(buf) + " (" + String(e) + ")";
  w += ", free memory " + String(ESP.getFreeHeap()) + " / largest block " + String(ESP.getMaxAllocHeap());
  return w;
}
String hostOf(const String &u) {
  int a = u.indexOf("://"); a = a < 0 ? 0 : a + 3;
  int b = u.indexOf('/', a);
  return u.substring(a, b < 0 ? u.length() : b);
}

// The trusted roots for a server: only what it needs, since each root costs memory in the handshake.
const char *rootsFor(const String &host) {
  if (host == "github.com" || host == "api.github.com") return ROOTS_GITHUB;
  if (host.endsWith(".githubusercontent.com")) return ROOTS_FILES;
  return ROOTS_ALL;
}
// A secure connection needs about 45 KB in one piece. Below that it fails, and the Wi-Fi driver (which needs
// memory for every packet) can seize up with it, so stop early with a clear message instead.
const uint32_t MIN_BLOCK = 50000;
bool memOk(const char *stepName) {
  uint32_t f = ESP.getFreeHeap(), b = ESP.getMaxAllocHeap();
  logf("Update: memory before %s: free %lu, largest block %lu", stepName, (unsigned long)f, (unsigned long)b);
  if (b >= MIN_BLOCK) return true;
  String t = String("Not enough free memory to ") + stepName + " (largest block " + String(b / 1024) + " KB, needs " + String(MIN_BLOCK / 1024) +
             " KB). Restart the board and try again.";
  diag::saveEvent(("Update: " + t).c_str());
  setErr(t);
  return false;
}

void doCheckOnce(bool *retry);
void doCheck() {
  bool retry = false;
  doCheckOnce(&retry);
  if (retry) { logf("Update: trying the check once more"); delay(1500); doCheckOnce(&retry); }
}

void doCheckOnce(bool *retry) {
  *retry = false;
  if (!memOk("check")) return;
  NetworkClientSecure c;
  c.setCACert(rootsFor("api.github.com"));
  c.setHandshakeTimeout(20);
  HTTPClient h;
  h.setTimeout(15000);
  h.setReuse(false);                           // never keep a connection (and its socket) open after we're done
  h.setUserAgent("AstroCore/" AC_FW_VERSION);  // GitHub's API refuses requests without one
  step = "check: connecting";
  if (!h.begin(c, API_URL)) { setErr("Couldn't start the connection."); return; }
  h.addHeader("Accept", "application/vnd.github+json");
  int code = h.GET();
  step = "check: reading reply";
  if (code < 0) {
    String t = "Update check failed: " + HTTPClient::errorToString(code) + ", " + tlsWhy(c, "api.github.com");
    logf("%s", t.c_str());
    diag::saveEvent(t.c_str());
    h.end(); c.stop(); setErr("Couldn't reach GitHub (" + HTTPClient::errorToString(code) + "). Check that your home Wi-Fi has internet."); return;
  }
  if (code == 404) { h.end(); setErr("No release found. The firmware repository may be private, or nothing has been released yet."); return; }
  if (code == 403 || code == 429) { h.end(); setErr("GitHub is limiting requests from your network. Try again in an hour."); return; }
  if (code != 200) { h.end(); setErr("GitHub answered with error " + String(code) + "."); return; }
  int len = h.getSize();
  if (len > (int)MAX_REPLY) { h.end(); setErr("GitHub's reply was too big."); return; }
  String body = h.getString();
  step = "check: closing";
  h.end();
  c.stop();
  step = "check: reading release";
  if (!body.length() && !*retry) { logf("Update: GitHub's reply was empty"); *retry = true; return; }   // happens now and then; one retry
  if (!body.length() || body.length() > MAX_REPLY) { setErr("GitHub's reply was empty or too big."); return; }

  String tag, n, u, a;
  readStr(body, findKey(body, "tag_name", 0), tag, 40);
  String pub;
  readStr(body, findKey(body, "published_at", 0), pub, 30);   // the release's own date comes before its assets
  readStr(body, findKey(body, "body", 0), n, MAX_NOTES);
  uint32_t size = 0;
  int at = findKey(body, "assets", 0);
  while (at >= 0) {                            // find the asset named firmware.bin
    int k = findKey(body, "name", at);
    if (k < 0) break;
    int next = readStr(body, k, a, 80);
    at = next < 0 ? k + 1 : next;
    if (next < 0 || a != ASSET_NAME) continue;
    int sk = findKey(body, "size", at);
    if (sk >= 0) size = strtoul(body.c_str() + sk, nullptr, 10);
    readStr(body, findKey(body, "browser_download_url", at), u, 300);
    break;
  }
  body = String();                             // free it before anything else

  int have[4], got[4];
  parseVer(AC_FW_VERSION, have);
  if (!tag.length() || !parseVer(tag, got)) { setErr("The latest release (" + tag + ") isn't tagged with a version number."); return; }
  int c2 = cmpVer(got, have);
  String ver = tag[0] == 'v' || tag[0] == 'V' ? tag.substring(1) : tag;
  xSemaphoreTake(mtx, portMAX_DELAY);
  latest = ver; latestDate = pub.substring(0, 10); notes = n; url = u; binSize = size; err = "";
  xSemaphoreGive(mtx);
  checkedAtMs = millis();
  if (c2 <= 0) { state = S_UPTODATE; logf("Update: up to date (this %s, latest release %s)", AC_FW_VERSION, ver.c_str()); return; }
  if (!u.length()) { setErr("Version " + ver + " is out, but its release has no firmware.bin attached."); return; }
  state = S_AVAILABLE;
  logf("Update: version %s is available (%u bytes)", ver.c_str(), (unsigned)size);
}

void doInstall() {
  String u;
  xSemaphoreTake(mtx, portMAX_DELAY); u = url; xSemaphoreGive(mtx);
  if (!inUpdateMode) audio::stop();           // in update mode sound was never started
  pct = 0;
  logf("Update: downloading %s", u.c_str());
  // GitHub answers the download link with a redirect to its file server. Ask for that address first, on its own
  // connection, then download from the file server on a completely fresh one: letting one connection follow the
  // redirect to a different server failed on real boards ("connection refused").
  String from = u;
  {
    if (!memOk("ask github.com for the download")) return;
    NetworkClientSecure c0;
    c0.setCACert(rootsFor(hostOf(from)));
    c0.setHandshakeTimeout(20);
    HTTPClient h;
    h.setTimeout(15000);
    h.setReuse(false);
    h.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);
    h.setUserAgent("AstroCore/" AC_FW_VERSION);
    const char *keep[] = {"Location"};
    h.collectHeaders(keep, 1);
    if (!h.begin(c0, from)) { setErr("Couldn't start the download."); return; }
    step = "install: asking github.com";
    int code = h.sendRequest("HEAD");
    if (code < 0) {
      String why = tlsWhy(c0, hostOf(from));
      String t = "Update: couldn't reach " + hostOf(from) + ": " + HTTPClient::errorToString(code) + ", " + why;
      logf("%s", t.c_str());
      diag::saveEvent(t.c_str());
      h.end(); c0.stop(); setErr("Couldn't reach " + hostOf(from) + " (" + HTTPClient::errorToString(code) + "). Nothing was changed; try again."); return;
    }
    String loc = h.header("Location");
    h.end();
    c0.stop();
    if (code >= 300 && code < 400 && loc.startsWith("https://")) {
      logf("Update: GitHub sent the download to %s", hostOf(loc).c_str());
      from = loc;
    } else if (code != 200) { setErr("GitHub answered the download with error " + String(code) + ". Nothing was changed; try again."); return; }
  }
  if (!memOk("download")) return;
  NetworkClientSecure c;                       // fresh connection for the file server
  c.setCACert(rootsFor(hostOf(from)));
  c.setHandshakeTimeout(20);
  HTTPUpdate hu(20000);
  hu.rebootOnUpdate(false);
  hu.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);   // in case the file server redirects again
  hu.onProgress([](int cur, int total) { if (total > 0) pct = (int)((int64_t)cur * 100 / total); });
  step = "install: downloading";
  t_httpUpdate_return r = hu.update(c, from, AC_FW_VERSION);
  String dlWhy = r == HTTP_UPDATE_OK ? String() : tlsWhy(c, hostOf(from));   // read before closing
  c.stop();
  if (r == HTTP_UPDATE_OK) {
    pct = 100;
    state = S_DONE;
    logf("Update: installed, restarting");
    if (inUpdateMode) {                        // the new firmware shows "up to date" and starts quietly
      xSemaphoreTake(mtx, portMAX_DELAY); err = ""; xSemaphoreGive(mtx);
      state = S_UPTODATE;
      leaveUpdateMode("update installed from GitHub");
    }
    diag::noteRestart("update installed from GitHub");
    delay(2500);                               // let the page see "restarting"
    ESP.restart();
  }
  String e = hu.getLastErrorString();
  int code = hu.getLastError();
  if (code == HTTP_UE_TOO_LESS_SPACE) e = "The new firmware is too big for this board's flash layout. Install it over USB instead.";
  else if (code == HTTP_UE_BIN_VERIFY_HEADER_FAILED || code == HTTP_UE_BIN_FOR_WRONG_FLASH) e = "The downloaded file isn't valid firmware for this board. Nothing was changed.";
  else {
    String t = "Update: download from " + hostOf(from) + " failed: " + e + ", " + dlWhy;
    logf("%s", t.c_str());
    diag::saveEvent(t.c_str());
    e = "The download from " + hostOf(from) + " failed (" + e + "). Nothing was changed; try again.";
  }
  setErr(e);
}

void jobTask(void *arg) {
  int job = (int)(intptr_t)arg;
  if (job == 1) doCheck(); else doInstall();
  step = "idle";
  running = false;
  vTaskDelete(nullptr);
}

bool start(int job, String *why) {
  if (running) { if (why) *why = "Already busy with an update."; return false; }
  if (web::uploadBusy()) { if (why) *why = "Wait until the file upload has finished."; return false; }
  if (!web::homeIp().length()) { if (why) *why = "Connect the droid to your home Wi-Fi first. It downloads updates through it."; return false; }
  if (restartAtMs) { if (why) *why = "Already restarting into update mode."; return false; }
  state = job == 1 ? S_CHECKING : S_INSTALLING;
  xSemaphoreTake(mtx, portMAX_DELAY); err = ""; xSemaphoreGive(mtx);
  bootJob.magic = JOB_MAGIC; bootJob.job = (uint8_t)job;
  diag::noteRestart(job == 1 ? "update mode: check for updates" : "update mode: install the update");
  logf("Update: restarting into update mode to %s", job == 1 ? "check for updates" : "install the update");
  restartAtMs = millis() + 1500;               // time for the page to get its answer
  return true;
}

}  // namespace

void begin() {
  if (!mtx) mtx = xSemaphoreCreateMutex();
  loadResult();
}

bool quietBoot() {
  if (bootJob.magic == QUIET_MAGIC && bootJob.quiet) { bootJob.magic = 0; quietThisBoot = true; }
  return quietThisBoot;
}

bool bootJobPending() { return bootJob.magic == JOB_MAGIC && (bootJob.job == 1 || bootJob.job == 2); }

void tick(unsigned long now) {
  if (restartAtMs && (long)(now - restartAtMs) >= 0) { restartAtMs = 0; ESP.restart(); }
}

void runBootJob() {
  int job = bootJob.job;
  bootJob.magic = 0;                           // cleared first: a crash in update mode leads to a normal start
  inUpdateMode = true;
  if (!mtx) mtx = xSemaphoreCreateMutex();
  pinMode(pins::LED, OUTPUT);
  logf("Update mode: %s. Only home Wi-Fi and the update are running.", job == 2 ? "installing the update" : "checking for updates");
  state = job == 2 ? S_INSTALLING : S_CHECKING;
  if (!S.homeSsid[0]) { setErr("Connect the droid to your home Wi-Fi first. It downloads updates through it."); leaveUpdateMode("update mode: no home Wi-Fi"); }
  WiFi.mode(WIFI_STA);
  WiFi.begin(S.homeSsid, S.homePass[0] ? S.homePass : nullptr);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) { digitalWrite(pins::LED, (millis() / 250) % 2); delay(50); }
  if (WiFi.status() != WL_CONNECTED) {
    setErr(String("In update mode the droid couldn't join ") + S.homeSsid + ". Nothing was changed; try again.");
    leaveUpdateMode("update mode: couldn't join home Wi-Fi");
  }
  logf("Update mode: on %s, free memory %lu, largest block %lu", S.homeSsid, (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
  // The job in its own task (TLS wants a big stack), at idle priority on core 0 so a long handshake never starves
  // the idle task the task watchdog watches; this start just blinks the LED until it's done.
  running = true;
  if (xTaskCreatePinnedToCore(jobTask, "update", 16384, (void *)(intptr_t)1, tskIDLE_PRIORITY, nullptr, 0) != pdPASS) { running = false; setErr("Couldn't start the update."); }
  while (running) { digitalWrite(pins::LED, (millis() / 120) % 2); delay(50); }
  if (job == 2 && state == S_AVAILABLE) {     // still newer: install it (restarts into the new firmware on success)
    state = S_INSTALLING;
    running = true;
    if (xTaskCreatePinnedToCore(jobTask, "update", 16384, (void *)(intptr_t)2, tskIDLE_PRIORITY, nullptr, 0) != pdPASS) { running = false; setErr("Couldn't start the update."); }
    while (running) { digitalWrite(pins::LED, (millis() / 60) % 2); delay(50); }
  }
  leaveUpdateMode(job == 2 ? "update mode: install finished" : "update mode: check finished");
}

bool busy() { return running || restartAtMs || state == S_INSTALLING || state == S_DONE; }
const char *phase() { return (const char *)step; }

bool startCheck(String *why) { return start(1, why); }

bool startInstall(String *why) {
  if (state != S_AVAILABLE) { if (why) *why = "Check for updates first."; return false; }
  return start(2, why);
}

String statusJson() {
  static const char *ST[] = {"idle", "checking", "uptodate", "available", "installing", "done", "failed"};
  xSemaphoreTake(mtx, portMAX_DELAY);
  String o = String("{\"state\":\"") + ST[state] + "\",\"current\":\"" AC_FW_VERSION "\",\"currentDate\":\"" AC_FW_DATE "\",\"latest\":" + jsonEscape(latest) +
             ",\"latestDate\":" + jsonEscape(latestDate) +
             ",\"notes\":" + jsonEscape(notes) + ",\"size\":" + String(binSize) + ",\"pct\":" + String((int)pct) +
             ",\"error\":" + jsonEscape(err) + ",\"checkedAgo\":" + String(checkedAtMs ? (long)((millis() - checkedAtMs) / 1000) : -1L) +
             ",\"online\":" + (web::homeIp().length() ? "true" : "false") + "}";
  xSemaphoreGive(mtx);
  return o;
}

}  // namespace updater
