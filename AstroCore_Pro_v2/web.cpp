// AstroCore Pro v2 - Wi-Fi (own access point + optional home network), settings page,
// SD card file manager, firmware upload
#include "astrocore.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <vector>
#include <algorithm>
#include "webpage.h"


namespace web {
namespace {
WebServer server(80);
DNSServer dns;
volatile bool apOn = false, wantOn = false;
// Web watchdog: the web task notes the time and what it's doing; the control loop (other core) restarts the board
// if that stops for WEB_FROZEN_MS, so a stuck page fixes itself and the restart reason says where it was stuck.
volatile unsigned long webBeatMs = 0;
volatile const char *webPhase = "starting";
const unsigned long WEB_FROZEN_MS = 45000;
String apSsid;
String apDefault;                      // AstroCore-XXXX from the chip ID
volatile bool apRestart = false;       // restartAp(): new name or password
String apNameNow() { return S.wifiSsid[0] ? String(S.wifiSsid) : S.droidName[0] ? String(S.droidName) : apDefault; }
unsigned long lastClientMs = 0;
volatile bool uploading = false;

// Home Wi-Fi: joined as well as the droid's own network. If it can't be found the
// board stops searching (searching makes the droid's own network hop channels,
// which disconnects phones) and retries every few minutes while nobody's connected.
enum HomeState { H_OFF, H_CONNECTING, H_CONNECTED, H_FAILED, H_TRIAL };
volatile HomeState homeState = H_OFF;
unsigned long homeTryMs = 0, homeRetryMs = 0;
volatile bool homeKick = false;              // settings changed / "Connect now"
const unsigned long HOME_CONNECT_MS = 20000;
const unsigned long HOME_RETRY_MS = 5UL * 60000UL;
String sdUpErr, sdUpPath;

// Network list for the page: an async scan run from the web task, results kept as JSON.
enum ScanState { SC_IDLE, SC_RUNNING, SC_DONE, SC_FAILED };
ScanState scanState = SC_IDLE;
bool scanWanted = false, scanResume = false;
unsigned long scanStartMs = 0, scanDoneMs = 0;
String scanNets = "[]";
const unsigned long SCAN_TIMEOUT_MS = 15000;

// Trying a new network from the page: it only replaces the saved one once it connects.
// If it fails the saved network (if any) is rejoined, so a typo can't strand the board.
enum TryState { TR_IDLE, TR_TRYING, TR_OK, TR_FAILED };
TryState tryState = TR_IDLE;
bool tryWanted = false;
char trySsid[33] = "", tryPass[65] = "";
const char *tryWhy = "";
unsigned long tryStartMs = 0, tryDoneMs = 0;
const unsigned long TRY_MAX_MS = 25000;
// Filled in by the Wi-Fi event task when the home connection drops or is refused.
volatile uint8_t staReason = 0, staAuthFails = 0, staNotFound = 0;

// Sorts a disconnect reason into what the page tells the user.
const char *reasonWhy(uint8_t r) {
  switch (r) {
    case WIFI_REASON_AUTH_FAIL: case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT: case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_MIC_FAILURE: case WIFI_REASON_802_1X_AUTH_FAILED:
    case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:          // password given for an open network, or the reverse
      return "auth";
    case WIFI_REASON_NO_AP_FOUND: case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
      return "notfound";
    case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD: case WIFI_REASON_BEACON_TIMEOUT: case WIFI_REASON_ASSOC_FAIL:
    case WIFI_REASON_CONNECTION_FAIL: case WIFI_REASON_AUTH_EXPIRE:
      return "weak";
    default: return "timeout";
  }
}

void onStaDisconnected(arduino_event_id_t, arduino_event_info_t info) {
  uint8_t r = info.wifi_sta_disconnected.reason;
  staReason = r;
  const char *w = reasonWhy(r);
  if (w[0] == 'a') staAuthFails = staAuthFails + 1;
  else if (w[0] == 'n') staNotFound = staNotFound + 1;
}

bool isEnterprise(wifi_auth_mode_t m) {
  return m == WIFI_AUTH_ENTERPRISE || m == WIFI_AUTH_WPA3_ENT_192 || m == WIFI_AUTH_WPA3_ENTERPRISE ||
         m == WIFI_AUTH_WPA2_WPA3_ENTERPRISE || m == WIFI_AUTH_WPA_ENTERPRISE;
}

String jsonStr(const String &s) {
  String o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if (c == '\n') o += "\\n";
    else if ((uint8_t)c >= 0x20) o += c;
  }
  return o + "\"";
}

void sendJson(const String &body, int code = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}

void handleStatus() {
  ControlStatus s = controlStatus();
  String o; o.reserve(512);
  o += "{\"fw\":\"" AC_FW_VERSION "\",\"fwDate\":\"" AC_FW_DATE "\"";
  o += ",\"uptime\":" + String(millis() / 1000);
  o += ",\"vin\":" + String(s.vin, 2);
  o += ",\"lowBatt\":" + String(s.lowBattery ? "true" : "false");
  o += ",\"ch3\":" + String(s.ch3Us) + ",\"ch4\":" + String(s.ch4Us) + ",\"ch5\":" + String(s.ch5Us);
  o += ",\"dome\":" + String(s.domeDeg, 1) + ",\"target\":" + String(s.targetDeg, 0);
  o += ",\"servoType\":" + String(s.servoType) + ",\"spin\":" + String(s.spinPct, 0);
  o += ",\"motionInput\":" + String(s.motionInput) + ",\"motionMode\":" + (s.motionMode ? "true" : "false");
  o += ",\"motionNow\":" + String(s.motionNow ? "true" : "false") + ",\"motionWarming\":" + (s.motionWarming ? "true" : "false");
  o += ",\"motionLeft\":" + String(s.motionLeftS);
  o += ",\"anim\":" + jsonStr(s.animName) + ",\"animMs\":" + String(s.animMs);
  o += ",\"personality\":" + String(s.personality ? "true" : "false");
  o += ",\"volLevel\":" + String(s.volumeLevel) + ",\"muted\":" + (s.muted ? "true" : "false") + ",\"volPct\":" + String(audio::volumePct());
  o += ",\"sd\":" + String(s.soundsOk ? "true" : "false") + ",\"tracks\":" + String(audio::randomCount());
  o += ",\"playing\":" + String(audio::busy() ? "true" : "false") + ",\"lastTrack\":" + String(audio::lastTrack());
  o += ",\"now\":" + jsonStr(audio::nowPlaying());
  o += ",\"audioErr\":" + jsonStr(audio::lastError());
  o += ",\"clients\":" + String(WiFi.softAPgetStationNum());
  static const char *HS[] = {"off", "connecting", "connected", "failed", "trying"};
  static const char *TS[] = {"idle", "trying", "ok", "failed"};
  o += ",\"homeState\":\"" + String(HS[homeState]) + "\",\"homeSsid\":" + jsonStr(S.homeSsid);
  o += ",\"homeIp\":\"" + (homeState == H_CONNECTED ? WiFi.localIP().toString() : String()) + "\"";
  o += ",\"homeRssi\":" + String(homeState == H_CONNECTED ? (int)WiFi.RSSI() : 0);
  o += ",\"tryState\":\"" + String(TS[tryState]) + "\",\"trySsid\":" + jsonStr(trySsid) + ",\"tryWhy\":\"" + tryWhy + "\"";
  o += ",\"tryAge\":" + String(tryState == TR_OK || tryState == TR_FAILED ? (millis() - tryDoneMs) / 1000 : 0);
  o += ",\"apSsid\":" + jsonStr(apSsid) + ",\"apIp\":\"" + WiFi.softAPIP().toString() + "\"";
  o += ",\"apNext\":" + jsonStr(apNameNow());       // the network name after the next restart
  o += ",\"name\":" + jsonStr(S.droidName) + ",\"setupDone\":" + String(S.setupDone ? "true" : "false");
  o += ",\"quietOn\":" + String(S.quietOn ? "true" : "false") + ",\"quiet\":" + String(clk::quietState());
  o += ",\"quietFrom\":" + String(S.quietFrom) + ",\"quietUntil\":" + String(S.quietUntil) + ",\"quietMode\":" + String(S.quietMode);
  o += ",\"clock\":\"" + clk::hhmm() + "\",\"clockFrom\":\"" + clk::source() + "\"";
  o += ",\"heap\":" + String(ESP.getFreeHeap());
  o += "}";
  sendJson(o);
}

void handleSet() {
  String errs;
  int n = 0;
  for (int i = 0; i < server.args(); i++) {
    String k = server.argName(i);
    if (k == "plain") continue;
    String err;
    if (k.startsWith("home")) homeKick = true;           // home network changed: reconnect
    if (settingsSet(k.c_str(), server.arg(i).c_str(), &err)) n++;
    else { errs += err; errs += "; "; }
  }
  controlCommand(CMD_REAPPLY_OUTPUTS);
  clk::applyTz();
  bool saved = n > 0 && settingsSave();                // page changes are kept straight away
  sendJson("{\"ok\":" + String(errs.length() ? "false" : "true") + ",\"applied\":" + String(n) + ",\"saved\":" + (saved ? "true" : "false") + ",\"error\":" + jsonStr(errs) + "}");
}

void handleCmd() {
  String c = server.arg("c");
  int n = server.arg("n").toInt();
  bool ok = true;
  if (c == "play") ok = controlCommand(CMD_PLAY_TRACK, n);
  else if (c == "random") ok = controlCommand(CMD_PLAY_RANDOM);
  else if (c == "stop") ok = controlCommand(CMD_STOP_SOUND);
  else if (c == "quiettest") ok = controlCommand(CMD_QUIET_TEST, n);   // a random sound at quiet-hours volume level n
  else if (c == "stopall") ok = controlCommand(CMD_STOP_ALL);          // the app's Stop everything button
  else if (c == "vol") ok = controlCommand(CMD_VOLUME_STEP, n);          // n = +1 / -1
  else if (c == "vollevel") ok = controlCommand(CMD_SET_VOLUME_LEVEL, n);
  else if (c == "mute") ok = controlCommand(CMD_MUTE, n);                // 0 / 1 / 2 = toggle
  else if (c == "personality") ok = controlCommand(CMD_SET_PERSONALITY, n);
  else if (c == "center") ok = controlCommand(CMD_CENTER);
  else if (c == "goto") ok = controlCommand(CMD_GOTO_DEG, n);
  else if (c == "spin") ok = controlCommand(CMD_SPIN, n, server.arg("ms").toInt());
  else if (c == "hold") ok = controlCommand(CMD_DOME_HOLD, n);
  else if (c == "spinhold") ok = controlCommand(CMD_DOME_SPIN_HOLD, n);   // continuous servo slider: -100..100 % of the spin speed, resent while held
  else if (c == "motion") ok = controlCommand(CMD_SET_MOTION_MODE, n);
  else if (c == "randmove") ok = controlCommand(CMD_RANDOM_MOVE);
  else if (c == "fav") ok = favorites::play(n);
  else if (c == "playfile") {
    String p = server.arg("path");
    ok = storage::soundsOk() && favorites::validPath(p);
    if (ok) audio::playFile(p.c_str());
  }
  else if (c == "reboot") { sendJson("{\"ok\":true}"); diag::noteRestart("restart from the app"); delay(300); ESP.restart(); }
  else ok = false;
  sendJson(String("{\"ok\":") + (ok ? "true" : "false") + "}");
}

bool fwRejected = false;                     // a manual upload arrived while the updater was busy

void handleUploadDone() {
  if (fwRejected) { fwRejected = false; uploading = false; sendJson("{\"ok\":false,\"error\":\"An update is already being installed.\"}"); return; }
  bool ok = !Update.hasError();
  sendJson(ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":" + jsonStr(Update.errorString()) + "}");
  uploading = false;
  if (ok) { diag::noteRestart("firmware update over Wi-Fi"); delay(500); ESP.restart(); }
}

void handleUploadChunk() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    fwRejected = updater::busy();
    if (fwRejected) { logf("Firmware upload refused: an update is being installed"); return; }
    uploading = true;
    audio::stop();
    logf("Firmware upload: %s", u.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) logf("Update begin failed: %s", Update.errorString());
  } else if (fwRejected) {
    return;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    beat();
    if (Update.write(u.buf, u.currentSize) != u.currentSize) logf("Update write failed");
  } else if (u.status == UPLOAD_FILE_END) {
    if (Update.end(true)) logf("Firmware upload complete: %u bytes", u.totalSize);
    else logf("Firmware upload failed: %s", Update.errorString());
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.abort(); uploading = false;
  }
}

