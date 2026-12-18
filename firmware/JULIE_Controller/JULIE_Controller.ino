/*
  JULIE_Controller.ino  -  wearable mechanical butterfly "JULIE"
  Board : Seeed Studio XIAO ESP32C3   (arduino-cli FQBN esp32:esp32:XIAO_ESP32C3, ESP32 Arduino core 3.x)
  Drive : 1x SG90 micro servo -> magnetic coupling -> crank / Scotch-yoke -> 2 rods -> 2 wing levers

  Status: COMPILED ONLY. Not yet run on hardware - see 04_Electronics/ELECTRONICS_DESIGN.md "bench bring-up".

  Pins (see 04_Electronics/Wiring/JULIE_wiring.svg)
    D0 / GPIO2  BAT_SENSE   battery via 220k/220k divider (ADC1)
    D1 / GPIO3  REED        reed switch to GND, closed when the brooch sits on its clasp (deep-sleep wake source)
    D2 / GPIO4  BAT_TEMP    10k B3950 NTC taped to the cell, to GND; 10k from NTC_PWR (ADC1)       [v1.2 safety]
    D3 / GPIO5  SERVO_EN    HIGH = servo power ON (drives 2N7002 -> AO3401A high-side P-FET)
    D4 / GPIO6  SERVO_PWM   50 Hz servo signal (through 1k series resistor)                                        [v1.2: was D2]
    D5 / GPIO7  NTC_PWR     powers the NTC divider only while measuring (0 uA in sleep)              [v1.2 safety]

  Safety (v1.2): a resettable PTC fuse (0.75 A hold / 1.5 A trip) in the battery + lead and the cell's own protection circuit are the
  primary hardware protection. This firmware adds a battery-temperature cut-out (45 C: motor off, 55 C: shut down,
  re-check every 2 min), an NTC-fault lock-out, a low-battery cut-out and a loop watchdog. Firmware CANNOT stop the
  XIAO's charger: never charge while worn or unattended.

  Modes:  rest | gentle | flutter | custom (speed+travel) | stop       Bloom personalities: hydrangea, sakura, lavender,
          peony, lotus, jasmine, marigold (set the motion character to match the clipped-on wing set).
  Commands (USB serial 115200 or BLE UART "JULIE"): rest, gentle, flutter, stop, speed <Hz>, travel <deg>,
          bloom <name>, status, cal centre <us>, cal usdeg <us/deg>, cal dir <1|-1>, cal save, sleep, help
*/
#include <Arduino.h>
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include "esp_sleep.h"
#include "theta_table.h"

// ------------------------------------------------------------------ pins & constants
static const int PIN_BAT = 2;        // D0
static const int PIN_REED = 3;       // D1
static const int PIN_NTC = 4;        // D2  (ADC1_CH4)
static const int PIN_SERVO_EN = 5;   // D3
static const int PIN_SERVO = 6;      // D4
static const int PIN_NTC_PWR = 7;    // D5

static const uint32_t PWM_FREQ = 50;          // Hz
static const uint8_t PWM_BITS = 14;           // 20 ms / 16384 = 1.22 us resolution
static const float US_MIN = 600.0f, US_MAX = 2400.0f;   // hard clamps protecting the SG90 end stops

static const float VBAT_LOW = 3.50f;      // limit to gentle mode below this
static const float VBAT_CUTOFF = 3.35f;   // park + deep sleep below this (protected cell cuts ~3.0 V)
static const float DIVIDER = 2.0f;        // 220k / 220k
static const uint32_t REED_OPEN_MS = 2000; // brooch removed from clasp for this long -> sleep
static const float SERVO_MAX_DPS = 350.0f;  // servo speed budget at battery voltage (bench-tune with "status")

// battery temperature safety (LiPo: discharge limit typically 60 C; we stop well before)
static const float T_WARN = 45.0f;        // C: motor off, motion refused until it cools below T_WARN - 5
static const float T_CUT = 55.0f;         // C: park, power down, deep sleep; wake every 2 min to re-check
static const uint64_t HOT_RECHECK_US = 120ULL * 1000000ULL;
static const float NTC_R25 = 10000.0f, NTC_B = 3950.0f, NTC_RFIX = 10000.0f;
static const uint32_t RUN_LIMIT_MS = 30UL * 60UL * 1000UL;  // continuous flutter/custom -> drop to gentle after 30 min

