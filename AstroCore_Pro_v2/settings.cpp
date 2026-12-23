// AstroCore Pro v2 - settings: defaults, flash storage, SD import, web schema
#include "astrocore.h"
#include <Preferences.h>
#include <SD_MMC.h>
#include <stddef.h>

Settings S;

int servoTravelDeg() { return S.servoType == SERVO_180 ? 180 : S.servoType == SERVO_360 ? 360 : 270; }

// Values that depend on the servo type. Loaded whenever the type is changed, so a
// 180 deg servo is never driven to 270 deg (it would stall against its end stop).
static void servoTypePresets(Settings &s) {
  switch (s.servoType) {
    case SERVO_180:
      s.servoMinUs = 500; s.servoMaxUs = 2500;
      s.centerDeg = 90; s.leftEndDeg = 0; s.rightEndDeg = 180;
      break;
    case SERVO_270:
      s.servoMinUs = 500; s.servoMaxUs = 2500;
      s.centerDeg = 135; s.leftEndDeg = 0; s.rightEndDeg = 270;
      break;
    case SERVO_360:                    // positional, full circle (e.g. Feetech FT6335M): 180 each way from the front
      s.servoMinUs = 500; s.servoMaxUs = 2500;
      s.centerDeg = 180; s.leftEndDeg = 0; s.rightEndDeg = 360;
      break;
    default: break;                    // continuous: its own settings are kept as they are
  }
}

void settingsDefaults(Settings &s) {
  memset(&s, 0, sizeof(s));
  // Dome servo - same defaults as v1.8
  s.servoType = SERVO_270;
  servoTypePresets(s);                 // pulse range, center, endpoints
  s.reverse = 0;
  s.maxVelDps = 60.0f; s.accelDps2 = 180.0f;
  s.velRandPct = 25.0f; s.accelRandPct = 30.0f;
  // Continuous rotation
  s.crStopUs = 1500;
  s.crMinOffsetUs = 40;  s.crMaxOffsetUs = 400;
  s.crSpeedPct = 50;
  s.crRampMs = 500;
  s.crCutWhenStopped = 1;
  s.crPersSpeedMinPct = 20; s.crPersSpeedMaxPct = 50;
  s.crPersSpinMinMs = 300;  s.crPersSpinMaxMs = 1500;
  // Personality
  s.persRangeDeg = 55;
  s.persMoveMinMs = 2000;  s.persMoveMaxMs = 10000;
  s.persMinMoveDeg = 10;
  s.persAnimPct = 25;
  s.persFirstMoveMs = 1800;
  s.persSoundMinMs = 3000; s.persSoundMaxMs = 10000;
  s.persSoundWaitForStop = 1;
  s.startInPersonality = 0;
  s.motionInput = MI_OFF;
  s.motionActiveLow = 0;
  s.motionHoldS = 60;
  s.motionModeAtStart = 1;
  s.motionWakeSound = 0;                       // wake silently unless asked
  strcpy(s.motionWakeSoundFile, "/02/001.mp3");
  // Audio: volume 10 = 80 %, about the loudest v1.8 DFPlayer step (23 of 30)
  s.volMaxPct = 80;
  s.volStartLevel = 6;
  strcpy(s.startupSoundFile, "/02/001.mp3");
  strcpy(s.modeSoundFile, "/02/001.mp3");
  s.toneBaseHz = 880;
  s.muteBloopPct = 30;
  // RC
  s.failsafe = FS_HOLD;
  // Outputs
  s.out2Mode = OUT_OFF; s.out2FixedUs = 1500;
  s.out3Mode = OUT_OFF; s.out3FixedUs = 1500;
  // Battery
  s.lowBattV = 0.0f;
  // Wi-Fi
  s.wifiEnabled = 1;
  s.wifiTimeoutMin = 10;
  s.wifiSsid[0] = 0;                   // empty = "AstroCore-XXXX" from the chip ID
  strcpy(s.wifiPass, "astrocore");
  s.homeSsid[0] = 0;
  s.homePass[0] = 0;
  // Droid, setup, quiet hours
  s.droidName[0] = 0;
  s.setupDone = 0;
  s.quietOn = 0;
  s.quietMode = 0;
  s.quietVol = 2;
  s.quietFrom = 22;
  s.quietUntil = 7;
  s.tz[0] = 0;
}

