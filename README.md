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

This project is a custom **ESP32-S3 audio player** built from a bare dev board (not a commercial audio devkit). It plays MP3 songs that are **stored on a laptop** and **streamed over Wi-Fi**, rather than stored in the ESP32's flash memory.

The flow is:

```text
Button press
  → ESP32 builds a URL  (laptop IP + :8000 + filename from info.json)
  → Laptop HTTP server sends the MP3
  → ESP32 decodes the MP3 (esp-audio-player / libhelix-mp3)
  → Digital audio goes out over I2S to a MAX98357 amplifier
  → Speaker plays the sound, OLED shows the song title
```

Only the **playlist metadata** (`title` + `audio` filename) lives on the ESP32, in a 3 MB SPIFFS partition (`spiffs/info.json`). The ten MP3 files themselves (`01.mp3` … `10.mp3`) live on the laptop in the `audio-library\songs` folder and are served by Python's built-in HTTP server on port `8000`.

This design was chosen because MP3 files are large relative to ESP32 flash, and keeping them on the laptop makes changing songs during a presentation fast and simple: drop a file in the folder, rename it to the next number, update `info.json`, and reflash only when the playlist changes.

In simple terms: **the laptop is the library, the Python server is the librarian, the phone hotspot is the hallway, and the ESP32 is the listener who asks for one song at a time.**

## Features

- Stream 10 MP3 songs from a laptop over a phone hotspot (HTTP, port 8000)
- Play / pause with a single middle-button click
- Next / previous song with the right / left buttons (with wrap-around)
- Double-click the middle button to switch between **Playlist mode** and **Volume mode**
- Volume control in steps of 10, with mute / unmute
- Live OLED feedback: volume bar, wrapped song title, volume percentage, Play/Pause key, and pressed-state highlighting for Prev/Next keys
- Debounced button polling (30 ms) with single- and double-click detection (350 ms window)
- Safe switching while paused: the player resumes briefly so the audio component can stop cleanly, then starts the pending song
- Mono-file handling: mono PCM is duplicated to both stereo I2S slots so the amplifier never sums sound with silence
- Partial I2S writes are retried until the full frame is sent, preventing fast/distorted playback from dropped PCM

## Learning Objectives

By completing this project, students demonstrate:

1. **ESP-IDF project structure** — `CMakeLists.txt`, `sdkconfig.defaults`, custom partition tables, and component management (`idf_component.yml`, `dependencies.lock`).
2. **FreeRTOS task design** — creating tasks with `xTaskCreate`, choosing stack sizes and priorities, and blocking on queues instead of busy-waiting.
3. **Inter-task communication** — message queues (`xQueueCreate` / `xQueueSend` / `xQueueReceive`) and mutexes (`std::mutex`) for shared state.
4. **GPIO input handling** — pull-up inputs, software debounce, and distinguishing press, release, single-click, and double-click events.
5. **I2C peripheral interfacing** — driving an SSD1306 OLED at address `0x3C` over GPIO 8/9.
6. **I2S digital audio** — configuring clocks/slots, handling mono vs. stereo, volume scaling, and partial DMA writes.
7. **Wi-Fi station mode and HTTP streaming** — event-driven connection handling, reconnect on disconnect, and consuming an HTTP audio stream.
8. **JSON parsing on a microcontroller** — validating playlist data with nlohmann/json in a no-exceptions build.
9. **System integration and debugging** — tracing faults across buttons, display, network, decoder, amplifier, and speaker using serial logs (`ESP_LOGI/W/E`).

## System Architecture

The system has four layers:

| Layer | Responsibility |
|---|---|
| **Presentation** | Laptop static songs + Python HTTP server; phone hotspot provides the shared LAN |
| **Network** | ESP32 Wi-Fi station, IP event handling, HTTP stream open/close |
| **Application** | Button events, playlist navigation, UI mode, OLED rendering, player state |
| **Audio output** | MP3 decode (component task), PCM gain/mute, I2S DMA write, MAX98357 + speaker |

![System architecture](docs/images/fig2_system_architecture.png)

**Figure 2 — System architecture.** The ESP32 stores only playlist metadata in SPIFFS; bulk MP3 data stays on the laptop. This supports the engineering decision to trade flash usage for a streaming dependency that is acceptable because the laptop remains connected during the presentation.