// ------------------------------------------------------------------ calibration (NVS)
Preferences prefs;
struct Cal { float centreUs = 1500.0f; float usPerDeg = 10.3f; int dir = 1; float parkTheta = 0.0f; } cal;

// ------------------------------------------------------------------ motion state
enum Mode { M_REST, M_GENTLE, M_FLUTTER, M_CUSTOM, M_STOP };
const char *MODE_NAMES[] = {"rest", "gentle", "flutter", "custom", "stop"};
Mode mode = M_REST;

struct Bloom { const char *name; float gentleHz, gentleTravel, flutterHz, flutterTravel, pauseChance; };
const Bloom BLOOMS[] = {
  // name         gentle Hz / travel   flutter Hz / travel   pause chance per cycle (gentle)
  // (flutter frequency is automatically capped by SERVO_MAX_DPS: ~1.5 Hz at full 35 deg, ~3 Hz at 16 deg)
  {"hydrangea",   0.45f, 22.0f,        1.5f, 35.0f,          0.35f},   // signature: calm, wide
  {"sakura",      0.60f, 18.0f,        2.6f, 18.0f,          0.25f},   // light, quick petals
  {"lavender",    0.35f, 15.0f,        1.2f, 28.0f,          0.45f},   // slow and dreamy
  {"peony",       0.40f, 25.0f,        1.5f, 35.0f,          0.30f},   // full, generous strokes
  {"lotus",       0.30f, 20.0f,        1.1f, 30.0f,          0.50f},   // serene
  {"jasmine",     0.50f, 16.0f,        2.8f, 15.0f,          0.30f},   // night-garden shimmer
  {"marigold",    0.70f, 20.0f,        2.2f, 22.0f,          0.20f},   // playful
};
const int N_BLOOMS = sizeof(BLOOMS) / sizeof(BLOOMS[0]);
int bloom = 0;

// commanded targets, and smoothed (slew-limited) actual values -> smooth acceleration / deceleration
float tgtHz = 0, tgtTravel = 0, tgtBase = 0;
float curHz = 0, curTravel = 0, curBase = 0;
float phase = 0;                  // rad
float customHz = 1.0f, customTravel = 30.0f;
bool servoOn = false;
uint32_t lastMs = 0, reedOpenSince = 0, lastBatMs = 0, pauseUntil = 0;
float vbat = 4.0f;
float tempC = 25.0f;
bool hotLock = false, ntcFault = false;
uint32_t lastTempMs = 0, fastSince = 0;

// ------------------------------------------------------------------ helpers
float alphaForTheta(float th) {               // linear interpolation in the kinematic table
  th = constrain(th, 0.0f, THETA_MAX_DEG);
  int i = (int)th; if (i >= 35) return ALPHA_FOR_THETA[35];
  float f = th - i;
  return ALPHA_FOR_THETA[i] * (1 - f) + ALPHA_FOR_THETA[i + 1] * f;
}

void writeServoUs(float us) {
  us = constrain(us, US_MIN, US_MAX);
  uint32_t duty = (uint32_t)(us * ((1UL << PWM_BITS) - 1) / (1000000.0f / PWM_FREQ));
  ledcWrite(PIN_SERVO, duty);
}

float usForTheta(float th) { return cal.centreUs + cal.dir * cal.usPerDeg * alphaForTheta(th); }

void servoPower(bool on) {
  if (on == servoOn) return;
  if (on) {
    writeServoUs(usForTheta(cal.parkTheta));   // safe start: pulse already at the park pose before power arrives
    delay(30);
    digitalWrite(PIN_SERVO_EN, HIGH);
    delay(250);                                 // let the servo settle at park before any motion
  } else {
    digitalWrite(PIN_SERVO_EN, LOW);
  }
  servoOn = on;
}

float readBattery() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_BAT);
  return DIVIDER * mv / 8.0f / 1000.0f;
}