// ---------------------------------------------------------------------------
// Settings table: one entry per setting drives storage, the web form, the SD
// file format and USB serial "set" commands.
// ---------------------------------------------------------------------------
enum SType : uint8_t { T_INT, T_FLOAT, T_BOOL, T_ENUM, T_STR, T_PASS, T_FILE };
struct SDesc {
  const char *key;
  const char *group;
  const char *label;
  SType type;
  size_t off;
  float lo, hi;
  const char *opts;   // enum labels separated by '|'
  const char *help;
  uint8_t vis = 15;   // which servo types show this on the web page (bit 0 = 180, 1 = 270, 2 = continuous, 3 = 360)
};
static const uint8_t V_POS = 1 | 2 | 8, V_CR = 4;

#define OFF(f) offsetof(Settings, f)
static const SDesc DESC[] = {
  {"droidName", "Droid", "Droid name", T_STR, OFF(droidName), 0, 32, nullptr, "Shown at the top of this page, and used as the droid's Wi-Fi network name unless you set a different one under Wi-Fi. Blank = AstroCore-XXXX. The network name changes after a restart."},
  {"setupDone", "Droid", "First-run setup done", T_BOOL, OFF(setupDone), 0, 1, nullptr, nullptr, 0},
  // servoType must come before the other servo settings: changing it loads presets, and the lines after it in a settings file override them.
  {"servoType", "Dome servo (OUT1)", "Servo type", T_ENUM, OFF(servoType), 0, 3, "180° servo|270° servo|Continuous rotation|360° servo (positional)", "Changing this loads suitable values for the settings below. Check them afterwards. A 360° positional servo goes to an angle anywhere in a full circle; a continuous rotation servo only spins."},
  {"servoMinUs", "Dome servo (OUT1)", "Pulse at 0° (µs)", T_INT, OFF(servoMinUs), 400, 2600, nullptr, "Most current 180°, 270° and 360° servos use 500. Some older 180° servos use 1000.", V_POS},
  {"servoMaxUs", "Dome servo (OUT1)", "Pulse at full travel (µs)", T_INT, OFF(servoMaxUs), 400, 2600, nullptr, "Most current servos use 2500. Some older 180° servos use 2000.", V_POS},
  {"centerDeg", "Dome servo (OUT1)", "Center (°)", T_INT, OFF(centerDeg), 0, 360, nullptr, "Where CH5 double-click and personality mode center the dome.", V_POS},
  {"leftEndDeg", "Dome servo (OUT1)", "Left endpoint (°)", T_INT, OFF(leftEndDeg), 0, 360, nullptr, "Where holding CH5 left sends the dome.", V_POS},
  {"rightEndDeg", "Dome servo (OUT1)", "Right endpoint (°)", T_INT, OFF(rightEndDeg), 0, 360, nullptr, "Where holding CH5 right sends the dome.", V_POS},
  {"crStopUs", "Dome servo (OUT1)", "Stop pulse (µs)", T_INT, OFF(crStopUs), 1300, 1700, nullptr, "The pulse at which the servo stands still. Use Hold stop pulse on the dome test card and adjust until it doesn't creep.", V_CR},
  {"crMinOffsetUs", "Dome servo (OUT1)", "Offset where it starts to turn (µs)", T_INT, OFF(crMinOffsetUs), 0, 300, nullptr, "Raise this if slow speeds don't turn at all.", V_CR},
  {"crMaxOffsetUs", "Dome servo (OUT1)", "Offset at full speed (µs)", T_INT, OFF(crMaxOffsetUs), 50, 1000, nullptr, "Most continuous servos reach full speed at 400-500. Some reach it at 200.", V_CR},
  {"crCutWhenStopped", "Dome servo (OUT1)", "Turn the signal off when stopped", T_BOOL, OFF(crCutWhenStopped), 0, 1, nullptr, "Stops slow creep on most servos. Turn it off if your servo twitches when stopped.", V_CR},
  {"reverse", "Dome servo (OUT1)", "Reverse direction", T_BOOL, OFF(reverse), 0, 1, nullptr, nullptr},
  {"maxVelDps", "Dome motion", "Top speed (°/s)", T_FLOAT, OFF(maxVelDps), 5, 400, nullptr, "30-120 typical. At 60 °/s, 270° takes about 4.5 s.", V_POS},
  {"accelDps2", "Dome motion", "Acceleration (°/s²)", T_FLOAT, OFF(accelDps2), 20, 2000, nullptr, "80-360 typical. Lower is smoother.", V_POS},
  {"velRandPct", "Dome motion", "Speed variation (%)", T_FLOAT, OFF(velRandPct), 0, 60, nullptr, "Random variation per personality move. 0 = always the same.", V_POS},
  {"accelRandPct", "Dome motion", "Acceleration variation (%)", T_FLOAT, OFF(accelRandPct), 0, 60, nullptr, nullptr, V_POS},
  {"crSpeedPct", "Dome motion", "Spin speed when holding CH5 (%)", T_INT, OFF(crSpeedPct), 5, 100, nullptr, nullptr, V_CR},
  {"crRampMs", "Dome motion", "Ramp time, stop to full speed (ms)", T_INT, OFF(crRampMs), 0, 5000, nullptr, "Higher is smoother. 0 = instant.", V_CR},
  {"persRangeDeg", "Personality mode", "Roaming range (± ° from center)", T_INT, OFF(persRangeDeg), 0, 135, nullptr, nullptr, V_POS},
  {"persMoveMinMs", "Personality mode", "Shortest pause between moves (ms)", T_INT, OFF(persMoveMinMs), 0, 120000, nullptr, nullptr},
  {"persMoveMaxMs", "Personality mode", "Longest pause between moves (ms)", T_INT, OFF(persMoveMaxMs), 0, 120000, nullptr, "1000/5000 busy, 3000/12000 sleepy."},
  {"persMinMoveDeg", "Personality mode", "Smallest move (°)", T_INT, OFF(persMinMoveDeg), 0, 90, nullptr, nullptr, V_POS},
  {"persAnimPct", "Personality mode", "Play an animation instead of a move (%)", T_INT, OFF(persAnimPct), 0, 100, nullptr, "How often a personality move is one of your animations marked to play in personality mode. 0 = never."},
  {"crPersSpeedMinPct", "Personality mode", "Slowest spin (%)", T_INT, OFF(crPersSpeedMinPct), 5, 100, nullptr, nullptr, V_CR},
  {"crPersSpeedMaxPct", "Personality mode", "Fastest spin (%)", T_INT, OFF(crPersSpeedMaxPct), 5, 100, nullptr, nullptr, V_CR},
  {"crPersSpinMinMs", "Personality mode", "Shortest spin (ms)", T_INT, OFF(crPersSpinMinMs), 100, 20000, nullptr, "How long each spin lasts, not counting the ramp.", V_CR},
  {"crPersSpinMaxMs", "Personality mode", "Longest spin (ms)", T_INT, OFF(crPersSpinMaxMs), 100, 20000, nullptr, nullptr, V_CR},
  {"persFirstMoveMs", "Personality mode", "Delay before first move (ms)", T_INT, OFF(persFirstMoveMs), 0, 30000, nullptr, nullptr},
  {"persSoundMinMs", "Personality mode", "Shortest gap between sounds (ms)", T_INT, OFF(persSoundMinMs), 0, 300000, nullptr, "Measured from the end of the previous sound."},
  {"persSoundMaxMs", "Personality mode", "Longest gap between sounds (ms)", T_INT, OFF(persSoundMaxMs), 0, 300000, nullptr, "2000/6000 chatty, 5000/15000 occasional."},
  {"persSoundWaitForStop", "Personality mode", "Start sounds only when the dome is still", T_BOOL, OFF(persSoundWaitForStop), 0, 1, nullptr, "On = a sound starts only once the dome has stopped moving. The dome can still start moving during a sound."},
  {"startInPersonality", "Personality mode", "Start in personality mode at power-up", T_BOOL, OFF(startInPersonality), 0, 1, nullptr, nullptr},
  {"motionInput", "Motion sensor", "Sensor connected to", T_ENUM, OFF(motionInput), 0, 7, "Not connected|RC IN CH3|RC IN CH4|RC IN CH5|AUX GPIO 4|AUX GPIO 5|AUX GPIO 6|AUX GPIO 15", "RC IN pins accept 3.3 V or 5 V signals. AUX pins are 3.3 V only. A channel used for the sensor no longer works as a receiver input."},
  {"motionActiveLow", "Motion sensor", "Sensor signal", T_ENUM, OFF(motionActiveLow), 0, 1, "High = motion|Low = motion", "Most PIR sensors, including the HC-SR501 type, go high on motion."},
  {"motionHoldS", "Motion sensor", "Stay active after the last motion (s)", T_INT, OFF(motionHoldS), 5, 3600, nullptr, "Personality mode ends, and the dome re-centers, once nothing has moved for this long."},
  {"motionModeAtStart", "Motion sensor", "Motion sensor mode on at power-up", T_BOOL, OFF(motionModeAtStart), 0, 1, nullptr, "Turn it on or off any time from the Remote card on this page."},
  {"motionWakeSound", "Motion sensor", "Play a sound when motion wakes the droid", T_BOOL, OFF(motionWakeSound), 0, 1, nullptr, "Off: motion starts personality mode silently. On: it plays the wake sound below first."},
  {"motionWakeSoundFile", "Motion sensor", "Wake sound", T_FILE, OFF(motionWakeSoundFile), 0, 159, nullptr, "Plays when motion starts personality mode, if the setting above is on. Choose any MP3 on the SD card."},
  {"quietOn", "Quiet hours", "Quiet hours", T_BOOL, OFF(quietOn), 0, 1, nullptr, "During these hours the droid's own sounds (random sounds and animations in personality mode, the motion wake sound, the startup sound) are left out or played quietly, as set below. The dome still moves, and sounds you play yourself play as normal. The droid gets the time from your home Wi-Fi, or from your phone each time it opens this page."},
  {"quietMode", "Quiet hours", "The droid's own sounds", T_ENUM, OFF(quietMode), 0, 1, "Don't play|Play at low volume", nullptr},
  {"quietVol", "Quiet hours", "Low volume", T_INT, OFF(quietVol), 1, 10, nullptr, "Volume level 1–10 for \"Play at low volume\". If your normal volume is lower, that's used."},
  {"quietFrom", "Quiet hours", "From", T_ENUM, OFF(quietFrom), 0, 23, "12 am|1 am|2 am|3 am|4 am|5 am|6 am|7 am|8 am|9 am|10 am|11 am|12 pm|1 pm|2 pm|3 pm|4 pm|5 pm|6 pm|7 pm|8 pm|9 pm|10 pm|11 pm", nullptr},
  {"quietUntil", "Quiet hours", "Until", T_ENUM, OFF(quietUntil), 0, 23, "12 am|1 am|2 am|3 am|4 am|5 am|6 am|7 am|8 am|9 am|10 am|11 am|12 pm|1 pm|2 pm|3 pm|4 pm|5 pm|6 pm|7 pm|8 pm|9 pm|10 pm|11 pm", "The same hour in both = quiet hours never start."},
  {"tz", "Quiet hours", "Time zone", T_STR, OFF(tz), 0, 47, nullptr, "Set automatically from your phone or computer when it opens this page."},
  {"volStartLevel", "Sound", "Volume at power-up (1-10)", T_INT, OFF(volStartLevel), 1, 10, nullptr, "Follows the last volume you set, so the droid starts at the volume it was turned off at. Mute isn't remembered."},
  {"volMaxPct", "Sound", "Loudness at volume 10 (%)", T_INT, OFF(volMaxPct), 10, 100, nullptr, "The 10 volume levels are spread evenly up to this. Lower it if volume 10 is too loud for your speaker."},
  {"startupSoundFile", "Sound", "Startup sound", T_FILE, OFF(startupSoundFile), 0, 159, nullptr, "Plays at power-up. Choose any MP3 on the SD card, or no sound."},
  {"modeSoundFile", "Sound", "Mode change sound", T_FILE, OFF(modeSoundFile), 0, 159, nullptr, "Plays when you turn personality mode on or off. The motion sensor has its own wake sound (Motion sensor settings)."},
  {"toneBaseHz", "Sound", "Volume tone pitch (Hz)", T_INT, OFF(toneBaseHz), 200, 3000, nullptr, nullptr},
  {"muteBloopPct", "Sound", "Mute bloop loudness (%)", T_INT, OFF(muteBloopPct), 0, 100, nullptr, "The descending bloop that confirms mute."},
  {"failsafe", "Receiver", "Dome on signal loss (manual mode)", T_ENUM, OFF(failsafe), 0, 1, "Hold position|Return to center", "A continuous rotation dome always stops.", V_POS},
  {"out2Mode", "Outputs", "OUT2 mode", T_ENUM, OFF(out2Mode), 0, 4, "Off|Fixed position|Follow CH3|Follow CH4|Follow CH5", "Follow = pass the receiver channel straight through."},
  {"out2FixedUs", "Outputs", "OUT2 fixed pulse (µs)", T_INT, OFF(out2FixedUs), 500, 2500, nullptr, nullptr},
  {"out3Mode", "Outputs", "OUT3 mode", T_ENUM, OFF(out3Mode), 0, 4, "Off|Fixed position|Follow CH3|Follow CH4|Follow CH5", nullptr},
  {"out3FixedUs", "Outputs", "OUT3 fixed pulse (µs)", T_INT, OFF(out3FixedUs), 500, 2500, nullptr, nullptr},
  {"lowBattV", "Battery", "Low battery warning (V)", T_FLOAT, OFF(lowBattV), 0, 15, nullptr, "0 = off. 3S LiPo: 10.5. 12 V lead-acid: 11.5. Ends personality mode and beeps every minute."},
  {"wifiEnabled", "Wi-Fi", "Wi-Fi at power-up", T_BOOL, OFF(wifiEnabled), 0, 1, nullptr, "Triple-click CH3 or press BOOT to turn Wi-Fi on later."},
  {"wifiTimeoutMin", "Wi-Fi", "Turn off after (minutes, nobody connected)", T_INT, OFF(wifiTimeoutMin), 0, 240, nullptr, "0 = stay on. Turning it off avoids any interference with 2.4 GHz radios."},
  {"wifiSsid", "Wi-Fi", "Network name", T_STR, OFF(wifiSsid), 0, 32, nullptr, "Blank = the droid's name (Droid settings), or AstroCore-XXXX if it has none. Forgot the password? Hold BOOT on the board for 10 seconds to put both back."},
  {"wifiPass", "Wi-Fi", "Password (8+ characters)", T_PASS, OFF(wifiPass), 8, 64, nullptr, nullptr},
  {"homeSsid", "Home Wi-Fi", "Home network name", T_STR, OFF(homeSsid), 0, 32, nullptr, "Join your home Wi-Fi as well, so the page opens from any phone or computer on it. 2.4 GHz networks only. Leave blank to use only the droid's own network."},
  {"homePass", "Home Wi-Fi", "Home network password", T_PASS, OFF(homePass), 8, 64, nullptr, "Kept on the board. It's never shown or put in the settings file."},
};
static const int NDESC = sizeof(DESC) / sizeof(DESC[0]);

