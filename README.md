# Entertainment Companion

An AI-powered interactive entertainment companion built using ESP32-S3 and XiaoZhi AI.

## 1. Project Overview

Entertainment Companion is an embedded systems project designed to interact with users through voice commands, animated facial expressions, and entertainment features.

The project combines artificial intelligence, audio processing, an OLED display, and microcontroller programming to create an interactive companion.

## 2. Features

### Original XiaoZhi Features

- AI-powered voice interaction
- Multiple language support
- Weather information
- Personality and memory

### Custom Features

- Emotion-based animated facial expressions
- Four selectable faces: Classic, Pip, Rivet, and Pixel
- Bad Apple animation playback
- Timer
- Counter
- Stopwatch
- LED blinking through voice commands

### Features Under Development

- Mini-games
- Additional music features

## 3. Hardware Components

| Component | Specification |
|---|---|
| Microcontroller | ESP32-S3-N16R8 (44-pin) |
| Microphone | INMP441 I2S |
| Amplifier | MAX98357A I2S |
| Display | SSD1306 OLED 0.96 inch |
| Speaker | 1W, 8 Ohm |
| Breadboard | Prototyping board |
| Jumper wires | Hardware connections |

## 4. Hardware Wiring Diagram

![Hardware Wiring Diagram](hardware/Entertainment_Companion_Wiring.png)

For detailed hardware documentation and GPIO pin mapping, see the [Hardware Documentation](hardware/README.md).

## 5. Software and Development Tools

- Visual Studio Code
- ESP-IDF v6.1.1 (pending final verification)
- XiaoZhi firmware v2.6.0
- XiaoZhi AI API
- Draw.io

## 6. How to Build and Run

1. Clone this repository:

   ```bash
   git clone https://github.com/GehadKh/Entertainment-Companion.git
   ```

2. Open the project directory in Visual Studio Code.
3. Install the ESP-IDF extension and ESP-IDF environment.
4. Connect the ESP32-S3 to the computer through USB.
5. Select ESP32-S3 as the target device.
6. Select the appropriate serial port.
7. Select UART as the flashing method.
8. Build, flash, and monitor the firmware.
9. Reset the ESP32-S3.

Final firmware configuration and setup instructions will be updated when the modified source code is uploaded.

## 7. Project Team

Developed as a university project for the Microprocessors and Microcontrollers course.

## 8. Credits

This project is based on the open-source XiaoZhi ESP32 firmware.

- Original repository: https://github.com/78/xiaozhi-esp32
- Firmware release: https://github.com/78/xiaozhi-esp32/releases/tag/v2.6.0

## 9. Project Status

Currently under development. Final source code, testing results, project report, and demonstration video will be added before submission.
