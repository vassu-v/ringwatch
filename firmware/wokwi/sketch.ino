// Ringwatch v0 firmware — ESP32-C3 + 12-pixel NeoPixel ring
// Time comes from NTP over Wi-Fi (in Wokwi: the "Wokwi-GUEST" network).
// Hold the button to fast-forward time (1 sim-minute every 40 ms) to check the face.
#include <WiFi.h>
#include <Adafruit_NeoPixel.h>
#include <time.h>

#define RING_PIN   4
#define BTN_PIN    5
#define NUM_PIX    12
#define BRIGHT     60          // 0-255, keep low: battery + eyes
#define TZ_OFFSET  19800       // IST = UTC+5:30

Adafruit_NeoPixel ring(NUM_PIX, RING_PIN, NEO_GRB + NEO_KHZ800);

const uint8_t HOUR_C[3] = {255, 110, 0};   // amber
const uint8_t MIN_C[3]  = {0, 180, 255};   // cyan

long ffOffset = 0;   // fast-forward minutes added by button

void addPix(float buf[][3], int i, const uint8_t c[3], float k) {
  i = ((i % NUM_PIX) + NUM_PIX) % NUM_PIX;
  for (int j = 0; j < 3; j++) buf[i][j] += c[j] * k;
}

void showTime(int h, int m) {
  float buf[NUM_PIX][3] = {};
  addPix(buf, h % 12, HOUR_C, 1.0);
  // minute: blend between the two LEDs either side (each LED = 5 min)
  float p = m / 5.0f; int a = (int)p; float f = p - a;
  addPix(buf, a, MIN_C, 1.0f - f);
  addPix(buf, a + 1, MIN_C, f);
  for (int i = 0; i < NUM_PIX; i++)
    ring.setPixelColor(i, min(255, (int)buf[i][0]), min(255, (int)buf[i][1]), min(255, (int)buf[i][2]));
  ring.show();
}

void spinner(int step) {           // shown while waiting for Wi-Fi / NTP
  ring.clear();
  ring.setPixelColor(step % NUM_PIX, 0, 0, 80);
  ring.show();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_PIN, INPUT_PULLUP);
  ring.begin(); ring.setBrightness(BRIGHT);

  WiFi.begin("Wokwi-GUEST", "", 6);
  for (int s = 0; WiFi.status() != WL_CONNECTED; s++) { spinner(s); delay(100); }
  Serial.println("WiFi ok");

  configTime(TZ_OFFSET, 0, "pool.ntp.org");
  struct tm t;
  for (int s = 0; !getLocalTime(&t, 100); s++) spinner(s);
  Serial.println("NTP ok");
}

void loop() {
  if (digitalRead(BTN_PIN) == LOW) ffOffset++;

  struct tm t;
  getLocalTime(&t, 10);
  long mins = (t.tm_hour * 60L + t.tm_min + ffOffset) % 720;
  int h = mins / 60, m = mins % 60;
  showTime(h, m);

  static int lastM = -1;
  if (m != lastM) { Serial.printf("%2d:%02d\n", h == 0 ? 12 : h, m); lastM = m; }
  delay(40);
}