static const SDesc *findDesc(const char *key) {
  for (int i = 0; i < NDESC; i++)
    if (strcasecmp(DESC[i].key, key) == 0) return &DESC[i];
  return nullptr;
}

static String valueOf(const Settings &s, const SDesc &d) {
  const uint8_t *base = (const uint8_t *)&s + d.off;
  switch (d.type) {
    case T_FLOAT: { float v; memcpy(&v, base, 4); return String(v, 2); }
    case T_STR: case T_PASS: case T_FILE: return String((const char *)base);
    default: { int32_t v; memcpy(&v, base, 4); return String(v); }
  }
}

bool settingsSet(const char *key, const char *value, String *err) {
  const SDesc *d = findDesc(key);
  if (!d) { if (err) *err = String("unknown setting ") + key; return false; }
  uint8_t *base = (uint8_t *)&S + d->off;
  String v = String(value); v.trim();
  switch (d->type) {
    case T_FLOAT: {
      float f = v.toFloat();
      if (f < d->lo || f > d->hi) { if (err) *err = String(key) + " out of range"; return false; }
      memcpy(base, &f, 4); break;
    }
    case T_BOOL: {
      int32_t b = (v == "1" || v.equalsIgnoreCase("true") || v.equalsIgnoreCase("on") || v.equalsIgnoreCase("yes")) ? 1 : 0;
      memcpy(base, &b, 4); break;
    }
    case T_STR: case T_PASS: case T_FILE: {
      size_t maxLen = (size_t)d->hi;
      if (d->type == T_FILE && v.length() && !favorites::validPath(v)) { if (err) *err = String(key) + " must be an MP3 path such as /02/001.mp3"; return false; }
      if (d->type == T_PASS && v.length() > 0 && v.length() < 8) { if (err) *err = "password must be 8+ characters"; return false; }
      if (d->type == T_PASS && v.length() == 0) return true;        // blank = keep current password
      if (v.length() > maxLen) { if (err) *err = String(key) + " too long"; return false; }
      memset(base, 0, maxLen + 1); memcpy(base, v.c_str(), v.length()); break;
    }
    default: {
      int32_t i = (int32_t)v.toInt();
      if (v.length() == 0 || i < (int32_t)d->lo || i > (int32_t)d->hi) { if (err) *err = String(key) + " out of range"; return false; }
      bool typeChange = (d->off == OFF(servoType)) && i != S.servoType;
      memcpy(base, &i, 4);
      if (typeChange) servoTypePresets(S);
    }
  }
  return true;
}

