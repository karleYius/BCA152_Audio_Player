<div align="center">

# 🎵 ESP32-S3 Laptop-Streamed Audio Player

**A Wi-Fi-enabled audio player built with ESP-IDF and FreeRTOS**

Stream and play MP3 songs directly from your laptop over Wi-Fi. Control playback and volume using physical buttons, while an SSD1306 OLED displays the current song and player status.

![ESP32-S3](https://img.shields.io/badge/Board-ESP32--S3-E7352C?logo=espressif&logoColor=white)
![ESP-IDF](https://img.shields.io/badge/Framework-ESP--IDF-blue)
![FreeRTOS](https://img.shields.io/badge/RTOS-FreeRTOS-6DB33F)
![Audio](https://img.shields.io/badge/Audio-MP3_Streaming-orange)
![Display](https://img.shields.io/badge/Display-SSD1306-blue)
![Output](https://img.shields.io/badge/Audio_Output-MAX98357A-purple)

</div>

---
## Project Overview

The **ESP32-S3 Laptop-Streamed Audio Player** is an embedded audio player that streams MP3 songs from a laptop to an ESP32-S3 over Wi-Fi.

The laptop acts as the audio server, hosting the MP3 files through a local Python HTTP server. The ESP32-S3 connects to the same phone hotspot, retrieves the selected song, decodes the MP3 audio, and plays it through a MAX98357 amplifier connected to a speaker.

An SSD1306 OLED display provides a simple interface for viewing the current song, volume level, and playback status. Physical buttons allow users to navigate the playlist, play or pause songs, and adjust the volume.

Only the playlist information is stored on the ESP32 using SPIFFS. The actual MP3 files remain on the laptop and are streamed when selected.

---

## Key Features

- **Wi-Fi Audio Streaming** – Streams MP3 files directly from a laptop through a local HTTP server.
- **MP3 Playback** – Decodes streamed MP3 audio and plays it through a MAX98357 amplifier and speaker.
- **Playlist Navigation** – Browse and switch between 10 available songs using physical buttons.
- **Playback Control** – Play, pause, and resume the currently selected song.
- **Volume Control** – Increase, decrease, and mute the audio volume.
- **OLED Interface** – Displays the song title, playback status, and volume level using an SSD1306 display.
- **Dual Operating Modes** – Switch between playlist navigation and volume control modes.
- **FreeRTOS Task Management** – Uses separate tasks and queues to handle button inputs and audio events.
- **SPIFFS Playlist Storage** – Stores playlist information on the ESP32 while keeping the actual MP3 files on the laptop.

---

## Learning Objectives

- Understand how to develop an ESP32-S3 application using ESP-IDF and FreeRTOS.
- Learn how to stream MP3 audio over Wi-Fi using HTTP.
- Understand how to decode MP3 audio and output sound through an I2S amplifier.
- Apply FreeRTOS tasks, queues, and mutexes for managing concurrent operations.
- Implement physical button controls with debouncing and click detection.
- Develop an OLED-based user interface using the SSD1306 display.
- Understand how to organize playlist information using SPIFFS.
- Practice debugging, hardware testing, and validating an embedded audio system.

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
└── main/
    ├── audio_player.cpp
    ├── Config.hpp
    ├── AppButton.hpp
    ├── AppNav.hpp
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

Unit testing was performed through manual testing of the audio player's core functions and behavior.

### Test Cases

| Test Case | Expected Result | Status |
|---|---|---|
| Load valid `info.json` | Playlist information loads correctly. | Passed |
| Load empty `info.json` | Player handles the empty playlist without crashing. | Passed |
| Load corrupted `info.json` | Invalid playlist data is handled safely. | Passed |
| Button debouncing | One press produces only one button event. | Passed |
| Single-click detection | Button click triggers the assigned action. | Passed |
| Double-click detection | Middle button switches between playlist and volume modes. | Passed |
| Play/Pause | Playback starts, pauses, and resumes correctly. | Passed |
| Next/Previous | Player switches to the selected song. | Passed |
| Change song while paused | Current track stops before the next song starts. | Passed |
| Volume and mute | Volume changes in steps of 10, and mute/unmute works. | Passed |

### Testing Approach

- Tested button inputs and click detection.
- Checked playlist loading and invalid JSON handling.
- Verified playback state transitions.
- Tested song navigation while playing and paused.
- Verified volume adjustment and mute behavior.

> [!NOTE]
> These tests were performed manually on the actual hardware. The project does not currently include an automated unit testing framework.

---
## Static Code Analysis

Static code analysis and code reviews were performed to check the reliability and maintainability of the project.

### Analysis Performed

| Area | Verification |
|---|---|
| Build validation | Checked for compilation errors using PlatformIO. |
| Error handling | Reviewed `esp_err_t` return values and error-handling paths. |
| Task management | Reviewed FreeRTOS task creation and task execution. |
| Queue handling | Checked queue operations and failure handling. |
| Mutex usage | Reviewed shared resource access and synchronization. |
| Blocking operations | Checked for blocking calls that could affect task execution. |
| Credential security | Verified that local Wi-Fi credentials are excluded from Git. |

### Results

- Project builds successfully using PlatformIO.
- Reviewed error-handling paths for ESP-IDF functions.
- Checked FreeRTOS task and queue operations.
- Verified mutex usage when accessing shared resources.
- Confirmed that `WifiSecrets.hpp` is excluded through `.gitignore`.

> [!NOTE]
> Static analysis was performed through build validation and manual code review. No dedicated static analysis report or automated CI pipeline was used.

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

| # | Decision | Alternatives considered | Rationale |
|---|---|---|---|
| 1 | **Stream MP3s from a laptop over HTTP** instead of storing them in SPIFFS | Store MP3s in the 3 MB SPIFFS partition; SD card; internal flash | 10 songs exceed comfortable flash use and the original animal-sample build proved storage-in-flash was inflexible. SD added hardware/code complexity. The laptop is already present and connected during presentations, so streaming gives a large library with zero on-device storage cost. Trade-off: requires same-network + running server (documented in Limitations). |
| 2 | **Keep only playlist metadata (`info.json`) on-device** | Embed titles in code; fetch playlist over HTTP | SPIFFS JSON lets the professor/grader edit titles and filenames without recompiling logic, and `AppNav` validates the format at boot with clear log errors. |
| 3 | **Three FreeRTOS tasks + two queues** instead of an interrupt-driven button handler or a single loop | GPIO interrupts; one super-loop | Polling at 10 ms with 30 ms debounce is simple and robust for human-speed buttons; queues decouple producers from the slower OLED render so audio never waits on I2C. |
| 4 | **Resume-then-stop for pause→switch** | Force-stop directly; restart device task | The audio component consumes `STOP` while paused without a `STOPPED` callback, deadlocking naive switches. Resuming first lets the normal stop/cleanup path run — a workaround grounded in observed component behavior, verified by regression test #5 above. |
| 5 | **Retry partial I2S DMA writes; convert tick timeout to ms** | Drop partial frames; pass timeout through unchanged | Dropped PCM frames caused fast/distorted playback; the component passes FreeRTOS ticks (100 Hz) where the I2S driver expects milliseconds, so the conversion is required for correct timeouts. |
| 6 | **Duplicate mono PCM to both stereo slots** | Let the amplifier average mono with silence | Keeps the I2S channel always stereo (simpler clocking) with no volume loss on mono files. |
| 7 | **Secrets in a git-ignored header + committed example template** | Hard-code SSID/password in tracked code | Hotspot credentials are presentation-local and must never be committed. `WifiSecrets.example.hpp` documents the required shape without leaking values. |
| 8 | **Custom minimal SSD1306 driver** (`Ssd1306.hpp`) instead of pulling in an LVGL/SquareLine stack | LVGL + SquareLine (original Box-Lite design) | The target is a bare ESP32-S3 with a 0.96″ OLED, not a Box-Lite touchscreen. A small driver keeps build time, flash, and complexity proportionate to a 128×64 monochrome display. |

## Limitations

Be ready to defend these honestly:

1. **Streaming dependency.** Playback requires: laptop on, Python server running, laptop IP unchanged (or `WifiSecrets.hpp` updated + reflash), and ESP32 + laptop on the same hotspot. There is no offline playback of the MP3s.
2. **Hard-coded base URL.** The laptop IP is compiled in. A DHCP change breaks streaming until the header is edited and the firmware reflashed. (Mitigation: hotspot DHCP reservations or mDNS — see Future Improvements.)
3. **HTTP only, no HTTPS.** Appropriate for a local hotspot demo; not suitable for untrusted networks. Audio is also not encrypted.
4. **Single-stream playback.** One song at a time; no gapless transition, crossfade, or queue-ahead buffering beyond the component's internal buffering.
5. **No automated test suite yet.** Verification is manual/hardware-based (see Unit Testing). There is no CI.
6. **Wokwi fidelity limits.** Simulation validates UI/navigation logic but not real Wi-Fi streaming or amplifier/speaker quality.
7. **Speaker quality ceiling.** A small 8 Ω speaker is thin/buzzy at high volume; the design mitigates this with the 100 µF supply capacitor and sane volume defaults (50%).
8. **Legacy assets.** Older animal-sample MP3/PNG files may still exist under `spiffs\` from the original Box-Lite-based design. They are not used by the current streamed playlist (which reads only `info.json`) and can be removed after confirming no demo depends on them — `info.json` itself must be kept.
9. **Security of the phone hotspot.** Anyone who knows the SSID/password on the same hotspot can reach port 8000 and list/download the songs. Acceptable for a classroom demo; not for production.

## Future Improvements

1. **mDNS / static DHCP reservation** so the laptop is reachable as `http://audio-player.local:8000/` without recompiling when its IP changes.
2. **On-device caching of the last-played song** in SPIFFS so a power/network hiccup does not silence a presentation.
3. **Host-side unit tests** for `AppNav` validation and button click classification, plus a CI workflow running `idf.py build` and cppcheck.
4. **Gapless/crossfade switching** and a proper playback queue instead of immediate stop/start.
5. **Volume persistence** via NVS so the device reboots at the presenter's preferred level.
6. **Rich UI:** album art or a progress bar on the OLED, and a scrolling title for very long names (current UI wraps to two lines and truncates with `...`).
7. **Secure transport option:** HTTPS with a locally generated certificate for trusted-network deployments.
8. **Replace Figure 5** with a real photograph of the finished wired hardware, and Figure 1 with an actual Wokwi screenshot export, before final submission.

## References and Acknowledgments

**References**

- Espressif Systems, *ESP-IDF Programming Guide v5.4.4* — build system, SPIFFS, Wi-Fi station mode, I2S driver.
- Espressif Systems, *ESP32-S3 Technical Reference Manual* — GPIO, I2C, and I2S peripheral behavior.
- chmorgan, *esp-audio-player* component (v2.0.1) and *esp-libhelix-mp3* (v1.0.3), ESP Component Registry — HTTP streaming, MP3 decoding, and the callback interface used in `AppAudio.hpp`.
- nlohmann, *JSON for Modern C++* (`main/json.hpp`, vendored) — playlist parsing in `AppNav.hpp`.
- SSD1306 datasheet (Sitronix) — 128×64 OLED command set implemented in `Ssd1306.hpp`.
- MAX98357A datasheet (Maxim/Analog Devices) — I2S amplifier pinout and `SD`/`GAIN` behavior.
- FreeRTOS documentation — queues, mutexes, and task creation semantics.
- Python Software Foundation, `http.server` module documentation — the laptop-side static file server.
- *Developing IoT Projects with ESP32* (2nd ed., Packt), Chapter 5, "Project — Audio Player" — the original Box-Lite project this design was adapted from (bare-board OLED/button/streaming rework is the team's own).

**Acknowledgments**

- The course laboratory (BCA152) for the original project brief and hardware allowance.
- The ESP-IDF and component authors whose libraries made Wi-Fi streaming and MP3 decoding feasible on a bare ESP32-S3.
- Panelists and classmates whose hardware tests surfaced the pause-switching and distorted-playback bugs documented in the Engineering Decisions section.
