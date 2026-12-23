// AstroCore Pro v2 firmware - shared definitions
#pragma once
#include <Arduino.h>
#include <FS.h>
#include <vector>

#define AC_FW_VERSION "1.0.7"
#define AC_FW_DATE "2026-12-23"        // release date (YYYY-MM-DD): change it with AC_FW_VERSION for each release

// ============================================================================
// PIN MAP (AstroCore Pro v2 board, ESP32-S3-WROOM-1-N8)
// ============================================================================
namespace pins {
constexpr int OUT1 = 11;       // dome / head servo (was D9 "SERVO")
constexpr int OUT2 = 17;       // user output (was D6 "CH4 OUT")
constexpr int OUT3 = 16;       // user output (new)
constexpr int RC_CH3 = 13;     // RC IN CH3 (sounds / modes / volume)
constexpr int RC_CH4 = 44;     // RC IN CH4 (user)
constexpr int RC_CH5 = 37;     // RC IN CH5 (dome)
constexpr int LED = 18;        // STAT LED (red)
constexpr int VIN_SENSE = 7;   // VIN / 11
constexpr int BOOT_BTN = 0;    // BOOT button (active low) - toggles Wi-Fi at runtime
constexpr int I2S_BCLK = 21;
constexpr int I2S_LRCK = 47;
constexpr int I2S_DOUT = 48;
constexpr int AMP_EN = 14;     // MAX98357A SD_MODE: HIGH = on
constexpr int SD_CLK = 39, SD_CMD = 38, SD_D0 = 40, SD_D1 = 41, SD_D2 = 42, SD_D3 = 2;
constexpr int SD_DETECT = 1;
constexpr int I2C_SDA = 9, I2C_SCL = 10;
constexpr int AUX[4] = {4, 5, 6, 15};   // AUX GPIO header, 3.3 V logic only
}  // namespace pins

constexpr float VIN_DIVIDER = 11.0f;   // 100k / 10k

// ============================================================================
// SETTINGS (persisted in flash; editable from the web page, SD card or USB)
// ============================================================================
enum OutMode : int32_t { OUT_OFF = 0, OUT_FIXED = 1, OUT_CH3 = 2, OUT_CH4 = 3, OUT_CH5 = 4 };
enum FailsafeMode : int32_t { FS_HOLD = 0, FS_CENTER = 1 };
// Motion sensor input: off, an RC IN channel (buffered, 5 V tolerant) or an AUX pin (3.3 V only)
enum MotionInput : int32_t { MI_OFF = 0, MI_CH3 = 1, MI_CH4 = 2, MI_CH5 = 3, MI_AUX4 = 4, MI_AUX5 = 5, MI_AUX6 = 6, MI_AUX15 = 7 };
enum ServoType : int32_t { SERVO_180 = 0, SERVO_270 = 1, SERVO_CONTINUOUS = 2, SERVO_360 = 3 };   // 360 = positional (added last: saved values keep their meaning)
int servoTravelDeg();                 // 180, 270 or 360 for positional servos (270 for continuous; unused there)

constexpr int VOLUME_LEVELS = 10;     // volume 1..10, plus mute