String settingsGet(const char *key) {
  const SDesc *d = findDesc(key);
  return d ? valueOf(S, *d) : String();
}

static void jsonEsc(String &o, const char *s) {
  o += '"';
  for (; s && *s; s++) {
    char c = *s;
    if (c == '"' || c == '\\') { o += '\\'; o += c; }
    else if ((uint8_t)c < 0x20) o += ' ';
    else o += c;
  }
  o += '"';
}

String settingsSchemaJson() {
  static const char *TN[] = {"int", "float", "bool", "enum", "str", "pass", "file"};
  String o; o.reserve(9000);
  o += "[";
  for (int i = 0; i < NDESC; i++) {
    const SDesc &d = DESC[i];
    if (i) o += ",";
    o += "{\"key\":"; jsonEsc(o, d.key);
    o += ",\"group\":"; jsonEsc(o, d.group);
    o += ",\"label\":"; jsonEsc(o, d.label);
    o += ",\"type\":\""; o += TN[d.type]; o += "\"";
    o += ",\"min\":"; o += String(d.lo, 0);
    o += ",\"max\":"; o += String(d.hi, 0);
    if (d.opts) { o += ",\"opts\":"; jsonEsc(o, d.opts); }
    if (d.help) { o += ",\"help\":"; jsonEsc(o, d.help); }
    o += ",\"vis\":"; o += d.vis;
    o += ",\"value\":";
    if (d.type == T_PASS) o += "\"\"";
    else { String v = valueOf(S, d); if (d.type == T_STR || d.type == T_FILE) jsonEsc(o, v.c_str()); else o += v; }
    o += "}";
  }
  o += "]";
  return o;
}

