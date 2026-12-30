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

## Code

`firmware/simple_wifi` is the easy one, it gets the time from Wi-Fi.

1. copy `secrets.example.h` to `secrets.h` and put your Wi-Fi name and password
2. run `pio run -t upload` in that folder
3. open the IP it prints in the serial monitor

`/time` shows the time, `/brightness?value=40` changes brightness.

If your ring is rotated, change `zeroLed` in the code or open `/zero?led=3`. That LED becomes 12 o'clock.

`firmware/ringwatch` is the bigger one with touch, Bluetooth and sleep.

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
| Case print, white SLS nylon | ₹920 to ₹2,360 |
| **Total** | **₹4,392 to ₹5,832** |

Print price is my estimate, not a real quote yet. Delivery is extra.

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