struct Settings {
  // --- Dome servo (OUT1) ---
  int32_t servoType;                  // ServoType. Changing it loads that type's presets
  int32_t servoMinUs, servoMaxUs;     // pulse width at 0 deg / full travel (positional)
  int32_t centerDeg;                  // dome center
  int32_t leftEndDeg, rightEndDeg;    // manual CH5 hold endpoints
  int32_t reverse;                    // 1 = reverse direction
  float maxVelDps, accelDps2;         // speed / acceleration
  float velRandPct, accelRandPct;     // per-move randomization (percent)
  // --- Continuous rotation dome servo ---
  int32_t crStopUs;                   // pulse at which the servo stands still (trim)
  int32_t crMinOffsetUs;              // offset from stop where it starts to turn
  int32_t crMaxOffsetUs;              // offset from stop at full speed
  int32_t crSpeedPct;                 // manual CH5 spin speed
  int32_t crRampMs;                   // time from stop to full speed
  int32_t crCutWhenStopped;           // 1 = no pulses while stopped (stops creep)
  int32_t crPersSpeedMinPct, crPersSpeedMaxPct;
  int32_t crPersSpinMinMs, crPersSpinMaxMs;
  // --- Personality mode ---
  int32_t persRangeDeg;
  int32_t persMoveMinMs, persMoveMaxMs;
  int32_t persMinMoveDeg;
  int32_t persAnimPct;                // chance (%) that a personality move is one of the animations marked for it
  int32_t persFirstMoveMs;
  int32_t persSoundMinMs, persSoundMaxMs;
  int32_t persSoundWaitForStop;       // 1 = sounds start only when the dome is at rest (v1.8 behavior)
  int32_t startInPersonality;
  // --- Motion sensor ---
  int32_t motionInput;                // MotionInput
  int32_t motionActiveLow;            // 1 = signal low means motion
  int32_t motionHoldS;                // personality mode lasts this long after the last motion
  int32_t motionModeAtStart;          // motion sensor mode on at power-up
  int32_t motionWakeSound;            // 1 = play motionWakeSoundFile when motion starts personality mode
  char motionWakeSoundFile[160];      // the wake sound ("" = none)
  // --- Audio ---
  int32_t volMaxPct;                  // loudness at volume 10 (percent)
  int32_t volStartLevel;              // volume 1..10 at power-up
  char startupSoundFile[160];         // MP3 played at power-up ("" = none)
  char modeSoundFile[160];            // MP3 played when personality mode turns on/off ("" = none)
  int32_t toneBaseHz;                 // volume tone pitch
  int32_t muteBloopPct;               // loudness of the "muted" bloop
  // --- RC ---
  int32_t failsafe;                   // what the dome does when the receiver signal is lost (manual mode)
  // --- User outputs ---
  int32_t out2Mode, out2FixedUs;
  int32_t out3Mode, out3FixedUs;
  // --- Battery ---
  float lowBattV;                     // 0 = off
  // --- Wi-Fi ---
  int32_t wifiEnabled;
  int32_t wifiTimeoutMin;             // turn the access point off after N minutes with no one connected (0 = never)
  char wifiSsid[33];
  char wifiPass[65];
  char homeSsid[33];                  // home Wi-Fi to join as well ("" = off)
  char homePass[65];
  // --- Droid, first-run setup, quiet hours ---
  char droidName[33];                 // "" = no name: the page says AstroCore Pro v2 and the network is AstroCore-XXXX
  int32_t setupDone;                  // the app's first-run setup has been finished or skipped
  int32_t quietOn;                    // quiet hours between quietFrom and quietUntil: the droid's own sounds (random, personality, motion wake, startup)
  int32_t quietMode;                  // ... 0 = don't play, 1 = play at quietVol
  int32_t quietVol;                   // volume level 1..10 for quietMode 1
  int32_t quietFrom, quietUntil;      // hours 0..23, local time
  char tz[48];                        // POSIX time zone, set by the phone that opens the page
};

extern Settings S;
inline bool servoContinuous() { return S.servoType == SERVO_CONTINUOUS; }

void settingsDefaults(Settings &s);
bool settingsLoad();                 // from NVS; false = defaults used
bool settingsSave();
bool settingsSet(const char *key, const char *value, String *err = nullptr);
String settingsGet(const char *key);
String settingsSchemaJson();         // schema + values for the web page
String settingsExportText();         // key = value text (same format as the SD file)
int settingsImportText(const String &text, String *log = nullptr);
bool settingsImportFromSd();         // /settings.txt -> applied, saved, renamed

// ============================================================================
// AUDIO
// ============================================================================
namespace audio {
bool begin();                        // starts the audio task (SD must be mounted)
void playRoot(int track);            // /0001.mp3 ...
void playFolder(int folder, int file);  // /02/001.mp3 ...
void playFile(const char *path, int capPct = -1);   // any MP3 on the card, e.g. "/04/r2 scream.mp3"; capPct: at most this loud (quiet hours), -1 = normal volume
String nowPlaying();                 // file name of the sound playing ("" if none)
String nowPlayingPath();             // full path of the sound playing ("" if none)
void rescanTracks();                 // re-scan the card after files change: numbered sounds and the random list (web task or setup)
void stop();
void setVolumePct(int pct);
int volumePct();
enum VolTone { VT_UP, VT_DOWN, VT_LIMIT, VT_MUTE, VT_UNMUTE };
void playVolumeTone(VolTone kind, int pct);   // short cue played at the new volume (mute: its own level)
void playLowBatteryTone();
void playWifiTone(bool on);
void playTick();                     // short blip: BOOT-button countdown
void playResetTone();                // rising sweep: Wi-Fi name and password reset
bool busy();                         // a sound or tone is playing
uint32_t finishedCount();            // increments every time a sound finishes (or fails to start)
int lastTrack();
int trackCount();                    // numbered root tracks found on the SD card
int pickRandomTrack();               // shuffle-bag random root track (0 if none)
int randomCount();                   // MP3s that random play can pick (any folder, minus the ones left out)
bool pickRandomPath(String *out);    // shuffle-bag pick from the random list (false if none)
void rebuildRandom(fs::FS *fs);      // randlist.cpp: re-read the card into the random list (called by rescanTracks)
const char *lastError();
}  // namespace audio