String settingsExportText() {
  String o = "# AstroCore Pro v2 settings (firmware " AC_FW_VERSION ")\n"
             "# Copy to the SD card as /settings.txt to apply at the next power-up.\n";
  const char *group = "";
  for (int i = 0; i < NDESC; i++) {
    const SDesc &d = DESC[i];
    if (d.type == T_PASS) continue;
    if (strcmp(group, d.group) != 0) { group = d.group; o += "\n# "; o += group; o += "\n"; }
    o += d.key; o += " = "; o += valueOf(S, d); o += "\n";
  }
  o += "# wifiPass = (not exported - add a line to change it)\n";
  return o;
}

// Compact form kept in flash: every setting including the password, no comments.
static String storageText() {
  String o; o.reserve(1200);
  for (int i = 0; i < NDESC; i++) { o += DESC[i].key; o += '='; o += valueOf(S, DESC[i]); o += '\n'; }
  return o;
}

int settingsImportText(const String &text, String *log) {
  int applied = 0, from = 0;
  while (from < (int)text.length()) {
    int nl = text.indexOf('\n', from);
    if (nl < 0) nl = text.length();
    String line = text.substring(from, nl);
    from = nl + 1;
    line.trim();
    if (!line.length() || line[0] == '#') continue;
    int eq = line.indexOf('=');
    if (eq < 0) continue;
    String k = line.substring(0, eq); k.trim();
    String v = line.substring(eq + 1);
    const SDesc *d = findDesc(k.c_str());
    if (d && d->type != T_STR && d->type != T_PASS && d->type != T_FILE) {   // inline comments allowed after numbers
      int hash = v.indexOf('#');
      if (hash >= 0) v = v.substring(0, hash);
    }
    v.trim();
    String err;
    if (settingsSet(k.c_str(), v.c_str(), &err)) applied++;
    else if (log) { *log += err; *log += "\n"; }
  }
  return applied;
}