// ---- SD card file manager ----
void sdResult(bool ok, const String &err, const String &extra = String()) {
  sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"error\":" + jsonStr(err) + extra + "}");
}

void handleSdUploadChunk() {
  HTTPUpload &u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    uploading = true;
    sdUpErr = ""; sdUpPath = "";
    String e;
    if (!sdfiles::uploadBegin(server.arg("dir"), u.filename, server.arg("overwrite") == "1", server.arg("mk") == "1", &e))
      sdUpErr = e.length() ? e : String("Upload failed");
  } else if (u.status == UPLOAD_FILE_WRITE) {
    beat();
    if (!sdUpErr.length()) sdfiles::uploadWrite(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    String e, p;
    if (!sdUpErr.length()) { if (sdfiles::uploadEnd(&p, &e)) sdUpPath = p; else sdUpErr = e; }
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    sdfiles::uploadAbort();
    sdUpErr = "Upload interrupted";
    uploading = false;
  }
}

void handleSdUploadDone() {
  uploading = false;
  bool ok = !sdUpErr.length() && sdUpPath.length();
  sdResult(ok, ok ? String() : (sdUpErr.length() ? sdUpErr : String("No file received")), ",\"path\":" + jsonStr(sdUpPath));
}

void routes() {
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html", PAGE_HTML);
  });
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/settings", HTTP_GET, [] { sendJson(settingsSchemaJson()); });
  server.on("/api/set", HTTP_POST, handleSet);
  server.on("/api/save", HTTP_POST, [] { sendJson(settingsSave() ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"save failed\"}"); });
  server.on("/api/defaults", HTTP_POST, [] {
    settingsDefaults(S); settingsSave(); controlCommand(CMD_REAPPLY_OUTPUTS);
    sendJson("{\"ok\":true}");
  });
  server.on("/api/import", HTTP_POST, [] {
    String log;
    int n = settingsImportText(server.arg("plain"), &log);
    controlCommand(CMD_REAPPLY_OUTPUTS);
    sendJson("{\"ok\":true,\"applied\":" + String(n) + ",\"error\":" + jsonStr(log) + "}");
  });
  server.on("/api/cmd", HTTP_POST, handleCmd);
  server.on("/api/favorites", HTTP_GET, [] { sendJson(favorites::json()); });
  server.on("/api/favorites", HTTP_POST, [] {
    String err;
    bool ok = favorites::replaceFromText(server.arg("plain"), &err);
    sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"error\":" + jsonStr(err) + "}");
  });
  server.on("/api/files", HTTP_GET, [] { sendJson(favorites::filesJson()); });
  // Animations (/animations/*.txt on the SD card)
  server.on("/api/anims", HTTP_GET, [] { sendJson(anim::listJson()); });
  server.on("/api/anims/save", HTTP_POST, [] {
    String e, f;
    bool ok = anim::save(server.arg("f"), server.arg("t"), &f, &e);
    sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"f\":" + jsonStr(f) + ",\"error\":" + jsonStr(e) + "}");
  });
  server.on("/api/anims/delete", HTTP_POST, [] {
    String e;
    bool ok = anim::remove(server.arg("f"), &e);
    sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"error\":" + jsonStr(e) + "}");
  });
  server.on("/api/anims/play", HTTP_POST, [] {
    String e;
    bool ok = anim::play(server.arg("f"), false, &e);
    sendJson(String("{\"ok\":") + (ok ? "true" : "false") + ",\"error\":" + jsonStr(e) + "}");
  });
  server.on("/api/anims/stop", HTTP_POST, [] { sendJson(controlCommand(CMD_ANIM_STOP) ? "{\"ok\":true}" : "{\"ok\":false}"); });
  // SD card file manager
  server.on("/api/sd", HTTP_GET, [] { sendJson(sdfiles::listJson()); });
  server.on("/api/sd/random", HTTP_POST, [] { String e; bool ok = sdfiles::setRandom(server.arg("path"), server.arg("on") == "1", &e); sdResult(ok, e); });
  server.on("/api/sd/delete", HTTP_POST, [] { String e; bool ok = sdfiles::remove(server.arg("path"), &e); sdResult(ok, e); });
  server.on("/api/sd/rename", HTTP_POST, [] {
    String e, p;
    bool ok = sdfiles::rename(server.arg("path"), server.arg("name"), &p, &e);
    sdResult(ok, e, ",\"path\":" + jsonStr(p));
  });
  server.on("/api/sd/rmdir", HTTP_POST, [] { String e; bool ok = sdfiles::removeDir(server.arg("path"), &e); sdResult(ok, e); });
  server.on("/api/sd/mkdir", HTTP_POST, [] { String e; bool ok = sdfiles::makeDir(server.arg("name"), &e); sdResult(ok, e); });
  server.on("/api/sd/upload", HTTP_POST, handleSdUploadDone, handleSdUploadChunk);
  // Check for updates (GitHub releases, through home Wi-Fi)
  server.on("/api/fwupdate", HTTP_GET, [] { sendJson(updater::statusJson()); });
  server.on("/api/fwupdate/check", HTTP_POST, [] {
    String why;
    bool ok = updater::startCheck(&why);
    sendJson(ok ? String("{\"ok\":true}") : "{\"ok\":false,\"error\":" + jsonStr(why) + "}");
  });
  server.on("/api/fwupdate/install", HTTP_POST, [] {
    String why;
    bool ok = updater::startInstall(&why);
    sendJson(ok ? String("{\"ok\":true}") : "{\"ok\":false,\"error\":" + jsonStr(why) + "}");
  });
  server.on("/api/clock", HTTP_POST, [] {          // the page sends the phone's clock and time zone when it loads
    clk::fromPhone((int64_t)atoll(server.arg("t").c_str()), server.arg("tz"));
    sendJson("{\"ok\":true,\"clock\":\"" + clk::hhmm() + "\"}");
  });
  server.on("/api/wifi/restart", HTTP_POST, [] {   // apply a new network name now (the phone has to rejoin)
    sendJson("{\"ok\":true,\"ssid\":" + jsonStr(apNameNow()) + "}");
    apRestart = true;
  });
  server.on("/api/home/connect", HTTP_POST, [] { homeKick = true; sendJson("{\"ok\":true}"); });
  // Home Wi-Fi setup: find networks, try one, forget the saved one
  server.on("/api/wifi/scan", HTTP_POST, [] {
    if (homeState == H_TRIAL || tryWanted) { sendJson("{\"ok\":false,\"error\":\"The board is joining a network. Try again in a few seconds.\"}"); return; }
    if (updater::busy()) { sendJson("{\"ok\":false,\"error\":\"Wait until the update has finished.\"}"); return; }
    if (scanState != SC_RUNNING) scanWanted = true;
    sendJson("{\"ok\":true}");
  });
  server.on("/api/wifi/scan", HTTP_GET, [] {
    static const char *SS[] = {"idle", "scanning", "done", "failed"};
    const char *st = scanWanted ? "scanning" : SS[scanState];
    sendJson(String("{\"state\":\"") + st + "\",\"age\":" + String(scanState == SC_DONE ? (millis() - scanDoneMs) / 1000 : 0) +
             ",\"nets\":" + (scanState == SC_DONE ? scanNets : String("[]")) + "}");
  });
  server.on("/api/wifi/join", HTTP_POST, [] {
    String ssid = server.arg("ssid"), pass = server.arg("pass");
    // "keep" = rejoin the saved network with its saved password (the page never sees it)
    if (server.arg("keep") == "1" && !pass.length() && ssid == S.homeSsid) pass = S.homePass;
    String err;
    if (!ssid.length() || ssid.length() > 32) err = "Enter a network name (up to 32 characters).";
    else if (pass.length() && (pass.length() < 8 || pass.length() > 64)) err = "Wi-Fi passwords are 8 to 63 characters.";
    else if (homeState == H_TRIAL || tryWanted) err = "Already joining a network.";
    else if (updater::busy()) err = "Wait until the update has finished.";
    if (err.length()) { sendJson("{\"ok\":false,\"error\":" + jsonStr(err) + "}"); return; }
    strlcpy(trySsid, ssid.c_str(), sizeof(trySsid));
    strlcpy(tryPass, pass.c_str(), sizeof(tryPass));
    tryWanted = true;
    tryState = TR_TRYING;                 // shown straight away; the web task starts it
    tryWhy = "";
    sendJson("{\"ok\":true}");
  });
  server.on("/api/wifi/forget", HTTP_POST, [] {
    if (updater::busy()) { sendJson("{\"ok\":false,\"error\":\"Wait until the update has finished.\"}"); return; }
    S.homeSsid[0] = 0; S.homePass[0] = 0;
    bool saved = settingsSave();
    tryState = TR_IDLE; trySsid[0] = 0; tryWanted = false;
    homeKick = true;                      // the web task drops the connection
    logf("Home Wi-Fi: forgotten");
    sendJson(String("{\"ok\":") + (saved ? "true" : "false") + "}");
  });
  server.on("/api/log", HTTP_GET, [] { server.send(200, "text/plain", diag::logText()); });
  server.on("/api/diag", HTTP_GET, [] { sendJson(diag::json()); });
  server.on("/api/diag/clear", HTTP_POST, [] { diag::clearHistory(); sendJson("{\"ok\":true}"); });
  server.on("/settings.txt", HTTP_GET, [] {
    server.sendHeader("Content-Disposition", "attachment; filename=settings.txt");
    server.send(200, "text/plain", settingsExportText());
  });
  server.on("/update", HTTP_POST, handleUploadDone, handleUploadChunk);
  server.onNotFound([] {                        // captive portal: send every other URL to the page
    server.sendHeader("Location", String("http://") + server.client().localIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  });
}

