// AstroCore Pro v2 - audio engine
// MP3 files from the microSD card are decoded on the ESP32 (minimp3) and sent
// over I2S to the MAX98357A amplifier. Volume tones are synthesised and mixed
// in, so they can play over a sound. Runs as its own task on core 0, so the
// control loop never waits for audio.
#include "astrocore.h"
#include <FS.h>
#include <ESP_I2S.h>
#include <vector>
#include <algorithm>
#include <atomic>
#include <mutex>
#define MINIMP3_ONLY_MP3
#include "minimp3.h"

namespace audio {
namespace {

enum : uint8_t { A_ROOT, A_FOLDER, A_STOP, A_TONE, A_PATH };
struct ACmd { uint8_t type; int16_t a, b; };

// ---- tones ----
struct Seg { float f0, f1; uint16_t ms, gapMs; };
struct Tone { Seg seg[4]; uint8_t n; uint8_t pct; };

QueueHandle_t q;
I2SClass i2s;
volatile int g_volPct = 50;
volatile int g_capPct = -1;            // the sound playing is at most this loud (quiet hours); -1 = normal
volatile uint32_t g_finished = 0;
std::atomic<int> g_pending{0};
volatile bool g_mp3Active = false, g_toneActive = false;
volatile int g_lastTrack = 0;
char g_err[64] = "";
char g_pathReq[160] = "";                 // file requested by playFile (latest request wins)
char g_nowName[64] = "";                  // file name of the sound playing
char g_nowPath[160] = "";                 // full path of the sound playing
portMUX_TYPE nameMux = portMUX_INITIALIZER_UNLOCKED;

struct TrackEntry { uint16_t num; String name; };
std::vector<TrackEntry> tracks;           // numbered root files, sorted (guarded by tracksMx)
std::mutex tracksMx;                       // the web task rescans after file changes
std::atomic<bool> bagStale{false};         // track list changed: rebuild the shuffle bag
std::vector<uint16_t> bag;                // shuffle bag (control thread only)
size_t bagPos = 0;
uint16_t lastPicked = 0;

// ---- decoder state (audio task only) ----
mp3dec_t dec;
File file;
uint8_t inbuf[8192];
int inLen = 0;
uint32_t rate = 44100;
int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
int16_t outbuf[1152 * 2];
bool ampOn = false;
uint32_t lastOutMs = 0;

// ---- tone state (audio task only) ----
Tone tone;
uint8_t toneSeg = 0;
uint32_t toneT = 0;
float tonePhase = 0;

void setErr(const char *e) { strncpy(g_err, e, sizeof(g_err) - 1); }

void setNowName(const char *path) {
  const char *b = path ? strrchr(path, '/') : nullptr;
  b = b ? b + 1 : (path ? path : "");
  portENTER_CRITICAL(&nameMux);
  strncpy(g_nowName, b, sizeof(g_nowName) - 1);
  g_nowName[sizeof(g_nowName) - 1] = 0;
  strncpy(g_nowPath, path ? path : "", sizeof(g_nowPath) - 1);
  g_nowPath[sizeof(g_nowPath) - 1] = 0;
  portEXIT_CRITICAL(&nameMux);
}

void finishMp3() {
  if (file) file.close();
  setNowName("");
  if (g_mp3Active) { g_mp3Active = false; g_finished = g_finished + 1; }
}

bool parseNum(const char *name, int digits, uint16_t *out) {
  const char *base = strrchr(name, '/');
  base = base ? base + 1 : name;
  if ((int)strlen(base) < digits + 4) return false;
  for (int i = 0; i < digits; i++) if (!isdigit((unsigned char)base[i])) return false;
  const char *ext = strrchr(base, '.');
  if (!ext || strcasecmp(ext, ".mp3") != 0) return false;
  *out = (uint16_t)atoi(String(base).substring(0, digits).c_str());
  return true;
}

String findInFolder(int folder, int fileNum) {
  char dirPath[8];
  snprintf(dirPath, sizeof(dirPath), "/%02d", folder);
  fs::FS *fs = storage::sounds();
  if (!fs) return String();
  File dir = fs->open(dirPath);
  if (!dir || !dir.isDirectory()) return String();
  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    uint16_t n;
    if (!f.isDirectory() && parseNum(f.name(), 3, &n) && n == fileNum) {
      String p = String(dirPath) + "/" + (strrchr(f.name(), '/') ? strrchr(f.name(), '/') + 1 : f.name());
      return p;
    }
  }
  return String();
}

String rootPathFor(int track) {
  std::lock_guard<std::mutex> lk(tracksMx);
  for (auto &t : tracks) if (t.num == track) return "/" + t.name;
  return String();
}

void skipId3() {
  uint8_t h[10];
  if (file.read(h, 10) == 10 && h[0] == 'I' && h[1] == 'D' && h[2] == '3') {
    uint32_t sz = ((h[6] & 0x7F) << 21) | ((h[7] & 0x7F) << 14) | ((h[8] & 0x7F) << 7) | (h[9] & 0x7F);
    if (h[5] & 0x10) sz += 10;   // footer
    file.seek(10 + sz);
  } else {
    file.seek(0);
  }
}

void startMp3(const String &path, int trackNum) {
  finishMp3();
  if (!path.length()) {
    setErr("sound file not found");
    g_finished = g_finished + 1;       // report as finished so schedulers move on
    return;
  }
  fs::FS *fs = storage::sounds();
  if (fs) file = fs->open(path, FILE_READ);
  if (!fs || !file) { setErr(fs ? "cannot open sound file" : "no SD card"); g_finished = g_finished + 1; return; }
  skipId3();
  mp3dec_init(&dec);
  inLen = 0;
  g_lastTrack = trackNum;
  setNowName(path.c_str());
  g_mp3Active = true;
}

void refill() {
  if (!file || inLen >= (int)sizeof(inbuf)) return;
  int r = file.read(inbuf + inLen, sizeof(inbuf) - inLen);
  if (r > 0) inLen += r;
}

// returns samples per channel (>0), 0 = nothing this round, -1 = end of file
int decodeFrame(mp3dec_frame_info_t *info) {
  for (int tries = 0; tries < 16; tries++) {
    if (inLen < 4096) refill();
    if (inLen == 0) return -1;
    int samples = mp3dec_decode_frame(&dec, inbuf, inLen, pcm, info);
    int used = info->frame_bytes;
    if (used > 0) { memmove(inbuf, inbuf + used, inLen - used); inLen -= used; }
    if (samples > 0) return samples;
    if (used == 0) {
      if (!file.available()) return -1;                 // trailing data, no more frames
      if (inLen >= (int)sizeof(inbuf)) {                // no sync word in a full buffer: drop it
        memmove(inbuf, inbuf + sizeof(inbuf) / 2, sizeof(inbuf) / 2);
        inLen = sizeof(inbuf) / 2;
      }
      refill();
    }
  }
  return 0;
}

int32_t gainQ15(int pct) {
  pct = constrain(pct, 0, 100);
  float g = (pct / 100.0f) * (pct / 100.0f);    // perceptual curve
  return (int32_t)(g * 32768.0f);
}

inline int16_t sat16(int32_t v) { return v > 32767 ? 32767 : (v < -32768 ? -32768 : (int16_t)v); }

// next tone sample (already scaled), 0 when idle
int32_t toneSample() {
  if (!g_toneActive) return 0;
  const Seg &s = tone.seg[toneSeg];
  uint32_t n = (uint32_t)s.ms * rate / 1000, gap = (uint32_t)s.gapMs * rate / 1000;
  int32_t out = 0;
  if (toneT < n) {
    float t = (float)toneT / n;
    float f = s.f0 + (s.f1 - s.f0) * t;
    tonePhase += 2.0f * PI * f / rate;
    if (tonePhase > 2.0f * PI) tonePhase -= 2.0f * PI;
    float ramp = rate * 0.006f;
    float env = min(1.0f, min(toneT / ramp, (n - toneT) / ramp));
    float g = (tone.pct / 100.0f) * (tone.pct / 100.0f);
    float v = (sinf(tonePhase) + 0.18f * sinf(3.0f * tonePhase)) * 0.42f * env * g;
    out = (int32_t)(v * 32767.0f);
  }
  if (++toneT >= n + gap) {
    toneT = 0; tonePhase = 0;
    if (++toneSeg >= tone.n) g_toneActive = false;
  }
  return out;
}

void setRate(uint32_t r) {
  if (r == rate || r == 0) return;
  rate = r;
  i2s.configureTX(rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
}

void ampEnable(bool on) {
  if (on == ampOn) return;
  ampOn = on;
  digitalWrite(pins::AMP_EN, on ? HIGH : LOW);
  if (on) delay(3);
}

void handle(const ACmd &c) {
  switch (c.type) {
    case A_ROOT: startMp3(rootPathFor(c.a), c.a); break;
    case A_FOLDER: startMp3(findInFolder(c.a, c.b), 0); break;
    case A_STOP: finishMp3(); g_toneActive = false; break;
    case A_PATH: {
      char p[sizeof(g_pathReq)];
      portENTER_CRITICAL(&nameMux);
      memcpy(p, g_pathReq, sizeof(p));
      portEXIT_CRITICAL(&nameMux);
      startMp3(String(p), 0);
      break;
    }
    default: break;
  }
}

Tone pendingTone;
portMUX_TYPE toneMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool toneRequested = false;

void audioTask(void *) {
  mp3dec_frame_info_t info;
  for (;;) {
    bool active = g_mp3Active || g_toneActive || toneRequested;
    ACmd c;
    while (xQueueReceive(q, &c, active ? 0 : pdMS_TO_TICKS(15)) == pdTRUE) {
      handle(c);
      g_pending--;
      active = true;
    }
    if (toneRequested) {
      portENTER_CRITICAL(&toneMux);
      tone = pendingTone; toneRequested = false;
      portEXIT_CRITICAL(&toneMux);
      toneSeg = 0; toneT = 0; tonePhase = 0; g_toneActive = tone.n > 0;
    }
    if (!g_mp3Active && !g_toneActive) {
      if (ampOn && millis() - lastOutMs > 400) ampEnable(false);
      continue;
    }

    int frames = 0, ch = 2;
    bool haveMp3 = false;
    if (g_mp3Active) {
      int n = decodeFrame(&info);
      if (n < 0) { finishMp3(); }
      else if (n > 0) {
        setRate(info.hz);
        frames = n; ch = info.channels; haveMp3 = true;
      }
    }
    if (!haveMp3) {
      if (!g_toneActive) continue;
      frames = 256;
    }
    int cap = g_capPct;
    int32_t g = gainQ15(cap >= 0 && cap < g_volPct ? cap : g_volPct);
    for (int i = 0; i < frames; i++) {
      int32_t l = 0, r = 0;
      if (haveMp3) {
        if (ch == 1) { l = r = pcm[i]; }
        else { l = pcm[2 * i]; r = pcm[2 * i + 1]; }
        l = (l * g) >> 15; r = (r * g) >> 15;
      }
      int32_t t = toneSample();
      outbuf[2 * i] = sat16(l + t);
      outbuf[2 * i + 1] = sat16(r + t);
    }
    ampEnable(true);
    i2s.write((uint8_t *)outbuf, frames * 4);
    lastOutMs = millis();
  }
}

void send(uint8_t type, int a = 0, int b = 0) {
  if (!q) return;
  ACmd c{type, (int16_t)a, (int16_t)b};
  g_pending++;
  if (xQueueSend(q, &c, 0) != pdTRUE) g_pending--;
}

void requestTone(const Tone &t) {
  portENTER_CRITICAL(&toneMux);
  pendingTone = t; toneRequested = true;
  portEXIT_CRITICAL(&toneMux);
}

void scanTracks() {
  std::vector<TrackEntry> found;
  fs::FS *fs = storage::sounds();
  File root;
  if (fs) root = fs->open("/");
  if (root) {
    for (File f = root.openNextFile(); f; f = root.openNextFile()) {
      uint16_t n;
      if (f.isDirectory()) continue;
      const char *nm = strrchr(f.name(), '/') ? strrchr(f.name(), '/') + 1 : f.name();
      if (nm[0] == '.') continue;   // macOS "._" files
      if (parseNum(nm, 4, &n) && n > 0) found.push_back({n, String(nm)});
    }
  }
  std::sort(found.begin(), found.end(), [](const TrackEntry &a, const TrackEntry &b) { return a.num < b.num; });
  rebuildRandom(fs);
  std::lock_guard<std::mutex> lk(tracksMx);
  tracks.swap(found);
  bagStale = true;
}

}  // namespace

bool begin() {
  pinMode(pins::AMP_EN, OUTPUT);
  digitalWrite(pins::AMP_EN, LOW);
  scanTracks();
  logf("Audio: %d numbered sounds, %d sounds for random play", (int)tracks.size(), randomCount());
  i2s.setPins(pins::I2S_BCLK, pins::I2S_LRCK, pins::I2S_DOUT);
  if (!i2s.begin(I2S_MODE_STD, rate, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO)) {
    setErr("I2S start failed");
    return false;
  }
  q = xQueueCreate(8, sizeof(ACmd));
  xTaskCreatePinnedToCore(audioTask, "audio", 24576, nullptr, 5, nullptr, 0);
  return true;
}

void playRoot(int track) { g_capPct = -1; send(A_ROOT, track); }
void playFolder(int folder, int fileNum) { g_capPct = -1; send(A_FOLDER, folder, fileNum); }
void stop() { send(A_STOP); }
void playFile(const char *path, int capPct) {
  g_capPct = capPct;
  portENTER_CRITICAL(&nameMux);
  strncpy(g_pathReq, path, sizeof(g_pathReq) - 1);
  g_pathReq[sizeof(g_pathReq) - 1] = 0;
  portEXIT_CRITICAL(&nameMux);
  send(A_PATH);
}
String nowPlaying() {
  portENTER_CRITICAL(&nameMux);
  String s(g_nowName);
  portEXIT_CRITICAL(&nameMux);
  return s;
}
void setVolumePct(int pct) { g_volPct = constrain(pct, 0, 100); }
int volumePct() { return g_volPct; }
bool busy() { return g_mp3Active || g_toneActive || toneRequested || g_pending.load() > 0; }
uint32_t finishedCount() { return g_finished; }
int lastTrack() { return g_lastTrack; }
int trackCount() { std::lock_guard<std::mutex> lk(tracksMx); return (int)tracks.size(); }
void rescanTracks() {
  scanTracks();
  logf("Audio: %d numbered sounds, %d sounds for random play", trackCount(), randomCount());
}
String nowPlayingPath() {
  portENTER_CRITICAL(&nameMux);
  String s(g_nowPath);
  portEXIT_CRITICAL(&nameMux);
  return s;
}
const char *lastError() { return g_err; }

int pickRandomTrack() {
  std::lock_guard<std::mutex> lk(tracksMx);
  if (tracks.empty()) return 0;
  if (bagStale.exchange(false)) bagPos = bag.size();   // list changed: start a fresh bag
  if (bagPos >= bag.size()) {
    bag.clear();
    for (auto &t : tracks) bag.push_back(t.num);
    for (int i = (int)bag.size() - 1; i > 0; i--) std::swap(bag[i], bag[esp_random() % (i + 1)]);
    if (bag.size() > 1 && bag[0] == lastPicked) std::swap(bag[0], bag[bag.size() - 1]);
    bagPos = 0;
  }
  lastPicked = bag[bagPos++];
  return lastPicked;
}

void playVolumeTone(VolTone kind, int pct) {
  float b = (float)S.toneBaseHz;
  Tone t{};
  t.pct = (uint8_t)constrain(pct, 0, 100);            // played at the new volume
  switch (kind) {
    case VT_UP:     t.seg[0] = {b, b, 55, 35}; t.seg[1] = {b * 1.26f, b * 1.26f, 70, 0}; t.n = 2; break;   // rising pair
    case VT_DOWN:   t.seg[0] = {b * 1.26f, b * 1.26f, 55, 35}; t.seg[1] = {b, b, 70, 0}; t.n = 2; break;  // falling pair
    case VT_LIMIT:  t.seg[0] = {b * 1.12f, b * 1.12f, 45, 0}; t.n = 1; break;                              // already at the end
    case VT_UNMUTE: t.seg[0] = {b * 0.55f, b * 1.30f, 200, 0}; t.n = 1; break;                             // upward sweep
    case VT_MUTE:   t.seg[0] = {b * 1.40f, b * 0.45f, 260, 0}; t.n = 1; t.pct = (uint8_t)S.muteBloopPct; break;  // descending bloop
  }
  requestTone(t);
}

void playLowBatteryTone() {
  float b = (float)S.toneBaseHz;
  int pct = max((int)S.muteBloopPct, (int)g_volPct);
  Tone t{};
  t.seg[0] = {b, b * 0.8f, 160, 90}; t.seg[1] = {b * 0.8f, b * 0.6f, 220, 0}; t.n = 2; t.pct = (uint8_t)pct;
  requestTone(t);
}

void playWifiTone(bool on) {
  float b = (float)S.toneBaseHz;
  int pct = max((int)S.muteBloopPct, (int)g_volPct);
  Tone t{};
  if (on) { t.seg[0] = {b * 1.2f, b * 1.2f, 50, 30}; t.seg[1] = {b * 1.8f, b * 1.8f, 50, 30}; t.seg[2] = {b * 2.4f, b * 2.4f, 70, 0}; }
  else    { t.seg[0] = {b * 2.4f, b * 2.4f, 50, 30}; t.seg[1] = {b * 1.8f, b * 1.8f, 50, 30}; t.seg[2] = {b * 1.2f, b * 1.2f, 70, 0}; }
  t.n = 3; t.pct = (uint8_t)pct;
  requestTone(t);
}

void playTick() {
  float b = (float)S.toneBaseHz;
  Tone t{}; t.seg[0] = {b * 1.5f, b * 1.5f, 30, 0}; t.n = 1; t.pct = (uint8_t)max((int)S.muteBloopPct, (int)g_volPct);
  requestTone(t);
}

void playResetTone() {
  float b = (float)S.toneBaseHz;
  Tone t{};
  t.seg[0] = {b, b * 2.0f, 220, 60}; t.seg[1] = {b * 1.5f, b * 1.5f, 70, 40}; t.seg[2] = {b * 2.0f, b * 2.0f, 70, 40}; t.seg[3] = {b * 3.0f, b * 3.0f, 120, 0};
  t.n = 4; t.pct = (uint8_t)max((int)S.muteBloopPct, (int)g_volPct);
  requestTone(t);
}

}  // namespace audio
