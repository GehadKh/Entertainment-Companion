
# Entertainment Companion

An AI-powered interactive entertainment companion built using ESP32-S3 and XiaoZhi AI.

<p align="center">
  <img src="images/prototype.jpeg" width="450" alt="Entertainment Companion Prototype">
</p>

## 1. Project Overview

Entertainment Companion is an embedded systems project designed to interact with users through voice commands, animated facial expressions, and entertainment features.

The project combines artificial intelligence, audio processing, an OLED display, physical buttons, and microcontroller programming to create an interactive companion.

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
- Three interactive mini-games
- Physical button controls
- Music during gameplay

### Animated Facial Expressions

The companion supports four animated face styles: Classic, Pip, Rivet, and Pixel.

Press the BOOT button twice to switch between face styles.

<p align="center">
  <img src="images/animated_faces.jpeg" width="400" alt="Animated Facial Expressions">
  <img src="images/classic_face.jpeg" width="400" alt="Classic Face">
</p>

### Mini-Games

The companion includes three interactive mini-games with music and physical button controls.

#### Mini Battle

<p align="center">
  <img src="images/mini_battle.jpeg" width="400" alt="Mini Battle">
</p>

#### Snake

<p align="center">
  <img src="images/snake_game.jpeg" width="400" alt="Snake Game">
</p>

#### Tower Climb

<p align="center">
  <img src="images/tower_climb.jpeg" width="400" alt="Tower Climb">
</p>

### Video Playback

The companion supports Bad Apple animation playback on the OLED display.

<p align="center">
  <img src="images/bad_apple.jpeg" width="400" alt="Bad Apple Animation">
</p>

### Controls

- Five physical buttons: Up, Down, Left, Right, and Action.
- Press the BOOT button twice to switch between animated face styles.
- Press BOOT or say "Hey Ivy" to exit games or video playback.
- Use voice commands to interact with the AI assistant and control supported functions.

## 3. Hardware Components

| Component | Specification |
|---|---|
| Microcontroller | ESP32-S3-N16R8 (44-pin) |
| Microphone | INMP441 I2S |
| Amplifier | MAX98357A I2S |
| Display | SSD1306 OLED 0.96 inch |
| Speaker | 1W, 8 Ohm |
| Breadboard | Prototyping board |
| Jumper Wires | Hardware connections |
| Push Buttons | 5 tactile push buttons |
| LED | External blue LED |
| Resistor | 220 Ω |
| Power Supply | USB 5V |

## 4. Hardware Wiring Diagram

<p align="center">
  <img src="hardware/Entertainment_Companion_Wiring.png" width="800" alt="Hardware Wiring Diagram">
</p>

The hardware integrates I2S audio communication, I2C display communication, GPIO button inputs, and LED control.

All GND connections share a common ground.

For detailed hardware documentation and GPIO pin mapping, see the [Hardware Documentation](hardware/README.md).

### Diagram Files

- [PNG Version](hardware/Entertainment_Companion_Wiring.png)
- [SVG Version](hardware/Entertainment_Companion_Wiring.svg)
- [Editable Draw.io Version](hardware/Entertainment%20Companion.drawio)

## 5. Software and Development Tools

- Visual Studio Code
- ESP-IDF v6.1.1 (pending final verification)
- XiaoZhi firmware v2.6.0
- XiaoZhi AI API
- Draw.io
- Git and GitHub

## 6. How to Build and Run

### Prerequisites

- Visual Studio Code
- ESP-IDF extension
- ESP-IDF development environment
- ESP32-S3 development board
- USB data cable
- Internet connection for XiaoZhi AI services

### Installation and Execution

1. Clone this repository:

   ```bash
   git clone https://github.com/GehadKh/Entertainment-Companion.git
   ```

2. Navigate to the project directory:

   ```bash
   cd Entertainment-Companion
   ```

3. Open the project in Visual Studio Code:

   ```bash
   code .
   ```

4. Install the ESP-IDF extension and ESP-IDF environment.

5. Connect the ESP32-S3 to the computer through USB.

6. Select ESP32-S3 as the target device.

7. Select the appropriate serial port.

8. Select UART as the flashing method.

9. Build, flash, and monitor the firmware.

10. Reset the ESP32-S3.

11. Configure Wi-Fi and complete XiaoZhi device activation if required.

Final firmware configuration and setup instructions will be updated when the modified source code is uploaded.

## 7. System Testing and Validation

System testing covers:

- Voice interaction
- Microphone and speaker functionality
- OLED display and animated expressions
- Physical button controls
- Mini-game functionality
- Timer, counter, and stopwatch
- LED control
- Network connectivity
- System reliability and fault handling

Testing documentation is available in the [Documentation Directory](docs/).

Final test results will be added after system validation.

## 8. Project Structure

```text
Entertainment-Companion/
├── docs/
├── hardware/
│   ├── Entertainment Companion.drawio
│   ├── Entertainment_Companion_Wiring.png
│   ├── Entertainment_Companion_Wiring.svg
│   └── README.md
├── images/
│   ├── animated_faces.jpeg
│   ├── bad_apple.jpeg
│   ├── classic_face.jpeg
│   ├── mini_battle.jpeg
│   ├── prototype.jpeg
│   ├── snake_game.jpeg
│   ├── tower_climb.jpeg
│   └── README.md
└── README.md
```

The project structure will be updated after the firmware source code is uploaded.

## 9. Project Team

Developed as a university project for the Microprocessors and Microcontrollers course.

Team member information and individual contributions will be added before final submission.

## 10. Credits

This project is based on the open-source XiaoZhi ESP32 firmware.

- Original repository: https://github.com/78/xiaozhi-esp32
- Firmware release: https://github.com/78/xiaozhi-esp32/releases/tag/v2.6.0
- Music credit: Toby Fox
- Animation credit: Bad Apple!!

All third-party assets belong to their respective copyright holders. Applicable licenses and permissions must be verified before final distribution.

## 11. Project Status

Currently under development.

- [x] Hardware prototype
- [x] Hardware wiring diagram
- [x] Hardware documentation
- [x] AI voice interaction
- [x] Animated facial expressions
- [x] Mini-games
- [x] Project photographs
- [ ] Final firmware source code upload
- [ ] Final system testing and validation
- [ ] Final project report
- [ ] Demonstration video
- [ ] Final submission