void homeConnect() {
  if (WiFi.getMode() != WIFI_AP_STA) WiFi.mode(WIFI_AP_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(S.homeSsid, S.homePass[0] ? S.homePass : nullptr);
  homeState = H_CONNECTING;
  homeTryMs = millis();
  logf("Home Wi-Fi: joining %s", S.homeSsid);
}

void homeStop(HomeState next) {
  WiFi.disconnect(false, false);
  WiFi.mode(WIFI_AP);                  // stop searching, so the droid's own network stays on one channel
  homeState = next;
  homeRetryMs = millis();
}

void startAp() {
  WiFi.setHostname("astrocore");
  WiFi.mode(S.homeSsid[0] ? WIFI_AP_STA : WIFI_AP);
  WiFi.softAP(apSsid.c_str(), strlen(S.wifiPass) >= 8 ? S.wifiPass : "astrocore");
  delay(100);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  MDNS.begin("astrocore");
  MDNS.addService("http", "tcp", 80);
  server.begin();
  apOn = true;
  lastClientMs = millis();
  logf("Wi-Fi on: network %s, http://%s or http://astrocore.local", apSsid.c_str(), WiFi.softAPIP().toString().c_str());
  homeKick = false;
  if (S.homeSsid[0]) homeConnect(); else homeState = H_OFF;
}

// After a scan or a failed try, go back to the droid's own network alone unless home Wi-Fi is in use.
void apOnlyIfIdle() { if (homeState == H_OFF || homeState == H_FAILED) WiFi.mode(WIFI_AP); }

void scanFinish(int n, unsigned long now) {
  struct Net { String s; int r; bool lock, ent; };
  std::vector<Net> v;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (!s.length() || s == apSsid) continue;          // hidden networks and the droid's own
    int r = WiFi.RSSI(i);
    wifi_auth_mode_t m = WiFi.encryptionType(i);
    bool dup = false;
    for (auto &x : v) if (x.s == s) { if (r > x.r) x.r = r; dup = true; break; }   // one entry per name
    if (!dup) v.push_back({s, r, m != WIFI_AUTH_OPEN, isEnterprise(m)});
  }
  std::sort(v.begin(), v.end(), [](const Net &a, const Net &b) { return a.r > b.r; });
  if (v.size() > 30) v.resize(30);
  String o = "[";
  for (size_t i = 0; i < v.size(); i++) {
    if (i) o += ",";
    o += "{\"s\":" + jsonStr(v[i].s) + ",\"r\":" + String(v[i].r) + ",\"l\":" + (v[i].lock ? "1" : "0") + ",\"e\":" + (v[i].ent ? "1" : "0") + "}";
  }
  scanNets = o + "]";
  scanState = SC_DONE;
  scanDoneMs = now;
  logf("Wi-Fi scan: %d networks found", (int)v.size());
}