Data flow for one play action:

1. `AppNav` loads `info.json` from SPIFFS into a `std::vector<Song_t>`.
2. `AppUi::makeAudioUrl()` concatenates `SONG_SERVER_BASE_URL` with the current filename (e.g. `01.mp3`).
3. `AppAudio` opens an HTTP stream (`audio_http_stream`) and hands its I/O handle to `audio_player_play_io()`.
4. The audio component decodes MP3 frames and calls back into `AppAudio` (`i2sClk`, `i2sWrite`) to push PCM into the I2S DMA channel.
5. Player callbacks post `PLAYING` / `PAUSED` / `STOPPED` events to the audio event queue; `AppUi` re-renders the OLED.

## FreeRTOS Architecture

ESP-IDF runs on FreeRTOS. This application creates **three tasks of its own**; the Wi-Fi/lwIP stack, HTTP client, and `esp-audio-player` component run as ESP-IDF-managed system tasks underneath.

| Task (name in code) | Stack | Priority | Role |
|---|---|---|---|
| `btn_poll` | 3 KB | 3 | Polls the 3 GPIOs every 10 ms, debounces, classifies clicks |
| `btn_evt` | 4 KB | 3 | Blocks on the button queue, handles events, re-renders OLED |
| `audio_evt` | 4 KB | 3 | Blocks on the audio queue, forwards events to `AppAudio`, re-renders OLED |
| *(component)* audio player task | managed by `chmorgan/esp-audio-player` (priority 5 in `audio_player_config_t`) | — | Decode loop + I2S clock/write callbacks |
| *(system)* Wi-Fi / lwIP / event loop | ESP-IDF defaults | — | Station connection, DHCP, TCP/HTTP transport |

![FreeRTOS communication](docs/images/fig3_freertos_communication.png)

**Figure 3 — FreeRTOS task-communication diagram.** Blocking queues decouple the fast (10 ms) button poller and the audio callbacks from slower OLED work, so rendering never blocks audio. Mutexes (`m_ui_access`, `m_state_mutex`) protect the only two pieces of genuinely shared mutable state.

Why three small tasks instead of one big loop? Because audio streaming, Wi-Fi, and button timing are independent concerns. A single blocking loop would either miss button presses while rendering the OLED, or stutter audio while waiting for the network. Queues let each producer work at its own rate.

## Hardware / Simulated Components

| Component | Detail | Role in this design |
|---|---|---|
| ESP32-S3 dev board | N16R8 (16 MB flash, 8 MB PSRAM), ESP-IDF v5.4.4 | Main controller: Wi-Fi STA, FreeRTOS, JSON playlist, I2S master |
| SSD1306 OLED 0.96″, 128×64 | I2C, address `0x3C` | Shows volume bar, song title, volume %, Play/Pause and Prev/Next keys |
| MAX98357 I2S amplifier | Class-D, `VIN` = 5 V, `SD` tied to 3V3 | Converts I2S PCM to amplified analog audio; SD high keeps it enabled |
| Speaker | 8 Ω, 3 W | Final audio output |
| 3× push buttons | GPIO → GND, internal pull-ups | Prev / Play-Pause-Mode / Next (active-low) |
| 100 µF capacitor (optional) | Across amplifier `VIN`–GND | Smooths the amplifier supply; reduces buzz on thin speakers |
| Laptop | Python `http.server`, port 8000 | Serves `01.mp3`…`10.mp3` from the `songs` folder |
| Phone hotspot | WPA2-PSK | Shared LAN so ESP32 and laptop can reach each other |
| USB data cable | USB-C/micro (board-dependent) | Build upload (`idf.py flash`) and serial monitor |

