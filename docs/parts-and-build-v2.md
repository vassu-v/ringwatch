# Ringwatch build notes

Circuit: `circuit-v2.svg` / `.pdf`.

Parts and prices: `bom.md`. Planned circuit changes: `plan.md`.

## Tools

- Fine-tip temperature-controlled soldering iron, 0.5 mm solder, flux, tweezers
- Multimeter (needed for the polarity and short checks)
- Calipers: measure your actual parts before printing
- A print service (below), hot glue or neutral-cure silicone for strain relief

## Order of work

1. Measure ring, board, cell and switches with calipers. Correct the model's sizes if they differ.
2. Bench-test board + ring + pads on USB, no battery. `py -3.10 -m platformio run -e supermini -t upload`
3. Solder the MOSFET and resistors, insulate with Kapton, test again.
4. Order all four case parts as one white nylon print (below), only after step 1. Paint them before fitting anything.
5. Fit pads and ring, route touch wires on the opposite side from the ring wires.
6. Meter check: no short between VBAT and GND, before applying any power. Check the BOOST jumper is open. Solder the cell last, one wire at a time, by metered polarity and not wire colour.
   First charge: meter in series with cell +, on the 10 A range. About 0.10 A is right. Above 0.12 A, unplug and do not use that board.
7. Close the lids only after a full charge that you watched.

## Things that will bite you

- **Battery life:** WS2812 LEDs use about 0.6 mA each even when dark, about 7 mA for the ring. Always-on from 250 mAh is roughly a day. Turning the ring off between touches is what gives long standby. The current firmware keeps it on.
- **Low battery:** some of these LEDs want 3.5-3.7 V, so blue and purple may fade or shift before the cell is empty.
- **LED current:** all 12 LEDs at full white can draw about 700 mA, far above what this cell should give. The firmware lights only a few; do not add a full-white mode.
- **Touch:** keep foil pads 8-15 mm across, plastic over them under 3 mm, no air gap, and about 4 mm from LED wires. Aluminium foil does not take solder: use copper tape, or clamp the wire.
- **Touch wake:** only the 12 o'clock pad can wake the S3 from deep sleep. The button always can.
- **Antenna:** no foil, battery or screws over the board's antenna end.
- **Battery safety:** leave the cell room to swell, no screw tips or sharp edges in its bay, never glue it hard, and charge off your wrist. Stop using it if it swells or gets hot.
- **Every charge:** switch on, stay nearby, unplug after about 3 hours, never overnight. The lit ring can stop the charger from ever finishing.
- **Uploading code:** slide the battery switch off first.
- **Water and sweat:** not waterproof or sweatproof. Take it off for exercise. If it gets wet, switch it off, open it and dry it. Never charge it damp.
- **Squeezing:** do not squeeze the two sides together, sit on it or crush it in a bag. The estimate meets its safety margin only up to about 3.8 kg per side. Stop wearing it if the case cracks.

## 3D print services

Ask for SLS or MJF nylon (PA12): strong, no support marks inside. Do not use resin: it is more brittle where the strap clamps.

| Service | What its site says |
|---|---|
| [IamRapid](https://iamrapid.com/instant-quotation/) | instant quote, from ₹99 per part, SLS and MJF nylon |
| [3Ding](https://3ding.in/print/) | instant quote, minimum ₹2,000 per file for SLS/MJF, ₹1,000 for resin, before GST |
| [Makenica](https://makenica.com/) | SLS, MJF and FDM, delivers across India, minimum not found |

There is no test piece, so measure the real parts first.

## Print files (`cad/print-clean`)

| File | What it is |
|---|---|
| `ringwatch_all_in_one` | all four parts laid out together, about one order |
| `body`, `face`, `lid_battery`, `lid_esp32` | the same four parts separately, if the shop prefers that |

Print all of them in **white SLS nylon (PA12)**, bead-blasted, no dye, STL in millimetres, at 100% scale. White matters: the LEDs shine through the face. MJF nylon is usually grey, so use it only if the shop confirms it is white.

Do not use PLA: it softens in a hot car, and this shape was not designed for a filament printer (thin walls, closed bends that would trap supports).

Finish: sand lightly with 400 grit, paint only the thorns, hour marks and ring orange, and leave the white face over the LEDs bare. Keep paint off the skin side, screw holes, strap slots and anywhere parts slide together.

### Measure these before ordering. Past these limits, the part will not fit

| Part | Limit |
|---|---|
| LED ring | outside 50.5 mm or less, inside 34.5 mm or more, total thickness 3.8 mm or less |
| ESP32 board | 24 x 18.6 mm or less, USB socket 3.5 mm tall or less |
| Battery | 32.5 x 21 x 5.7 mm or less |
| Strap | metal end 36 mm or shorter, fabric 28 mm or narrower at the connector |

The slide switch, button and lids have only 0.1-0.2 mm to spare in the model, so expect some light sanding.


Have someone qualified check the design before it is used.