void updateScan(unsigned long now) {
  if (scanWanted && homeState != H_TRIAL) {
    scanWanted = false;
    if (homeState == H_CONNECTING) { scanResume = true; homeStop(H_FAILED); }   // a join attempt blocks scanning
    WiFi.scanDelete();
    // Short dwell per channel so phones on the droid's network stay connected while it looks around.
    if (WiFi.scanNetworks(true, false, false, 120) == WIFI_SCAN_FAILED) { scanState = SC_FAILED; logf("Wi-Fi scan: couldn't start"); }
    else { scanState = SC_RUNNING; scanStartMs = now; return; }
  } else if (scanState == SC_RUNNING) {
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING && now - scanStartMs < SCAN_TIMEOUT_MS) return;
    if (n >= 0) scanFinish(n, now);
    else { scanState = SC_FAILED; logf("Wi-Fi scan: failed"); }
    WiFi.scanDelete();
  } else return;
  apOnlyIfIdle();
  if (scanResume) { scanResume = false; if (S.homeSsid[0]) homeConnect(); }
}

void tryBegin(unsigned long now) {
  tryWanted = false;
  WiFi.disconnect(false, false);
  if (WiFi.getMode() != WIFI_AP_STA) WiFi.mode(WIFI_AP_STA);
  staReason = 0; staAuthFails = 0; staNotFound = 0;
  WiFi.setAutoReconnect(true);
  WiFi.begin(trySsid, tryPass[0] ? tryPass : nullptr);
  homeState = H_TRIAL;
  tryStartMs = now;
  logf("Home Wi-Fi: trying %s", trySsid);
}