// returns battery temperature in C, or NAN if the sensor is open / shorted
float readTempC() {
  digitalWrite(PIN_NTC_PWR, HIGH); delayMicroseconds(500);
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) mv += analogReadMilliVolts(PIN_NTC);
  digitalWrite(PIN_NTC_PWR, LOW);
  float v = mv / 8.0f, vcc = 3300.0f;
  if (v < 40.0f || v > vcc - 40.0f) return NAN;              // shorted (hot-looking) or open: treat as a fault
  float r = NTC_RFIX * v / (vcc - v);
  float invT = 1.0f / 298.15f + logf(r / NTC_R25) / NTC_B;
  return 1.0f / invT - 273.15f;
}

void hotShutdown();

// temperature + sensor check; returns true if motion is allowed
bool safetyCheck() {
  float t = readTempC();
  ntcFault = isnan(t);
  if (!ntcFault) tempC = t;
  if (!ntcFault && tempC >= T_CUT) hotShutdown();
  if (ntcFault || tempC >= T_WARN) hotLock = true;
  else if (hotLock && tempC < T_WARN - 5.0f) hotLock = false;
  return !hotLock;
}

void loadCal() {
  prefs.begin("julie", true);
  cal.centreUs = prefs.getFloat("centre", cal.centreUs);
  cal.usPerDeg = prefs.getFloat("usdeg", cal.usPerDeg);
  cal.dir = prefs.getInt("dir", cal.dir);
  bloom = prefs.getInt("bloom", 0);
  prefs.end();
  if (bloom < 0 || bloom >= N_BLOOMS) bloom = 0;
}

void saveCal() {
  prefs.begin("julie", false);
  prefs.putFloat("centre", cal.centreUs); prefs.putFloat("usdeg", cal.usPerDeg);
  prefs.putInt("dir", cal.dir); prefs.putInt("bloom", bloom);
  prefs.end();
}

void setMode(Mode m) {
  if (hotLock && m != M_REST && m != M_STOP) m = M_STOP;                     // safety lock: no motion
  if (vbat < VBAT_LOW && (m == M_FLUTTER || m == M_CUSTOM)) m = M_GENTLE;   // protect a tired battery
  mode = m;
  const Bloom &b = BLOOMS[bloom];
  switch (m) {
    case M_REST:    tgtHz = 0; tgtTravel = 0; tgtBase = 0; break;
    case M_GENTLE:  tgtHz = b.gentleHz; tgtTravel = b.gentleTravel; tgtBase = 0; break;
    case M_FLUTTER: tgtHz = b.flutterHz; tgtTravel = b.flutterTravel; tgtBase = 0; break;
    case M_CUSTOM:  tgtHz = customHz; tgtTravel = customTravel; tgtBase = 0; break;
    case M_STOP:    tgtHz = 0; tgtTravel = 0; tgtBase = 0; break;
  }
  if (m != M_REST && m != M_STOP) servoPower(true);
}

void goToSleep() {
  setMode(M_STOP);
  uint32_t t0 = millis();
  while (curTravel > 0.2f && millis() - t0 < 3000) { delay(10); /* loop() not running: ramp manually */
    curTravel *= 0.9f; writeServoUs(usForTheta(curBase + curTravel * 0.5f * (1 - cos(phase)))); }
  writeServoUs(usForTheta(cal.parkTheta)); delay(300);
  servoPower(false);
  BLEDevice::deinit(false);
  pinMode(PIN_REED, INPUT_PULLUP);
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_REED, ESP_GPIO_WAKEUP_GPIO_LOW);   // wake when back on the clasp
  Serial.println("sleep");
  Serial.flush();
  esp_deep_sleep_start();
}

// over-temperature: park, cut servo power, radio off, and sleep on a timer only (not the reed, which would wake it
// straight back up while it is still on the clasp). setup() re-checks the temperature on every wake.
void hotShutdown() {
  hotLock = true;
  digitalWrite(PIN_SERVO_EN, LOW); servoOn = false;
  Serial.printf("OVERHEAT %.1f C - shutting down\n", tempC); Serial.flush();
  BLEDevice::deinit(false);
  esp_sleep_enable_timer_wakeup(HOT_RECHECK_US);
  esp_deep_sleep_start();
}

