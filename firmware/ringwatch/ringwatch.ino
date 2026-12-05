// Ringwatch v1 firmware: time-only face on a 12-LED NeoPixel ring, dim always-on,
// 4 touch pads for rotation, Bluetooth time sync.
// Boards: ESP32 DevKit (desk testing), ESP32-S3 DevKit, ESP32-S3 SuperMini (the watch).
// Wiring: docs/desk-setup.md and docs/wiring-supermini.svg
//
// How it runs
//   Asleep (most of the time): chip in deep sleep, ring keeps showing a DIM face on its own.
//     It wakes once a minute for a moment to redraw the face, then sleeps again.
//   Awake (after a touch or button press): bright face, rotation, Bluetooth sync.
//     Bright for SHOW_MS, then dim; back to deep sleep AWAKE_MS after the last activity
//     (stays awake while a phone is connected or in set-time mode).
//
// Controls while awake
//   rotate (pads 12 -> 3 -> 6 -> 9)  brightness up / down
//   hold button 1.5 s                set-time mode (face blinks): rotate = +/- 1 min
//                                    (fast rotation = 5 min), press button to finish
//   Bluetooth sync                   ring flashes green
// Serial (115200, "Newline"):  t 9:17  sets the time  |  d  toggles touch readings
//
// #define RW_SIM   // Wokwi build: push buttons instead of touch pads, no Bluetooth
                    // (tools/make_wokwi.js turns this on when it builds firmware/wokwi/sketch.ino)
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <esp_sleep.h>
#include <driver/gpio.h>

#if defined(RW_BOARD_SUPERMINI)            // ESP32-S3 SuperMini (set in platformio.ini)
  #define RING_PIN     6
  #define RING_PWR_PIN 7                   // gate of the AO3400 that switches the ring's GND
  #define BTN_PIN      8                   // watch button, to GND
  #define TOUCH_PINS   1, 2, 4, 5          // pads at 12, 3, 6, 9 o'clock
#elif CONFIG_IDF_TARGET_ESP32S3            // ESP32-S3 DevKit
  #define RING_PIN     16
  #define RING_PWR_PIN 15
  #define BTN_PIN      0                   // BOOT button on the board
  #define TOUCH_PINS   4, 5, 6, 7
#elif CONFIG_IDF_TARGET_ESP32              // ESP32 DevKit
  #define RING_PIN     18
  #define RING_PWR_PIN 19
  #define BTN_PIN      0                   // BOOT button on the board
  #define TOUCH_PINS   32, 33, 27, 14      // T9, T8, T7, T6
#else
  #error "This chip has no touch pins (e.g. ESP32-C3/C6). Use an ESP32 or ESP32-S3 board."
#endif

#define SHOW_MS        8000                // bright face after a touch
#define AWAKE_MS       20000               // then dim but awake (time to sync), then deep sleep
#define LONG_PRESS_MS  1500
#define SET_IDLE_MS    20000               // set-time mode ends by itself after this
#define DIM_BRIGHT     6                   // 0-255: always-on face level. Tune on the real ring.

#include "face.h"
#include "clock.h"
#include "touch_ring.h"
#include "ble_sync.h"

Adafruit_NeoPixel ring(FACE_N, RING_PIN, NEO_GRB + NEO_KHZ800);

const uint8_t BRIGHT_STEPS[] = { 8, 20, 45, 90, 160 };
RTC_DATA_ATTR int brightIdx = 2;           // kept through deep sleep
RTC_DATA_ATTR bool powerUpDone = false;    // false only on the very first start after power-on

enum Mode { NORMAL, SET_TIME };
Mode mode = NORMAL;
uint32_t brightUntil = 0, awakeUntil = 0, flashUntil = 0, setIdleUntil = 0, lastStepMs = 0;
bool touchDebug = false;