// ============================================================================
// CONTROL (RC, servos, personality) - runs in loop() on core 1
// ============================================================================
enum CmdType : uint8_t {
  CMD_PLAY_TRACK, CMD_PLAY_RANDOM, CMD_STOP_SOUND, CMD_VOLUME_STEP, CMD_SET_VOLUME_LEVEL, CMD_MUTE, CMD_TOGGLE_PERSONALITY,
  CMD_SET_PERSONALITY, CMD_CENTER, CMD_GOTO_DEG, CMD_SPIN, CMD_RANDOM_MOVE, CMD_DOME_HOLD, CMD_SET_MOTION_MODE, CMD_REAPPLY_OUTPUTS, CMD_REBOOT,
  CMD_ANIM_PLAY, CMD_ANIM_STOP, CMD_STOP_ALL, CMD_DOME_SPIN_HOLD, CMD_QUIET_TEST          // play: sent by controlPlayAnim(), not directly
};
void controlBegin();
void controlLoop();
bool controlCommand(CmdType type, int32_t a = 0, int32_t b = 0);   // thread-safe
namespace anim { struct Program; }
bool controlPlayAnim(anim::Program *p, bool fromPersonality);       // thread-safe; the control loop takes ownership

struct ControlStatus {
  int ch3Us, ch4Us, ch5Us;          // -1 = no signal
  float domeDeg, targetDeg;         // positional servos
  int servoType;
  float spinPct;                    // continuous servo: current speed, -100..100 (+ = right)
  bool personality;
  int volumeLevel;                  // 1..10
  bool muted;
  float vin;
  bool lowBattery;
  bool soundsOk;                    // an SD card is mounted
  int motionInput;                  // MotionInput (0 = no sensor configured)
  bool motionMode;                  // motion sensor mode on (watching for motion)
  bool motionNow;                   // sensor currently reports motion
  bool motionWarming;               // sensor ignored for the first seconds after power-up
  int motionLeftS;                  // seconds until sensor-started personality mode ends, -1 = not running
  char animName[129];               // animation playing ("" = none)
  uint32_t animMs;                  // how long it has been playing
};
ControlStatus controlStatus();

// ============================================================================
// WEB / WI-FI
// ============================================================================
// ============================================================================
// FAVORITES (named shortcuts to sound files, kept on the SD card in
// /favorites.txt; used by the web task only)
// ============================================================================
namespace favorites {
constexpr int MAX_COUNT = 40;
constexpr int MAX_NAME = 64;          // bytes (UTF-8); the page limits names to 32 characters
constexpr int MAX_PATH = 159;
void load();                          // read /favorites.txt (call once, after the SD card is mounted)
String json();                        // [{"name":..,"path":..,"ok":true}, ...]
bool replaceFromText(const String &text, String *err);  // "name = /path" lines; validated, saved to the card
bool play(int index);                 // 0-based
bool validPath(const String &path);   // an MP3 path on the card, no ".."
String filesJson();                   // every MP3 on the card (root + 2 folder levels) for the file picker
int renamePath(const String &from, const String &to);   // update favorites after a rename; returns how many
}  // namespace favorites

// ============================================================================
// SD CARD FILE MANAGER (web page "Sound files" card; web task only)
// ============================================================================
// ============================================================================
// SOUND STORAGE: the microSD card
// ============================================================================
namespace storage {
void begin();                         // mount the SD card (sets g_sdOk)
fs::FS *sounds();                     // the SD card's files (nullptr if there's no card)
bool soundsOk();                      // an SD card is mounted
uint64_t totalBytes();
uint64_t usedBytes();
void spaceChanged();                  // files were added or removed: re-measure the space
void makeParents(fs::FS &fs, const String &path);
}  // namespace storage

namespace sdfiles {                   // SD card file manager
String listJson();                    // MP3s with sizes, folders, card space
bool remove(const String &path, String *err);
bool rename(const String &path, const String &newName, String *newPath, String *err);   // same folder
bool makeDir(const String &name, String *err);                                          // new folder in the root
bool removeDir(const String &dir, String *err);                                         // a folder and everything in it
bool uploadBegin(const String &dir, const String &fileName, bool overwrite, bool makeDirs, String *err);   // makeDirs: create missing folders (folder upload)
bool uploadWrite(const uint8_t *data, size_t len);
bool uploadEnd(String *path, String *err);
void uploadAbort();
// Sounds left out of random play (personality mode, Random sound, CH3 single click, the animation "random" block).
// Kept on the card as /random_skip.txt, one path per line, so it travels with the sounds.
extern const char *SKIP_FILE;
void readSkipList(fs::FS &fs, std::vector<String> &out);
bool setRandom(const String &path, bool on, String *err);   // on = may be picked at random
}  // namespace sdfiles

