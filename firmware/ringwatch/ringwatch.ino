// Ringwatch v1 desk firmware: time-only face on a 12-LED NeoPixel ring.
// Board now: any ESP32 dev board (ESP32 / ESP32-S3 DevKit). Final watch: ESP32-S3.
//
// Wiring: ring DIN -> GPIO 4, ring VCC -> 5V (or 3V3), ring GND -> GND
//         button between GPIO 5 and GND (hold = fast-forward 1 min every 40 ms)
//
// Setting the time (Serial Monitor, 115200 baud, "Newline" line ending):
//   t 9:17     -> sets the time to 9:17
// Optional internet time: copy secrets.example.h to secrets.h and fill in your Wi-Fi.
#include <Adafruit_NeoPixel.h>
#include <WiFi.h>
#include <time.h>
#include <sys/time.h>
#include "face.h"

#define RING_PIN   4
#define BTN_PIN    5
#define BRIGHT     60        // 0-255, keep low: battery + eyes
#define TZ_OFFSET  19800     // IST = UTC+5:30

Adafruit_NeoPixel ring(FACE_N, RING_PIN, NEO_GRB + NEO_KHZ800);

uint32_t rgb(FaceColor c) {
  switch (c) {
    case ORANGE: return ring.Color(255, 80, 0);
    case PURPLE: return ring.Color(150, 0, 255);
    case BLUE:   return ring.Color(0, 40, 255);
    default:     return 0;
  }
}

void setClock(int h, int m) {
  long utc = ((h * 3600L + m * 60L - TZ_OFFSET) % 86400 + 86400) % 86400;  // clock runs in UTC
  struct timeval tv = { (time_t)utc, 0 };
  settimeofday(&tv, nullptr);
}

void readSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') { line += c; continue; }
    int h, m;
    if (sscanf(line.c_str(), "t %d:%d", &h, &m) == 2 && h >= 0 && h < 24 && m >= 0 && m < 60) {
      setClock(h, m);
      Serial.printf("time set to %d:%02d\n", h, m);
    }
    line = "";
  }
}

#if __has_include("secrets.h")
#include "secrets.h"
void netTime() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 100 && WiFi.status() != WL_CONNECTED; i++) delay(100);
  if (WiFi.status() != WL_CONNECTED) { Serial.println("WiFi failed, set time by serial"); return; }
  configTime(TZ_OFFSET, 0, "pool.ntp.org");
  struct tm t;
  if (getLocalTime(&t, 5000)) Serial.println("internet time ok");
  WiFi.disconnect(true);
}
#else
void netTime() { Serial.println("no secrets.h: set time with  t H:MM"); }
#endif

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin();
  ring.setBrightness(BRIGHT);
  setenv("TZ", "IST-5:30", 1);   // POSIX sign is inverted: this means UTC+5:30
  tzset();
  setClock(10, 10);
  netTime();
}

void loop() {
  readSerial();

  static long ff = 0;                       // fast-forward minutes from the button
  if (digitalRead(BTN_PIN) == LOW) ff++;

  struct tm t;
  getLocalTime(&t, 10);
  long mins = (t.tm_hour * 60L + t.tm_min + ff) % 720;
  int h = mins / 60, m = mins % 60;

  FaceColor f[FACE_N];
  faceFrame(h, m, f);
  for (int i = 0; i < FACE_N; i++) ring.setPixelColor(i, rgb(f[i]));
  ring.show();

  static int last = -1;
  if (mins != last) { Serial.printf("%d:%02d\n", h == 0 ? 12 : h, m); last = mins; }
  delay(40);
}