void tryEnd(bool ok, const char *why, unsigned long now) {
  tryDoneMs = now;
  if (ok) {
    strlcpy(S.homeSsid, trySsid, sizeof(S.homeSsid));
    strlcpy(S.homePass, tryPass, sizeof(S.homePass));
    bool saved = settingsSave();
    homeState = H_CONNECTED;
    clk::ntpStart();
    tryState = TR_OK;
    tryWhy = saved ? "" : "notsaved";
    logf("Home Wi-Fi: connected to %s and saved, http://%s or http://astrocore.local", trySsid, WiFi.localIP().toString().c_str());
  } else {
    tryState = TR_FAILED;
    tryWhy = why;
    logf("Home Wi-Fi: couldn't join %s (%s, reason %u); nothing changed", trySsid, why, (unsigned)staReason);
    WiFi.disconnect(false, false);
    if (S.homeSsid[0]) homeConnect();      // back to the saved network
    else homeStop(H_OFF);
  }
  memset(tryPass, 0, sizeof(tryPass));
}

void updateHome(unsigned long now) {
  if (homeKick) {
    homeKick = false;
    if (homeState == H_TRIAL) { tryState = TR_IDLE; tryWanted = false; }
    if (S.homeSsid[0]) { WiFi.disconnect(false, false); homeConnect(); }
    else if (homeState != H_OFF) { homeStop(H_OFF); logf("Home Wi-Fi: off"); }
  }
  updateScan(now);
  if (tryWanted && scanState != SC_RUNNING) tryBegin(now);
  if (homeState == H_TRIAL) {
    unsigned long t = now - tryStartMs;
    if (WiFi.status() == WL_CONNECTED) tryEnd(true, "", now);
    else if (staAuthFails >= 2) tryEnd(false, "auth", now);
    else if (staNotFound >= 3 && t > 6000) tryEnd(false, "notfound", now);
    else if (t > TRY_MAX_MS) tryEnd(false, staReason ? reasonWhy(staReason) : "timeout", now);
    return;
  }
  switch (homeState) {
    case H_CONNECTING:
      if (WiFi.status() == WL_CONNECTED) {
        homeState = H_CONNECTED;
        clk::ntpStart();
        logf("Home Wi-Fi: connected to %s, http://%s or http://astrocore.local", S.homeSsid, WiFi.localIP().toString().c_str());
      } else if (now - homeTryMs > HOME_CONNECT_MS) {
        logf("Home Wi-Fi: couldn't join %s (out of range or wrong password); retrying every few minutes", S.homeSsid);
        char t[120];
        snprintf(t, sizeof t, "Home Wi-Fi: couldn't rejoin %s within 20 s (%s, reason %u)", S.homeSsid, reasonWhy(staReason), (unsigned)staReason);
        diag::saveEvent(t);
        homeStop(H_FAILED);
      }
      break;
    case H_CONNECTED:
      if (WiFi.status() != WL_CONNECTED) {
        homeState = H_CONNECTING; homeTryMs = now;
        char t[120];
        snprintf(t, sizeof t, "Home Wi-Fi: connection to %s lost (%s, reason %u; update job: %s)", S.homeSsid, reasonWhy(staReason), (unsigned)staReason, updater::phase());
        logf("%s, reconnecting", t);
        diag::saveEvent(t);
      }
      break;
    case H_FAILED:
      if (S.homeSsid[0] && WiFi.softAPgetStationNum() == 0 && now - homeRetryMs > HOME_RETRY_MS) homeConnect();
      break;
    default: break;
  }
}

