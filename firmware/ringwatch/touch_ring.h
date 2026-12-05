// 4 capacitive touch pads around the ring, in clockwise order: 12, 3, 6, 9 o'clock.
// Finger moves to the next pad clockwise -> TE_CW, to the next pad anticlockwise -> TE_CCW.
// Any new touch that isn't a rotation step -> TE_TAP.
//
// Works on ESP32 (reading drops when touched) and ESP32-S3 (reading rises when touched):
// a pad counts as touched when its reading moves TOUCH_SENS (default 20%) away from
// its idle value, in either direction. Idle values are measured at boot, so don't
// touch the pads while the board starts. Serial command "d" prints live readings.
#pragma once
#include <Arduino.h>
#include <math.h>

#ifndef TOUCH_SENS
#define TOUCH_SENS 0.20f
#endif
#ifndef ROTATE_MS
#define ROTATE_MS 700       // max gap between two pads to count as one rotation step
#endif

#define PAD_COUNT 4
static const uint8_t PAD_PINS[PAD_COUNT] = { TOUCH_PINS };   // TOUCH_PINS set in ringwatch.ino

enum TouchEvent : uint8_t { TE_NONE, TE_TAP, TE_CW, TE_CCW };

struct Pad { float base; uint32_t raw; uint8_t hits; bool down; };
static Pad pads[PAD_COUNT];
static int lastPad = -1;
static uint32_t lastPadMs = 0;

// Idle readings are measured once at power-up and kept through deep sleep, because after a
// touch wake-up the finger is still on a pad and a fresh measurement would be wrong.
RTC_DATA_ATTR static float padIdle[PAD_COUNT];

static void touchBegin(bool measure) {
#ifdef RW_SIM
  for (int i = 0; i < PAD_COUNT; i++) { pinMode(PAD_PINS[i], INPUT_PULLUP); pads[i] = { 1, 0, 0, false }; }
  return;
#endif
  for (int i = 0; i < PAD_COUNT; i++) {
    if (measure || padIdle[i] <= 0) {
      float sum = 0;
      for (int k = 0; k < 16; k++) { sum += touchRead(PAD_PINS[i]); delay(5); }
      padIdle[i] = sum / 16;
    }
    pads[i].base = padIdle[i];
    pads[i].raw = (uint32_t)pads[i].base;
    pads[i].hits = 0;
    pads[i].down = false;
  }
}

// Lets a touch wake the chip from deep sleep. ESP32: any pad. ESP32-S3: only one pad can
// wake it (a chip limit), so the 12 o'clock pad does; the button wakes it on both.
static void touchArmWake() {
#ifndef RW_SIM
  for (int i = 0; i < PAD_COUNT; i++) {
    const float base = pads[i].base > 0 ? pads[i].base : padIdle[i];
#if CONFIG_IDF_TARGET_ESP32S3
    touchSleepWakeUpEnable(PAD_PINS[i], (touch_value_t)(base * (1 + TOUCH_SENS)));   // reading rises
    break;
#else
    touchSleepWakeUpEnable(PAD_PINS[i], (touch_value_t)(base * (1 - TOUCH_SENS)));   // reading drops
#endif
  }
#endif
}

// Call every ~20 ms. Returns at most one TouchEvent per call. (Returned as uint8_t so the
// Arduino IDE's auto-generated declarations work even when this is pasted into the .ino.)
static uint8_t touchPoll() {
  uint8_t ev = TE_NONE;
  const uint32_t now = millis();
  for (int i = 0; i < PAD_COUNT; i++) {
    Pad &p = pads[i];
#ifdef RW_SIM                               // simulator: a push button stands in for each pad
    const bool active = digitalRead(PAD_PINS[i]) == LOW;
    p.raw = active;
#else
    p.raw = touchRead(PAD_PINS[i]);
    const bool active = p.base > 0 && fabsf(((float)p.raw - p.base) / p.base) > TOUCH_SENS;
#endif
    if (active) { if (p.hits < 3) p.hits++; }
    else { p.hits = 0; p.base += ((float)p.raw - p.base) * 0.01f; }   // follow slow drift

    const bool down = p.hits >= 2;              // 2 readings in a row = a real touch
    if (down && !p.down) {                      // finger just arrived on pad i
      if (lastPad >= 0 && i != lastPad && now - lastPadMs < ROTATE_MS) {
        const int step = (i - lastPad + PAD_COUNT) % PAD_COUNT;
        if (step == 1) ev = TE_CW;
        else if (step == PAD_COUNT - 1) ev = TE_CCW;
      }
      if (ev == TE_NONE) ev = TE_TAP;
      lastPad = i;
    }
    if (down && i == lastPad) lastPadMs = now;  // resting on a pad keeps the rotation going
    p.down = down;
  }
  return ev;
}

static void touchPrintDebug() {
  for (int i = 0; i < PAD_COUNT; i++)
    Serial.printf("pad%d(GPIO%d) %5u / idle %5u %s   ", i, PAD_PINS[i], (unsigned)pads[i].raw,
                  (unsigned)pads[i].base, pads[i].down ? "TOUCH" : "     ");
  Serial.println();
}