// ---------------------------------------------------------------------------
// Flash storage
// ---------------------------------------------------------------------------
// Settings are stored as "key=value" text and loaded on top of the defaults. A
// firmware update that adds, removes or reorders settings therefore keeps every
// saved value it still recognizes; new settings simply start at their defaults.
bool settingsLoad() {
  settingsDefaults(S);
  Preferences p;
  if (!p.begin("astrocore", true)) return false;
  String text = p.isKey("cfgtxt") ? p.getString("cfgtxt", "") : String();
  p.end();
  if (!text.length()) return false;
  String log;
  int n = settingsImportText(text, &log);
  if (log.length()) logf("Stored settings skipped:\n%s", log.c_str());
  // A board that was set up before first-run setup existed (1.0.5 and earlier) skips it.
  if (n > 0 && !text.startsWith("setupDone=") && text.indexOf("\nsetupDone=") < 0) S.setupDone = 1;
  return n > 0;
}

bool settingsSave() {
  Preferences p;
  if (!p.begin("astrocore", false)) return false;
  String text = storageText();
  bool ok = p.putString("cfgtxt", text) == text.length();
  if (p.isKey("cfg")) p.remove("cfg");          // binary format used by early drafts
  if (p.isKey("magic")) p.remove("magic");
  p.end();
  return ok;
}

// /settings.txt on the SD card is applied once at power-up, saved, and renamed
// to /settings_applied.txt so later changes made on the web page are kept.
// Apply a /settings.txt from one storage, save, and rename it settings_applied.txt.
static bool importSettingsFile(fs::FS &fs, const char *where) {
  if (!fs.exists("/settings.txt")) return false;
  File f = fs.open("/settings.txt", FILE_READ);
  if (!f) return false;
  String text = f.readString();
  f.close();
  String log;
  int n = settingsImportText(text, &log);
  settingsSave();
  fs.remove("/settings_applied.txt");
  fs.rename("/settings.txt", "/settings_applied.txt");
  logf("Settings file on %s: %d applied%s%s", where, n, log.length() ? ", problems:\n" : "", log.c_str());
  return true;
}

bool settingsImportFromSd() {
  return g_sdOk && importSettingsFile(SD_MMC, "SD card");
}
