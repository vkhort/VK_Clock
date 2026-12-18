# VK_Clock — Universal Smart Watch Firmware & Watchface Builder for ESP32-S3

[Russian version (README_RU.md)](README_RU.md)

**VK_Clock** is a modular firmware for building desktop and wearable watches based on **ESP32-S3**, supporting displays of various resolutions and shapes (rectangular and round). The key feature of the project is **DialEditor**, an interactive browser-based watchface builder that lets you configure the position, scale, and behavior of watch hands or digital segments in real time directly from your PC without reflashing the microcontroller.

---

## Live Demonstration

### 1. Watchface Examples on Display
The **VK_Clock** rendering engine draws a watchface supporting 4 types of hands (hour, minute, second, subdial) with smooth rotation and transparency (`0xF81F`), as well as 4 types of segment indicators (7-segment for digits and 14-segment for letters and weekdays, including blinking elements).

* **Analog Watchface (Rolex Daytona):**  
<img width="280" height="325" alt="VK_Clock4" src="https://github.com/user-attachments/assets/a4cc7875-450a-4091-984b-d290673e42c8" />

* **Hybrid Digital-Analog Watchface (Casio AE-1200):**  
<img width="280" height="320" alt="VK_Clock5" src="https://github.com/user-attachments/assets/267fdf17-a160-42d5-867e-8a9dc5a28207" />

### 2. Web Watchface Builder (DialEditor)
Watchface elements are configured in a desktop browser using the exact same sprites rendered on the watch. You can drag elements into position with your mouse and save the configuration directly to the device over Wi-Fi or USB (Web Serial).

* **Real-Time Analog Hand Configuration:**  
<img width="480" height="250" alt="VK_Clock1" src="https://github.com/user-attachments/assets/56045c8e-f56a-4d02-b6e7-aa888eb890a5" />
* **Configuring Segment Indicators:**  
<img width="480" height="276" alt="VK_Clock2" src="https://github.com/user-attachments/assets/604f8099-2a86-40d0-aeed-22365abdb0e3" />

### 3. Built-in Device Web Portal
The watch runs a lightweight HTTP server (accessible via its local IP address or through the fallback access point `VK_Clock` / `192.168.4.1`) to manage saved Wi-Fi networks and switch the active watchface.

![Built-in VK_Clock Settings Web Interface](docs/VK_Clock3.png)

---

## Supported Hardware

The project architecture isolates display and peripheral settings into board profiles (`include/boards/` and `platformio.ini`). Switching between target boards is done by selecting the build environment in PlatformIO:

| PlatformIO Profile | Board & Display | Resolution & Shape | Controller & Bus | Key Features |
| :--- | :--- | :--- | :--- | :--- |
| `esp32-s3-touch-lcd-169` | **Waveshare ESP32-S3-Touch-LCD-1.69** | `240×280` (Rectangular) | ST7789 (SPI) | 16 MB Flash, 8 MB PSRAM, hardware `PCF85063` RTC, top/bottom status bars |
| `esp32-s3-touch-lcd-146` | **Waveshare ESP32-S3-Touch-LCD-1.46** | `412×412` (Round) | SPD2010 (QSPI) | 16 MB Flash, 8 MB PSRAM, `TCA9554` I/O expander, `PCF85063` RTC, auto-scaling |
| `esp32-s3-zero-gc9a01` | **ESP32-S3-Zero + 1.28" Display** | `240×240` (Round) | GC9A01 (SPI) | 4 MB Flash, 2 MB PSRAM, runs on internal ESP32-S3 RTC + NTP |

---

## Key Features

