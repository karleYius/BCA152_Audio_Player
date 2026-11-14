# ESP32-S3 Audio Player

An animal-sound audio player built on an **ESP32-S3** with a small **OLED screen**, **three push buttons**, and a **MAX98357 amplifier with a speaker**. It plays MP3 animal sounds (dog, donkey, goose, sheep), shows the current animal and volume on the display, and is fully controlled with the three buttons.

BCA152 - Laboratory 4

---

## Demo

### Demo video

> **[Watch the demo video] (https://drive.google.com/file/d/16wBPs3yhXLc_cC3bIZsvsZMXtDJgs90h/view?usp=sharing)**

### Circuit

### Circuit wiring <img width="3000" height="4000" alt="circuit_wiring" src="https://github.com/user-attachments/assets/824a8fa9-fa7d-4e19-a0f6-af3c9f3505a3" />
)

---

## Features

- Play and pause an MP3 sound with one button
- Move to the next or previous animal in the playlist
- Volume control in steps of 10, with mute and unmute
- Live status on the OLED: volume bar, animal name, volume percentage, and Play/Pause state
- Double-click on the middle button switches between **playlist mode** and **volume mode**
- The active control is highlighted on the screen
- Sound files and the animal list are stored in the board's flash memory

---

## Hardware

- ESP32-S3 board (N16R8: 16 MB flash, 8 MB PSRAM)
- 0.96 inch SSD1306 OLED, 128x64, I2C (4 pins)
- MAX98357 I2S amplifier module
- 8 ohm, 3 W speaker
- 3 push buttons
- Breadboard and jumper wires
- 100 uF capacitor across the amplifier's power pins (optional, makes the sound smoother)
- USB data cable

---

## Wiring

### OLED (I2C)

- OLED GND to board GND
- OLED VCC to board 3V3
- OLED SDA to GPIO 8
- OLED SCL to GPIO 9

### MAX98357 amplifier (I2S)

- VIN to board 5V
- GND to board GND
- DIN to GPIO 6
- BCLK to GPIO 4
- LRC to GPIO 5
- SD to board 3V3 (keeps the amplifier switched on)
- GAIN: not connected
- Speaker wires in the amplifier's screw terminal
- Optional: 100 uF capacitor between VIN and GND (the striped leg goes to GND)

### Buttons

Each button connects between a GPIO pin and GND. The internal pull-up resistors are used, so no external resistors are needed.

- Left button: GPIO 1
- Middle button: GPIO 2
- Right button: GPIO 42

All pins are set in one place: `main/Config.hpp`.

---

## Controls

**Playlist mode** (default, the Play box is filled)

- Left button: previous animal
- Middle button, single click: play or pause
- Right button: next animal

**Volume mode** (the volume bar has a double border)

- Left button: volume down
- Middle button, single click: mute or unmute
- Right button: volume up

**Double-click the middle button** to switch between the two modes.

---

## Software

- ESP-IDF v5.4.4
- [chmorgan/esp-audio-player](https://components.espressif.com/components/chmorgan/esp-audio-player) for MP3 playback (downloaded automatically on the first build)
- [nlohmann/json](https://github.com/nlohmann/json) to read the animal list (`main/json.hpp`, included in the project)
- A small OLED driver written for this project (`main/Ssd1306.hpp`)

### Project structure

```
audio_player/
  CMakeLists.txt
  partitions.csv          custom partition table (3 MB "storage" partition)
  sdkconfig.defaults      board and library settings
  spiffs/                 sound files (.mp3), images, and info.json (animal list)
  main/
    CMakeLists.txt
    idf_component.yml     downloads the audio library
    audio_player.cpp      program entry point
    Config.hpp            all pin numbers
    Ssd1306.hpp           OLED driver and text drawing
    AppButton.hpp         button reading, debounce, single and double click
    AppAudio.hpp          MP3 playback through I2S, volume and mute
    AppNav.hpp            animal list and current selection
    AppUi.hpp             connects buttons, audio, and the display
    json.hpp              JSON library
```

---

## Build and flash

1. Install ESP-IDF v5.4.4 and open the ESP-IDF terminal (on Windows, a PowerShell with the ESP-IDF environment loaded, so the prompt shows `(venv)`).
2. Go to the project folder:

```
cd audio_player
```

3. Select the chip. This also creates `sdkconfig` from `sdkconfig.defaults`:

```
idf.py set-target esp32s3
```

4. Build (the first build downloads the audio library, so an internet connection is needed):

```
idf.py build
```

5. Connect the board with a USB data cable. Find its serial port (on Windows, in Device Manager under Ports) and flash. Replace `COM13` with your own port:

```
idf.py -p COM13 flash monitor
```

Press `Ctrl+]` to leave the serial monitor.

---

## Troubleshooting

- **The OLED stays blank.** Check that VCC is on 3V3 and that SDA and SCL are on GPIO 8 and 9. If the SDA and SCL wires are swapped, the screen will not answer. Some modules use the I2C address `0x3D`; change `OLED_ADDR` in `main/Config.hpp` if so.
- **No sound.** Connect the amplifier's SD pin to 3V3. Check VIN on 5V, and BCLK, LRC, DIN on GPIO 4, 5, 6. Check that the volume is not at 0 and that MUTE is not showing.
- **Thin or buzzy sound.** A small speaker has little bass. Mount it on a closed box, keep the volume at or below about 70, and add a capacitor across the amplifier's power pins.
- **`idf.py` is not recognized.** Open the ESP-IDF terminal, or load the ESP-IDF environment script before running `idf.py`.
- **The COM port is denied.** Close any other serial monitor that is still open, then try again.

---

## Credits

This project is based on Chapter 5, "Project - Audio Player", of *Developing IoT Projects with ESP32* (2nd edition, Packt Publishing). The original project runs on the ESP32-S3-Box-Lite. This version was reworked for a bare ESP32-S3 board with an SSD1306 OLED, push buttons, and a MAX98357 amplifier, so the display, button, and audio code were rewritten.
