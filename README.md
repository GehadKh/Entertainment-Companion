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
- Press BOOT to exit games or interrupt video playback.
- Use the wake word "Hey Ivy" to return to voice interaction.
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
- ESP-IDF v6.1.1 (pending independent verification)
- XiaoZhi firmware v2.6.0
- XiaoZhi AI API
- Draw.io
- Git and GitHub
- FFmpeg with Opus encoding support

## 6. How to Build and Run

### Prerequisites

- Visual Studio Code
- ESP-IDF extension
- ESP-IDF v6.1.1
- ESP32-S3-N16R8 development board
- USB data cable
- Internet connection for XiaoZhi AI services
- FFmpeg with Opus encoding support for optional media features

### Installation and Execution

1. Clone this repository:

   ```bash
   git clone https://github.com/GehadKh/Entertainment-Companion.git
   ```

2. Navigate to the firmware directory:

   ```bash
   cd Entertainment-Companion/firmware
   ```

3. Restore the project configuration and dependency versions using PowerShell:

   ```powershell
   Copy-Item sdkconfig.project sdkconfig
   Copy-Item dependencies.project.lock dependencies.lock
   ```

4. Open the firmware directory in Visual Studio Code:

   ```bash
   code .
   ```

5. Install the ESP-IDF extension and configure ESP-IDF v6.1.1.

6. Connect the ESP32-S3 to the computer through USB.

7. Verify the project configuration:

   - Target: ESP32-S3
   - Board: Bread Compact Wi-Fi
   - Flash size: 16 MB
   - Display: SSD1306 128x64
   - Animated eyes: Enabled
   - PSRAM: Octal, 80 MHz

8. Select the appropriate serial port.

9. Select UART as the flashing method.

10. Build, flash, and monitor the firmware using the ESP-IDF extension.

11. Reset the ESP32-S3.

12. Configure Wi-Fi and complete XiaoZhi device activation if required.

### Optional Media Assets

Copyrighted music and video files are not included in the public GitHub repository.

Users must provide their own legally obtained media files if they wish to enable the corresponding media features.

See [Media Setup Instructions](firmware/local_media/README.md) for supported filenames, preparation steps, and requirements.

The mini-games support silent operation without their optional music files.

A full flash is required when updating the media assets.

### Build Verification

The original prototype has been built and tested by the project team.

An independent clean build from this repository is pending verification.

## 7. System Testing and Validation

System testing covers:

- Voice interaction
- Microphone and speaker functionality
- OLED display and animated expressions
- Physical button controls
- Mini-game functionality
- Timer, counter, and stopwatch
- LED control
- Music and video playback
- Network connectivity and recovery
- System reliability and fault handling

### Test Results

| Metric | Result |
|---|---|
| Total test cases | 24 |
| Passed | 24 |
| Failed | 0 |
| Reported success rate | 100% |

These results were reported by the project team during prototype testing.

Detailed test cases are available in [Testing and Validation](docs/Testing.md).

### Project Report

The complete project report includes the system overview, hardware design, software implementation, testing results, and team responsibilities.

[View Project Report (PDF)](docs/Entertainment_Companion_Report.pdf)

### Demonstration Video

The project demonstration video has been completed and is provided exclusively in the university submission package.

The demonstration video is not published in the public GitHub repository.

## 8. Project Structure

```text
Entertainment-Companion/
├── docs/
│   ├── Entertainment_Companion_Report.pdf
│   └── Testing.md
├── firmware/
│   ├── main/
│   ├── scripts/
│   ├── partitions/
│   ├── local_media/
│   ├── CMakeLists.txt
│   ├── sdkconfig.project
│   ├── dependencies.project.lock
│   ├── LICENSE
│   └── README.md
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

The structure above represents the public GitHub repository. The university submission package additionally contains the project demonstration video.

### Main Firmware Modules

| Module | Responsibility |
|---|---|
| config.h | Hardware GPIO configuration |
| compact_wifi_board.cc | Hardware initialization and integration |
| oled_eyes.cc | Animated facial expressions |
| oled_games.cc | Game management |
| mini_battle.cc | Mini Battle game |
| snake.cc | Snake game |
| tower_climb.cc | Tower Climb game |
| time_tools.cc | Timer, counter, and stopwatch |
| desk_clock.cc | Clock functionality |
| lamp_controller.h | LED control |
| audio_service.cc | Audio processing |

## 9. Project Team

Developed as a university project for the Microprocessors and Microcontrollers course.

| Team Member | Responsibilities |
|---|---|
| Laurence | Hardware integration, firmware development, AI configuration, custom feature implementation, and system testing. |
| Gehad | Circuit diagram design, GPIO documentation, GitHub repository management, README, testing documentation, and project report. |
| Nikita | Firmware build verification, independent system testing, and software troubleshooting. |
| Orpy | Gameplay evaluation, sound quality, responsiveness, and user experience assessment. |
| Mukaddas | Presentation preparation, demonstration video, and live demonstration preparation. |

## 10. Credits and Licensing

This project extends the open-source XiaoZhi ESP32 firmware with custom entertainment features and hardware integration.

- Original repository: https://github.com/78/xiaozhi-esp32
- Base release: v2.6.0
- Upstream base commit: 8b51b123
- Development environment: ESP-IDF v6.1.1
- Original firmware license: MIT
- Music credit: Toby Fox
- Animation credit: Bad Apple!!

The original firmware license and copyright notices are preserved in [LICENSE](firmware/LICENSE).

Third-party media assets belong to their respective copyright holders. Attribution does not replace the need for applicable licenses or permissions.

## 11. Project Status

- [x] Hardware prototype
- [x] Hardware wiring diagram
- [x] Hardware documentation
- [x] AI voice interaction
- [x] Animated facial expressions
- [x] Mini-games
- [x] Timer, counter, and stopwatch
- [x] LED control
- [x] Project photographs
- [x] Firmware source code upload
- [x] Project configuration and dependency documentation
- [x] Prototype testing (24/24 reported passed)
- [x] Final project report
- [x] Demonstration video (included in the university submission only)
- [x] Independent clean build verification
- [x] Final submission

The prototype, firmware development, project documentation, final report, and demonstration video have been completed.
