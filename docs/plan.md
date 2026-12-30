# Proposed plan

The circuit drawing (`circuit-v2.png`) is what we have now. These are the changes we want next. None are built or tested.

## Circuit changes

| Change | Why |
|---|---|
| 200 mA resettable fuse in the ring's red wire, right at B+ | If the code or a wire fails, all LEDs could go full white and pull 700 mA. That could burn skin |
| Keep the MOSFET on GPIO 7 | Lets the ESP32 turn the ring off |
| Two 100k resistors from the 5V pin to GND, middle to GPIO 9 | Tells us when USB is plugged in |
| Turn the ring off while charging | The ring's own current can stop the charger from finishing |
| Coat the soldered parts, plug the USB port when worn | Sweat |

USB check: about 2.5 V on GPIO 9 means USB, 2.1 V or less means battery. Measure the 5V pin on your board first, clones differ.

When the ring is off, set GPIO 6 to input so no current leaks in through the data wire.

## Order

1. Test the ring, board and simple Wi-Fi code on a desk, on USB, no battery.
2. Set `zeroLed` so 12 o'clock is at the top.
3. Add the fuse and check it trips.
4. Add the USB check and the ring off code.
5. Check that charging really stops.
6. Measure every part, then order the case.
7. Get someone who knows LiPo batteries to look at it before wearing it.
