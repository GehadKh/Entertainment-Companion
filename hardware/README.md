# Hardware Documentation

## 1. Hardware Components

| Component | Specification |
|---|---|
| Microcontroller | ESP32-S3-N16R8 (44-pin) |
| Microphone | INMP441 I2S |
| Amplifier | MAX98357A I2S |
| Display | SSD1306 OLED 0.96 inch |
| Speaker | 1W, 8 Ohm |
| Push Buttons | 5 tactile push buttons |
| LED | Blue LED |
| Resistor | 220 Ohm |
| Breadboard | Prototyping breadboard |
| Jumper Wires | Hardware connections |
| Power Supply | USB 5V |

## 2. Wiring Diagram

![Hardware Wiring Diagram](Entertainment_Companion_Wiring.png)

### Diagram Files

- [PNG Version](Entertainment_Companion_Wiring.png)
- [SVG Version](Entertainment_Companion_Wiring.svg)
- [Editable Draw.io Version](Entertainment%20Companion.drawio)

## 3. GPIO Pin Mapping

### INMP441 Microphone (I2S)

| Microphone Pin | ESP32-S3 Connection |
|---|---|
| WS | GPIO 4 |
| SCK | GPIO 5 |
| SD | GPIO 6 |
| VDD | 3.3V |
| GND | GND |
| L/R | GND |

### MAX98357A Amplifier (I2S)

| Amplifier Pin | Connection |
|---|---|
| DIN | GPIO 7 |
| BCLK | GPIO 15 |
| LRC | GPIO 16 |
| VIN | 3.3V |
| GND | GND |
| GAIN | GND |
| SD | Not Connected |
| SPK+ | Speaker Positive |
| SPK- | Speaker Negative |

### SSD1306 OLED Display (I2C)

| Display Pin | ESP32-S3 Connection |
|---|---|
| SDA | GPIO 8 |
| SCL | GPIO 9 |
| VCC | 3.3V |
| GND | GND |

### Game Control Buttons

| Button | GPIO | Other Terminal |
|---|---|---|
| UP | GPIO 10 | GND |
| DOWN | GPIO 11 | GND |
| LEFT | GPIO 12 | GND |
| RIGHT | GPIO 13 | GND |
| ACTION | GPIO 14 | GND |

The five push buttons provide physical controls for the interactive mini-games.

### LED Circuit

| Component | Connection |
|---|---|
| GPIO 18 | 220 Ohm resistor |
| Resistor | LED Anode (+) |
| LED Cathode (-) | GND |

Connection sequence:

GPIO 18 → 220 Ohm Resistor → LED (+) → LED (-) → GND

The resistor limits the current to protect the LED and GPIO pin.

## 4. Communication Protocols

- I2S: Digital audio communication with the microphone and amplifier.
- I2C: Communication with the OLED display.
- GPIO: Digital input from buttons and output to the LED.
- Wi-Fi: Communication with the XiaoZhi AI service.

## 5. Power and Safety Notes

- The ESP32-S3 is powered through USB (5V).
- The microphone, amplifier, and OLED use the 3.3V supply.
- All GND connections share a common ground.
- The speaker is connected directly to the amplifier outputs.
- Neither speaker output should be connected to GND.
- The LED must use a current-limiting resistor.
- Disconnect power before modifying the wiring.

## 6. Hardware Revision

The updated hardware includes five physical control buttons and an LED circuit, supporting interactive games and voice-controlled LED functionality.

All previous audio and display connections remain unchanged.