uint32_t rgb(FaceColor c) {
  switch (c) {
    case ORANGE: return ring.Color(255, 80, 0);
    case PURPLE: return ring.Color(150, 0, 255);
    case BLUE:   return ring.Color(0, 40, 255);
    default:     return 0;
  }
}

void activity() {                          // any touch, press or sync
  brightUntil = millis() + SHOW_MS;
  awakeUntil  = millis() + AWAKE_MS;
}

// ---- LEDs ------------------------------------------------------------------
void drawFace(uint8_t level, bool blank) {   // (no default arguments: Arduino's auto-prototypes break on them)
  static uint32_t last[FACE_N];
  static int lastLevel = -1;
  uint32_t px[FACE_N] = {0};
  if (!blank) {
    int h, m;
    localHM(h, m);
    FaceColor f[FACE_N];
    faceFrame(h, m, f);
    for (int i = 0; i < FACE_N; i++) px[i] = rgb(f[i]);
  }
  if (memcmp(px, last, sizeof px) == 0 && lastLevel == level) return;   // nothing changed
  ring.setBrightness(level);
  for (int i = 0; i < FACE_N; i++) ring.setPixelColor(i, px[i]);
  ring.show();
  memcpy(last, px, sizeof px);
  lastLevel = level;
}

void render() {
  const uint32_t now = millis();
  if (now < flashUntil) {                  // sync confirmation
    ring.setBrightness(BRIGHT_STEPS[brightIdx]);
    for (int i = 0; i < FACE_N; i++) ring.setPixelColor(i, ring.Color(0, 120, 30));
    ring.show();
    return;
  }
  if (mode == SET_TIME) drawFace(BRIGHT_STEPS[brightIdx], (now / 300) % 2);   // blink
  else if (now < brightUntil) drawFace(BRIGHT_STEPS[brightIdx], false);
  else drawFace(DIM_BRIGHT, false);
}

// ---- sleep -----------------------------------------------------------------
void ringPower(bool on) {
  gpio_hold_dis((gpio_num_t)RING_PWR_PIN);
  pinMode(RING_PWR_PIN, OUTPUT);
  digitalWrite(RING_PWR_PIN, on ? HIGH : LOW);
}

void sleepUntilNextMinute() {             // never returns: the chip restarts in setup() on wake
  drawFace(DIM_BRIGHT, false);                  // the ring keeps showing this while the chip sleeps
  // Hold the data line low and the ring switched on through deep sleep.
  pinMode(RING_PIN, OUTPUT);
  digitalWrite(RING_PIN, LOW);
  gpio_hold_en((gpio_num_t)RING_PIN);
  gpio_hold_en((gpio_num_t)RING_PWR_PIN);
  gpio_deep_sleep_hold_en();

  const time_t now = time(nullptr);
  const uint64_t us = (uint64_t)(60 - now % 60) * 1000000ULL + 20000ULL;   // just past the minute
  esp_sleep_enable_timer_wakeup(us);
  esp_sleep_enable_ext0_wakeup((gpio_num_t)BTN_PIN, 0);                   // button pressed = LOW
  touchArmWake();
  Serial.flush();
  esp_deep_sleep_start();
}

// ---- inputs ----------------------------------------------------------------
void readSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { line += c; continue; }
    int h, m;
    if (sscanf(line.c_str(), "t %d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) {
      setLocalHM(h, m);
      Serial.printf("time set to %d:%02d\n", h, m);
      activity();
    } else if (line == "d") {
      touchDebug = !touchDebug;
    }
    line = "";
  }
}

// Short press -> 1, long press (fires while still held) -> 2, else 0.
int pollButton() {
  static uint32_t downAt = 0;
  static bool wasDown = false, longFired = false;
  const bool down = digitalRead(BTN_PIN) == LOW;
  int r = 0;
  if (down && !wasDown) { downAt = millis(); longFired = false; }
  if (down && !longFired && millis() - downAt > LONG_PRESS_MS) { longFired = true; r = 2; }
  if (!down && wasDown && !longFired && millis() - downAt > 30) r = 1;
  wasDown = down;
  return r;
}

