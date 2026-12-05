// Ringwatch v1 desk firmware: time-only face on a 12-LED NeoPixel ring,
// 4 touch pads for rotation, Bluetooth time sync.
// Boards: ESP32 DevKit (testing now) or ESP32-S3 DevKit (the watch). Wiring: docs/desk-setup.md
//
// Controls
//   touch any pad / press BOOT   -> show the time for SHOW_MS
//   rotate while showing         -> brightness up (clockwise) / down
//   hold BOOT 1.5 s              -> set-time mode (face blinks): rotate = +/- 1 min
//                                   (fast rotation = 5 min), press BOOT to finish
//   Bluetooth sync               -> ring flashes green once
// Serial (115200, "Newline"):  t 9:17  sets the time  |  d  toggles touch readings
// #define RW_SIM   // Wokwi build: push buttons instead of touch pads, no Bluetooth
                    // (tools/make_wokwi.js turns this on when it builds firmware/wokwi/sketch.ino)
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>

#if CONFIG_IDF_TARGET_ESP32S3
  #define RING_PIN   16
  #define TOUCH_PINS 4, 5, 6, 7          // pads at 12, 3, 6, 9 o'clock
#elif CONFIG_IDF_TARGET_ESP32
  #define RING_PIN   18
  #define TOUCH_PINS 32, 33, 27, 14      // pads at 12, 3, 6, 9 o'clock (T9, T8, T7, T6)
#else
  #error "This chip has no touch pins (e.g. ESP32-C3/C6). Use an ESP32 or ESP32-S3 board."
#endif
#define BTN_PIN        0                 // the BOOT button already on the dev board
#define SHOW_MS        8000              // how long the time stays on after a touch
#define LONG_PRESS_MS  1500
#define SET_IDLE_MS    20000             // set-time mode ends by itself after this

#include "face.h"
#include "clock.h"
#include "touch_ring.h"
#include "ble_sync.h"

Adafruit_NeoPixel ring(FACE_N, RING_PIN, NEO_GRB + NEO_KHZ800);

const uint8_t BRIGHT_STEPS[] = { 8, 20, 45, 90, 160 };
int brightIdx = 2;

enum Mode { NORMAL, SET_TIME };
Mode mode = NORMAL;
uint32_t awakeUntil = 0, flashUntil = 0, setIdleUntil = 0, lastStepMs = 0;
bool touchDebug = false;

uint32_t rgb(FaceColor c) {
  switch (c) {
    case ORANGE: return ring.Color(255, 80, 0);
    case PURPLE: return ring.Color(150, 0, 255);
    case BLUE:   return ring.Color(0, 40, 255);
    default:     return 0;
  }
}

void wake() { awakeUntil = millis() + SHOW_MS; }

// ---- inputs --------------------------------------------------------------
void readSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { line += c; continue; }
    int h, m;
    if (sscanf(line.c_str(), "t %d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) {
      setLocalHM(h, m);
      Serial.printf("time set to %d:%02d\n", h, m);
      wake();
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
  } else if (now < awakeUntil) {
    brightIdx = constrain(brightIdx + dir, 0, (int)sizeof(BRIGHT_STEPS) - 1);
    ring.setBrightness(BRIGHT_STEPS[brightIdx]);
  }
  lastStepMs = now;
  wake();
}

// ---- output: only push to the LEDs when something changed (less touch noise)
void render() {
  const uint32_t now = millis();
  uint32_t px[FACE_N] = {0};
  static uint32_t last[FACE_N];
  static int lastBright = -1;

  if (now < flashUntil) {
    for (int i = 0; i < FACE_N; i++) px[i] = ring.Color(0, 120, 30);
  } else if (mode == SET_TIME || now < awakeUntil) {
    const bool blinkOff = mode == SET_TIME && (now / 300) % 2;
    if (!blinkOff) {
      int h, m;
      localHM(h, m);
      FaceColor f[FACE_N];
      faceFrame(h, m, f);
      for (int i = 0; i < FACE_N; i++) px[i] = rgb(f[i]);
    }
  }                                         // otherwise all off (watch asleep)

  if (memcmp(px, last, sizeof px) == 0 && lastBright == brightIdx) return;
  for (int i = 0; i < FACE_N; i++) ring.setPixelColor(i, px[i]);
  ring.show();
  memcpy(last, px, sizeof px);
  lastBright = brightIdx;
}

// ---- optional Wi-Fi time (copy secrets.example.h to secrets.h) ------------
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

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin();
  ring.setBrightness(BRIGHT_STEPS[brightIdx]);
  applyTz(tzMinutes);
  setLocalHM(10, 10);                       // placeholder until a sync
  touchBegin();                             // hands off the pads during boot
  netTime();
#ifdef RW_SIM
  Serial.println("Ringwatch ready (simulator: buttons = pads, no Bluetooth). Type  t H:MM");
#else
  bleBegin();
  Serial.println("Ringwatch ready. Sync over Bluetooth, or type  t H:MM");
#endif
  wake();
}

void loop() {
  readSerial();

  const int b = pollButton();
  if (b == 2) { mode = SET_TIME; setIdleUntil = millis() + SET_IDLE_MS; Serial.println("set-time mode"); }
  if (b == 1) { if (mode == SET_TIME) { mode = NORMAL; Serial.println("time saved"); } wake(); }
  if (mode == SET_TIME && millis() > setIdleUntil) { mode = NORMAL; wake(); }

  switch (touchPoll()) {
    case TE_TAP: wake(); break;
    case TE_CW:  Serial.println("rotate CW");  onRotate(+1); break;
    case TE_CCW: Serial.println("rotate CCW"); onRotate(-1); break;
    default: break;
  }

  if (bleSynced) {
    bleSynced = false;
    flashUntil = millis() + 500;
    wake();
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
  delay(20);
}
