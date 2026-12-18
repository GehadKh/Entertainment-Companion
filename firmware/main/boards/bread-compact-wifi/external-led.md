# Voice-controlled LED on GPIO 18

Unplug power before wiring. On the [ESP32-S3-DevKitC-1](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp-dev-kits-en-master-esp32s3.pdf#page=10) with USB at the
bottom, look for **18** between **17** and **8** on the left header.
Use a standard [two-leg indicator LED](https://learn.adafruit.com/all-about-leds/what-are-leds-used-for?view=all) and a 220 Ω series resistor.

```text
GPIO 18 ──[ 220 Ω ]── long leg (+) LED short leg (−) ── GND
```

Put the LED legs in separate breadboard rows. The resistor can go on
either side of the LED. The ESP32 drives the LED directly, so no jumper
to 3V3 or 5V is needed. Red is a good first test. Some blue LEDs need
nearly the full 3.3 V and may look dim. [Adafruit explains how to choose the resistor.](https://learn.adafruit.com/getting-to-know-the-555/voltage-dividers)

Wake XiaoZhi and try the following requests. The assistant needs access
to the device's MCP tools. The ESP32 handles each flash locally.

| Say | Result |
| --- | --- |
| “Turn on the LED.” | Steady light, cancelling any blink |
| “Blink the LED five times.” | Five flashes, then off |
| “Keep blinking the LED once per second.” | Repeats until a new command or restart |
| “Is the LED blinking?” | Reports the commanded state |
| “Stop blinking.” or “Turn off the LED.” | Off |

`self.lamp.blink` accepts a `count` of 1–100 flashes (default 3) or 0 for
continuous blinking. Each on and off phase lasts `interval_ms` milliseconds
(200–5000, default 500). The LED starts off at boot. The built-in status
LED, Action button and game pins are independent.