namespace web {
void begin();
void setEnabled(bool on);
bool enabled();
int clients();
String ssid();
String homeIp();                      // address on the home network ("" if not connected)
bool uploadBusy();                    // a firmware or sound file upload is in progress
void beat(const char *phase = nullptr);  // "the web task is still working" (long jobs call it); phase = what it's doing
void watchdog(unsigned long now);     // control loop: restart if the web page has stopped being served (see web.cpp)
void restartAp();                     // apply a new network name or password now (and turn Wi-Fi on)
}  // namespace web

// ============================================================================
// CLOCK and QUIET HOURS (clock.cpp). Time comes from home Wi-Fi (NTP) or from
// the phone that opens the page; it survives restarts but not power-off.
// ============================================================================
namespace clk {
void begin();                         // after settingsLoad: apply the time zone
void applyTz();                       // after the tz setting changes
void fromPhone(int64_t epochMs, const String &tz);   // web task: the page sends the phone's clock
void ntpStart();                      // web task: home Wi-Fi connected
bool valid();                         // the time is known
int quietState();                     // 0 = not quiet (or quiet hours off), 1 = quiet now, -1 = quiet hours on but the time isn't known
inline bool quiet() { return quietState() == 1; }
String hhmm();                        // local time "21:58", "" if unknown
const char *source();                 // "home Wi-Fi", "phone" or ""
}  // namespace clk

// ============================================================================
// ANIMATIONS (blocks built on the web page, /animations/*.txt on the SD card;
// parsed in the web task, played by the control loop). Format: anim.cpp.
// ============================================================================
namespace anim {
constexpr int MAX_STEPS = 256;        // after repeats are expanded
constexpr int MAX_FILES = 40;
constexpr int MAX_TEXT = 4096;        // bytes per file
constexpr int MAX_NAME = 32;
constexpr int POOL = 1536;            // bytes for sound paths
enum StepType : uint8_t { A_SOUND, A_RANDOM, A_STOP, A_VOLUME, A_MOVE, A_CENTER, A_RANDMOVE, A_SPIN, A_WAIT, A_OUT };
inline bool isDome(uint8_t t) { return t == A_MOVE || t == A_CENTER || t == A_RANDMOVE || t == A_SPIN; }   // blocks that move the dome: one at a time
// a/b by type: VOLUME a=level; MOVE a=deg from center (+ right), b=speed 1..3; CENTER b=speed;
// SPIN a=% (-100..100), b=centiseconds; WAIT a=centiseconds; OUT a=2|3, b=deg 0..180
struct Step { uint8_t type, with; int16_t a, b; uint16_t path; };   // with: starts together with the step before
struct Program {
  char name[MAX_NAME * 4 + 1];
  bool personality;
  uint16_t count, poolUsed;
  Step steps[MAX_STEPS];
  char pool[POOL];                    // sound paths, '\0'-separated; Step.path is an offset
  const char *path(const Step &s) const { return pool + s.path; }
};
bool parse(const String &text, Program &p, String *err, String *name, bool *personality);
void begin();                         // after the SD card is mounted
void rescan();                        // re-read which animations play in personality mode
String listJson();                    // [{"f":file,"t":text}, ...]
bool save(const String &file, const String &text, String *outFile, String *err);   // file "" = new
bool remove(const String &file, String *err);
bool play(const String &file, bool fromPersonality, String *err);
void requestPersonality();            // control loop: play a random personality animation soon
bool personalityAvailable();
void update();                        // web task: serves requestPersonality()
}  // namespace anim

namespace diag {                      // restart reasons, a log that survives restarts, crash details
void begin();                         // first thing in setup()
void addLog(const char *line, size_t n);
void tick(unsigned long now);         // control loop: uptime and memory health
void noteRestart(const char *why);    // just before ESP.restart(), so the next start can say why
void saveEvent(const char *text);     // keep a line in flash (survives power-off): Wi-Fi drop-outs, update failures
String logText();
String json();
void clearHistory();
}  // namespace diag

namespace updater {                   // "Check for updates" from GitHub releases (needs home Wi-Fi)
void begin();
bool startCheck(String *why);         // runs in the background; see statusJson()
bool startInstall(String *why);       // after a check found a newer version; restarts when done
bool busy();                          // checking, downloading or about to restart
const char *phase();                  // the step the update job is on ("idle" when none), for the web watchdog
bool bootJobPending();                // this start should be update mode (set by startCheck/startInstall)
void runBootJob();                    // update mode: home Wi-Fi + the job, then restarts (never returns)
void tick(unsigned long now);         // control loop: restarts into update mode when a job was asked for
bool quietBoot();                     // this start follows update mode: skip the startup sound
String statusJson();
}  // namespace updater

// entry points (called from the .ino)
void acSetup();
void acLoop();

// shared flags
extern volatile bool g_sdOk;          // SD card mounted
void logf(const char *fmt, ...);
