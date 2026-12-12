# AQ-Sensor

A standalone indoor air quality monitor with a 4.3" touch screen, built around a
Sensirion SEN66. No phone app or smart-home system needed: it shows CO₂, PM2.5,
VOC, NOx, temperature and humidity, says in plain words what the air is like and
whether to open a window, keeps 24-hour graphs, and fetches the outside
temperature, PM2.5 and pollen over Wi-Fi.

## Hardware

| Part | Notes |
|---|---|
| Waveshare ESP32-S3-Touch-LCD-4.3 (N16R8) | 800×480 RGB panel, GT911 touch, CH422G IO expander |
| Sensirion SEN66 | CO₂, PM1–10, VOC, NOx, T, RH |
| Adafruit SEN6x breakout (product 6331) | Adapts the SEN66 cable to a 4-wire I2C connection |
| Seeed Grove screw terminal | Joins the display's I2C lead to the breakout |
| 470 µF 16 V electrolytic capacitor | Across VCC/GND at the screw terminal, for the sensor fan's start-up current |

Wiring: [docs/WIRING.md](docs/WIRING.md). Enclosure and print files: [enclosure/PRINTING.md](enclosure/PRINTING.md).

## Firmware (version 4)

`firmware/AirQualityMonitor/`. Open `AirQualityMonitor.ino` in the Arduino IDE;
the other files open as tabs.

- **Five screen styles**, each in light and dark:
  - **Glance**: a big plain-language headline, the background tinted by the air quality, six small dials
  - **Halo**: a ring split into the four air readings, six readings with 24-hour trend lines
  - **Daylight**: instrument-style dials in a 3 × 2 grid
  - **Okno** (window): a window with London outside. It opens when the room needs air, tilts for a
    little air, and stays shut when there is smog outside. Day, night and smog skies; the readings sit on the sill
  - **Zegar** (clock): a station clock whose ring shows the last 12 hours of air, a big verdict,
    and a ticker that shows one reading at a time, large
- **Smog outside**: when the outdoor PM2.5 is over 35 µg/m³ and worse than indoors, every style says
  to keep the windows shut, or to air only briefly when the room is stuffy.
- **Theme**: automatic (light from sunrise to sunset at the saved location, worked out on the board), light or dark.
- **Language**: Polish (default) or English.
- **Plain-language verdict** by cause: Świeże / Duszno / Zaduch / Dym / Zapachy / Spaliny, with advice.
- **Getting better or worse**: if the air stays bad for 15 minutes and isn't improving, the
  screen blinks once a second (never during the night window); "Coraz lepiej" once a window is open.
- **Tryb chamski** (rude mode): optional, Polish only, off by default.
- **Graphs**: tap any reading for its last 24 hours.
- **Settings** (gear, top right), in two tabs. *Serwis* opens only when you hold it for 2 seconds,
  so the calibration settings can't be changed by accident:
  - *Ekran*: style, theme, language, night screen-off times, rude mode, screen off now
  - *Serwis*: sensor fan clean (also automatic weekly, never at night), CO₂ calibration,
    automatic CO₂ self-calibration, temperature offset, Wi-Fi setup, check for update
- **Night mode**: the screen switches off overnight (default 23:00–07:00); a tap lights it for a minute.
- **Wi-Fi (optional)**: clock, outside conditions from Open-Meteo, updates over Wi-Fi.
  Everything else works offline.

### Arduino IDE setup

1. Boards Manager: **esp32 by Espressif Systems**, latest **3.x** (the build uses 3.3.13).
2. Libraries: **LovyanGFX**, **Sensirion I2C SEN66**, **WiFiManager** (tzapu), **ArduinoJson** (v7).
3. Tools menu:
   - Board: **ESP32S3 Dev Module**
   - USB CDC On Boot: **Disabled**
   - PSRAM: **OPI PSRAM**
   - Flash Size: **16MB**
   - Partition Scheme: **16M Flash (3MB APP/9.9MB FATFS)** (needed for updates over Wi-Fi)
4. Plug into the board's **UART** USB-C port, pick its port, and Upload.

The first install has to be over USB. After that the monitor can update itself.

### Publishing an update (updates over Wi-Fi)

1. Change the code and raise `FW_VERSION` in `AirQualityMonitor.ino` (e.g. 4 → 5). Commit and push.
2. On GitHub: **Releases → Draft a new release**, tag **`v5`** (must match `FW_VERSION`), **Publish**.
3. The *Build firmware* action compiles it and attaches `AirQualityMonitor.ino.bin` to the release.
4. Monitors check GitHub a few minutes after connecting and nightly around 3 am, and install
   anything newer. *Settings → Serwis (hold) → Sprawdź aktualizację* checks straight away.

Every push also gets compiled by the action, so a change that doesn't build shows up as a red ✗.

### Fonts

The smooth fonts (with Polish letters) are generated into `fonts_*.h` by
`tools/make_fonts.py` from Atkinson Hyperlegible, Manrope and Archivo (SIL Open
Font License). `tools/preview.py` draws approximate previews of the screens.

## Third-party CAD

Not included in this repo; download them from the makers: [docs/CAD-SOURCES.md](docs/CAD-SOURCES.md).
