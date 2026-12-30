// Ringwatch - simple Wi-Fi version
// Gets the time from the internet and shows it on a 12-LED ring.
//
// orange = hour
// purple = 5 minute mark
// blue   = extra minutes (0 to 4)
//
// Written with help from AI. It compiles but I have not tried it on the real watch yet.
//
// Copy secrets.example.h to secrets.h and put your Wi-Fi name and password in it.

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Adafruit_NeoPixel.h>
#include "secrets.h"

#define RING_PIN   6
#define RING_POWER 7    // MOSFET that turns the ring on
#define BUTTON_PIN 8    // button to GND, turns Wi-Fi back on
#define NUM_LEDS   12

// Which LED sits at 12 o'clock. Everything else is counted from this one.
// If the ring is soldered in rotated, just change this number (0 to 11).
int zeroLed = 0;

// Set to false if the LEDs on your ring count anticlockwise.
bool clockwise = true;    // not checked yet which way mine goes

int brightness = 40;                      // just a guess, check on the real ring
const int MAX_BRIGHTNESS = 80;            // keeps the current and heat low

const long TIME_ZONE = 5.5 * 3600;        // India is UTC +5:30
const unsigned long WIFI_ON_TIME = 5UL * 60 * 1000;   // Wi-Fi turns off after 5 min to save battery

Adafruit_NeoPixel ring(NUM_LEDS, RING_PIN, NEO_GRB + NEO_KHZ800);
WebServer server(80);
Preferences prefs;

int face[NUM_LEDS];                       // what each clock position shows
enum { OFF, ORANGE, PURPLE, BLUE };

bool wifiOn = false;
bool serverStarted = false;
unsigned long wifiStart = 0;

// ---------- clock face ----------

// keeps a position between 0 and 11
int wrap(int pos) {
  return (pos + 24) % 12;
}

// turns a clock position (0 = 12 o'clock, 3 = 3 o'clock) into the real LED number
int ledNumber(int pos) {
  if (clockwise) return wrap(zeroLed + pos);
  return wrap(zeroLed - pos);
}

// checks that the blue LEDs won't touch the hour LED on this side
// dir is 1 for clockwise, -1 for anticlockwise
bool sideIsFree(int fivePos, int hourPos, int extra, int dir) {
  for (int i = 1; i <= extra + 2; i++) {
    if (wrap(fivePos + dir * i) == hourPos) return false;
  }
  return true;
}

// checks if the blue LEDs would cover 12 o'clock
bool coversTwelve(int fivePos, int extra, int dir) {
  for (int i = 2; i <= extra + 1; i++) {
    if (wrap(fivePos + dir * i) == 0) return true;
  }
  return false;
}

// works out the colour of all 12 positions
void makeFace(int hour, int minute) {
  for (int i = 0; i < 12; i++) face[i] = OFF;

  int hourPos = hour % 12;
  int fivePos = minute / 5;
  int extra = minute % 5;

  // blue goes clockwise from purple, or the other way if that side is blocked
  bool rightFree = sideIsFree(fivePos, hourPos, extra, 1);
  bool leftFree = sideIsFree(fivePos, hourPos, extra, -1);
  int dir = 1;
  if (!rightFree && leftFree) dir = -1;
  if (rightFree && leftFree && coversTwelve(fivePos, extra, 1) && !coversTwelve(fivePos, extra, -1)) dir = -1;

  // start at 2 so there is one empty LED next to purple
  for (int i = 2; i <= extra + 1; i++) {
    face[wrap(fivePos + dir * i)] = BLUE;
  }
  face[fivePos] = PURPLE;
  face[hourPos] = ORANGE;                 // the hour always wins
}

void showFace() {
  ring.clear();
  ring.setBrightness(brightness);
  for (int pos = 0; pos < 12; pos++) {
    uint32_t color = 0;
    if (face[pos] == ORANGE) color = ring.Color(255, 80, 0);
    if (face[pos] == PURPLE) color = ring.Color(150, 0, 255);
    if (face[pos] == BLUE)   color = ring.Color(0, 40, 255);
    ring.setPixelColor(ledNumber(pos), color);
  }
  ring.show();
}

