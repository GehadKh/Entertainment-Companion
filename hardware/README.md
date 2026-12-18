# Hardware Documentation

## 1. Hardware Components

| Component | Specification |
|---|---|
| Microcontroller | ESP32-S3-N16R8 (44-pin) |
| Microphone | INMP441 I2S |
| Amplifier | MAX98357A I2S |
| Display | SSD1306 OLED 0.96 inch |
| Speaker | 1W, 8 Ohm |
| Breadboard | Prototyping board |
| Jumper wires | Hardware connections |
| Power supply | USB 5V |

## 2. Wiring Diagram

![Entertainment Companion Wiring Diagram](Entertainment_Companion_Wiring.png)

### Diagram Files

- [PNG Version](Entertainment_Companion_Wiring.png)
- [SVG Version](Entertainment_Companion_Wiring.svg)
- [Editable Draw.io Version](Entertainment%20Companion.drawio)

## 3. GPIO Pin Mapping

### INMP441 Microphone

| Microphone Pin | ESP32-S3 Connection |
|---|---|
| WS | GPIO 4 |
| SCK | GPIO 5 |
| SD | GPIO 6 |
| VDD | 3.3V |
| GND | GND |
| L/R | GND |

### MAX98357A Amplifier

| Amplifier Pin | ESP32-S3 Connection |
|---|---|
| DIN | GPIO 7 |
| BCLK | GPIO 15 |
| LRC | GPIO 16 |
| VIN | 3.3V |
| GND | GND |
| GAIN | GND |
| SD | Not connected |

### SSD1306 OLED Display

| Display Pin | ESP32-S3 Connection |
|---|---|
| SDA | GPIO 8 |
| SCL | GPIO 9 |
| VCC | 3.3V |
| GND | GND |

### Speaker

| Speaker Pin | Amplifier Connection |
|---|---|
| Positive (+) | SPK+ |
| Negative (-) | SPK- |

## 4. Power and Safety Notes

- The ESP32-S3 is powered through USB.
- All GND connections share a common ground.
- Speaker outputs must not be connected to GND.
- The wiring diagram represents logical connections rather than physical pin positions.

## 5. Hardware Status

The diagram documents the current audio and display circuit. Final wiring verification and any additional LED or sensor connections will be documented after hardware integration is completed.
