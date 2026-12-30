# Ringwatch

A watch I'm making that shows the time with a ring of 12 LEDs. The middle is just a hole.

![Ringwatch](docs/preview.png)

- orange = hour
- purple = 5 min mark
- blue = extra minutes

So 9:17 is orange on 9, purple on 3 and 2 blue ones for the extra 2 min.

Not printed yet, still ordering parts. Battery and charging are not tested yet either.

## What I used

ESP32-S3 SuperMini, WS2812 12 LED ring, small LiPo, 4 touch pads, 1 button. Case is 3D printed. Strap is bought.

- [parts and prices](docs/parts.md)
- [circuit](docs/circuit.png)
- case files are in `cad/case`

## Code

`firmware/simple_wifi` is the easy one, it gets the time from Wi-Fi.

1. copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password
2. run `pio run -t upload` in that folder
3. open the IP it prints in the serial monitor

`/time` shows the time, `/brightness?value=40` changes brightness.

If your ring is rotated, change `zeroLed` in the code or open `/zero?led=3`. That LED becomes 12 o'clock.

`firmware/ringwatch` is the bigger one with touch, Bluetooth and sleep.

`sim/face.html` shows the face in a browser.

## To do

- [ ] add a small fuse for the ring
- [ ] turn the ring off while charging
- [ ] print the case
- [ ] put it all together

## Credits

Claude helped a lot with designing the 3D model. A friend helped too.