// ------------------------------------------------------------------ commands
String reply;
void handle(String c) {
  c.trim(); c.toLowerCase(); reply = "";
  if (c == "rest") setMode(M_REST);
  else if (c == "gentle") setMode(M_GENTLE);
  else if (c == "flutter") setMode(M_FLUTTER);
  else if (c == "stop") setMode(M_STOP);
  else if (c.startsWith("speed ")) { customHz = constrain(c.substring(6).toFloat(), 0.1f, 2.5f); setMode(M_CUSTOM); }
  else if (c.startsWith("travel ")) { customTravel = constrain(c.substring(7).toFloat(), 3.0f, THETA_MAX_DEG); setMode(M_CUSTOM); }
  else if (c.startsWith("bloom ")) {
    String n = c.substring(6);
    for (int i = 0; i < N_BLOOMS; i++) if (n == BLOOMS[i].name) { bloom = i; saveCal(); setMode(mode); }
  }
  else if (c.startsWith("cal centre ")) { cal.centreUs = constrain(c.substring(11).toFloat(), 1000.0f, 2000.0f); }
  else if (c.startsWith("cal usdeg ")) { cal.usPerDeg = constrain(c.substring(10).toFloat(), 7.0f, 14.0f); }
  else if (c.startsWith("cal dir ")) { cal.dir = c.substring(8).toInt() < 0 ? -1 : 1; }
  else if (c == "cal save") saveCal();
  else if (c == "sleep") goToSleep();
  else if (c == "help") reply = "rest gentle flutter stop | speed <0.1-2.5Hz> | travel <3-35deg> | bloom <name> | status | cal centre/usdeg/dir/save | sleep";
  if (reply.length() == 0 && hotLock)
    reply = String("SAFETY LOCK: ") + (ntcFault ? "battery temperature sensor fault" : "battery too warm") + " - motion disabled. ";
  if (reply.length() == 0 || hotLock)
    reply += String("mode=") + MODE_NAMES[mode] + " bloom=" + BLOOMS[bloom].name + " hz=" + String(curHz, 2) +
            " travel=" + String(curTravel, 1) + " vbat=" + String(vbat, 2) + " temp=" + (ntcFault ? String("FAULT") : String(tempC, 1)) +
            " servo=" + (servoOn ? "on" : "off");
}

// ------------------------------------------------------------------ BLE UART (Nordic UART Service UUIDs)
#define NUS_SVC "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX  "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX  "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
BLECharacteristic *txChar = nullptr;
volatile bool bleCmdReady = false; String bleCmd;
class RxCB : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override { bleCmd = String(ch->getValue().c_str()); bleCmdReady = true; }
};
class SrvCB : public BLEServerCallbacks {
  void onDisconnect(BLEServer *s) override { BLEDevice::startAdvertising(); }
};

void setupBLE() {
  BLEDevice::init("JULIE");
  BLEServer *srv = BLEDevice::createServer();
  srv->setCallbacks(new SrvCB());
  BLEService *svc = srv->createService(NUS_SVC);
  txChar = svc->createCharacteristic(NUS_TX, BLECharacteristic::PROPERTY_NOTIFY);
  txChar->addDescriptor(new BLE2902());
  BLECharacteristic *rx = svc->createCharacteristic(NUS_RX, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  rx->setCallbacks(new RxCB());
  svc->start();
  BLEDevice::getAdvertising()->addServiceUUID(NUS_SVC);
  BLEDevice::startAdvertising();
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  pinMode(PIN_SERVO_EN, OUTPUT); digitalWrite(PIN_SERVO_EN, LOW);      // servo unpowered at boot
  pinMode(PIN_NTC_PWR, OUTPUT); digitalWrite(PIN_NTC_PWR, LOW);
  pinMode(PIN_REED, INPUT_PULLUP);
  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);
  Serial.begin(115200);
  enableLoopWDT();                                       // a hung loop resets the board -> servo boots unpowered
  safetyCheck();                                         // sleeps again straight away if the cell is still hot
  if (hotLock && esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER) hotShutdown();   // still cooling: keep sleeping
  loadCal();
  ledcAttach(PIN_SERVO, PWM_FREQ, PWM_BITS);
  vbat = readBattery();
  if (vbat < VBAT_CUTOFF && vbat > 1.0f) goToSleep();   // (vbat ~0 = USB powered without battery: allow)
  setupBLE();
  lastMs = millis();
  setMode(M_GENTLE);                                     // attaching to the clasp = a soft "hello" flutter
  Serial.println("JULIE ready - type help");
}

