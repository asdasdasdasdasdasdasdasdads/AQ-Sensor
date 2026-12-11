# AQ-Sensor

A standalone indoor air quality monitor with a 4.3" touch screen, built around a
Sensirion SEN66. No phone app or smart-home system needed: it shows CO₂, PM2.5,
VOC, NOx, temperature and humidity, says in plain words whether to open a window,
keeps 24-hour graphs, and fetches the outside weather, PM2.5 and pollen over Wi-Fi.

## Hardware

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-4.3 (N16R8) | 800×480 RGB panel, GT911 touch, CH422G IO expander |
| Sensirion SEN66 | CO₂, PM1–10, VOC, NOx, T, RH |
| Adafruit SEN6x breakout (product 6331) | Adapts the SEN66 cable to a 4-wire I2C connection |
| Seeed Grove screw terminal | Joins the display's I2C lead to the breakout |
| 470 µF 16 V electrolytic capacitor | Across VCC/GND at the screw terminal, for the sensor fan's start-up current |

Wiring: [docs/WIRING.md](docs/WIRING.md). Enclosure: [enclosure/PRINTING.md](enclosure/PRINTING.md).

## Firmware

`firmware/AirQualityMonitor/AirQualityMonitor.ino` (current version: 3)

Features: six live readings with plain-language advice, 24 h graphs (tap a tile),
settings (hold the screen 3 s): sensor fan clean, CO₂ calibration, automatic
self-calibration, temperature offset, Wi-Fi setup, update check, night
screen-off and "screen off now". Optional Wi-Fi adds the clock, outside
conditions (Open-Meteo) and updates over the air.

### Arduino IDE setup

1. Boards Manager: **esp32 by Espressif Systems**, latest **3.x**.
2. Libraries: **LovyanGFX**, **Sensirion I2C SEN66**, **WiFiManager** (tzapu), **ArduinoJson** (v7).
3. Tools menu:
   - Board: **ESP32S3 Dev Module**
   - USB CDC On Boot: **Disabled**
   - PSRAM: **OPI PSRAM**
   - Flash Size: **16MB**
   - Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)** (needed for updates over Wi-Fi)
4. Plug into the board's **UART** USB-C port, pick its COM/tty port, and Upload.

### Updates over Wi-Fi

`UPDATE_MANIFEST_URL` in the sketch points at a small JSON file that names the
latest version and where to download it. The board checks it a few minutes
after connecting and nightly at about 3 am. Not set up yet.

## Third-party CAD

Not included in this repo; download them from the makers: [docs/CAD-SOURCES.md](docs/CAD-SOURCES.md).
