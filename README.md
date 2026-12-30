# Ringwatch

A watch I'm making that shows the time with a ring of 12 LEDs. The middle is just a hole.

![Ringwatch](docs/preview.png)

- orange = hour
- purple = 5 min mark
- blue = extra minutes

So 9:17 is orange on 9, purple on 3 and 2 blue ones for the extra 2 min.

Not printed yet, so a lot of this is still to be checked.

## What I used

ESP32-S3 SuperMini, WS2812 12-LED ring, small LiPo, 4 touch pads, 1 button. Case is white SLS nylon, 3D printed. Strap is bought.

- [circuit](docs/circuit.png)
- print file: `cad/ringwatch_case.stl`, all 4 case parts in one file, for white SLS nylon
- STEP files in `cad/` too, one per case part plus all in one, if you want to check the fit or change something
- case model source in `cad/model-source/`, the case is scripted CAD and the STEP and STL were exported from it

## Code

`firmware/simple_wifi` is the easy one, it gets the time from Wi-Fi.

1. copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password
2. run `pio run -t upload` in that folder
3. open the IP it prints in the serial monitor

`/time` shows the time, `/brightness?value=40` changes brightness.

If your ring is rotated, change `zeroLed` in the code or open `/zero?led=3`. That LED becomes 12 o'clock.

`firmware/ringwatch` is the bigger one with touch, Bluetooth and sleep. Build it from the repo root:

```
pio run -e supermini -t upload
pio device monitor
```

`supermini` is the watch board. There are also `esp32` and `esp32s3` desk builds in the same `platformio.ini`.

Two things to know:

- Bluetooth time sync has no pairing or password yet. Anyone nearby can set the time. Fine on my desk, not finished.
- The slide switch sits between the battery and the board, so switch off also disconnects the charger. It only charges with the switch on.
- The Wi-Fi code never sleeps. Wi-Fi turns off after 5 min but the chip stays awake and redraws the face, so on the 250 mAh cell expect hours, not days. Not measured yet. The bigger firmware deep sleeps between minutes, that is the one meant for wearing.

## Parts

Prices from Dec 2026, mostly Amazon.

| Part | Price |
|---|---|
| [12-LED ring, 50 mm](https://www.amazon.in/xcluma-WS2812-12-Bit-outer-inner/dp/B0974Y8NMR) | ₹167 |
| [ESP32-S3 SuperMini](https://www.amazon.in/RoboThings-ESP32-S3-Supermini-Bluetooth-Electronics/dp/B0HP87CTH8) | ₹599 |
| [LiPo 502030 250 mAh](https://www.amazon.in/KP-502030-Rechargeable-Battery-Bluetooth/dp/B09Q65HB5J) | ₹330 |
| [AO3400 MOSFET, 3 pcs](https://www.amazon.in/AO3400-N-Channel-MOSFET-SMD-SOT-23-Package/dp/B09P1NZX65) | ₹74 |
| [Slide switch SS12D00, 5 pcs](https://www.amazon.in/slide-switch-3-pin/s?k=slide+switch+3+pin) | ₹56 |
| [Button 3 x 6 x 5 mm, 10 pcs](https://www.amazon.in/smd-tactile-push-button-switch/s?k=smd+tactile+push+button+switch) | ₹399 |
| [Fuse 200 mA resettable, 10 pcs](https://www.amazon.in/pptc-fuse/s?k=pptc+fuse) | ₹249 |
| [Resistor kit](https://www.amazon.in/Kinds-Value-Resistor-Assortment-electronic/dp/B08WKJPY5M) (need 100, 330, 100k) | ₹235 |
| [Copper tape 20 mm](https://www.amazon.in/HASTHIP%C2%AE-Wrapping-Ainsulating-Self-Adhesive-Conductive/dp/B0DW8KVY5X) | ₹519 |
| [Kapton tape](https://www.amazon.in/Aadvay-Enterprises-Polyamide-Resistant-Temperature/dp/B0968LHV6W) | ₹194 |
| [Alpine loop strap](https://www.amazon.in/Matrix-Accessorize-Alpine-Adjustable-Replacement/dp/B0HLW4RZZY) | ₹349 |
| [M2 x 8 countersunk Allen screws, 10 pcs](https://onlyscrews.in/products/m2-x-8mm-hex-allen-csk-high-tensile10-9-black-oxide-screw-dia-2mm-length-8mm) (need 6) | ₹40 |
| [47 µF capacitor](https://www.lioncircuits.com/parts/1210X476K100CT) | ₹124 |
| [30 AWG wire](https://robu.in/product-category/wires-and-cables/silicone-wires/) | ₹137 |
| [Case print, white SLS nylon, 3Ding quote](https://3ding.in/print/) | ₹2,360 |
| **Total** | **₹5,832** |

Case print is a real quote from [3Ding](https://3ding.in/print/) on 30 Dec 2026 (ref 3DPS-573449568): part ₹1,304, SLS minimum order ₹2,000, plus 18% GST ₹360, shipping free, total ₹2,360. Ships in 4 to 5 days. Delivery is included for the print, extra for the other parts. Same list as a spreadsheet in `BOM.csv`.

## Putting it together

Not done yet, this is the order I plan to follow. Steps marked untested have not been tried on real parts.

1. Desk test first, no battery: wire the ring, board and button on USB power, run the Wi-Fi code, check the face lights up. (untested)
2. Set `zeroLed` so 12 o'clock is at the top of the ring. (untested)
3. Add the 200 mA fuse in the ring's power wire and check it trips. (untested, still on the to-do list)
4. Check the USB voltage sense and ring-off-while-charging behaviour. (untested)
5. Check that charging really stops when the cell is full. (untested)
6. Measure every real part against the case before ordering the print. (untested)
7. Order the case print, white SLS nylon, `cad/ringwatch_case.stl` is all 4 parts in one file.
8. Solder the small parts: MOSFET, resistors, capacitor, fuse, switch, button, then the ring and touch pads (copper tape), following `docs/circuit.png`. (untested)
9. Fit board, ring and battery in the case, close the lids with the 6 M2 x 8 screws, attach the strap. (untested)
10. Get someone who knows LiPo batteries to look at it before wearing it.

## Careful

This is a LiPo battery on your wrist, and some problems are not fixed yet:

- Nothing limits the ring's current yet. The fuse is still a to-do. A fault could make it hot enough to burn.
- Charging may not stop by itself. Stay with it, unplug after 3 hours, never charge it overnight or on your wrist.
- It is not sweatproof or waterproof.
- Don't squeeze it or sit on it.

## Not checked yet

- the Wi-Fi code on the real watch (it does compile)
- battery life and charging
- if touch works through the case
- if the light looks good through the case
- if all the parts really fit

## To do

- [ ] add a small fuse for the ring
- [ ] turn the ring off while charging
- [ ] make a PETG version (this file is only for nylon)
- [ ] print the case
- [ ] put it all together

## Credits

Claude helped a lot with the 3D model, and with the circuit and the Wi-Fi code. A friend helped too.
