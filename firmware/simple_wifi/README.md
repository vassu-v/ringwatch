# Simple Wi-Fi version

Gets the time over Wi-Fi and shows it on the ring. Not tried on a real board yet. No touch, no Bluetooth, no sleep, so use it for desk testing. It will drain the watch battery in a few hours.

1. Copy `secrets.example.h` to `secrets.h` and put your Wi-Fi in it. Use 2.4 GHz.
2. Run `pio run -t upload` in this folder.
3. Open the serial monitor to get the watch's address.

| Link | Does |
|---|---|
| `/time` | shows the time and settings |
| `/zero?led=3` | makes LED 3 the 12 o'clock LED, and remembers it |
| `/brightness?value=40` | 1 to 80 |

If the 12 o'clock LED blinks, it is still getting the time. Wi-Fi turns off after 5 minutes. Press the button to turn it back on.

If the ring counts the wrong way, set `clockwise` to `false` in the code.

There is no password on these links, so only use it on your own Wi-Fi.
