// AstroCore Pro v2 - control: RC inputs, dome motion, personality mode, outputs
// Ported from AstroCore Control Unit v1.8. The RC gestures, motion profile and
// personality behavior are unchanged; the DFPlayer workarounds (servo detach,
// suppression windows, BUSY pin, watchdogs, rest breaks) are gone because the
// servo now runs on hardware PWM with its own supply and audio is non-blocking.
#include "astrocore.h"
#include <math.h>
#include <atomic>

// ============================================================================
// FIXED TUNING (same values as v1.8)
// ============================================================================
static const uint32_t RC_STALE_US = 250000UL;
static const unsigned long SERVO_UPDATE_MS = 20;
static const int TARGET_ARRIVE_DEG = 2;

static const unsigned long CLICK_WINDOW_CH5_MS = 400;
static const int CH5_CENTER_US = 1500;
static const unsigned long BOOT_COUNTDOWN_MS = 3000;   // BOOT held this long: ticks and LED flicker start
static const unsigned long BOOT_RESET_MS = 10000;      // BOOT held this long: Wi-Fi name and password reset
static unsigned long bootDownMs = 0;                    // BOOT held since (0 = not held); also read by the LED
static const int CH5_PRESS_THRESHOLD_US = 200;
static const int CH5_RELEASE_THRESHOLD_US = 140;

static const unsigned long CLICK_WINDOW_CH3_MS = 400;
static const int CH3_PRESS_HIGH_US = 1700;
static const int CH3_RELEASE_HIGH_US = 1500;
static const unsigned long CH3_DEBOUNCE_MS = 120;
static const unsigned long CH3_LONG_PRESS_MS = 900;     // CH3 held this long (and released) = mute on/off
static const unsigned long VOL_REPEAT_DELAY_MS = 600;   // CH3 + CH5 held: first repeat after this...
static const unsigned long VOL_REPEAT_MS = 350;         // ...then one step every this often
static const unsigned long CH3_MIN_CLICK_PRESS_MS = 60;

static const int CH5_IDLE_MIN_US = 1400;
static const int CH5_IDLE_MAX_US = 1600;
static const int CH5_RIGHT_MIN_US = 1880;
static const int CH5_LEFT_MAX_US = 1120;
static const uint8_t CH5_CONFIRM_FRAMES = 6;
static const unsigned long CH5_HOLD_MS = 150;

static const unsigned long PERSONALITY_GUARD_MS = 2500;
static const unsigned long SOUND_STUCK_MS = 120000UL;   // safety: reschedule if a sound never reports finished
static const unsigned long FAILSAFE_MS = 1000;
static const unsigned long LOW_BATT_CONFIRM_MS = 5000;
static const unsigned long LOW_BATT_REPEAT_MS = 60000;

static const unsigned long CR_CUT_DELAY_MS = 300;       // continuous servo: stop pulses this long before cutting the signal
static const unsigned long CR_TEST_DEFAULT_MS = 2000;
static const unsigned long CR_TEST_MAX_MS = 30000;
static const uint32_t CR_PERS_REVERSE_PCT = 65;          // personality spins: chance of turning back the other way

static const unsigned long MOTION_WARMUP_MS = 30000;   // PIR sensors give false triggers while warming up
static const unsigned long MOTION_DEBOUNCE_MS = 100;
static const unsigned long WEB_HOLD_TIMEOUT_MS = 700;   // app dome buttons resend every 250 ms; stop if they go quiet

static const uint32_t PWM_FREQ = 50;
static const uint8_t PWM_BITS = 14;

