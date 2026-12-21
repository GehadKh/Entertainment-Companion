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

| Component       | Specification           |
| --------------- | ----------------------- |
| Microcontroller | ESP32-S3-N16R8 (44-pin) |
| Microphone      | INMP441 I2S             |
| Amplifier       | MAX98357A I2S           |
| Display         | SSD1306 OLED 0.96 inch  |
| Speaker         | 1W, 8 Ohm               |
| Breadboard      | Prototyping board       |
| Jumper Wires    | Hardware connections    |
| Push Buttons    | 5 tactile push buttons  |
| LED             | External blue LED       |
| Resistor        | 220 Ω                   |
| Power Supply    | USB 5V                  |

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
- ESP-IDF v6.1.1
- ESP32-S3-N16R8 development board
- USB data cable
- Internet connection for XiaoZhi AI services
- FFmpeg with Opus encoding support for optional media features

### Installation and Execution

1. Extract this ZIP to a new folder and open a terminal in that folder. Use the included files for this build. A fresh GitHub clone omits the local music and video.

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

### Media included in this local copy

This ZIP includes the four original media inputs in `firmware/local_media/`.

| File              | Used for                                                   |
| ----------------- | ---------------------------------------------------------- |
| `clip.mp4`        | Bad Apple!! video and audio                                |
| `sword.mp3`       | Snake and standalone SWORD playback                        |
| `ever_higher.mp3` | Tower Climb and standalone Ever Higher playback            |
| `from_now_on.mp3` | Mini Battle and standalone From Now On (Battle 2) playback |

This is a source package. The build converts the four files with FFmpeg and libopus. Use a full project flash to write both the application and the media assets. See [Media Setup Instructions](firmware/local_media/README.md).

The Git ignore rules still exclude these media files. Keep the media and any builds containing it out of public uploads unless you have permission to redistribute them.

### Build Verification

The original prototype has been built and tested by the project team. An independent clean build from this repository has been successfully verified.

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

| Metric                | Result |
| --------------------- | ------ |
| Total test cases      | 24     |
| Passed                | 24     |
| Failed                | 0      |
| Reported success rate | 100%   |

These results were reported by the project team during prototype testing.

Detailed test cases are available in [Testing and Validation](docs/Testing.md).

### Project Report

[View the project report (PDF)](docs/Entertainment_Companion_Report.pdf).

### Demonstration Video

The project demonstration video has been completed and is provided exclusively in the university submission package. It is not published on the public GitHub repository.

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

The structure above represents the public GitHub repository. The university submission package additionally includes the demonstration video. Local media assets are stored in `firmware/local_media/` when supplied.

### Main Firmware Modules

| Module                | Responsibility                          |
| --------------------- | --------------------------------------- |
| config.h              | Hardware GPIO configuration             |
| compact_wifi_board.cc | Hardware initialization and integration |
| oled_eyes.cc          | Animated facial expressions             |
| oled_games.cc         | Game management                         |
| mini_battle.cc        | Mini Battle game                        |
| snake.cc              | Snake game                              |
| tower_climb.cc        | Tower Climb game                        |
| time_tools.cc         | Timer, counter, and stopwatch           |
| desk_clock.cc         | Clock functionality                     |
| lamp_controller.h     | LED control                             |
| audio_service.cc      | Audio processing                        |

## 9. Project Team

Developed as a university project for the Microprocessors and Microcontrollers course.

| Team Member       | Contributions and assigned responsibilities                                                                                  |
| ----------------- | ---------------------------------------------------------------------------------------------------------------------------- |
| Lu Win (Laurence) | Hardware integration, firmware development, AI configuration, custom feature implementation, and system testing.             |
| Gehad             | Circuit diagram design, GPIO documentation, GitHub repository management, README, testing documentation, and project report. |
| Nikita            | Firmware build verification, independent system testing, and software troubleshooting.                                       |
| Orpy              | Gameplay evaluation, sound quality, responsiveness, and user experience assessment.                                          |
| Muqaddas          | Presentation preparation, demonstration video, and live demonstration preparation.                                           |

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
- [x] Independent clean build verification
- [x] Final project report
- [x] Demonstration video (included in the university submission only)
- [x] Final submission
