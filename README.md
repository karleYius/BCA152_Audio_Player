# 🎵 ESP32-S3 Laptop-Streamed Audio Player

**A Wi-Fi-enabled MP3 audio player developed using ESP-IDF, FreeRTOS, and PlatformIO.**

![ESP32-S3](https://img.shields.io/badge/Board-ESP32--S3-E7352C)
![ESP-IDF](https://img.shields.io/badge/Framework-ESP--IDF-blue)
![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-green)
![Audio](https://img.shields.io/badge/Audio-MP3_Streaming-orange)
![Display](https://img.shields.io/badge/Display-SSD1306-blue)
![Testing](https://img.shields.io/badge/Unit_Tests-26_Passed-brightgreen)

## Project Overview

The **ESP32-S3 Laptop-Streamed Audio Player** is an embedded audio system that streams MP3 music from a laptop to an ESP32-S3 microcontroller over a local Wi-Fi network.

The laptop acts as the music server, hosting MP3 files through a Python HTTP server. The ESP32-S3 connects to the same phone hotspot, retrieves the selected MP3 file, decodes the audio, and sends it through an I2S interface to a MAX98357 amplifier and speaker.

An SSD1306 OLED display shows the current song, volume level, and playback status. Three physical push buttons allow users to navigate songs, control playback, and adjust volume.

The project uses SPIFFS to store playlist information, while the actual MP3 files remain on the laptop.

FreeRTOS manages concurrent operations through tasks, queues, and mutexes.

The system has been tested using physical ESP32-S3 hardware. Audio playback, button controls, and OLED functionality work successfully.

Additional verification includes 26 passing native unit tests and Cppcheck static analysis with zero reported defects in the configured analysis scope.

---

## Key Features

- **Wi-Fi MP3 Streaming:** Streams MP3 files from a laptop using a local HTTP server.
- **MP3 Playback:** Decodes streamed audio and plays it through a MAX98357 I2S amplifier.
- **Playlist Navigation:** Supports navigation between 10 songs.
- **Playback Control:** Play, pause, and resume the selected song.
- **Volume Control:** Increase, decrease, mute, and unmute audio.
- **Dual Operating Modes:** Switch between playlist navigation and volume control.
- **Physical Button Input:** Uses three push buttons with debouncing and click detection.
- **OLED Interface:** Displays song titles, playback status, and volume.
- **SPIFFS Storage:** Stores playlist information in JSON format.
- **FreeRTOS Tasks:** Separates button polling, UI event handling, and audio event processing.
- **Inter-Task Communication:** Uses queues and mutexes for event handling and synchronization.
- **Native Unit Testing:** Includes 26 passing tests using Unity.
- **Static Code Analysis:** Uses Cppcheck to inspect selected application logic and test files.

## Learning Objectives

This project aims to:

1. Develop an embedded audio player using ESP32-S3 and ESP-IDF.
2. Implement HTTP-based MP3 streaming over Wi-Fi.
3. Understand MP3 decoding and I2S audio output.
4. Apply FreeRTOS tasks, queues, and mutexes.
5. Implement button debouncing and click detection.
6. Integrate an SSD1306 OLED display.
7. Manage playlist information using SPIFFS and JSON.
8. Separate portable application logic from hardware-dependent code.
9. Perform native unit testing and static code analysis.
10. Verify the completed application using physical hardware.
    
---

## System Architecture

The system uses a laptop as the MP3 file server and an ESP32-S3 as the audio playback controller. Both devices connect to the same phone hotspot to communicate over Wi-Fi.

The ESP32-S3 retrieves the selected MP3 file through HTTP, decodes the audio, and sends the output to the MAX98357 amplifier through I2S. The SSD1306 OLED displays the playback information, while physical buttons allow the user to control the player.

### System Architecture Diagram

```mermaid
flowchart LR
    A["Laptop<br/>MP3 Files + HTTP Server"] <-->|"Wi-Fi / HTTP"| B["Phone Hotspot"]
    B <-->|"Wi-Fi"| C["ESP32-S3<br/>MP3 Decoder"]
    D["Buttons"] --> C
    E["SPIFFS<br/>Playlist"] --> C
    C --> F["SSD1306 OLED"]
    C -->|"I2S"| G["MAX98357"]
    G --> H["8Ω Speaker"]
```
---
## FreeRTOS Architecture

The project uses FreeRTOS to organize the audio player's operations into separate tasks. Each task is responsible for a specific function, allowing button inputs and audio events to be processed independently.

### FreeRTOS Tasks

| Task | Priority | Stack Size | Responsibility |
|---|---:|---:|---|
| `btn_poll` | 3 | 3 KB | Polls the physical buttons every 10 ms and detects button state changes. |
| `btn_evt` | 3 | 4 KB | Processes button events, including single clicks, double clicks, and navigation commands. |
| `audio_evt` | 3 | 4 KB | Processes audio-related events and manages playback state transitions. |
| Audio Component Task | Managed by component | Managed by component | Handles MP3 decoding and I2S audio output. |
| Wi-Fi System Tasks | Managed by ESP-IDF | Managed by ESP-IDF | Handles Wi-Fi connection and network communication. |

### Task Interaction Diagram

```mermaid
flowchart LR
    A["Physical Buttons"] --> B["btn_poll"]
    B --> C[("Button Queue")]
    C --> D["btn_evt"]
    D --> E[("Audio Queue")]
    E --> F["audio_evt"]
    F --> G["Audio Component"]
    G --> H["MP3 Decoder"]
    H --> I["I2S Output"]
    I --> J["MAX98357"]
    J --> K["Speaker"]

    D --> L["OLED UI"]
    F --> M["Playback State"]
    M --> L
```
---
### Actual Hardware Setup

<p align="center">
  <img
    src="https://github.com/user-attachments/assets/1df5bac8-2b79-497b-b1bd-35197bf32575"
    alt="Actual hardware setup of the Smart Plant Monitoring System using an ESP32, DHT11, and potentiometer"
    width="750"
  />
</p>

<p align="center">
  <em>Physical hardware setup used for testing the Smart Plant Monitoring System.</em>
</p>

## Hardware / Simulated Components

The project uses an ESP32-S3 as the main controller, along with audio, display, and input components.

| Component | Purpose |
|---|---|
| ESP32-S3 (ESP-WROOM-32) | Main microcontroller for audio streaming and playback control. |
| MAX98357 I2S Amplifier | Converts digital I2S audio into speaker output. |
| 8Ω Speaker | Produces the decoded audio. |
| SSD1306 OLED (128×64) | Displays song title, volume, and playback status. |
| 3 Push Buttons | Controls song navigation, playback, and volume. |
| Phone Hotspot | Provides the Wi-Fi network between the laptop and ESP32-S3. |
| Laptop | Hosts the MP3 files through a Python HTTP server. |

> [!NOTE]
> **Hardware Simulation**
>
> This project was tested using actual hardware. Wokwi can only simulate the button controls and OLED interface; laptop-based HTTP streaming and actual speaker output require physical hardware.

---
## Pin Configuration

The following table shows the GPIO assignments used for the ESP32-S3 audio player.

| Component | Pin | Description |
|---|---|---|
| Left Push Button | GPIO 1 | Previous song / Decrease volume |
| Middle Push Button | GPIO 2 | Play/Pause / Mode switch / Mute |
| Right Push Button | GPIO 42 | Next song / Increase volume |
| OLED SDA | GPIO 8 | I2C data |
| OLED SCL | GPIO 9 | I2C clock |
| I2S BCLK | GPIO 4 | Bit clock |
| I2S LRC | GPIO 5 | Word select / Left-right clock |
| I2S DIN | GPIO 6 | Audio data output |

---
## Task Design

The system uses three application-level FreeRTOS tasks to handle button polling, button events, and audio events.

| Task | Priority | Stack Size | Responsibility |
|---|---:|---:|---|
| `btn_poll` | 3 | 3 KB | Polls physical buttons every 10 ms and detects input changes. |
| `btn_evt` | 3 | 4 KB | Processes button events, including single clicks, double clicks, and navigation. |
| `audio_evt` | 3 | 4 KB | Handles audio commands and manages playback state transitions. |

The audio component also manages its own decoding and I2S output task, while Wi-Fi operations are handled by ESP-IDF system tasks.

> [!NOTE]
> **Task Management**
>
> The application tasks use separate responsibilities to keep button handling responsive while audio playback and network operations run independently.

---
## Inter-Task Communication

The application uses FreeRTOS queues and mutexes to exchange data safely between tasks and protect shared resources.

### Queues

| Queue | Size | Purpose |
|---|---:|---|
| Button Queue | 10 | Transfers detected button events from `btn_poll` to `btn_evt`. |
| Audio Queue | 10 | Sends playback commands from `btn_evt` to `audio_evt`. |

> [!NOTE]
> **Queue Handling**
>
> Queue operations use zero-timeout sends to avoid blocking the application tasks when transferring events.

### Mutexes

| Mutex | Purpose |
|---|---|
| `m_ui_access` | Protects shared OLED interface access. |
| `m_state_mutex` | Protects shared playback state and related data. |

### Communication Flow

```mermaid
flowchart LR
    A["btn_poll"] -->|"Button Events"| B[("Button Queue")]
    B --> C["btn_evt"]
    C -->|"Audio Commands"| D[("Audio Queue")]
    D --> E["audio_evt"]
```

---
## State Machine

The audio player uses four states to manage playback behavior:

| State | Description |
|---|---|
| `IDLE` | No song is currently playing. |
| `PLAYING` | The selected song is actively playing. |
| `PAUSED` | Playback is temporarily stopped and can be resumed. |
| `SWITCHING` | The player is stopping the current song and preparing the next selected song. |

### State Transition Diagram

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> PLAYING: Play
    PLAYING --> PAUSED: Pause
    PAUSED --> PLAYING: Resume
    PLAYING --> SWITCHING: Change Song
    PAUSED --> SWITCHING: Change Song
    SWITCHING --> PLAYING: New Song Started
    PLAYING --> IDLE: Stop / Playback Finished
    PAUSED --> IDLE: Stop
    SWITCHING --> IDLE: Stop Completed
```

> [!NOTE]
> **Playback Behavior**
>
> When changing songs while paused, the player briefly resumes playback before stopping the current track. The next song starts after the audio component confirms that the previous track has reached the `STOPPED` state.

---
## Repository Structure

```text
BCA152_Audio_Player/
├── platformio.ini
├── CMakeLists.txt
├── partitions.csv
├── sdkconfig.defaults
├── dependencies.lock
├── README.md
├── docs/
│   └── images/
├── spiffs/
│   └── info.json
├── test/
│   ├── test_audio_logic/
│   │   └── test_main.cpp
│   ├── test_buttons/
│   │   └── test_main.cpp
│   └── test_playlist/
│       └── test_main.cpp
└── main/
    ├── audio_player.cpp
    ├── Config.hpp
    ├── AppButton.hpp
    ├── AppNav.hpp
    ├── AppAudioLogic.hpp
    ├── AppButtonLogic.hpp
    ├── AppNavLogic.hpp
    ├── AppUi.hpp
    ├── AppAudio.hpp
    ├── AppWifi.hpp
    ├── Ssd1306.hpp
    ├── json.hpp
    └── WifiSecrets.example.hpp
```

> [!NOTE]
> The actual `WifiSecrets.hpp` file contains local Wi-Fi credentials and is excluded from Git using `.gitignore`. Create it using `WifiSecrets.example.hpp` before building the project.

---
## Getting Started

### Prerequisites

Before running the project, make sure you have the following:

- ESP32-S3 development board
- PlatformIO IDE or Visual Studio Code with the PlatformIO extension
- USB cable for programming the ESP32-S3
- Python 3 installed on the laptop
- Laptop and ESP32-S3 connected to the same Wi-Fi hotspot
- Required hardware components connected according to the Pin Configuration section

### Project Setup

1. Clone the repository:

   ```bash
   git clone https://github.com/candiceguinoo/BCA152_Audio_Player.git
   ```

2. Open the project folder in Visual Studio Code.

3. Create `WifiSecrets.hpp` inside the `main` folder using `WifiSecrets.example.hpp` as a reference.

4. Enter your Wi-Fi hotspot credentials and laptop's local IP address in `WifiSecrets.hpp`.

5. Make sure the playlist file `spiffs/info.json` contains the song information and matches the MP3 filenames hosted on the laptop.

### Prepare the Laptop Song Server

1. Place the MP3 files inside the laptop's `songs` folder.

2. Open a terminal in the `songs` folder.

3. Start the Python HTTP server:

   ```powershell
   py -m http.server 8000 --bind 0.0.0.0
   ```

4. Open the following address on the laptop to check if the server is running:

   ```text
   http://127.0.0.1:8000/
   ```

> [!NOTE]
> The ESP32-S3 must use the laptop's hotspot IP address, not `127.0.0.1`. Both devices must be connected to the same hotspot for audio streaming to work.

---
## Building the Project

The project can be built and uploaded using PlatformIO.

### Build the Project

Open the project folder in the VS Code terminal and run:

```powershell
pio run
```

This compiles the source code and checks for build errors.

### Upload to the ESP32-S3

Connect the ESP32-S3 to your laptop using a USB cable, then run:

```powershell
pio run -t upload
```

If needed, specify the board's serial port:

```powershell
pio run -t upload --upload-port COM13
```

Replace `COM13` with the actual COM port assigned to your ESP32-S3.

### Open Serial Monitor

After uploading, open the serial monitor:

```powershell
pio device monitor
```

Or specify the port and baud rate:

```powershell
pio device monitor -p COM13 -b 115200
```

> [!NOTE]
> Keep the laptop's Python HTTP server running while testing audio playback. The ESP32-S3 retrieves MP3 files from the laptop over Wi-Fi.

---

## Project Documentation

---

## Unit Testing

The project uses the Unity testing framework through PlatformIO to test the audio player's application logic. Automated native tests run on the development computer without requiring the ESP32-S3 board.

### Automated Unit Testing

Run the tests using:

```powershell
pio test -e native
```

### Test Results

| Metric | Result |
|---|---|
| Testing Framework | Unity |
| Test Environment | Native |
| Total Tests | 26 |
| Passed | 26 |
| Failed | 0 |
| Overall Result | PASSED |

### Test Coverage

The automated tests cover three main areas:

- **Audio Logic:** Tests the audio player's portable application logic.
- **Button Handling:** Tests button debouncing and click detection.
- **Playlist Navigation:** Tests playlist handling and navigation logic.

### Hardware Testing

Aside from automated unit testing, the audio player was also tested using physical ESP32-S3 hardware.

The hardware tests verified playback, song navigation, volume control, button responses, and OLED updates.

> [!NOTE]
> Native tests verify selected application logic. Hardware-dependent functions, such as actual I2S audio output and OLED operation, are verified separately using physical hardware.

---

## Static Code Analysis

Static code analysis and code reviews were performed to check the reliability and maintainability of the project.

### Analysis Performed

## Static Code Analysis

Static code analysis was performed using Cppcheck through PlatformIO to identify possible code defects in selected application logic and native test files.

### Running Static Analysis

Run Cppcheck using:

```powershell
pio check -e native
```

### Analysis Scope

The configured analysis includes six files:

1. `main/AppAudioLogic.hpp`
2. `main/AppButtonLogic.hpp`
3. `main/AppNavLogic.hpp`
4. `test/test_audio_logic/test_main.cpp`
5. `test/test_buttons/test_main.cpp`
6. `test/test_playlist/test_main.cpp`

### Results

| Metric | Result |
|---|---|
| Static Analyzer | Cppcheck |
| Environment | Native |
| Files Analyzed | 6 |
| Reported Defects | 0 |
| Overall Result | PASSED |

Cppcheck reported zero defects in the six configured files.

Additional manual code review and PlatformIO build verification were performed to check task management, queue operations, mutex synchronization, error handling, and Wi-Fi credential handling.

> [!NOTE]
> The Cppcheck result applies only to the configured native analysis scope. It does not mean that every ESP-IDF or hardware-dependent source file was analyzed.


---
## Functional Verification

The audio player was tested using the actual ESP32-S3 hardware to verify its main features and overall operation.

### Functional Test Results

| Test | Expected Result | Status |
|---|---|---|
| ESP32-S3 boot | Device starts without errors. | Passed |
| Wi-Fi connection | ESP32-S3 connects to the laptop's hotspot. | Passed |
| HTTP connection | ESP32-S3 successfully connects to the laptop's Python server. | Passed |
| Audio streaming | MP3 files are retrieved from the laptop. | Passed |
| Audio playback | Streamed audio plays through the speaker. | Passed |
| Play/Pause | Playback can be paused and resumed. | Passed |
| Next/Previous | Player switches between songs correctly. | Passed |
| Playlist mode | OLED displays the selected song. | Passed |
| Volume mode | Volume can be adjusted using the buttons. | Passed |
| Mute/Unmute | Audio can be muted and restored. | Passed |
| OLED updates | Display reflects playback and volume changes. | Passed |

### Serial Monitor Evidence

The following logs confirm that the ESP32-S3 successfully connected to the hotspot and established an HTTP connection with the laptop's audio server.

```text
I wifi: Connecting to laptop hotspot 'Gamestart'
I wifi: connected with Gamestart, aid = 5, channel 6
I esp_netif_handlers: sta ip: 192.168.162.21
I wifi: Connected to hotspot; laptop song server URL: http://192.168.162.23:8000/
I audio_http_stream: Creating HTTP client for URL: http://192.168.162.23:8000/01.mp3
I audio_http_stream: HTTP connection opened successfully
I audio_http_stream: Content-type: audio/mpeg
```
### Audio Quality Verification

During initial testing, some MP3 files had distorted audio or failed to play. The files were converted from 48 kHz VBR to 44.1 kHz, 128 kbps CBR stereo.

After conversion, all 10 songs played successfully through the physical speaker.

<badge color="success">All functional tests passed</badge>

> [!NOTE]
> The results were verified using the actual hardware, laptop HTTP server, OLED display, push buttons, and speaker.
---

## Engineering Decisions

Several engineering decisions were made during development to improve the performance, reliability, and usability of the audio player.

| Decision | Reason |
|---|---|
| Laptop-based audio streaming | MP3 files are stored on the laptop instead of the ESP32-S3 to avoid SPIFFS storage limitations. |
| Local playlist storage | Only `info.json` is stored in ESP32-S3 SPIFFS, keeping song information accessible to the device. |
| GPIO polling for buttons | A 10 ms polling interval provides consistent button detection and works with the debounce logic. |
| Queue-based communication | FreeRTOS queues allow button and audio events to be processed separately by their respective tasks. |
| Mutex protection | Mutexes prevent conflicts when multiple tasks access shared UI and player state data. |
| Resume-before-stop workaround | The audio component must briefly resume a paused track before stopping it and switching to another song. |
| I2S partial-write handling | Retrying incomplete I2S writes helps prevent audio data from being lost. |
| Mono-to-stereo duplication | Mono audio samples are duplicated across both stereo channels for output through the amplifier. |
| Local Wi-Fi configuration | Wi-Fi credentials are kept in a separate, Git-ignored `WifiSecrets.hpp` file to avoid exposing them in the repository. |

### Audio Format Adjustment

Initial MP3 files encoded at 48 kHz with approximately 260 kbps VBR caused distortion and playback issues. Converting them to 44.1 kHz, 128 kbps CBR stereo improved playback consistency across all 10 songs.

> [!NOTE]
> These decisions were based on actual hardware testing and issues encountered during project development.
---

## Limitations

Despite successfully implementing the main features, the project has some limitations:

- **Internet/Network Dependency:** The laptop and ESP32-S3 must remain connected to the same Wi-Fi hotspot for audio streaming.
- **Laptop Dependency:** The Python HTTP server must remain running while the audio player is in use.
- **Fixed Laptop IP:** The laptop's IP address is configured in `WifiSecrets.hpp`. If it changes, the configuration must be updated.
- **No Offline Playback:** Songs cannot be played when the laptop server is unavailable.
- **Unencrypted Streaming:** The project uses HTTP instead of HTTPS, so it is intended for use within a trusted local network.
- **No Gapless Playback:** Switching between songs may produce a short pause.
- **Limited Testing Automation:** Unit testing is performed manually, without an automated testing framework or CI pipeline.
- **Wokwi Not Used:** The project was tested using physical hardware rather than a Wokwi simulation.
- **Speaker Quality:** The small 8-ohm speaker has limited audio output, especially at higher volume levels. Around 50% volume provided better sound quality during testing.

---

## Future Improvements

The following improvements can be considered for future versions of the project:

- **mDNS Support:** Use a hostname instead of a fixed laptop IP address to make server access easier.
- **Automated Testing:** Add automated tests for button handling, playlist loading, and playback state transitions.
- **Continuous Integration:** Set up a CI pipeline to automatically build and check the project whenever changes are pushed.
- **Song Caching:** Cache the currently selected song on the ESP32-S3 to allow limited playback when the laptop server is unavailable.
- **Volume Persistence:** Store the last selected volume level using Non-Volatile Storage (NVS).
- **Playback Progress:** Add a progress indicator to the OLED display showing the current song's playback position.
- **Secure Streaming:** Implement HTTPS to protect audio data during transmission.
- **Improved Documentation:** Include more actual hardware photos, OLED screenshots, and serial monitor evidence.
- **Audio Hardware Upgrade:** Use a higher-quality speaker or audio output setup for better sound reproduction.

---

## References and Acknowledgments

### References

The following documentation, libraries, and resources were used during the development of this project:

1. **Espressif Systems.** [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/v5.5.0/esp32s3/).
2. **Espressif Systems.** [ESP32-S3 Technical Reference Manual](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf).
3. **PlatformIO.** [PlatformIO Documentation](https://docs.platformio.org/).
4. **ESP Audio Player.** [chmorgan/esp-audio-player](https://github.com/chmorgan/esp-audio-player).
5. **ESP Helix MP3 Decoder.** [chmorgan/esp-libhelix-mp3](https://github.com/chmorgan/esp-libhelix-mp3).
6. **nlohmann.** [JSON for Modern C++](https://github.com/nlohmann/json).
7. **Solomon Systech.** SSD1306 OLED Controller Datasheet.
8. **Texas Instruments.** [MAX98357A Digital Input Class-D Amplifier Datasheet](https://www.ti.com/lit/ds/symlink/max98357a.pdf).
9. **FreeRTOS.** [FreeRTOS Documentation](https://www.freertos.org/Documentation/RTOS_book.html).
10. **Python Software Foundation.** [Python HTTP Server Documentation](https://docs.python.org/3/library/http.server.html).
11. **Packt Publishing.** *Developing IoT Projects with ESP32*, 2nd Edition, Chapter 5. Used as a reference for the original Box-Lite project adaptation.

### Acknowledgments

**Asst. Prof. Paul Rodolf P. Castor, M.Sc.**  
For his guidance and support throughout the development of this project.

**AI Assistance**  
Claude, by Anthropic, and ChatGPT, by OpenAI, were used for setup guidance, code review, troubleshooting, and documentation drafting. The hardware implementation, testing, and results are my own.