void loop() {
  uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f; lastMs = now;
  if (dt > 0.1f) dt = 0.1f;

  if (Serial.available()) { handle(Serial.readStringUntil('\n')); Serial.println(reply); }
  if (bleCmdReady) { bleCmdReady = false; handle(bleCmd); if (txChar) { txChar->setValue(reply.c_str()); txChar->notify(); } }

  if (now - lastTempMs > 2000) {                             // battery temperature every 2 s
    lastTempMs = now;
    if (!safetyCheck() && mode != M_STOP && mode != M_REST) setMode(M_STOP);
  }
  if (mode == M_FLUTTER || mode == M_CUSTOM) {               // limit continuous hard running (heat, battery)
    if (fastSince == 0) fastSince = now;
    else if (now - fastSince > RUN_LIMIT_MS) { setMode(M_GENTLE); fastSince = 0; }
  } else fastSince = 0;
  if (now - lastBatMs > 5000) {
    lastBatMs = now; vbat = 0.8f * vbat + 0.2f * readBattery();
    if (vbat > 1.0f && vbat < VBAT_CUTOFF) goToSleep();
    if (vbat > 1.0f && vbat < VBAT_LOW && (mode == M_FLUTTER || mode == M_CUSTOM)) setMode(M_GENTLE);
  }
  if (digitalRead(PIN_REED) == HIGH) {                       // brooch taken off its clasp
    if (reedOpenSince == 0) reedOpenSince = now;
    else if (now - reedOpenSince > REED_OPEN_MS) goToSleep();
  } else reedOpenSince = 0;

  // gentle mode: occasional resting pauses, like a perched butterfly
  float hzTarget = tgtHz, trTarget = tgtTravel;
  if (mode == M_GENTLE && now < pauseUntil) { hzTarget = 0; trTarget = 0; }

  // servo speed cap: peak crank speed of the raised-cosine stroke = PI * f * (alpha span).  An SG90 on a 1S cell
  // (3.7 V) is assumed good for ~400 deg/s unloaded (datasheet 0.1 s/60 deg at 4.8 V); keep 350 deg/s so it tracks.
  float span = fabsf(alphaForTheta(curBase) - alphaForTheta(curBase + fmaxf(trTarget, curTravel)));
  if (span > 1.0f) hzTarget = fminf(hzTarget, SERVO_MAX_DPS / ((float)PI * span));

  // slew limits -> smooth acceleration / deceleration
  const float HZ_RATE = 0.8f;     // Hz per second
  const float TR_RATE = 25.0f;    // deg of travel per second
  curHz += constrain(hzTarget - curHz, -HZ_RATE * dt, HZ_RATE * dt);
  curTravel += constrain(trTarget - curTravel, -TR_RATE * dt, TR_RATE * dt);
  curBase += constrain(tgtBase - curBase, -TR_RATE * dt, TR_RATE * dt);

  phase += 2 * PI * curHz * dt;
  if (phase >= 2 * PI) {
    phase -= 2 * PI;
    if (mode == M_GENTLE && random(1000) < BLOOMS[bloom].pauseChance * 1000) pauseUntil = now + random(1500, 5000);
  }
  // raised-cosine stroke: theta = base + travel * (1 - cos(phase)) / 2  -> zero velocity at both ends
  float th = curBase + curTravel * 0.5f * (1.0f - cosf(phase));
  if (servoOn) writeServoUs(usForTheta(th));

  // at rest: once the wings are parked, cut servo power (no hum, no drain)
  if ((mode == M_REST || mode == M_STOP) && curTravel < 0.2f && curHz < 0.05f && servoOn) {
    writeServoUs(usForTheta(cal.parkTheta)); delay(200); servoPower(false); phase = 0;
  }
  delay(5);
}