// ============================================================================
// HELPERS
// ============================================================================
static inline int clampInt(int v, int lo, int hi) { if (hi < lo) { int t = lo; lo = hi; hi = t; } return v < lo ? lo : (v > hi ? hi : v); }
static bool quietSilent();   // quiet hours (see applyVolume)
static int quietCap();
static inline float clampF(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline float randFloatRange(float a, float b) { return b <= a ? a : a + (b - a) * (esp_random() / 4294967295.0f); }
static inline unsigned long randomBetween(unsigned long a, unsigned long b) {
  return b <= a ? a : a + (unsigned long)(esp_random() % (b - a + 1));
}

// ============================================================================
// RC INPUTS (hardware edge interrupts on all three channels)
// ============================================================================
struct RcChan {
  int pin;
  volatile uint32_t riseUs, lastEdgeUs;
  volatile uint16_t pulseUs;
};
static RcChan rc[3] = {{pins::RC_CH3, 0, 0, 0}, {pins::RC_CH4, 0, 0, 0}, {pins::RC_CH5, 0, 0, 0}};
enum { IX_CH3 = 0, IX_CH4 = 1, IX_CH5 = 2 };

// The RC channel taken by the motion sensor (if any) no longer acts as a receiver input.
static int motionRcIx() {
  switch (S.motionInput) {
    case MI_CH3: return IX_CH3;
    case MI_CH4: return IX_CH4;
    case MI_CH5: return IX_CH5;
    default: return -1;
  }
}

static void IRAM_ATTR rcIsr(void *arg) {
  RcChan *c = (RcChan *)arg;
  uint32_t now = micros();
  if (digitalRead(c->pin)) c->riseUs = now;
  else {
    uint32_t w = now - c->riseUs;
    if (w >= 700 && w <= 2300) { c->pulseUs = (uint16_t)w; c->lastEdgeUs = now; }
  }
}

static int readRc(int ix) {
  if (ix == motionRcIx()) return -1;
  uint16_t pw = rc[ix].pulseUs;
  uint32_t last = rc[ix].lastEdgeUs;
  if (pw < 900 || pw > 2100) return -1;
  if ((micros() - last) > RC_STALE_US) return -1;
  return (int)pw;
}

// ============================================================================
// SERVO OUTPUTS (LEDC hardware PWM, 50 Hz, 14-bit = ~1.2 µs steps)
// ============================================================================
static void pwmWriteUs(int pin, float us) {
  uint32_t duty = (uint32_t)lroundf(us * ((1 << PWM_BITS) - 1) / (1000000.0f / PWM_FREQ));
  ledcWrite(pin, duty);
}

static float degToUs(float deg) {
  float hi = (float)servoTravelDeg();
  deg = clampF(deg, 0.0f, hi);
  if (S.reverse) deg = hi - deg;
  return S.servoMinUs + deg * (float)(S.servoMaxUs - S.servoMinUs) / hi;
}

struct UserOut { int pin; bool attached; int lastValidUs; };
static UserOut outs[2] = {{pins::OUT2, false, 0}, {pins::OUT3, false, 0}};
static int animOutUs[2] = {-1, -1};          // an animation's "out" block; overrides the output's own mode while it plays

static void updateUserOutputs() {
  for (int i = 0; i < 2; i++) {
    UserOut &o = outs[i];
    int mode = i == 0 ? S.out2Mode : S.out3Mode;
    int fixedUs = i == 0 ? S.out2FixedUs : S.out3FixedUs;
    int us = animOutUs[i];
    if (us < 0) switch (mode) {
      case OUT_FIXED: us = fixedUs; break;
      case OUT_CH3: { int v = readRc(IX_CH3); if (v > 0) o.lastValidUs = v; us = o.lastValidUs; break; }
      case OUT_CH4: { int v = readRc(IX_CH4); if (v > 0) o.lastValidUs = v; us = o.lastValidUs; break; }
      case OUT_CH5: { int v = readRc(IX_CH5); if (v > 0) o.lastValidUs = v; us = o.lastValidUs; break; }
      default: break;
    }
    if (mode == OUT_OFF && animOutUs[i] < 0) {
      if (o.attached) { ledcDetach(o.pin); o.attached = false; pinMode(o.pin, OUTPUT); digitalWrite(o.pin, LOW); }
      o.lastValidUs = 0;
      continue;
    }
    if (us <= 0) continue;                      // following a channel that has never had a signal
    if (!o.attached) { o.attached = ledcAttach(o.pin, PWM_FREQ, PWM_BITS); }
    if (o.attached) pwmWriteUs(o.pin, (float)us);
  }
}

// ============================================================================
// STATE (names follow v1.8)
// ============================================================================
static int clickCountCh5 = 0;
static unsigned long lastClickCh5Ms = 0;
static bool wasPressedCh5 = false, pressedStateCh5 = false;

static bool pressedStateCh3 = false;
static unsigned long lastCh3EdgeMs = 0;
static int clickCountCh3 = 0;
static unsigned long lastClickCh3Ms = 0;
static bool wasPressedLogicalCh3 = false;
static unsigned long ch3PressStartMs = 0;
static bool ch3ComboArmed = false;    // CH3 went down while CH5 was centered: CH5 now changes volume
static bool ch3ComboUsed = false;     // a volume step happened during this CH3 hold (so no click / mute on release)
static int volComboDir = 0;
static unsigned long volComboNextMs = 0;
static bool ch5SuppressUntilIdle = false;   // after a volume combo, ignore CH5 until it's centered again

static int currentDeg = 135, targetDeg = 135;
static float currentDegF = 135.0f, servoVelDps = 0.0f;
static float moveMaxVelDps = 60.0f, moveAccelDps2 = 180.0f;
static float sliderVelDps = 0.0f;           // positional servo: speed the app's dome slider asks for (0 = not in use)
static int lastRandomizedTargetDeg = 135;
static unsigned long lastServoUpdateMs = 0;
static bool centerCommandActive = false;   // a commanded move (center / web go-to) runs until it arrives
static int commandTargetDeg = 135;
static float lastWrittenUs = -1;

static bool personalityMode = false;
static unsigned long nextPersonalityMoveMs = 0, nextPersonalitySoundMs = 0;
static unsigned long personalityGuardUntilMs = 0;
static bool waitingForSoundEnd = false;
static uint32_t soundFinishedRef = 0;
static unsigned long soundStartedMs = 0;

static int ch5CandidateDir = 0;
static uint8_t ch5CandidateCount = 0;
static bool ch5Armed = false;
static unsigned long ch5ArmedSinceMs = 0;
static int ch5MoveDir = 0;
static unsigned long ch5LastValidMs = 0;
static bool failsafeFired = false;

static int volumeLevel = 6;           // 1..VOLUME_LEVELS
static int animSavedLevel = -1;       // level to restore after an animation's "volume" block
static unsigned long volSaveAtMs = 0;   // remember the volume this long after the last change (0 = nothing to save)
static const unsigned long VOL_SAVE_DELAY_MS = 5000;
static bool volumeMuted = false;

// continuous rotation
static float crSpeed = 0.0f, crTarget = 0.0f;          // -1..1, + = right (higher pulse before reverse)
static unsigned long crStoppedSinceMs = 0;
static bool crTestActive = false;                     // web / USB spin test or stop-pulse hold
static float crTestSpeed = 0.0f;
static unsigned long crTestUntilMs = 0;
static bool crPersSpinning = false;
static unsigned long crPersSpinEndMs = 0;
static int crLastDir = 1;
static int appliedServoType = -1;

// app (web page) dome buttons: act like holding CH5
static int webHoldDir = 0;
static float webHoldFrac = 1.0f;          // continuous servo: share of the spin speed the app's slider asks for (0..1)
static unsigned long webHoldUntilMs = 0;

// motion sensor mode
static bool motionMode = false;                // watching for motion
static bool motionActive = false;              // debounced sensor state
static bool motionRawLast = false;
static unsigned long motionRawSinceMs = 0;
static bool motionStarted = false;             // personality mode is running because of the sensor
static bool motionNeedsClear = false;          // personality was turned off during motion: wait for it to clear
static unsigned long motionUntilMs = 0;
static int appliedMotionInput = -1, appliedMotionPolarity = -1;
static bool rcEverSeen = false;                // a receiver has been seen since power-up

static float vinFiltered = 0;
static bool lowBattery = false;
static unsigned long lowBattBelowSinceMs = 0, lastLowBattToneMs = 0;

static QueueHandle_t cmdQ;
struct Cmd { uint8_t type; int32_t a, b; };

static anim::Program *animP = nullptr;      // the animation playing (owned here), or none
static void animEnd(const char *why);

static portMUX_TYPE statusMux = portMUX_INITIALIZER_UNLOCKED;
static ControlStatus status;

// ============================================================================
// MOTION (accel-limited, randomized per move - v1.8 algorithm)
// ============================================================================
static int centerDeg() { return clampInt(S.centerDeg, 0, servoTravelDeg()); }
static int clampTravel(int deg) { return clampInt(deg, 0, servoTravelDeg()); }

static void holdHere() {
  targetDeg = currentDeg;
  currentDegF = (float)currentDeg;
  servoVelDps = 0.0f;
}

static void randomizeMoveParamsIfNewTarget() {
  if (targetDeg == lastRandomizedTargetDeg) return;
  if (abs(targetDeg - currentDeg) <= (TARGET_ARRIVE_DEG + 1)) { lastRandomizedTargetDeg = targetDeg; return; }
  float vr = S.velRandPct / 100.0f, ar = S.accelRandPct / 100.0f;
  moveMaxVelDps = clampF(randFloatRange(S.maxVelDps * (1 - vr), S.maxVelDps * (1 + vr)), 5.0f, 600.0f);
  moveAccelDps2 = clampF(randFloatRange(S.accelDps2 * (1 - ar), S.accelDps2 * (1 + ar)), 20.0f, 3000.0f);
  lastRandomizedTargetDeg = targetDeg;
}

static void writeDome(float deg) {
  float us = degToUs(deg);
  if (fabsf(us - lastWrittenUs) >= 0.5f) { pwmWriteUs(pins::OUT1, us); lastWrittenUs = us; }
}

static void updateServoMotion() {
  unsigned long now = millis();
  if (now - lastServoUpdateMs < SERVO_UPDATE_MS) return;
  float dt = (now - lastServoUpdateMs) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  lastServoUpdateMs = now;

  randomizeMoveParamsIfNewTarget();
  if (sliderVelDps > 0.0f) moveMaxVelDps = sliderVelDps;   // the slider sets the speed while it's held
  float diff = (float)targetDeg - currentDegF;
  if (fabsf(diff) < 0.5f) {
    currentDegF = (float)targetDeg;
    servoVelDps = 0.0f;
  } else {
    float desiredSpeed = sqrtf(2.0f * moveAccelDps2 * fabsf(diff));
    if (desiredSpeed > moveMaxVelDps) desiredSpeed = moveMaxVelDps;
    float desiredVel = diff > 0 ? desiredSpeed : -desiredSpeed;
    float maxDv = moveAccelDps2 * dt;
    servoVelDps += clampF(desiredVel - servoVelDps, -maxDv, maxDv);
    float step = servoVelDps * dt;
    if (fabsf(step) > fabsf(diff)) { currentDegF = (float)targetDeg; servoVelDps = 0.0f; }
    else currentDegF += step;
  }
  currentDegF = clampF(currentDegF, 0.0f, (float)servoTravelDeg());
  currentDeg = (int)lroundf(currentDegF);
  writeDome(currentDegF);                       // sub-degree resolution: smoother slow moves
}

// ============================================================================
// CONTINUOUS ROTATION MOTION (speed control, ramped; no position feedback)
// ============================================================================
static float crPulseUs(float sp) {
  if (S.reverse) sp = -sp;
  if (fabsf(sp) < 0.001f) return (float)S.crStopUs;
  int minOff = S.crMinOffsetUs, maxOff = max(S.crMaxOffsetUs, S.crMinOffsetUs);
  float off = minOff + fabsf(sp) * (float)(maxOff - minOff);
  return S.crStopUs + (sp > 0 ? off : -off);
}

static void updateCrMotion() {
  unsigned long now = millis();
  if (now - lastServoUpdateMs < SERVO_UPDATE_MS) return;
  float dt = (now - lastServoUpdateMs) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  lastServoUpdateMs = now;

  float maxDs = S.crRampMs > 0 ? dt * 1000.0f / S.crRampMs : 2.0f;
  crSpeed += clampF(crTarget - crSpeed, -maxDs, maxDs);
  if (fabsf(crSpeed) < 0.001f) crSpeed = 0.0f;

  bool stopped = crSpeed == 0.0f && crTarget == 0.0f;
  if (!stopped) crStoppedSinceMs = 0;
  else if (!crStoppedSinceMs) crStoppedSinceMs = now;
  bool holdingStopPulse = crTestActive && crTestSpeed == 0.0f;   // stop-trim test keeps the signal on
  if (stopped && S.crCutWhenStopped && !holdingStopPulse && now - crStoppedSinceMs >= CR_CUT_DELAY_MS) {
    if (lastWrittenUs != 0) { ledcWrite(pins::OUT1, 0); lastWrittenUs = 0; }   // no pulses: servo idles
    return;
  }
  float us = crPulseUs(crSpeed);
  if (fabsf(us - lastWrittenUs) >= 0.5f) { pwmWriteUs(pins::OUT1, us); lastWrittenUs = us; }
}

static bool domeAtRest() {
  if (servoContinuous()) return crTarget == 0.0f && crSpeed == 0.0f;
  return abs(targetDeg - currentDeg) <= TARGET_ARRIVE_DEG && fabsf(servoVelDps) < 5.0f;
}

// ============================================================================
// PERSONALITY MODE
// ============================================================================
static bool persAnimRoll() {
  if (quietSilent()) return false;                    // animations may have sounds: none during silent quiet hours
  return S.persAnimPct > 0 && anim::personalityAvailable() && (int)(esp_random() % 100) < S.persAnimPct;
}

static void scheduleNextPersonalityMove() {
  nextPersonalityMoveMs = millis() + randomBetween(S.persMoveMinMs, S.persMoveMaxMs);
}

static void scheduleNextPersonalitySound(unsigned long baseMs) {
  nextPersonalitySoundMs = baseMs + randomBetween(S.persSoundMinMs, S.persSoundMaxMs);
}

static void chooseNewPersonalityTarget() {
  int lo = clampTravel(centerDeg() - S.persRangeDeg);
  int hi = clampTravel(centerDeg() + S.persRangeDeg);
  if (hi < lo) { int t = lo; lo = hi; hi = t; }
  if (hi == lo) { targetDeg = lo; return; }
  int newTarget = targetDeg;
  for (int i = 0; i < 10; i++) {
    newTarget = lo + (int)(esp_random() % (uint32_t)(hi - lo + 1));
    if (S.persMinMoveDeg <= 0 || abs(newTarget - targetDeg) >= S.persMinMoveDeg) break;
  }
  targetDeg = newTarget;
}

static void resetCh3InputState() {
  clickCountCh3 = 0; lastClickCh3Ms = 0;
  wasPressedLogicalCh3 = false; ch3PressStartMs = 0;
  ch3ComboArmed = ch3ComboUsed = false; volComboDir = 0;
  pressedStateCh3 = false; lastCh3EdgeMs = millis();
}

// A second press of the app's personality button within this time is ignored, so an accidental
// double tap can't turn the mode straight back on (or off). Only button presses are held back.
static const unsigned long PERS_LOCK_MS = 1500;
static unsigned long persChangedMs = 0;
static bool persEverChanged = false;
static bool persLocked(bool want) {
  if (want == personalityMode || !persEverChanged || millis() - persChangedMs >= PERS_LOCK_MS) return false;
  logf("Personality mode press ignored: pressed again within %.1f s", PERS_LOCK_MS / 1000.0);
  return true;
}

static void setPersonality(bool on, bool withSound, const char *why = "") {
  if (on == personalityMode) return;
  persChangedMs = millis(); persEverChanged = true;
  if (animP) animEnd("personality mode changed");
  motionStarted = false;               // any change hands control back to the user; the sensor code re-marks its own
  if (!on) motionNeedsClear = motionActive;   // don't restart straight away on the same motion
  if (withSound && storage::soundsOk() && S.modeSoundFile[0]) audio::playFile(S.modeSoundFile);
  personalityMode = on;
  centerCommandActive = false;
  ch5CandidateDir = 0; ch5CandidateCount = 0; ch5Armed = false; ch5MoveDir = 0;
  resetCh3InputState();
  holdHere();
  crTarget = 0.0f; crPersSpinning = false; crTestActive = false;   // continuous: ramp to a stop
  waitingForSoundEnd = false;
  if (on) {
    personalityGuardUntilMs = millis() + PERSONALITY_GUARD_MS;
    nextPersonalityMoveMs = personalityGuardUntilMs + S.persFirstMoveMs;
    scheduleNextPersonalitySound(personalityGuardUntilMs + S.persFirstMoveMs);
  } else {
    personalityGuardUntilMs = 0;
  }
  lastRandomizedTargetDeg = currentDeg;
  logf("Personality mode %s (%s)", on ? "ON" : "OFF", why);
}

// Continuous servo: random spins (direction, speed, length) separated by the
// normal personality pauses. There is no position feedback, so the dome is free
// to wander; it usually turns back the way it came, which keeps it looking around.
static void updatePersonalityCr(unsigned long now, bool inGuard) {
  if (inGuard) { crTarget = 0.0f; crPersSpinning = false; return; }
  if (crPersSpinning) {
    if ((long)(now - crPersSpinEndMs) >= 0) {
      crPersSpinning = false;
      crTarget = 0.0f;
      nextPersonalityMoveMs = now + (unsigned long)S.crRampMs + randomBetween(S.persMoveMinMs, S.persMoveMaxMs);
    }
    return;
  }
  if (crSpeed != 0.0f || now < nextPersonalityMoveMs) return;
  if (persAnimRoll()) {                                     // this time, one of the user's animations
    anim::requestPersonality();
    nextPersonalityMoveMs = now + randomBetween(S.persMoveMinMs, S.persMoveMaxMs);
    return;
  }
  int dir = (esp_random() % 100) < CR_PERS_REVERSE_PCT ? -crLastDir : crLastDir;
  float lo = (float)min(S.crPersSpeedMinPct, S.crPersSpeedMaxPct), hi = (float)max(S.crPersSpeedMinPct, S.crPersSpeedMaxPct);
  float speed = randFloatRange(lo, hi) / 100.0f;
  unsigned long spinMs = randomBetween(min(S.crPersSpinMinMs, S.crPersSpinMaxMs), max(S.crPersSpinMinMs, S.crPersSpinMaxMs));
  crTarget = dir * speed;
  crLastDir = dir;
  crPersSpinning = true;
  crPersSpinEndMs = now + (unsigned long)(S.crRampMs * speed) + spinMs;    // ramp-up time + time at speed
}

static void updatePersonality(unsigned long now) {
  bool inGuard = now < personalityGuardUntilMs;
  if (servoContinuous()) {
    updatePersonalityCr(now, inGuard);
  } else {
    bool atTarget = abs(targetDeg - currentDeg) <= TARGET_ARRIVE_DEG;
    if (inGuard) holdHere();
    if (!inGuard && now >= nextPersonalityMoveMs && atTarget) {
      if (persAnimRoll()) anim::requestPersonality();     // this time, one of the user's animations
      else chooseNewPersonalityTarget();
      scheduleNextPersonalityMove();
    }
  }

  // Next sound is timed from the end of the previous one.
  if (waitingForSoundEnd) {
    if (audio::finishedCount() != soundFinishedRef || now - soundStartedMs > SOUND_STUCK_MS) {
      waitingForSoundEnd = false;
      scheduleNextPersonalitySound(now);
    }
    return;
  }
  if (inGuard || now < nextPersonalitySoundMs || audio::busy()) return;
  if (quietSilent()) return;                          // silent quiet hours: the dome keeps moving, no sounds
  if (!storage::soundsOk() || audio::randomCount() == 0) return;
  if (S.persSoundWaitForStop && !domeAtRest()) return;

  String path;
  if (!audio::pickRandomPath(&path)) return;
  soundFinishedRef = audio::finishedCount();
  audio::playFile(path.c_str(), quietCap());
  waitingForSoundEnd = true;
  soundStartedMs = now;
}

// ============================================================================
// CH3 / CH5 GESTURES (v1.8 logic)
// ============================================================================
static bool updateCh5PressedState(int pwmUs) {
  int delta = pwmUs < 0 ? 0 : pwmUs - CH5_CENTER_US;
  if (!pressedStateCh5) pressedStateCh5 = abs(delta) > CH5_PRESS_THRESHOLD_US;
  else pressedStateCh5 = abs(delta) > CH5_RELEASE_THRESHOLD_US;
  return pressedStateCh5;
}

static bool getCh3PressedLogical(int pwmCh3) {
  if (pwmCh3 < 0) return pressedStateCh3;
  bool pressedNow = !pressedStateCh3 ? (pwmCh3 >= CH3_PRESS_HIGH_US) : !(pwmCh3 <= CH3_RELEASE_HIGH_US);
  if (pressedNow != pressedStateCh3) {
    unsigned long now = millis();
    if (now - lastCh3EdgeMs >= CH3_DEBOUNCE_MS) { lastCh3EdgeMs = now; pressedStateCh3 = pressedNow; }
  }
  return pressedStateCh3;
}

static bool ch5ActiveForLockout(int pwm) {
  if (pwm < 0) return false;
  return pwm <= CH5_LEFT_MAX_US || pwm >= CH5_RIGHT_MIN_US || pwm < CH5_IDLE_MIN_US || pwm > CH5_IDLE_MAX_US;
}

static int rawDirFromStrictWindows(int pwm) {
  if (pwm < 0) return 99;
  if (pwm >= CH5_RIGHT_MIN_US) return +1;
  if (pwm <= CH5_LEFT_MAX_US) return -1;
  if (pwm >= CH5_IDLE_MIN_US && pwm <= CH5_IDLE_MAX_US) return 0;
  return 2;
}

static void updateCh5Arming(int pwmCh5) {
  int raw = rawDirFromStrictWindows(pwmCh5);
  if (raw == 99 || raw == 2 || raw == 0) {
    ch5CandidateDir = 0; ch5CandidateCount = 0; ch5Armed = false; ch5MoveDir = 0;
    return;
  }
  if (!ch5Armed) {
    if (raw != ch5CandidateDir) { ch5CandidateDir = raw; ch5CandidateCount = 1; }
    else if (ch5CandidateCount < 255) ch5CandidateCount++;
    if (ch5CandidateCount >= CH5_CONFIRM_FRAMES) { ch5Armed = true; ch5ArmedSinceMs = millis(); ch5MoveDir = 0; }
  } else {
    if (raw != ch5CandidateDir) { ch5CandidateDir = 0; ch5CandidateCount = 0; ch5Armed = false; ch5MoveDir = 0; return; }
    ch5MoveDir = (millis() - ch5ArmedSinceMs) >= CH5_HOLD_MS ? ch5CandidateDir : 0;
  }
}

// ---- volume: levels 1..10 spread evenly up to volMaxPct, plus mute ----
static int levelPct(int level) { return (S.volMaxPct * level + VOLUME_LEVELS / 2) / VOLUME_LEVELS; }
static void applyVolume() { audio::setVolumePct(volumeMuted ? 0 : levelPct(volumeLevel)); }

// Quiet hours, for the droid's own sounds (personality, motion wake, startup; not ones the user plays):
static bool quietSilent() { return clk::quiet() && S.quietMode == 0; }                 // leave them out
static int quietCap() { return clk::quiet() && S.quietMode == 1 ? levelPct(clampInt(S.quietVol, 1, VOLUME_LEVELS)) : -1; }   // or play them at most this loud

static void setVolumeLevel(int level, bool withTone) {
  int old = volumeLevel;
  bool wasMuted = volumeMuted;
  volumeLevel = clampInt(level, 1, VOLUME_LEVELS);
  volumeMuted = false;
  animSavedLevel = -1;                  // the user's choice now; an animation won't put the old level back
  if (volumeLevel != S.volStartLevel) volSaveAtMs = millis() + VOL_SAVE_DELAY_MS;   // start at this volume next time
  applyVolume();
  if (withTone) audio::playVolumeTone(volumeLevel > old ? audio::VT_UP : volumeLevel < old ? audio::VT_DOWN : wasMuted ? audio::VT_UNMUTE : audio::VT_LIMIT, levelPct(volumeLevel));
  logf("Volume %d (%d%%)", volumeLevel, levelPct(volumeLevel));
}

// Up / down one level. Either one also unmutes.
static void stepVolume(int dir) { setVolumeLevel(volumeLevel + (dir > 0 ? 1 : -1), true); }

static void setMuted(bool m) {
  if (m == volumeMuted) return;
  volumeMuted = m;
  applyVolume();
  audio::playVolumeTone(m ? audio::VT_MUTE : audio::VT_UNMUTE, levelPct(volumeLevel));
  logf("Volume %s", m ? "muted" : "unmuted");
}

static void playManualRandom() {
  if (!storage::soundsOk()) return;
  String path;                        // any folder, minus the sounds left out of random play
  if (audio::pickRandomPath(&path)) audio::playFile(path.c_str());   // a new sound replaces one that is still playing
}

static void toggleWifi() {
  bool on = !web::enabled();
  web::setEnabled(on);
  audio::playWifiTone(on);
}

// ============================================================================
// BATTERY, LED, BOOT BUTTON
// ============================================================================
static void updateBattery(unsigned long now) {
  static unsigned long lastMs = 0;
  if (now - lastMs < 100) return;
  lastMs = now;
  float v = analogReadMilliVolts(pins::VIN_SENSE) / 1000.0f * VIN_DIVIDER;
  vinFiltered = vinFiltered <= 0 ? v : vinFiltered + 0.1f * (v - vinFiltered);

  if (S.lowBattV <= 0 || vinFiltered < 4.5f) {       // off, or running from USB only
    lowBattery = false; lowBattBelowSinceMs = 0;
    return;
  }
  if (!lowBattery) {
    if (vinFiltered < S.lowBattV) {
      if (!lowBattBelowSinceMs) lowBattBelowSinceMs = now;
      if (now - lowBattBelowSinceMs >= LOW_BATT_CONFIRM_MS) {
        lowBattery = true;
        logf("Low battery: %.2f V", vinFiltered);
        if (personalityMode) setPersonality(false, false, "low battery");
        audio::playLowBatteryTone();
        lastLowBattToneMs = now;
      }
    } else lowBattBelowSinceMs = 0;
  } else {
    if (vinFiltered > S.lowBattV + 0.4f) { lowBattery = false; lowBattBelowSinceMs = 0; }
    else if (now - lastLowBattToneMs >= LOW_BATT_REPEAT_MS) { audio::playLowBatteryTone(); lastLowBattToneMs = now; }
  }
}

static void updateLed(unsigned long now, bool rcLost) {
  uint32_t duty;
  if (bootDownMs && now - bootDownMs >= BOOT_COUNTDOWN_MS) duty = (now / 60) % 2 ? 255 : 0;                // flicker: BOOT held, Wi-Fi reset coming
  else if (!storage::soundsOk() || audio::randomCount() == 0) duty = (now / 125) % 2 ? 255 : 0;             // fast blink: SD card or sounds missing
  else if (lowBattery) { uint32_t p = now % 1500; duty = (p < 120 || (p > 240 && p < 360)) ? 255 : 0; }  // double blink
  else if (!personalityMode && rcLost) duty = (now / 500) % 2 ? 255 : 0;                        // slow blink: no receiver
  else if (personalityMode) { float ph = (now % 3000) / 3000.0f; duty = (uint32_t)(20 + 235 * (0.5f - 0.5f * cosf(2 * PI * ph))); }  // breathing
  else duty = 160;                                                                               // steady: ready
  ledcWrite(pins::LED, duty);
}

// Holding BOOT for 10 s puts the droid's Wi-Fi name and password back to the defaults, so a forgotten
// password never needs a USB cable. Nothing else changes.
static void wifiRecover() {
  S.wifiSsid[0] = 0;                           // network name back to the droid's name, or AstroCore-XXXX
  strcpy(S.wifiPass, "astrocore");
  bool saved = settingsSave();
  web::restartAp();
  audio::playResetTone();
  logf("BOOT held 10 s: Wi-Fi name and password reset%s", saved ? "" : " (saving failed)");
  diag::saveEvent("Wi-Fi name and password reset with the BOOT button");
}

static void updateBootButton(unsigned long now) {
  static bool last = true;
  static unsigned long changedMs = 0;
  static bool handled = true, reset = false;
  static int ticks = 0;
  bool v = digitalRead(pins::BOOT_BTN);
  if (v != last) { last = v; changedMs = now; handled = false; }
  if (!handled && now - changedMs > 50) {
    handled = true;
    if (!v) { bootDownMs = now ? now : 1; reset = false; ticks = 0; }       // pressed
    else if (bootDownMs) {                                                // released
      unsigned long held = now - bootDownMs;
      bootDownMs = 0;
      if (!reset && held < BOOT_COUNTDOWN_MS) toggleWifi();              // a short press: Wi-Fi on/off, as before
      else if (!reset) logf("BOOT released after %lu s: Wi-Fi reset cancelled", held / 1000);
    }
  }
  if (bootDownMs && !reset) {
    unsigned long held = now - bootDownMs;
    if (held >= BOOT_RESET_MS) { reset = true; wifiRecover(); }
    else if (held >= BOOT_COUNTDOWN_MS && (int)((held - BOOT_COUNTDOWN_MS) / 1000) >= ticks) { ticks++; audio::playTick(); }   // a tick a second
  }
}

// ============================================================================
// RANDOM MOVE (app button): one move to a random spot within the personality
// roaming range, at a random speed between 40 % and 100 % of top speed. A
// continuous servo does one random spin using the personality spin settings.
// ============================================================================
static void randomMove(bool fromAnim = false) {
  if (personalityMode && !fromAnim) setPersonality(false, false, "Random move from the app");
  webHoldDir = 0;
  if (servoContinuous()) {
    int dir = (esp_random() % 100) < CR_PERS_REVERSE_PCT ? -crLastDir : crLastDir;
    float lo = (float)min(S.crPersSpeedMinPct, S.crPersSpeedMaxPct), hi = (float)max(S.crPersSpeedMinPct, S.crPersSpeedMaxPct);
    float speed = randFloatRange(lo, hi) / 100.0f;
    unsigned long spinMs = randomBetween(min(S.crPersSpinMinMs, S.crPersSpinMaxMs), max(S.crPersSpinMinMs, S.crPersSpinMaxMs));
    crLastDir = dir;
    crTestActive = true;
    crTestSpeed = dir * speed;
    crTestUntilMs = millis() + (unsigned long)(S.crRampMs * speed) + spinMs;
    logf("Random spin: %s %.0f%% for %lu ms", dir > 0 ? "right" : "left", speed * 100, spinMs);
    return;
  }
  targetDeg = currentDeg;
  chooseNewPersonalityTarget();                         // within the roaming range, at least the smallest move away
  float f = randFloatRange(0.40f, 1.00f);
  moveMaxVelDps = clampF(S.maxVelDps * f, 5.0f, 600.0f);
  moveAccelDps2 = clampF(S.accelDps2 * (0.5f + 0.6f * f), 20.0f, 3000.0f);   // slow moves start gently too
  lastRandomizedTargetDeg = targetDeg;                  // keep these, don't re-randomize
  commandTargetDeg = targetDeg;
  centerCommandActive = true;                           // runs to the end like a center command
  logf("Random move to %d deg at %.0f deg/s", targetDeg, moveMaxVelDps);
}

// ============================================================================
// ANIMATIONS (format and parsing: anim.cpp). Blocks start in order; one without
// "with" waits for the block before it to finish (a sound until it ends, a dome
// move until the dome arrives, a wait for its time). The dome, sounds and
// OUT2/OUT3 are driven the same way the app's own buttons drive them. Holding
// the dome from the transmitter or the app, or any dome button, stops it.
// ============================================================================
static bool animFromPers = false;
static int animIx = -1;                       // last block started
static unsigned long animStartMs = 0, animStepMs = 0;
static const unsigned long ANIM_SOUND_MAX_MS = 120000, ANIM_MOVE_MAX_MS = 20000, ANIM_OUT_MS = 500;

static int rightSign() { return S.rightEndDeg >= S.leftEndDeg ? 1 : -1; }

static void animDomeTo(int deg, int speed) {
  if (servoContinuous()) return;
  float f = speed == 1 ? 0.35f : speed == 2 ? 0.65f : 1.0f;
  commandTargetDeg = targetDeg = clampTravel(deg);
  centerCommandActive = true;
  moveMaxVelDps = clampF(S.maxVelDps * f, 5.0f, 600.0f);
  moveAccelDps2 = clampF(S.accelDps2 * (0.5f + 0.6f * f), 20.0f, 3000.0f);
  lastRandomizedTargetDeg = targetDeg;                  // keep this speed, don't re-randomize
}

static void animStartStep(const anim::Step &s) {
  switch (s.type) {
    case anim::A_SOUND: if (storage::soundsOk()) audio::playFile(animP->path(s), animFromPers ? quietCap() : -1); break;
    case anim::A_RANDOM: if (animFromPers) { String p; if (audio::pickRandomPath(&p)) audio::playFile(p.c_str(), quietCap()); } else playManualRandom(); break;
    case anim::A_STOP: audio::stop(); break;
    case anim::A_VOLUME:
      if (animSavedLevel < 0) animSavedLevel = volumeLevel;
      volumeLevel = clampInt(s.a, 1, VOLUME_LEVELS);
      applyVolume();
      break;
    case anim::A_MOVE: animDomeTo(centerDeg() + rightSign() * s.a, s.b); break;
    case anim::A_CENTER: animDomeTo(centerDeg(), s.b); break;
    case anim::A_RANDMOVE: randomMove(true); break;
    case anim::A_SPIN:
      if (!servoContinuous()) break;
      crTestActive = true;
      crTestSpeed = clampInt(s.a, -100, 100) / 100.0f;
      crTestUntilMs = millis() + (unsigned long)s.b * 10UL;
      break;
    case anim::A_OUT: animOutUs[s.a == 3 ? 1 : 0] = 500 + s.b * 2000 / 180; break;
    default: break;                                     // A_WAIT: nothing to start
  }
}

static int animDomeIx = -1;                 // the last dome block started (-1 = none)
static unsigned long animDomeMs = 0;
static bool animStepDone(const anim::Step &s, unsigned long now) {
  unsigned long t = now - animStepMs;
  switch (s.type) {
    case anim::A_SOUND: case anim::A_RANDOM: return (t > 50 && !audio::busy()) || t > ANIM_SOUND_MAX_MS;
    case anim::A_MOVE: case anim::A_CENTER: return servoContinuous() || !centerCommandActive || t > ANIM_MOVE_MAX_MS;
    case anim::A_RANDMOVE: return (servoContinuous() ? !crTestActive : !centerCommandActive) || t > ANIM_MOVE_MAX_MS;
    case anim::A_SPIN: return !servoContinuous() || !crTestActive;
    case anim::A_WAIT: return t >= (unsigned long)s.a * 10UL;
    case anim::A_OUT: return t >= ANIM_OUT_MS;
    default: return true;                               // stop, volume
  }
}

static void animEnd(const char *why) {
  if (!animP) return;
  logf("Animation \"%s\": %s", animP->name, why);
  delete animP;
  animP = nullptr;
  animOutUs[0] = animOutUs[1] = -1;                     // outputs back to their own settings
  if (animSavedLevel >= 0) { volumeLevel = animSavedLevel; animSavedLevel = -1; applyVolume(); }
  crTestActive = false;
  if (animFromPers && personalityMode) {                // carry on with normal personality mode
    scheduleNextPersonalityMove();
    scheduleNextPersonalitySound(millis());
    waitingForSoundEnd = false;
  }
}

static void animBegin(anim::Program *p, bool fromPers) {
  if (fromPers && (!personalityMode || animP || lowBattery)) { delete p; return; }   // too late, or one is already playing
  if (animP) animEnd("replaced");
  if (!fromPers && personalityMode) setPersonality(false, false, "an animation started");
  animP = p;
  animFromPers = fromPers;
  animIx = -1;
  animDomeIx = -1;
  animStartMs = animStepMs = millis();
  webHoldDir = 0;
  centerCommandActive = false;
  crTestActive = false;
  logf("Animation \"%s\": playing (%d blocks)%s", p->name, p->count, fromPers ? " in personality mode" : "");
}

// The dome does one move at a time: a dome block waits until the dome has finished the dome block before it,
// even when other blocks (a sound, a wait) came in between.
static bool animDomeBusy(unsigned long now) {
  if (animDomeIx < 0) return false;
  bool busy = servoContinuous() ? crTestActive : centerCommandActive;
  if (!busy) return false;
  if (animP->steps[animDomeIx].type != anim::A_SPIN && now - animDomeMs > ANIM_MOVE_MAX_MS) return false;   // stuck: don't hang the animation
  return true;
}

// Starts every block whose turn has come. Returns true while the animation is playing.
static bool animUpdate(unsigned long now) {
  if (!animP) return false;
  for (int guard = 0; guard < 64; guard++) {            // instant blocks chain within one pass
    bool prevDone = animIx < 0 || animStepDone(animP->steps[animIx], now);
    int nx = animIx + 1;
    if (nx >= animP->count) {
      if (prevDone) { animEnd("finished"); return false; }
      return true;
    }
    if (!prevDone && !animP->steps[nx].with) return true;
    if (anim::isDome(animP->steps[nx].type) && animDomeBusy(now)) return true;
    animIx = nx;
    animStepMs = now;
    if (anim::isDome(animP->steps[nx].type)) { animDomeIx = nx; animDomeMs = now; }
    animStartStep(animP->steps[nx]);
  }
  return true;
}

// ============================================================================
// MOTION SENSOR MODE
// Motion starts personality mode; more motion keeps it going; once nothing has
// moved for motionHoldS seconds it ends and the dome re-centers. Turning
// personality mode on or off by hand takes over: the sensor won't end a session
// the user started, and after it is turned off the motion must clear before the
// sensor can start a new one.
// ============================================================================
static int motionPin() {
  switch (S.motionInput) {
    case MI_CH3: return pins::RC_CH3;
    case MI_CH4: return pins::RC_CH4;
    case MI_CH5: return pins::RC_CH5;
    case MI_AUX4: return pins::AUX[0];
    case MI_AUX5: return pins::AUX[1];
    case MI_AUX6: return pins::AUX[2];
    case MI_AUX15: return pins::AUX[3];
    default: return -1;
  }
}

static void endMotionPersonality() {
  setPersonality(false, false, "motion sensor: no motion");
  if (!servoContinuous()) { centerCommandActive = true; commandTargetDeg = centerDeg(); }
  logf("Motion sensor: no motion for %d s, back to idle", (int)S.motionHoldS);
}

static void setMotionMode(bool on) {
  if (on == motionMode) return;
  if (!on && motionStarted && personalityMode) endMotionPersonality();
  motionMode = on;
  motionStarted = false;
  logf("Motion sensor mode %s", on ? "ON" : "OFF");
}

// Set the pin up for the selected input. AUX pins get a pull towards "no motion",
// so an unplugged sensor never triggers. RC IN pins are driven by their buffer.
static void applyMotionInput() {
  static int lastAuxPin = -1;
  if (lastAuxPin >= 0) { pinMode(lastAuxPin, INPUT); lastAuxPin = -1; }
  int pin = motionPin();
  if (S.motionInput >= MI_AUX4 && pin >= 0) { pinMode(pin, S.motionActiveLow ? INPUT_PULLUP : INPUT_PULLDOWN); lastAuxPin = pin; }
  if (S.motionInput == MI_OFF && motionStarted && personalityMode) endMotionPersonality();
  motionActive = motionRawLast = false;
  motionRawSinceMs = millis();
  motionStarted = motionNeedsClear = false;
  appliedMotionInput = S.motionInput;
  appliedMotionPolarity = S.motionActiveLow;
}

static void updateMotion(unsigned long now) {
  int pin = motionPin();
  if (pin < 0) { motionActive = false; return; }
  bool raw = digitalRead(pin) == (S.motionActiveLow ? LOW : HIGH);
  if (raw != motionRawLast) { motionRawLast = raw; motionRawSinceMs = now; }
  bool wasActive = motionActive;
  if (now - motionRawSinceMs >= MOTION_DEBOUNCE_MS) motionActive = raw;
  if (motionActive && !wasActive) logf("Motion detected");
  if (!motionActive) motionNeedsClear = false;

  if (!motionMode || now < MOTION_WARMUP_MS) return;
  if (motionActive && !motionNeedsClear && !personalityMode && !lowBattery) {
    setPersonality(true, false, "motion sensor: motion");   // the mode sound is for when you switch modes
    if (S.motionWakeSound && S.motionWakeSoundFile[0] && storage::soundsOk() && !quietSilent()) audio::playFile(S.motionWakeSoundFile, quietCap());
    motionStarted = true;
    motionUntilMs = now + (unsigned long)S.motionHoldS * 1000UL;
  }
  if (!motionStarted || !personalityMode) return;
  if (motionActive) motionUntilMs = now + (unsigned long)S.motionHoldS * 1000UL;   // more motion: keep going
  else if ((long)(now - motionUntilMs) >= 0) endMotionPersonality();
}

// ============================================================================
// COMMANDS (from the web page / USB console; run on the control thread)
// ============================================================================
// Called at start-up and whenever the servo type setting changes: stop whatever the
// dome was doing and start the new type from a safe state.
static void applyServoType() {
  if (animP) animEnd("servo type changed");
  if (personalityMode) setPersonality(false, false, "servo type changed");
  centerCommandActive = false;
  crTarget = crSpeed = 0.0f; crTestActive = false; crPersSpinning = false; crStoppedSinceMs = 0;
  if (!servoContinuous()) {
    bool fromContinuous = appliedServoType == SERVO_CONTINUOUS || appliedServoType < 0;
    currentDegF = fromContinuous ? (float)centerDeg() : clampF(currentDegF, 0.0f, (float)servoTravelDeg());
    currentDeg = (int)lroundf(currentDegF);
    holdHere();
    lastRandomizedTargetDeg = targetDeg;
  }
  lastWrittenUs = -1;
  if (appliedServoType >= 0) logf("Servo type: %s", S.servoType == SERVO_180 ? "180" : S.servoType == SERVO_270 ? "270" : S.servoType == SERVO_360 ? "360 positional" : "continuous");
  appliedServoType = S.servoType;
}

// An animation is handed over through this slot (newest wins) plus a queued command.
static std::atomic<anim::Program *> animPending{nullptr};
bool controlPlayAnim(anim::Program *p, bool fromPersonality) {
  delete animPending.exchange(p);
  if (controlCommand(CMD_ANIM_PLAY, 0, fromPersonality ? 1 : 0)) return true;
  delete animPending.exchange(nullptr);
  return false;
}

bool controlCommand(CmdType type, int32_t a, int32_t b) {
  if (!cmdQ) return false;
  Cmd c{(uint8_t)type, a, b};
  return xQueueSend(cmdQ, &c, 0) == pdTRUE;
}

static void runCommand(const Cmd &c) {
  switch (c.type) {
    case CMD_PLAY_TRACK: if (storage::soundsOk()) audio::playRoot(c.a); break;
    case CMD_QUIET_TEST: { String p; if (storage::soundsOk() && audio::pickRandomPath(&p)) audio::playFile(p.c_str(), levelPct(clampInt(c.a, 1, VOLUME_LEVELS))); break; }
    case CMD_PLAY_RANDOM: playManualRandom(); break;
    case CMD_STOP_SOUND: audio::stop(); break;
    case CMD_VOLUME_STEP: stepVolume(c.a); break;                       // +1 up, -1 down
    case CMD_SET_VOLUME_LEVEL: setVolumeLevel(c.a, true); break;
    case CMD_MUTE: setMuted(c.a == 2 ? !volumeMuted : c.a != 0); break;  // 0 unmute, 1 mute, 2 toggle
    case CMD_TOGGLE_PERSONALITY: if (!persLocked(!personalityMode)) setPersonality(!personalityMode, true, "app or USB toggle"); break;
    case CMD_SET_PERSONALITY: if (!persLocked(c.a != 0)) setPersonality(c.a != 0, true, "app button"); break;
    case CMD_CENTER: if (animP) animEnd("stopped"); if (!personalityMode && !servoContinuous()) { centerCommandActive = true; commandTargetDeg = centerDeg(); } break;
    case CMD_GOTO_DEG:
      if (servoContinuous()) break;
      if (animP) animEnd("stopped");
      if (personalityMode) setPersonality(false, false, "dome command from the app");
      centerCommandActive = true;
      commandTargetDeg = clampTravel(c.a);
      break;
    case CMD_SPIN:                               // a = speed % (-100..100), b = ms; a = 0 and b = 0 stops
      if (!servoContinuous()) break;
      if (animP) animEnd("stopped");
      if (personalityMode) setPersonality(false, false, "spin command from the app");
      if (c.a == 0 && c.b <= 0) { crTestActive = false; crTarget = 0.0f; break; }
      crTestActive = true;
      crTestSpeed = clampInt(c.a, -100, 100) / 100.0f;
      crTestUntilMs = millis() + (c.b > 0 ? min((unsigned long)c.b, CR_TEST_MAX_MS) : CR_TEST_DEFAULT_MS);
      break;
    case CMD_RANDOM_MOVE: if (animP) animEnd("stopped"); randomMove(); break;
    case CMD_DOME_HOLD:                          // a = -1 left, +1 right, 0 release; resent while held
      if (c.a == 0) { webHoldDir = 0; break; }
      if (animP) animEnd("stopped");
      if (personalityMode) setPersonality(false, false, "dome hold from the app");
      centerCommandActive = false; crTestActive = false;
      webHoldDir = c.a < 0 ? -1 : 1;
      webHoldFrac = 1.0f;
      webHoldUntilMs = millis() + WEB_HOLD_TIMEOUT_MS;
      break;
    case CMD_DOME_SPIN_HOLD:                     // the app's dome slider: a = -100..100 % (continuous: of the spin speed; positional: of the top speed), 0 = release; resent while held
      if (c.a == 0) { webHoldDir = 0; break; }
      if (animP) animEnd("stopped");
      if (personalityMode) setPersonality(false, false, "dome slider in the app");
      crTestActive = false; centerCommandActive = false;
      webHoldDir = c.a < 0 ? -1 : 1;
      webHoldFrac = clampInt(abs(c.a), 0, 100) / 100.0f;
      webHoldUntilMs = millis() + WEB_HOLD_TIMEOUT_MS;
      break;
    case CMD_SET_MOTION_MODE: setMotionMode(c.a == 2 ? !motionMode : c.a != 0); break;   // 0 off, 1 on, 2 toggle
    case CMD_REAPPLY_OUTPUTS:
      if (S.servoType != appliedServoType) applyServoType();
      if (S.motionInput != appliedMotionInput || S.motionActiveLow != appliedMotionPolarity) applyMotionInput();
      lastWrittenUs = -1;
      applyVolume();
      break;
    case CMD_REBOOT: diag::noteRestart("restart command"); delay(200); ESP.restart(); break;
    case CMD_ANIM_PLAY: { anim::Program *p = animPending.exchange(nullptr); if (p) animBegin(p, c.b == 1); break; }
    case CMD_ANIM_STOP: animEnd("stopped"); break;
    case CMD_STOP_ALL:                           // Stop everything: animation, both modes, sound, and the dome where it is
      if (animP) animEnd("stopped");
      setMotionMode(false);
      setPersonality(false, false, "Stop everything in the app");
      audio::stop();
      webHoldDir = 0;
      centerCommandActive = false;
      holdHere();
      crTarget = 0.0f; crPersSpinning = false; crTestActive = false;
      logf("Stop everything");
      break;
  }
}

// ============================================================================
// USB SERIAL CONSOLE
// ============================================================================
static void printHelp() {
  Serial.println(F("Commands: status | settings | set <key> <value> | save | defaults | play <n> | random | stop |"));
  Serial.println(F("          vol <1-10>|up|down | mute [on|off] | center | goto <deg> | spin <-100..100> [ms] | personality on|off | motion on|off | wifi on|off |"));
  Serial.println(F("          update [check|status|install] | reboot"));
}

static void handleSerialLine(String line) {
  line.trim();
  if (!line.length()) return;
  int sp = line.indexOf(' ');
  String cmd = sp < 0 ? line : line.substring(0, sp);
  String arg = sp < 0 ? String() : line.substring(sp + 1);
  arg.trim();
  cmd.toLowerCase();
  if (cmd == "help" || cmd == "?") printHelp();
  else if (cmd == "status") {
    ControlStatus s = controlStatus();
    char dome[40];
    if (s.servoType == SERVO_CONTINUOUS) snprintf(dome, sizeof(dome), "spin %+.0f%%", s.spinPct);
    else snprintf(dome, sizeof(dome), "%.1f -> %.0f", s.domeDeg, s.targetDeg);
    Serial.printf("fw %s | VIN %.2f V%s | CH3 %d CH4 %d CH5 %d | dome %s | %s | vol %d%s | SD %s, %d sounds | Wi-Fi %s (%d clients) | home %s\n",
                  AC_FW_VERSION, s.vin, s.lowBattery ? " LOW" : "", s.ch3Us, s.ch4Us, s.ch5Us, dome,
                  s.personality ? "personality" : "manual", s.volumeLevel, s.muted ? " muted" : "",
                  storage::soundsOk() ? "ok" : "missing", audio::trackCount(), web::enabled() ? web::ssid().c_str() : "off", web::clients(),
                  web::homeIp().length() ? web::homeIp().c_str() : "not connected");
  }
  else if (cmd == "settings") Serial.print(settingsExportText());
  else if (cmd == "set") {
    int s2 = arg.indexOf(' ');
    String err;
    if (s2 < 0) Serial.println("usage: set <key> <value>");
    else if (settingsSet(arg.substring(0, s2).c_str(), arg.substring(s2 + 1).c_str(), &err)) {
      controlCommand(CMD_REAPPLY_OUTPUTS);
      Serial.println("ok (type save to keep it)");
    } else Serial.println(err);
  }
  else if (cmd == "save") Serial.println(settingsSave() ? "saved" : "save failed");
  else if (cmd == "defaults") { settingsDefaults(S); settingsSave(); controlCommand(CMD_REAPPLY_OUTPUTS); Serial.println("defaults restored and saved"); }
  else if (cmd == "play") controlCommand(CMD_PLAY_TRACK, arg.toInt());
  else if (cmd == "random") controlCommand(CMD_PLAY_RANDOM);
  else if (cmd == "stop") controlCommand(CMD_STOP_SOUND);
  else if (cmd == "vol") {
    if (arg == "up" || arg == "+") controlCommand(CMD_VOLUME_STEP, 1);
    else if (arg == "down" || arg == "-") controlCommand(CMD_VOLUME_STEP, -1);
    else controlCommand(CMD_SET_VOLUME_LEVEL, arg.toInt());
  }
  else if (cmd == "mute") controlCommand(CMD_MUTE, arg == "on" ? 1 : arg == "off" ? 0 : 2);
  else if (cmd == "center") controlCommand(CMD_CENTER);
  else if (cmd == "goto") controlCommand(CMD_GOTO_DEG, arg.toInt());
  else if (cmd == "motion") controlCommand(CMD_SET_MOTION_MODE, arg == "on" ? 1 : arg == "off" ? 0 : 2);
  else if (cmd == "spin") {                      // spin 40 3000 = 40 % right for 3 s; spin 0 = stop; spin 0 10000 = hold stop pulse 10 s
    int s2 = arg.indexOf(' ');
    controlCommand(CMD_SPIN, arg.toInt(), s2 < 0 ? 0 : arg.substring(s2 + 1).toInt());
  }
  else if (cmd == "personality") controlCommand(CMD_SET_PERSONALITY, arg == "on" || arg == "1");
  else if (cmd == "wifi") web::setEnabled(arg == "on" || arg == "1");
  else if (cmd == "reboot") controlCommand(CMD_REBOOT);
  else if (cmd == "update") {
    String why;
    if (arg == "install") Serial.println(updater::startInstall(&why) ? "downloading and installing; the board restarts when done" : why);
    else if (arg.length() && arg != "check") Serial.println(updater::statusJson());
    else Serial.println(updater::startCheck(&why) ? "checking GitHub; type 'update status' for the result" : why);
  }
  else { Serial.print("unknown command: "); Serial.println(cmd); printHelp(); }
}

static void pollSerial() {
  static String buf;
  while (Serial.available()) {
    char ch = (char)Serial.read();
    if (ch == '\n' || ch == '\r') { if (buf.length()) handleSerialLine(buf); buf = ""; }
    else if (buf.length() < 160) buf += ch;
  }
}

// ============================================================================
// SETUP / LOOP
// ============================================================================
ControlStatus controlStatus() {
  portENTER_CRITICAL(&statusMux);
  ControlStatus s = status;
  portEXIT_CRITICAL(&statusMux);
  return s;
}

void controlBegin() {
  cmdQ = xQueueCreate(16, sizeof(Cmd));
  for (auto &c : rc) {
    pinMode(c.pin, INPUT);
    attachInterruptArg(c.pin, rcIsr, &c, CHANGE);
  }
  pinMode(pins::BOOT_BTN, INPUT_PULLUP);
  for (auto &o : outs) { pinMode(o.pin, OUTPUT); digitalWrite(o.pin, LOW); }
  ledcAttach(pins::LED, 2000, 8);
  ledcAttach(pins::OUT1, PWM_FREQ, PWM_BITS);

  applyServoType();
  if (!servoContinuous()) writeDome(currentDegF);
  else { pwmWriteUs(pins::OUT1, (float)S.crStopUs); lastWrittenUs = (float)S.crStopUs; }

  volumeLevel = clampInt(S.volStartLevel, 1, VOLUME_LEVELS);
  volumeMuted = false;
  applyVolume();
  scheduleNextPersonalityMove();
  scheduleNextPersonalitySound(millis());

  if (updater::quietBoot()) logf("Back from update mode: no startup sound");
  else if (quietSilent()) logf("Quiet hours: no startup sound");      // a restart at night keeps the time
  else if (storage::soundsOk() && S.startupSoundFile[0]) audio::playFile(S.startupSoundFile, quietCap());
  if (S.startInPersonality) setPersonality(true, false, "start-up setting");
  applyMotionInput();
  motionMode = S.motionModeAtStart != 0;
  lastServoUpdateMs = millis();
  printHelp();
}

void controlLoop() {
  unsigned long now = millis();
  diag::tick(now);
  web::watchdog(now);
  updater::tick(now);

  Cmd c;
  while (cmdQ && xQueueReceive(cmdQ, &c, 0) == pdTRUE) runCommand(c);
  pollSerial();

  int pwmCh5 = readRc(IX_CH5);
  int pwmCh3 = readRc(IX_CH3);
  if (volSaveAtMs && (long)(now - volSaveAtMs) >= 0) {   // one flash write after a burst of presses
    volSaveAtMs = 0;
    if (animSavedLevel < 0 && S.volStartLevel != volumeLevel) { S.volStartLevel = volumeLevel; settingsSave(); logf("Volume %d remembered for next power-up", volumeLevel); }
  }
  bool rcLost = pwmCh5 < 0 && pwmCh3 < 0;
  if (!rcLost) rcEverSeen = true;
  updateMotion(now);
  if (webHoldDir != 0 && (long)(now - webHoldUntilMs) >= 0) webHoldDir = 0;   // app went quiet: release
  if (pwmCh5 >= 0) { ch5LastValidMs = now; failsafeFired = false; }

  // ---- CH3 + CH5 volume: hold CH3 first, then CH5 left = down, right = up ----
  // (CH5/CH6 mixed onto CH5 on the transmitter: the two dome buttons.) While CH3 is
  // held this way CH5 doesn't move the dome, and the CH3 release isn't a click.
  bool ch5Lockout = ch5ActiveForLockout(pwmCh5);
  bool ch3Pressed = getCh3PressedLogical(pwmCh3);
  if (ch3Pressed && !wasPressedLogicalCh3) { ch3PressStartMs = now; ch3ComboUsed = false; ch3ComboArmed = !ch5Lockout; }
  if (!ch3Pressed) ch3ComboArmed = false;
  bool volCombo = ch3Pressed && ch3ComboArmed;
  int ch5Raw = rawDirFromStrictWindows(pwmCh5);
  if (volCombo && (ch5Raw == -1 || ch5Raw == 1)) {
    if (ch5Raw != volComboDir) { volComboDir = ch5Raw; stepVolume(ch5Raw); volComboNextMs = now + VOL_REPEAT_DELAY_MS; }
    else if ((long)(now - volComboNextMs) >= 0) { stepVolume(ch5Raw); volComboNextMs = now + VOL_REPEAT_MS; }   // held: repeat
    ch3ComboUsed = true;
    ch5SuppressUntilIdle = true;
  } else volComboDir = 0;
  if (ch5SuppressUntilIdle && !volCombo && !ch5Lockout) ch5SuppressUntilIdle = false;
  int pwmCh5Dome = (volCombo || ch5SuppressUntilIdle) ? -1 : pwmCh5;   // what the dome and CH5 clicks see

  // ---- CH5 clicks (double-click = center) ----
  bool isPressedCh5 = updateCh5PressedState(pwmCh5Dome);
  if (isPressedCh5 && !wasPressedCh5) { clickCountCh5++; lastClickCh5Ms = now; }
  wasPressedCh5 = isPressedCh5;
  if (clickCountCh5 > 0 && (now - lastClickCh5Ms) > CLICK_WINDOW_CH5_MS) {
    if (clickCountCh5 == 2 && !personalityMode && !servoContinuous()) { centerCommandActive = true; commandTargetDeg = centerDeg(); }
    clickCountCh5 = 0;
  }

  // ---- CH3: click = sound, double = personality, triple = Wi-Fi, long press = mute ----
  if (ch5Lockout && !volCombo) {
    resetCh3InputState();               // CH5 in use (dome): ignore CH3, as in v1.8
  } else {
    if (!ch3Pressed && wasPressedLogicalCh3) {
      unsigned long held = ch3PressStartMs ? now - ch3PressStartMs : 0;
      if (ch3ComboUsed) {}                                              // it was a volume combo
      else if (held >= CH3_LONG_PRESS_MS) { clickCountCh3 = 0; setMuted(!volumeMuted); }
      else if (held >= CH3_MIN_CLICK_PRESS_MS) { clickCountCh3++; lastClickCh3Ms = now; }
      ch3PressStartMs = 0; ch3ComboUsed = false;
    }
    wasPressedLogicalCh3 = ch3Pressed;
    if (!ch3Pressed && clickCountCh3 > 0 && (now - lastClickCh3Ms) > CLICK_WINDOW_CH3_MS) {
      if (clickCountCh3 >= 3) toggleWifi();
      else if (clickCountCh3 == 2) setPersonality(!personalityMode, true, "CH3 double-click");
      else if (!personalityMode) playManualRandom();
      clickCountCh3 = 0;
    }
  }

  // ---- dome ----
  sliderVelDps = 0.0f;                          // set again below only while the app slider drives a positional dome
  bool animOn = animUpdate(now);                // an animation drives the dome like an app command
  if ((!personalityMode || animOn) && servoContinuous()) {
    // Hold CH5 = spin that way, release = ramp to a stop (signal loss releases too).
    updateCh5Arming(pwmCh5Dome);
    int dir = ch5MoveDir != 0 ? ch5MoveDir : webHoldDir;
    if (dir != 0 && animP) animEnd("taken over");
    if (dir != 0) crTestActive = false;
    if (crTestActive && (long)(now - crTestUntilMs) >= 0) crTestActive = false;
    float frac = ch5MoveDir != 0 ? 1.0f : webHoldFrac;     // CH5 is on/off; the app slider sets how fast
    crTarget = crTestActive ? crTestSpeed : dir * frac * S.crSpeedPct / 100.0f;
  } else if (!personalityMode || animOn) {
    updateCh5Arming(pwmCh5Dome);
    int dir = ch5MoveDir != 0 ? ch5MoveDir : webHoldDir;
    if (dir != 0 && animP) animEnd("taken over");
    if (dir != 0) centerCommandActive = false;
    // The app slider turns the dome toward the endpoint at a share of the top speed; CH5 and the old hold buttons use the normal speed
    sliderVelDps = (ch5MoveDir == 0 && webHoldDir != 0 && webHoldFrac < 1.0f) ? max(5.0f, S.maxVelDps * webHoldFrac) : 0.0f;
    if (pwmCh5 < 0 && S.failsafe == FS_CENTER && !failsafeFired && ch5LastValidMs && (now - ch5LastValidMs) > FAILSAFE_MS) {
      failsafeFired = true;
      centerCommandActive = true;
      commandTargetDeg = centerDeg();
    }
    if (centerCommandActive) {
      targetDeg = commandTargetDeg;
      if (currentDeg == targetDeg && fabsf(servoVelDps) < 1.0f) centerCommandActive = false;   // finish the move exactly
    } else if (dir == -1) targetDeg = clampTravel(S.leftEndDeg);
    else if (dir == +1) targetDeg = clampTravel(S.rightEndDeg);
    else targetDeg = currentDeg;                         // stick released or no signal: stop where it is
  } else {
    updatePersonality(now);
  }

  if (servoContinuous()) updateCrMotion();
  else updateServoMotion();
  updateUserOutputs();
  updateBattery(now);
  updateLed(now, rcLost && rcEverSeen);
  static unsigned long quietCheckMs = 0;
  static int quietWas = 0;
  if (now - quietCheckMs >= 1000) {
    quietCheckMs = now;
    int q = clk::quietState();
    if (q != quietWas) {
      if (q == 1) logf("Quiet hours started (%s)", clk::hhmm().c_str());
      else if (quietWas == 1) logf("Quiet hours ended (%s)", clk::hhmm().c_str());
      quietWas = q;
    }
  }     // no warning when there is no receiver at all (app-only use)
  updateBootButton(now);

  ControlStatus s{readRc(IX_CH3), readRc(IX_CH4), pwmCh5, currentDegF, (float)targetDeg, (int)S.servoType,
                  crSpeed * 100.0f, personalityMode, volumeLevel, volumeMuted, vinFiltered, lowBattery, storage::soundsOk(),
                  (int)S.motionInput, motionMode, motionActive, now < MOTION_WARMUP_MS,
                  (motionStarted && personalityMode) ? (int)(((long)(motionUntilMs - now) + 999) / 1000) : -1, {0}, 0};
  if (animP) { strlcpy(s.animName, animP->name, sizeof(s.animName)); s.animMs = now - animStartMs; }
  else { s.animName[0] = 0; s.animMs = 0; }
  portENTER_CRITICAL(&statusMux);
  status = s;
  portEXIT_CRITICAL(&statusMux);
}