* **Flicker-Free Rendering:** Double buffering in PSRAM (`_bgSprite` + `_canvas`) pushing each complete frame in a single pass.
* **Auto-Scaling & Round Display Fitting:** The base coordinate grid (`240×240` / `240×280`) automatically scales up to high-resolution screens (`412×412`), while the `roundScale` parameter neatly fits square watchfaces inside round displays.
* **Reliable Timekeeping:** NTP time synchronization with storage in a non-volatile hardware RTC (`PCF85063`, when available) to keep accurate time across reboots and offline periods.
* **Dual PC Editor Connection:** Send live previews without saving (`PREVIEW_CFG`) or write permanently to `LittleFS` (`SAVE_CFG`) over both Wi-Fi (HTTP) and USB (Web Serial).
* **Fault-Tolerant Wi-Fi:** Stores up to 3 Wi-Fi networks with automatic fallback to Access Point (`AP Mode`) when no known network is reachable.

---

## Project Structure

```text
VK_Clock/
├── data/                         # Files to upload to LittleFS (Upload Filesystem Image)
│   ├── casio/                    # Assets and config for the digital-analog watchface
│   └── rolex/                    # Assets and config for the analog watchface
├── docs/                         # Screenshots and demo videos for README
├── include/
│   ├── boards/                   # Hardware board profiles (board_config.h, board_display.h)
│   │   ├── s3zero_gc9a01/
│   │   ├── waveshare_146/
│   │   └── waveshare_169/
│   ├── classes.h                 # LittleFS storage and Wi-Fi manager
│   ├── config.h                  # Core system constants
│   ├── config_task.h             # NTP settings, screen refresh rate, and board selection
│   ├── display.h                 # Graphics and watchface rendering engine
│   ├── html_const.h              # Built-in web page for Wi-Fi and watchface settings
│   └── VK_Clock.h                # Watch core, RTC, and editor command handler
├── src/                          # Source files (.cpp)
├── DialEditor.html               # Web watchface builder (runs locally on PC)
├── DialEditor.css                # Editor stylesheet
├── DialEditor.js                 # Live preview, config parser, and ESP32 communication logic
├── platformio.ini                # Build environments for all three boards
├── partitions.csv                # Partition table for 16 MB Flash boards
└── partitions_4mb.csv            # Partition table for 4 MB Flash boards
```

---

## Watchface File Format (`data/<theme_name>/`)

Each watchface resides in its own directory inside `LittleFS` (up to 8 lowercase alphanumeric characters) and contains a `config` text file along with PNG sprites (magenta `0xF81F` is treated as transparent):

* `dial.png` — Watchface background image.
* `hour_hand.png`, `minute_hand.png`, `second_hand.png`, `subdial_hand.png` — Hand sprites.
* `hour_segment.png`, `minute_segment.png`, `second_segment.png`, `small_segment.png` — Segment indicator templates.
* `config` — Text configuration file for elements:
  * `roundScale=0.78` — (Optional) Scale factor to fit square watchfaces onto round displays.
  * `itemN=hand|type|source|X|Y|pivotY|scale` — Hand definition (`Hour`, `Minute`, `Second`, `Month`, `Date`, `Week`).
  * `itemN=rect|type|source|X|Y|width|height|fgColor|bgColor|blinkMs` — Segment block definition (`Hour`, `Minute`, `Second`, `Month`, `Date`, `Weekday`, `Blink`).

---

## Quick Start (Build & Flash)

1. Install **VS Code** with the **PlatformIO IDE** extension.
2. Open the project folder and optionally set your default Wi-Fi credentials in `include/config_task.h` before flashing (or configure them later via the `VK_Clock` access point).
3. Select your target board profile in the PlatformIO bottom status bar (`esp32-s3-touch-lcd-169`, `esp32-s3-touch-lcd-146`, or `esp32-s3-zero-gc9a01`).
4. Upload the watchface assets to the microcontroller's filesystem:  
   **PlatformIO → Project Tasks → Platform → Upload Filesystem Image**.
5. Build and flash the firmware:  
   **PlatformIO → Project Tasks → General → Upload**.
6. To customize watchfaces, open `DialEditor.html` in a Chromium-based browser (Chrome / Edge), enter the watch's IP address (or connect via USB), and click **Connect**.