void onRotate(int dir) {                   // dir = +1 clockwise, -1 anticlockwise
  const uint32_t now = millis();
  if (mode == SET_TIME) {
    addMinutes(dir * (now - lastStepMs < 250 ? 5 : 1));
    setIdleUntil = now + SET_IDLE_MS;
  } else if (now < brightUntil) {
    brightIdx = constrain(brightIdx + dir, 0, (int)sizeof(BRIGHT_STEPS) - 1);
  }
  lastStepMs = now;
  activity();
}

// ---- optional Wi-Fi time on first power-up (copy secrets.example.h to secrets.h) ----
#if __has_include("secrets.h")
#include "secrets.h"
void netTime() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 100 && WiFi.status() != WL_CONNECTED; i++) delay(100);
  if (WiFi.status() == WL_CONNECTED) {
    configTime(0, 0, "pool.ntp.org");      // clock stays in UTC; timezone applied below
    struct tm t;
    Serial.println(getLocalTime(&t, 5000) ? "internet time ok" : "internet time failed");
  } else {
    Serial.println("WiFi failed");
  }
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  applyTz(tzMinutes);
}
#else
void netTime() {}
#endif

// ---- main ------------------------------------------------------------------
void setup() {
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  gpio_deep_sleep_hold_dis();
  gpio_hold_dis((gpio_num_t)RING_PIN);
  ringPower(true);
  ring.begin();
  applyTz(tzMinutes);                      // the timezone setting itself is lost in deep sleep

  if (cause == ESP_SLEEP_WAKEUP_TIMER) {   // once-a-minute redraw: no serial, no Bluetooth
    sleepUntilNextMinute();
  }

  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  const bool firstStart = !powerUpDone;
  if (firstStart) {
    setLocalHM(10, 10);                    // placeholder until a sync
    powerUpDone = true;
  }
  touchBegin(firstStart);                  // hands off the pads at power-up
  if (firstStart) netTime();
#ifdef RW_SIM
  Serial.println("Ringwatch ready (simulator: buttons = pads, no Bluetooth). Type  t H:MM");
#else
  bleBegin();
  Serial.println("Ringwatch awake. Sync over Bluetooth, or type  t H:MM");
#endif
  activity();
}

void loop() {
  readSerial();

  const int b = pollButton();
  if (b == 2) { mode = SET_TIME; setIdleUntil = millis() + SET_IDLE_MS; Serial.println("set-time mode"); }
  if (b == 1) { if (mode == SET_TIME) { mode = NORMAL; Serial.println("time saved"); } activity(); }
  if (mode == SET_TIME && millis() > setIdleUntil) { mode = NORMAL; activity(); }

  switch (touchPoll()) {
    case TE_TAP: activity(); break;
    case TE_CW:  Serial.println("rotate CW");  onRotate(+1); break;
    case TE_CCW: Serial.println("rotate CCW"); onRotate(-1); break;
    default: break;
  }

  if (bleSynced) {
    bleSynced = false;
    flashUntil = millis() + 500;
    activity();
    int h, m;
    localHM(h, m);
    Serial.printf("Bluetooth sync: %d:%02d (UTC%+d min)\n", h, m, tzMinutes);
  }

  static uint32_t lastDbg = 0;
  if (touchDebug && millis() - lastDbg > 200) { lastDbg = millis(); touchPrintDebug(); }

  int h, m;
  static int lastMin = -1;
  localHM(h, m);
  if (m != lastMin) { lastMin = m; Serial.printf("%d:%02d\n", h % 12 ? h % 12 : 12, m); }

  render();

  const bool busy = mode == SET_TIME || bleConnected || touchDebug;
  if (!busy && millis() > awakeUntil) {
    Serial.println("sleeping (dim face stays on)");
    sleepUntilNextMinute();
  }
  delay(20);
}
