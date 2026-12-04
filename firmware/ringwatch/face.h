// Ringwatch face rules (12 LEDs, LED 0 = 12 o'clock, counting clockwise).
//
//   Orange = hour            (LED h % 12)
//   Purple = 5-minute mark   (LED m / 5)
//   Blue   = extra minutes   (m % 5 LEDs, 0-4)
//
// Rules:
//   1. Hour and 5-minute mark on the same LED -> only orange is shown there.
//   2. Blue LEDs start on the LED just after purple (clockwise).
//      If that run would touch the hour LED, they go the other way
//      (counter-clockwise, just before purple). On 12 LEDs one side is always free.
#pragma once
#include <stdint.h>

#define FACE_N 12

enum FaceColor : uint8_t { OFF = 0, ORANGE, PURPLE, BLUE };

// Fills out[12] with which colour each LED shows. h = 0-23, m = 0-59.
inline void faceFrame(int h, int m, FaceColor out[FACE_N]) {
  for (int i = 0; i < FACE_N; i++) out[i] = OFF;
  const int hourLed = h % FACE_N;
  const int minLed  = m / 5;
  const int extra   = m % 5;

  if (extra) {
    int dir = 1;                                   // clockwise first
    for (int k = 1; k <= extra; k++)
      if ((minLed + k) % FACE_N == hourLed) dir = -1;
    for (int k = 1; k <= extra; k++)
      out[(minLed + dir * k + FACE_N) % FACE_N] = BLUE;
  }
  out[minLed]  = PURPLE;
  out[hourLed] = ORANGE;                           // orange wins rule 1
}
