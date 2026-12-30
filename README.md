# Ringwatch

A watch that shows the time on a ring of 12 LEDs, with a hole through the middle.

![Ringwatch](docs/preview.png)

- Orange LED: hour
- Purple LED: 5 minute mark
- Blue LEDs: extra minutes

It uses an ESP32-S3 SuperMini, a small LiPo battery, four touch pads and a 3D printed case.

**This is still a design. The case has not been printed or worn yet.**

## Files

- `docs/bom.md`: parts and prices
- `docs/circuit-v2.png`: circuit
- `docs/plan.md`: what we want to change next
- `docs/parts-and-build-v2.md`: build notes and size limits
- `cad/print-clean/`: case files to print
- `firmware/simple_wifi/`: simple code, time over Wi-Fi
- `firmware/ringwatch/`: full code with touch, Bluetooth and sleep
- `sim/face.html`: try the clock face in a browser
- `milestones/`: saved versions

## Careful

This is a LiPo battery on your wrist, and some problems are not fixed yet:

- Nothing limits the ring's current. A fault could make it hot enough to burn.
- Charging may not stop by itself. Stay with it, unplug after 3 hours, never charge it overnight or on your wrist.
- It is not sweatproof or waterproof.
- Don't squeeze it or sit on it.

Fixes are in `docs/plan.md`. Ask someone who knows LiPo batteries to check yours before you wear it.