**Simulated equivalents (Wokwi):** the ESP32-S3, SSD1306 OLED, buttons, and wiring can be simulated for UI/navigation logic. The MAX98357 + speaker and the *external laptop HTTP server* are the parts that simulation handles least faithfully — see [Running the Wokwi Simulation](#running-the-wokwi-simulation).

![Wokwi-style circuit](docs/images/fig1_circuit_wiring.png)

**Figure 1 — Wokwi circuit image (pin-accurate wiring).** Every wire matches `main/Config.hpp`: OLED on GPIO 8/9, I2S on GPIO 4/5/6, buttons on GPIO 1/2/42. The dashed concept at top-left is the wireless HTTP link — the one connection that cannot be drawn as a physical wire.

## Pin Configuration

All pins are defined in one place, `main/Config.hpp`. **Do not move pins in individual files** — change them here only.

| Signal | GPIO | Peripheral / pin | Notes |
|---|---|---|---|
| OLED SDA | GPIO 8 | SSD1306 SDA | I2C data |
| OLED SCL | GPIO 9 | SSD1306 SCL | I2C clock, address `0x3C` (`OLED_ADDR`) |
| I2S BCLK | GPIO 4 | MAX98357 BCLK | Bit clock |
| I2S LRC (WS) | GPIO 5 | MAX98357 LRC | Word-select / left-right clock |
| I2S DIN | GPIO 6 | MAX98357 DIN | Serial audio data |
| Button LEFT | GPIO 1 | Button to GND | Prev (playlist mode) / volume down (volume mode) |
| Button MID | GPIO 2 | Button to GND | Play/Pause or Mute; double-click toggles mode |
| Button RIGHT | GPIO 42 | Button to GND | Next (playlist mode) / volume up (volume mode) |

Power wiring:

- OLED `GND→GND`, `VCC→3V3`
- MAX98357 `VIN→5V`, `GND→GND`, `SD→3V3`, `GAIN` unconnected
- Speaker wires into the amplifier screw terminal
- Each button between its GPIO and `GND` (internal pull-ups enabled in `AppButton`)

## Task Design

| Task | Created in | Blocking call | Period / trigger | Owns |
|---|---|---|---|---|
| `btn_poll` (`AppButton::pollTask`) | `AppButton::init()` | `vTaskDelay(10 ms)` | Every 10 ms | GPIO sampling, debounce counters, click classifier |
| `btn_evt` (`AppUi::buttonEventTask`) | `AppUi::init()` | `xQueueReceive(..., portMAX_DELAY)` | On button event | UI mode, navigation calls, volume/mute calls, `render()` |
| `audio_evt` (`AppUi::audioEventTask`) | `AppUi::init()` | `xQueueReceive(..., portMAX_DELAY)` | On player event | Play/pause display state, pending-URL handoff |
| Audio component task | `audio_player_new()` in `AppAudio::init()` | Internal to component | Continuous while playing | HTTP read → MP3 decode → `i2sWrite` callback |

Design rules applied:

- **No busy-waiting.** Event tasks sleep in `xQueueReceive` until work arrives.
- **Short critical sections.** `m_state_mutex` in `AppAudio` is held only to read/update player state and pending-URL flags — never while doing network I/O.
- **Rendering is serialized.** Both event tasks funnel through `AppUi::render()` under `m_ui_access`, so the OLED framebuffer is never drawn by two tasks at once.
- **Failure is loud.** If any `xTaskCreate` or `xQueueCreate` fails, `init()` returns `false` and `app_main` logs the failure instead of continuing in a half-started state.

## Inter-Task Communication

Two **message queues** (depth 10 each) and two **mutexes**:

| Mechanism | Producer → Consumer | Payload | Why a queue/mutex and not a shared variable |
|---|---|---|---|
| Button event queue | `btn_poll` → `btn_evt` | `eBtnEvent` (`L_PRESSED`, `L_RELEASED`, `M_CLICK`, `M_DCLICK`, `R_PRESSED`, `R_RELEASED`) | Button timing (10 ms) must not be coupled to OLED render time; events are ordered and must not be lost |
| Audio event queue | Audio callback → `audio_evt` | `eAudioEvent` (`PLAYING`, `PAUSED`, `STOPPED`) | The component callback runs in the decoder task; the UI must react asynchronously without blocking decode |
| `m_ui_access` (`std::mutex`) | `btn_evt` ⇄ `audio_evt` | Protects UI state + OLED | Two tasks can both call `render()`; the mutex serializes framebuffer access |
| `m_state_mutex` (`std::mutex`) | UI tasks ⇄ audio callback | Player state, current/pending URL, pending-stop flags | `STOPPED` handoff (close old stream → start pending URL) must be atomic |

Queue sends use a **zero timeout** (`xQueueSend(..., 0)`): if a queue is momentarily full, the producer drops the event rather than blocking the audio path. This is deliberate — blocking the decoder on a UI queue could cause audible dropouts.

The Wi-Fi layer deliberately does **not** use a queue: it uses the ESP-IDF **event loop** (`WIFI_EVENT_STA_START`, `WIFI_EVENT_STA_DISCONNECTED`, `IP_EVENT_STA_GOT_IP`), reconnecting automatically on disconnect. The playlist itself is read once at startup (`AppNav::init`) and then treated as read-only, so it needs no synchronization at all.

## State Machine

There are two cooperating state machines: the **player state** (in `AppAudio` + the audio component) and the **UI mode** (in `AppUi`).

**Player states:** `IDLE/STOPPED → STARTING → PLAYING ⇄ PAUSED`, with a `SWITCHING` side-path for changing songs, and `STOPPED` as the cleanup state that closes the HTTP stream and starts any pending URL.

**UI modes:** `PLAYLIST` (middle click = play/pause) ⇄ `VOLUME` (middle click = mute, left/right = volume), toggled by middle double-click.

![State machine](docs/images/fig4_state_machine.png)

**Figure 4 — State-machine diagram.** The pause-then-switch path is the non-obvious part: the audio component consumes `STOP` while paused without leaving `PAUSE`, so `AppAudio` first resumes, waits for the `PLAYING` callback, then stops — guaranteeing the old stream is cleaned up before the next URL starts. This fixed the "press Next while paused and nothing happens" bug during development.

Transition summary:

| From | Event | To | Action |
|---|---|---|---|
| IDLE | Play / Next (active) | STARTING | Open HTTP stream, `audio_player_play_io()` |
| STARTING | `PLAYING` callback | PLAYING | Clear `m_start_pending`, OLED shows "Pause" |
| PLAYING | Middle click | PAUSED | `audio_player_pause()` + pause HTTP stream |
| PAUSED | Middle click | PLAYING | `audio_player_resume()` + resume HTTP stream |
| PLAYING/PAUSED | Next/Prev | SWITCHING | Store pending URL; stop (resume-then-stop if paused) |
| SWITCHING | `STOPPED` callback | STARTING | Close old stream, open pending URL |
| PLAYING | Stream ends / error | STOPPED | Close stream, OLED shows "Play" |

## Repository Structure

```text
audio_player/
├── CMakeLists.txt              # Project entry (ESP-IDF project.cmake)
├── partitions.csv              # Custom table: nvs / phy / factory 2M / storage SPIFFS 3M
├── sdkconfig.defaults          # Target esp32s3, 16 MB flash, MP3+WAV+HTTP enabled
├── dependencies.lock           # Locked component versions (audio player 2.0.1, helix-mp3 1.0.3)
├── README.md                   # This file
├── docs/images/                # Figures 1–5 used by this README
├── spiffs/
│   └── info.json               # Playlist: [{title, audio}, ...] — the only file the ESP32 needs
└── main/
    ├── CMakeLists.txt          # Component sources + SPIFFS image rule
    ├── idf_component.yml       # Declares chmorgan/esp-audio-player dependency
    ├── audio_player.cpp        # app_main(): NVS, SPIFFS mount, init order
    ├── Config.hpp              # ALL pin numbers (single source of truth)
    ├── AppButton.hpp           # btn_poll task: debounce + click classification
    ├── AppNav.hpp              # Playlist load/validate (nlohmann/json)
    ├── AppUi.hpp               # btn_evt + audio_evt tasks, OLED rendering, URL building
    ├── AppAudio.hpp            # I2S setup, gain/mute, pause-switch state handling
    ├── AppWifi.hpp             # Wi-Fi station + event handler + reconnect
    ├── Ssd1306.hpp             # Minimal SSD1306 I2C driver used by the UI
    ├── json.hpp                # nlohmann/json (vendored, header-only)
    ├── WifiSecrets.hpp         # LOCAL ONLY — hotspot SSID/password + server URL (git-ignored)
    └── WifiSecrets.example.hpp # Template: copy to WifiSecrets.hpp and fill in
```

A separate folder outside this repo, `audio-library\songs\`, holds the actual MP3 files (`01.mp3` … `10.mp3`) plus `start_song_server.bat`, which serves that folder on port 8000. It is intentionally **not** part of the ESP-IDF project.

## Getting Started

### Prerequisites

- ESP-IDF **v5.4.4** (with the ESP-IDF PowerShell/terminal environment loaded, prompt shows `(venv)`)
- Python 3 (`py` launcher on Windows) for the laptop song server
- ESP32-S3 dev board, USB data cable, SSD1306 OLED, MAX98357 + speaker, 3 buttons, breadboard/jumpers
- A phone with a mobile hotspot, and the ten MP3 files in `audio-library\songs\`

### One-time setup

1. **Create your local secrets file** (never commit it):

   ```powershell
   Copy-Item main\WifiSecrets.example.hpp main\WifiSecrets.hpp
   # then edit WifiSecrets.hpp: SSID, PASSWORD, and SONG_SERVER_BASE_URL
   ```

2. **Check the laptop's hotspot IP.** Connect the laptop to the phone hotspot, then:

   ```cmd
   ipconfig
   ```

   Note the active Wi-Fi adapter's **IPv4 Address** (e.g. `192.168.162.23`), and set:

   ```cpp
   inline constexpr char SONG_SERVER_BASE_URL[] = "http://192.168.162.23:8000/";
   ```

   `0.0.0.0` must **never** be used here — it means "listen on all interfaces" and is only valid for the server's `--bind` flag.

3. **Start the song server** (keep this window open during playback):

   ```powershell
   cd C:\audio-library\songs
   py -m http.server 8000 --bind 0.0.0.0
   ```

   Or double-click `audio-library\start_song_server.bat`, which does the same thing.

4. **Verify the server** in a browser on the laptop: open `http://127.0.0.1:8000/` — you should see `01.mp3` … `10.mp3`. (On the phone/ESP32 you would use the laptop's real IP instead of `127.0.0.1`.)

## Building the Project

```powershell
cd C:\audio_player
idf.py set-target esp32s3   # first time only; creates sdkconfig from sdkconfig.defaults
idf.py build
idf.py -p COM13 flash monitor   # replace COM13 with your board's port
```

Notes:

- The first build downloads the audio component; an internet connection is required once. Afterwards, `managed_components\` caches it locally.
- `build\` is generated output (~170 MB). Delete it freely to clean the tree; `idf.py build` recreates it. Keep it only if you want to reflash the current `audio_player.bin` / `storage.bin` without rebuilding.
- `sdkconfig` is generated from `sdkconfig.defaults` — edit the `.defaults` file for changes you want to keep.
- Press `Ctrl+]` to exit the serial monitor. Common log tags: `wifi`, `nav`, `ui`, `audio`, `button`.

## Running the Wokwi Simulation

Wokwi is useful for exercising the **UI and navigation logic** (buttons, OLED rendering, mode switching) without hardware. It is **not** a faithful substitute for the full audio path.

What works well in simulation:

- ESP32-S3 boot, SPIFFS playlist load, OLED drawing (SSD1306 over I2C)
- Button debounce, single/double-click classification, playlist/volume modes
- Serial log inspection of the state machine

What does **not** simulate faithfully:

- **Wi-Fi streaming from your real laptop.** Wokwi has no access to your LAN HTTP server, so `SONG_SERVER_BASE_URL` requests will fail/time out in simulation. Expect `audio` errors about opening the HTTP stream.
- **MAX98357 + speaker audio quality.** There is no real amplifier/speaker path; treat any simulated audio as stubbed.
- **Hotspot/IP addressing.** `WifiSecrets.hpp` values are real-network values; in Wokwi they simply won't resolve.

Recommended simulation workflow: build the firmware (`idf.py build`), load the `.bin` + partition/SPIFFS image into Wokwi's ESP32-S3 with the OLED and three buttons wired per Figure 1, then verify navigation and OLED rendering. Use the real hardware + laptop server (sections above) for any claim about streaming, decoding, or sound quality.

![Circuit wiring](docs/images/fig1_circuit_wiring.png)

**Figure 1 (repeated for clarity) — Wokwi circuit image.** Use this exact wiring in Wokwi: OLED SDA/SCL on GPIO 8/9, buttons on GPIO 1/2/42 to GND. If the simulated OLED stays blank, SDA/SCL are swapped or the address differs — the driver uses `0x3C`, and some modules need `0x3D` (`OLED_ADDR` in `Config.hpp`).

## Unit Testing

There is **no automated host-side unit-test suite in this repository yet** — this is stated openly so a reviewer does not mistake manual checks for automated coverage. Verification during development was done with targeted manual tests (see next section) plus serial-log inspection.

The most testable units, and how they were checked by hand:

| Unit | Manual check performed | Expected result |
|---|---|---|
| `AppNav::init` | Corrupt/empty `info.json`, missing `title` | Logs `nav` error, `m_nav_ready=false`, OLED shows "List unavailable" |
| `AppButton` debounce | Rapid bounce / slow press on each button | Exactly one `PRESSED`/`RELEASED` pair per physical actuation |
| Click timing | Single vs. double middle click | Single = play/pause after 350 ms window; double = mode toggle |
| `AppAudio` gain/mono | Play a mono file, raise volume to 100 | Both channels carry signal; no distortion from dropped frames |
| Pause→Next | Pause, then Next | Old stream stops, new song starts (resume-then-stop path) |

**Future test harness (planned):** extract `AppNav` validation and the button classifier into plain C++ functions compilable on the host, then add googletest/Unity cases for malformed JSON variants and click-timing edge cases. The component's own host tests live under `managed_components\chmorgan__esp-audio-player\test\` and are not part of this project's tests.

## Static Code Analysis

No CI pipeline is configured in this repository. The checks that *are* practical locally, and were used informally during development:

```powershell
# 1. Clean build with warnings visible — treat new warnings in main\ as defects
idf.py build