// blinks the 12 o'clock LED while we don't know the time yet
void showWaiting() {
  ring.clear();
  ring.setBrightness(brightness);
  if ((millis() / 500) % 2 == 0) ring.setPixelColor(ledNumber(0), ring.Color(0, 40, 255));
  ring.show();
}

bool timeIsSet() {
  return time(nullptr) > 1700000000;      // before the first sync the clock starts in 1970
}

// ---------- web api ----------
// AI helped with this part

// GET /time  ->  {"time":"09:17","zeroLed":0,"brightness":40}
void handleTime() {
  char text[80];
  if (timeIsSet()) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    snprintf(text, sizeof(text), "{\"time\":\"%02d:%02d\",\"zeroLed\":%d,\"brightness\":%d}",
             t.tm_hour, t.tm_min, zeroLed, brightness);
  } else {
    snprintf(text, sizeof(text), "{\"time\":null,\"zeroLed\":%d,\"brightness\":%d}", zeroLed, brightness);
  }
  server.send(200, "application/json", text);
}

// reads a whole number from the link, returns -1 if it is missing or not a number
int getNumber(const char* name) {
  String value = server.arg(name);
  if (value.length() == 0 || value.length() > 3) return -1;
  for (unsigned int i = 0; i < value.length(); i++) {
    if (!isDigit(value[i])) return -1;
  }
  return value.toInt();
}

// GET /zero?led=3  ->  makes LED 3 the 12 o'clock one, and remembers it
void handleZero() {
  int led = getNumber("led");
  if (led < 0 || led > 11) {
    server.send(400, "text/plain", "led must be 0 to 11");
    return;
  }
  zeroLed = led;
  prefs.putInt("zeroLed", zeroLed);
  handleTime();
}

// GET /brightness?value=40
void handleBrightness() {
  int value = getNumber("value");
  if (value < 1 || value > MAX_BRIGHTNESS) {
    server.send(400, "text/plain", "value must be 1 to " + String(MAX_BRIGHTNESS));
    return;
  }
  brightness = value;
  prefs.putInt("brightness", brightness);
  handleTime();
}

// ---------- Wi-Fi ----------
// Wi-Fi setup written and debugged with AI
// TODO: check what happens if the Wi-Fi drops halfway

void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(TIME_ZONE, 0, "pool.ntp.org");
  wifiOn = true;
  wifiStart = millis();
}

void stopWifi() {
  if (serverStarted) server.stop();
  serverStarted = false;
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiOn = false;
  Serial.println("Wi-Fi off");
}

// ---------- main ----------

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RING_POWER, OUTPUT);
  digitalWrite(RING_POWER, HIGH);         // ring on

  prefs.begin("ringwatch");
  zeroLed = prefs.getInt("zeroLed", zeroLed);
  brightness = prefs.getInt("brightness", brightness);

  ring.begin();
  server.on("/time", handleTime);
  server.on("/zero", handleZero);
  server.on("/brightness", handleBrightness);
  startWifi();
}

void loop() {
  if (wifiOn && !serverStarted && WiFi.status() == WL_CONNECTED) {
    server.begin();
    serverStarted = true;
    Serial.print("Open http://");
    Serial.print(WiFi.localIP());
    Serial.println("/time");
  }
  if (serverStarted) server.handleClient();

  // turn Wi-Fi off after 5 minutes, but only once we have the time
  // TODO: check how much battery this really saves
  if (wifiOn && timeIsSet() && millis() - wifiStart > WIFI_ON_TIME) stopWifi();
  if (!wifiOn && digitalRead(BUTTON_PIN) == LOW) startWifi();

  if (timeIsSet()) {
    time_t now = time(nullptr);
    struct tm t;
    localtime_r(&now, &t);
    makeFace(t.tm_hour, t.tm_min);
    showFace();
  } else {
    showWaiting();
  }
  delay(20);
}
