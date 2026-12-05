# Desk setup (v1: time + touch + Bluetooth sync)

## Wiring

| Part | ESP32 DevKit (testing now) | ESP32-S3 DevKit (the watch) |
|---|---|---|
| Ring DIN | GPIO 18 | GPIO 16 |
| Ring VCC / GND | 5V (VIN) / GND | 5V / GND |
| Touch pad at 12 o'clock | GPIO 32 | GPIO 4 |
| Touch pad at 3 o'clock | GPIO 33 | GPIO 5 |
| Touch pad at 6 o'clock | GPIO 27 | GPIO 6 |
| Touch pad at 9 o'clock | GPIO 14 | GPIO 7 |
| Button | BOOT button on the board (GPIO 0), nothing to wire | same |

ESP32-C3 and C6 have no touch pins; the sketch refuses to build for them.

**Touch pads for the desk:** a jumper wire into each pin, ending in a small square of
aluminium foil or copper tape (about 1 cm) taped around the ring at 12, 3, 6 and 9.
Keep the four wires apart and short. Later, test the same pads under the clear cover
you plan to use, since a cover makes the change in reading smaller.

## PlatformIO (already on this PC, compiles both boards)

From the `ringwatch` folder:

```
py -3.10 -m platformio run                      # build ESP32 + ESP32-S3
py -3.10 -m platformio run -e esp32 -t upload   # upload to the ESP32 dev board
py -3.10 -m platformio device monitor           # serial monitor (type  t 9:17  then Enter)
```

`platformio.ini` points at `firmware/ringwatch`, so PlatformIO and the Arduino IDE build the
same files. Bluetooth partition layout and the NeoPixel library are set there already.

## Arduino IDE (alternative)

1. Boards Manager: install **esp32 by Espressif**.
2. Library Manager: install **Adafruit NeoPixel**.
3. Board: *ESP32 Dev Module* (or *ESP32S3 Dev Module*).
4. Tools → Partition Scheme → **Huge APP (3MB No OTA)**. Bluetooth makes the sketch too big
   for the default layout.
5. Open `firmware/ringwatch/ringwatch.ino`, upload, open Serial Monitor at 115200, line ending "Newline".
6. Don't touch the pads while it boots: it measures their idle readings then.

## Using it

The face is **always on, dim**. Between touches the chip is in deep sleep and wakes once a
minute for a moment to redraw it. A touch or button press wakes it fully: bright face for 8 s,
then dim but awake for 20 s in total (time for a Bluetooth sync), then deep sleep again.
It stays awake while a phone is connected or in set-time mode. `DIM_BRIGHT` in
`ringwatch.ino` sets the always-on level (tune it on the real ring).

On the ESP32-S3 only the 12 o'clock pad can wake it from deep sleep (a chip limit); the
button always can. On the ESP32 dev board any pad can.

**SuperMini wiring:** see `wiring-supermini.svg`. Build with `py -3.10 -m platformio run -e supermini`.

Wokwi can't simulate deep sleep (it restarts the chip instead), so test sleep on a real board.

| Do | Result |
|---|---|
| Touch any pad, or press BOOT | bright face for 8 s, awake 20 s |
| Slide finger 12 → 3 → 6 … while showing | brightness up (anticlockwise: down) |
| Hold BOOT 1.5 s | set-time mode, face blinks; rotate = ±1 min (fast = ±5); press BOOT to finish |
| Bluetooth sync | ring flashes green, time shows |
| Serial `t 9:17` | sets the time |
| Serial `d` | prints live touch readings (to tune `TOUCH_SENS`) |

If touches are missed or fire by themselves, send `d`, watch the readings while touching,
and change `TOUCH_SENS` (default 0.20 = 20 % change) at the top of `touch_ring.h`.

## Bluetooth sync

The watch shows up as **Ringwatch**.

- **From the laptop (one tap):** in the `tools` folder run `python -m http.server 8000`,
  open `http://localhost:8000/sync.html` in Chrome or Edge, press the button, pick Ringwatch.
  Sends UTC time and your timezone.
- **From the phone, by hand:** free **nRF Connect** app → connect to Ringwatch → the service
  starting `8f1d0000` → its characteristic → write text such as `9:17`. Reading the same
  characteristic shows the watch's time.
- **From the phone, one tap:** the same `sync.html` page works in Chrome on Android, but it must
  be served over https (e.g. GitHub Pages). Not set up yet.

No pairing or security yet: anyone nearby could set the time. Fine for the desk build.