# 2. cppcheck over first-party sources (managed_components\ excluded: it is vendored)
cppcheck --enable=all --suppress=missingIncludeSystem main/

# 3. clang-format style consistency (optional, if configured)
clang-format --dry-run --Werror main/*.hpp main/*.cpp
```

Manual review points applied during development (use this as a checklist):

- Every `esp_err_t` result is checked or explicitly handled with `ESP_ERROR_CHECK`.
- Every `xTaskCreate` / `xQueueCreate` failure path frees previously allocated resources (`vQueueDelete`, `vTaskDelete`).
- No credentials in tracked files: `WifiSecrets.hpp` is in `.gitignore`; only `WifiSecrets.example.hpp` (placeholders) is committed.
- Shared state is always under a mutex; queues are never sent to while holding `m_state_mutex` across a blocking call.

## Functional Verification

End-to-end checks performed on real hardware (ESP32-S3 + OLED + MAX98357 + phone hotspot + laptop server):

1. **Boot:** serial shows SPIFFS mounted, Wi-Fi connected (`IP_EVENT_STA_GOT_IP` logs the base URL), OLED renders the first song title and volume.
2. **Play/Pause:** middle click starts `01.mp3`; OLED flips between "Play"/"Pause"; second click pauses the HTTP stream without stutter on resume.
3. **Navigate while playing:** Next/Prev change tracks immediately (stop → pending URL → start).
4. **Navigate while idle:** Next/Prev only move the selection/title; no audio starts until Play is pressed.
5. **Navigate while paused:** the resume-then-stop path switches tracks correctly (regression test for the earlier pause-switch bug).
6. **Volume mode:** double-click middle → double-bordered volume bar; left/right step volume by 10; middle click mutes/unmutes and the bar shows `MUTE`.
7. **Wrong-IP failure mode:** with a stale base URL, the `audio` log shows the HTTP open failure and the UI stays responsive — confirming the failure is in addressing/server, not in the UI or decoder.
8. **Server-down failure mode:** closing the Python server window stops new streams but the device remains controllable; restarting the server restores playback without reflashing.

![Finished system](docs/images/fig5_finished_system.png)

**Figure 5 — Finished-system screenshot (rendered view of the running UI).** The frame shows exactly what `AppUi::render()` draws: a volume bar at 50%, the wrapped song title, the filled "Pause" key while playing, and the Prev/Next keys. Replace this rendered figure with a photograph of your wired hardware (with the same UI state visible) before submission if your rubric requires a photo.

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