void stopAp() {
  server.stop();
  dns.stop();
  MDNS.end();
  WiFi.disconnect(false, false);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  apOn = false;
  homeState = H_OFF;
  if (tryState == TR_TRYING) tryState = TR_IDLE;
  tryWanted = scanWanted = scanResume = false;
  scanState = SC_IDLE;
  logf("Wi-Fi off");
}

void webTask(void *) {
  for (;;) {
    anim::update();                            // personality mode asked for an animation
    if (apRestart) {                           // new name or password: restart the droid's network with it
      apRestart = false;
      if (apOn) { server.handleClient(); vTaskDelay(pdMS_TO_TICKS(300)); stopAp(); }   // let the reply go out first
      apSsid = apNameNow();
      wantOn = true;
    }
    if (wantOn && !apOn) startAp();
    if (!wantOn && apOn) stopAp();
    webBeatMs = millis();
    if (apOn) {
      webPhase = "answering DNS";
      dns.processNextRequest();
      webPhase = "serving a page request";
      server.handleClient();
      unsigned long now = millis();
      webBeatMs = now;
      webPhase = "home Wi-Fi";
      updateHome(now);
      webPhase = "idle";
      // Stay on while someone's connected, a file is uploading, or we're on the home network.
      if (WiFi.softAPgetStationNum() > 0 || uploading || homeState == H_CONNECTED || updater::busy()) lastClientMs = now;
      else if (S.wifiTimeoutMin > 0 && now - lastClientMs > (unsigned long)S.wifiTimeoutMin * 60000UL) {
        logf("Wi-Fi: nobody connected for %d min", (int)S.wifiTimeoutMin);
        wantOn = false;
      }
      vTaskDelay(2);
    } else {
      vTaskDelay(pdMS_TO_TICKS(50));
    }
  }
}
}  // namespace

