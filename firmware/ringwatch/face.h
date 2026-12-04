// Ringwatch face rules (12 LEDs, LED 0 = 12 o'clock, counting clockwise).
//
//   Orange = hour            (LED h % 12)
//   Purple = 5-minute mark   (LED m / 5)
//   Blue   = extra minutes   (m % 5 LEDs, 0-4)
//
// Rules:
//   1. Hour and 5-minute mark on the same LED -> only orange is shown there.
//   2. Blue LEDs sit in one run with one empty LED between them and purple:
//        P . b b
//   3. There is also at least one empty LED between the blue run and orange.
//   4. Clockwise side first. Use the counter-clockwise side if the clockwise side
//      breaks rule 3, or if it would put blue on LED 0 (12 o'clock) and the other
//      side would not.
//   5. With 4 extra minutes and the hour exactly opposite purple, no side fits
//      rule 3 (it would need 13 LEDs). Then blue goes clockwise and touches orange.
#pragma once
#include <stdint.h>

#define FACE_N 12

enum FaceColor : uint8_t { OFF = 0, ORANGE, PURPLE, BLUE };

inline int faceWrap(int i) { return ((i % FACE_N) + FACE_N) % FACE_N; }

// Can the blue run go on this side (dir = +1 clockwise, -1 counter-clockwise)?
// Checks the gap LED, the run itself and the LED just past the run for the hour LED.
inline bool faceSideFits(int minLed, int hourLed, int extra, int dir) {
  for (int k = 1; k <= extra + 2; k++)
    if (faceWrap(minLed + dir * k) == hourLed) return false;
  return true;
}

inline bool faceSideUsesTwelve(int minLed, int extra, int dir) {
  for (int k = 2; k <= extra + 1; k++)
    if (faceWrap(minLed + dir * k) == 0) return true;
  return false;
}

// Fills out[12] with which colour each LED shows. h = 0-23, m = 0-59.
inline void faceFrame(int h, int m, FaceColor out[FACE_N]) {
  for (int i = 0; i < FACE_N; i++) out[i] = OFF;
  const int hourLed = h % FACE_N;
  const int minLed  = m / 5;
  const int extra   = m % 5;

  if (extra) {
    const bool cw  = faceSideFits(minLed, hourLed, extra, +1);
    const bool ccw = faceSideFits(minLed, hourLed, extra, -1);
    // Neither side fits only with 4 extra minutes and the hour exactly opposite purple
    // (12 of 720 times): then blue goes clockwise and touches orange.
    int dir = (cw || !ccw) ? +1 : -1;
    if (cw && ccw && faceSideUsesTwelve(minLed, extra, +1) && !faceSideUsesTwelve(minLed, extra, -1))
      dir = -1;
    for (int k = 2; k <= extra + 1; k++)          // k = 1 is the empty gap LED
      out[faceWrap(minLed + dir * k)] = BLUE;
  }
  out[minLed]  = PURPLE;
  out[hourLed] = ORANGE;                           // orange wins rule 1
}