void begin() {
  uint64_t mac = ESP.getEfuseMac();
  char def[24];
  snprintf(def, sizeof(def), "AstroCore-%02X%02X", (unsigned)((mac >> 32) & 0xFF), (unsigned)((mac >> 40) & 0xFF));
  apDefault = def;
  apSsid = apNameNow();
  routes();
  WiFi.onEvent(onStaDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  wantOn = S.wifiEnabled != 0;
  // Idle priority on purpose. The WebServer library busy-waits (up to 5 s per read,
  // without yielding) when a client sends part of a request and stalls, which
  // happens on Wi-Fi (a phone sleeping, the AP changing channel when home Wi-Fi
  // joins). Above idle priority that starved core 0's idle task and the task
  // watchdog restarted the board. At idle priority the two share the core, so a
  // stalled client only holds up the page.
  xTaskCreatePinnedToCore(webTask, "web", 8192, nullptr, tskIDLE_PRIORITY, nullptr, 0);
}

void setEnabled(bool on) { wantOn = on; }
void restartAp() { apRestart = true; }
bool enabled() { return wantOn; }
int clients() { return apOn ? WiFi.softAPgetStationNum() : 0; }
String ssid() { return apSsid; }
bool uploadBusy() { return uploading; }
void beat(const char *phase) { webBeatMs = millis(); if (phase) webPhase = phase; }
void watchdog(unsigned long now) {
  unsigned long b = webBeatMs;
  if (!apOn || !b || (long)(now - b) < (long)WEB_FROZEN_MS) return;
  // Only the RTC log and the restart reason: no flash or SD access from here, in case that's what's stuck.
  char why[64];
  snprintf(why, sizeof why, "web froze: %.22s; update: %.16s", (const char *)webPhase, updater::phase());
  logf("Wi-Fi page stopped responding for %lu s (%s, update job: %s); restarting", (now - b) / 1000, (const char *)webPhase, updater::phase());
  diag::noteRestart(why);
  delay(300);
  ESP.restart();
}
String homeIp() { return homeState == H_CONNECTED ? WiFi.localIP().toString() : String(); }

}  // namespace web
