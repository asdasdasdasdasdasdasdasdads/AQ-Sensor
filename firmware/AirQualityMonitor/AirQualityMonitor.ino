/*
  Standalone Air Quality Monitor  -  v2
  -------------------------------------
  Waveshare ESP32-S3-Touch-LCD-4.3  +  Sensirion SEN66 (via Adafruit SEN6x breakout)

  Features
    - Colour-coded banner with plain-English advice, six live readings
    - Tap a reading for its 24-hour graph
    - Hold anywhere for 3 seconds to open Settings:
        fan clean (also automatic every 7 days), CO2 calibration, auto-calibration,
        temperature offset, Wi-Fi setup, software update, sensor health
    - Optional Wi-Fi: clock, outdoor weather/PM2.5/pollen (Open-Meteo), nightly
      self-update from a URL you control. Works fully offline without it.

  Arduino IDE  ->  Tools menu:
    Board:             ESP32S3 Dev Module      (core: "esp32 by Espressif Systems" v3.x)
    Flash Size:        16MB (128Mb)
    PSRAM:             OPI PSRAM
    Partition Scheme:  16M Flash (3MB APP/9.9MB FATFS)   <-- has the two app slots OTA needs
    USB CDC On Boot:   Disabled                (use the "UART" USB-C port)

  Libraries (Library Manager):
    LovyanGFX            by lovyan03
    Sensirion I2C SEN66  by Sensirion  (+ Sensirion Core)
    WiFiManager          by tzapu
    ArduinoJson          by Benoit Blanchon  (v7)
*/

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <Wire.h>
#include <SensirionI2cSen66.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <functional>
#include <math.h>
#include <time.h>

// ============================================================================
//  Your settings
// ============================================================================
const int   FW_VERSION = 3;   // bump this every time you publish an update

// Link to a small JSON file you control, e.g. in a GitHub repo:
//   {"version": 3, "url": "https://github.com/<you>/<repo>/releases/download/v3/AirQualityMonitor.ino.bin"}
// Leave empty to disable self-updates.
const char* UPDATE_MANIFEST_URL = "";

const char* TZ_INFO       = "GMT0BST,M3.5.0/1,M10.5.0";   // UK time with BST
const char* SETUP_AP_NAME = "AirMonitor-Setup";
const char* GEO_COUNTRY   = "GB";                         // used to look up the town name

// ============================================================================
//  Thresholds - edit to taste
// ============================================================================
const float CO2_GOOD  = 1000, CO2_FAIR  = 1500;   // ppm
const float PM25_GOOD = 15,   PM25_FAIR = 35;     // ug/m3 (WHO 24h guideline / top of UK DAQI "Low")
const float VOC_GOOD  = 150,  VOC_FAIR  = 250;    // Sensirion VOC index (100 = typical for the room)
const float NOX_GOOD  = 20,   NOX_FAIR  = 150;    // Sensirion NOx index (1 = normal)

const float TEMP_GOOD_LO = 18, TEMP_GOOD_HI = 24, TEMP_FAIR_LO = 16, TEMP_FAIR_HI = 26;  // deg C
const float RH_GOOD_LO   = 40, RH_GOOD_HI   = 60, RH_FAIR_LO   = 30, RH_FAIR_HI   = 70;  // %

const float POLLEN_MODERATE = 30, POLLEN_HIGH = 50, POLLEN_VERY_HIGH = 150;  // grains/m3

const uint32_t READ_INTERVAL_MS    = 2000;
const uint32_t RETRY_INTERVAL_MS   = 10000;
const uint32_t STATUS_INTERVAL_MS  = 60000;          // sensor health check
const uint32_t OUTDOOR_INTERVAL_MS = 30UL * 60000;   // outdoor data refresh
const uint32_t PAGE_TIMEOUT_MS     = 120000;         // graph/settings return to main screen
const uint32_t FAN_CLEAN_HOURS     = 168;            // automatic fan clean every 7 days of running
const uint32_t NIGHT_WAKE_MS       = 60000;          // a tap at night lights the screen for this long

// Night screen-off choices (hours, 24h clock). Tapping the Settings button cycles through them.
struct NightPreset { int8_t start, end; };
const NightPreset NIGHT_PRESETS[] = { {-1, -1}, {21, 7}, {22, 7}, {23, 7}, {23, 8}, {0, 7} };
const uint8_t NIGHT_PRESET_COUNT  = sizeof(NIGHT_PRESETS) / sizeof(NIGHT_PRESETS[0]);
const uint8_t NIGHT_DEFAULT       = 3;               // 23:00-07:00

// ============================================================================
//  Board pins / chips
// ============================================================================
#define I2C_SDA  8
#define I2C_SCL  9
#define TOUCH_INT 4

#define CH422G_ADDR_SYS 0x24
#define CH422G_ADDR_OUT 0x38
#define EXIO_TP_RST  (1 << 1)
#define EXIO_DISP    (1 << 2)
#define EXIO_LCD_RST (1 << 3)
#define EXIO_SD_CS   (1 << 4)

const uint8_t SEN66_ADDR = 0x6B;

// ============================================================================
//  Display driver (800x480 RGB panel)
// ============================================================================
class LGFX : public lgfx::LGFX_Device {
public:
  lgfx::Bus_RGB   _bus;
  lgfx::Panel_RGB _panel;

  LGFX() {
    {
      auto c = _panel.config();
      c.memory_width = 800;  c.memory_height = 480;
      c.panel_width  = 800;  c.panel_height  = 480;
      c.offset_x = 0;        c.offset_y = 0;
      _panel.config(c);
    }
    {
      auto c = _panel.config_detail();
      c.use_psram = 1;
      _panel.config_detail(c);
    }
    {
      auto c = _bus.config();
      c.panel = &_panel;
      c.pin_d0  = GPIO_NUM_14; c.pin_d1  = GPIO_NUM_38; c.pin_d2  = GPIO_NUM_18;  // blue
      c.pin_d3  = GPIO_NUM_17; c.pin_d4  = GPIO_NUM_10;
      c.pin_d5  = GPIO_NUM_39; c.pin_d6  = GPIO_NUM_0;  c.pin_d7  = GPIO_NUM_45;  // green
      c.pin_d8  = GPIO_NUM_48; c.pin_d9  = GPIO_NUM_47; c.pin_d10 = GPIO_NUM_21;
      c.pin_d11 = GPIO_NUM_1;  c.pin_d12 = GPIO_NUM_2;  c.pin_d13 = GPIO_NUM_42;  // red
      c.pin_d14 = GPIO_NUM_41; c.pin_d15 = GPIO_NUM_40;

      c.pin_henable = GPIO_NUM_5;
      c.pin_vsync   = GPIO_NUM_3;
      c.pin_hsync   = GPIO_NUM_46;
      c.pin_pclk    = GPIO_NUM_7;
      c.freq_write  = 16000000;

      // Waveshare's own panel timings: short blanking = ~39 Hz refresh at 16 MHz
      c.hsync_polarity = 0; c.hsync_front_porch = 8; c.hsync_pulse_width = 4; c.hsync_back_porch = 8;
      c.vsync_polarity = 0; c.vsync_front_porch = 8; c.vsync_pulse_width = 4; c.vsync_back_porch = 8;
      c.pclk_active_neg = 1;
      c.de_idle_high    = 0;
      c.pclk_idle_high  = 0;
      _bus.config(c);
    }
    _panel.setBus(&_bus);
    setPanel(&_panel);
  }
};

LGFX lcd;
LGFX_Sprite piece(&lcd);   // small reusable off-screen buffer (see pushElement)

// ============================================================================
//  Colours (RGB888)
// ============================================================================
const uint32_t COL_BG     = 0x0B1220;
const uint32_t COL_TILE   = 0x1E293B;
const uint32_t COL_BUTTON = 0x334155;
const uint32_t COL_GRID   = 0x334155;
const uint32_t COL_LABEL  = 0xCBD5E1;
const uint32_t COL_TEXT   = 0xF8FAFC;
const uint32_t COL_DARK   = 0x0F172A;
const uint32_t COL_GOOD   = 0x22C55E;
const uint32_t COL_FAIR   = 0xF59E0B;
const uint32_t COL_POOR   = 0xEF4444;
const uint32_t COL_NA     = 0x64748B;
const uint32_t COL_LINE   = 0x38BDF8;
const uint32_t COL_ACCENT = 0x2563EB;

// Types used in function signatures must exist before the first function,
// because the Arduino IDE auto-generates prototypes there.
enum Screen { SCR_MAIN, SCR_GRAPH, SCR_SETTINGS, SCR_CAL, SCR_WIFI };
typedef std::function<void(LGFX_Sprite&, int, int)> PaintFn;

// ============================================================================
//  Levels and metrics
// ============================================================================
enum Level : int8_t { LV_NA = -1, LV_GOOD = 0, LV_FAIR = 1, LV_POOR = 2 };

uint32_t levelColour(Level l) {
  switch (l) {
    case LV_GOOD: return COL_GOOD;
    case LV_FAIR: return COL_FAIR;
    case LV_POOR: return COL_POOR;
    default:      return COL_NA;
  }
}

const char* levelWord(Level l) {
  switch (l) {
    case LV_GOOD: return "Good";
    case LV_FAIR: return "Fair";
    case LV_POOR: return "Poor";
    default:      return "Warming up";
  }
}

Level levelHigherWorse(float v, float good, float fair) {
  if (isnan(v)) return LV_NA;
  if (v <= good) return LV_GOOD;
  if (v <= fair) return LV_FAIR;
  return LV_POOR;
}

Level levelBand(float v, float gLo, float gHi, float fLo, float fHi) {
  if (isnan(v)) return LV_NA;
  if (v >= gLo && v <= gHi) return LV_GOOD;
  if (v >= fLo && v <= fHi) return LV_FAIR;
  return LV_POOR;
}

// Metric order matches the tile grid: row*3 + col
enum { M_CO2 = 0, M_PM25, M_TEMP, M_RH, M_VOC, M_NOX, M_COUNT };

struct MetricDef {
  const char* label;
  const char* unit;
  int   decimals;
  bool  band;          // false: higher is worse (a = good, b = fair)  true: comfort band
  float a, b, c, d;    // band: a..b good, c..d fair
  float minSpan;       // smallest y-range on the graph
};

const MetricDef METRICS[M_COUNT] = {
  {"Carbon dioxide",  "ppm",         0, false, CO2_GOOD,  CO2_FAIR,  0, 0, 300},
  {"Fine particles",  "PM2.5 ug/m3", 1, false, PM25_GOOD, PM25_FAIR, 0, 0, 10},
  {"Temperature",     "C",           1, true,  TEMP_GOOD_LO, TEMP_GOOD_HI, TEMP_FAIR_LO, TEMP_FAIR_HI, 3},
  {"Humidity",        "%",           0, true,  RH_GOOD_LO, RH_GOOD_HI, RH_FAIR_LO, RH_FAIR_HI, 10},
  {"VOC (odours)",    "index",       0, false, VOC_GOOD,  VOC_FAIR,  0, 0, 50},
  {"NOx (gas fumes)", "index",       0, false, NOX_GOOD,  NOX_FAIR,  0, 0, 10},
};

Level metricLevel(int m, float v) {
  const MetricDef& d = METRICS[m];
  return d.band ? levelBand(v, d.a, d.b, d.c, d.d) : levelHigherWorse(v, d.a, d.b);
}

const char* tempWord(float t) {
  if (isnan(t)) return "Warming up";
  if (t < TEMP_FAIR_LO)  return "Cold";
  if (t < TEMP_GOOD_LO)  return "Cool";
  if (t <= TEMP_GOOD_HI) return "Comfortable";
  if (t <= TEMP_FAIR_HI) return "Warm";
  return "Hot";
}

const char* rhWord(float h) {
  if (isnan(h)) return "Warming up";
  if (h < RH_FAIR_LO)  return "Very dry";
  if (h < RH_GOOD_LO)  return "Dry";
  if (h <= RH_GOOD_HI) return "Comfortable";
  if (h <= RH_FAIR_HI) return "Humid";
  return "Very humid";
}

const char* pollenWord(float p) {
  if (isnan(p)) return "";
  if (p < POLLEN_MODERATE)  return "low";
  if (p < POLLEN_HIGH)      return "moderate";
  if (p < POLLEN_VERY_HIGH) return "high";
  return "very high";
}

// ============================================================================
//  Saved settings
// ============================================================================
Preferences prefs;

struct Settings {
  String   town;
  float    lat = NAN, lon = NAN;
  bool     asc = true;            // CO2 automatic self-calibration
  float    tempOffset = 0;        // added to the displayed temperature
  uint32_t runHours = 0;
  uint32_t lastCleanHours = 0;
  uint8_t  night = NIGHT_DEFAULT;  // index into NIGHT_PRESETS (0 = never switch off)
} settings;

void loadSettings() {
  prefs.begin("aqm", false);
  settings.town           = prefs.getString("town", "");
  settings.lat            = prefs.getFloat("lat", NAN);
  settings.lon            = prefs.getFloat("lon", NAN);
  settings.asc            = prefs.getBool("asc", true);
  settings.tempOffset     = prefs.getFloat("toff", 0);
  settings.runHours       = prefs.getUInt("runh", 0);
  settings.lastCleanHours = prefs.getUInt("cleanh", 0);
  settings.night          = prefs.getUChar("night", NIGHT_DEFAULT);
  if (settings.night >= NIGHT_PRESET_COUNT) settings.night = NIGHT_DEFAULT;
}

void saveSettings() {
  prefs.putString("town", settings.town);
  prefs.putFloat("lat", settings.lat);
  prefs.putFloat("lon", settings.lon);
  prefs.putBool("asc", settings.asc);
  prefs.putFloat("toff", settings.tempOffset);
  prefs.putUInt("runh", settings.runHours);
  prefs.putUInt("cleanh", settings.lastCleanHours);
  prefs.putUChar("night", settings.night);
}

// ============================================================================
//  Drawing helper: draw an area through a small off-screen buffer, in pieces
//  of at most 400x120, so the RGB panel never sees one huge memory copy.
//  The paint function draws in element coordinates minus (ox, oy).
// ============================================================================

void pushPause() { delay(25); }

bool pieceBegin(int w, int h) {
  piece.deleteSprite();
  piece.setColorDepth(16);
  piece.setPsram(false);                       // fast internal RAM first
  if (piece.createSprite(w, h)) return true;
  piece.setPsram(true);                        // fall back to PSRAM if RAM is tight
  return piece.createSprite(w, h) != nullptr;
}

void pushElement(int x, int y, int w, int h, const PaintFn& paint) {
  const int PW = 400, PH = 120;
  for (int oy = 0; oy < h; oy += PH) {
    for (int ox = 0; ox < w; ox += PW) {
      int pw = min(PW, w - ox), ph = min(PH, h - oy);
      if (!pieceBegin(pw, ph)) continue;
      piece.fillScreen(COL_BG);
      paint(piece, ox, oy);
      piece.pushSprite(x + ox, y + oy);
      piece.deleteSprite();
      pushPause();
    }
  }
}

void fmtVal(char* out, size_t n, float v, int decimals) {
  if (isnan(v)) snprintf(out, n, "--");
  else          snprintf(out, n, "%.*f", decimals, v);
}

void drawButton(LGFX_Sprite& s, int ox, int oy, int x, int y, int w, int h,
                const char* label, uint32_t bg, uint32_t fg) {
  s.fillRoundRect(x - ox, y - oy, w, h, 12, bg);
  s.setFont(&fonts::FreeSansBold12pt7b);
  s.setTextSize(1);
  s.setTextColor(fg);
  s.setTextDatum(textdatum_t::middle_center);
  s.drawString(label, x - ox + w / 2, y - oy + h / 2);
}

void drawLines(LGFX_Sprite& s, int ox, int oy, int x, int y, const char* const* lines, int n,
               int step, uint32_t colour) {
  s.setFont(&fonts::FreeSans12pt7b);
  s.setTextSize(1);
  s.setTextColor(colour);
  s.setTextDatum(textdatum_t::baseline_left);
  for (int i = 0; i < n; i++) s.drawString(lines[i], x - ox, y - oy + i * step);
}

bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

// Full-screen message, used during blocking jobs (fan clean, update, ...)
void drawMessage(const char* title, const char* line1, const char* line2) {
  pushElement(0, 0, 800, 480, [&](LGFX_Sprite& s, int ox, int oy) {
    s.fillRoundRect(40 - ox, 120 - oy, 720, 240, 20, COL_TILE);
    s.setTextDatum(textdatum_t::middle_center);
    s.setFont(&fonts::FreeSansBold24pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_TEXT);
    s.drawString(title, 400 - ox, 190 - oy);
    s.setFont(&fonts::FreeSans18pt7b);
    s.setTextColor(COL_LABEL);
    s.drawString(line1, 400 - ox, 260 - oy);
    s.drawString(line2, 400 - ox, 305 - oy);
  });
}

// ============================================================================
//  CH422G expander (backlight / resets)
// ============================================================================
uint8_t exioState = 0;

void exioWrite(uint8_t v) {
  exioState = v;
  Wire.beginTransmission(CH422G_ADDR_OUT);
  Wire.write(v);
  Wire.endTransmission();
}

void expanderInit() {
  Wire.beginTransmission(CH422G_ADDR_SYS);
  Wire.write(0x01);                       // enable EXIO outputs
  Wire.endTransmission();

  // Reset LCD and touch together. Holding the touch INT pin low during reset
  // makes the GT911 touch chip use I2C address 0x5D.
  pinMode(TOUCH_INT, OUTPUT);
  digitalWrite(TOUCH_INT, LOW);
  exioWrite(EXIO_SD_CS);                  // both in reset, backlight off
  delay(20);
  exioWrite(EXIO_SD_CS | EXIO_TP_RST | EXIO_LCD_RST);
  delay(60);
  pinMode(TOUCH_INT, INPUT);
  delay(50);
}

void backlight(bool on) {
  exioWrite(on ? (exioState | EXIO_DISP) : (exioState & ~EXIO_DISP));
}

// ============================================================================
//  Touch (GT911, read directly over the shared I2C bus)
// ============================================================================
uint8_t gtAddr = 0;

bool gtRead(uint16_t reg, uint8_t* buf, size_t n) {
  Wire.beginTransmission(gtAddr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint16_t)gtAddr, n) != n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

void gtWrite(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(gtAddr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  Wire.write(v);
  Wire.endTransmission();
}

void touchInit() {
  const uint8_t candidates[2] = {0x5D, 0x14};
  for (uint8_t a : candidates) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { gtAddr = a; break; }
  }
  Serial.printf("Touch controller: %s\n", gtAddr ? "found" : "not found");
}

// Returns true while a finger is on the screen
bool touchRead(int& x, int& y) {
  static bool lastDown = false;
  static int lastX = 0, lastY = 0;
  if (!gtAddr) return false;
  uint8_t st;
  if (!gtRead(0x814E, &st, 1)) return lastDown;
  if (st & 0x80) {                         // new data ready
    uint8_t n = st & 0x0F;
    if (n > 0) {
      uint8_t p[4];
      if (gtRead(0x8150, p, 4)) {
        lastX = p[0] | (p[1] << 8);
        lastY = p[2] | (p[3] << 8);
      }
    }
    lastDown = n > 0;
    gtWrite(0x814E, 0);
  }
  x = lastX; y = lastY;
  return lastDown;
}

// ============================================================================
//  SEN66 sensor
// ============================================================================
SensirionI2cSen66 sen;

struct Reading {
  float v[M_COUNT] = {NAN, NAN, NAN, NAN, NAN, NAN};
} cur;

bool sensorOk = false;
uint8_t failCount = 0;
uint32_t deviceStatus = 0;
uint32_t lastRead = 0, lastRetry = 0, lastStatus = 0;

// --- raw commands for features the library wrapper may not cover ---
uint8_t senCrc(uint8_t a, uint8_t b) {
  uint8_t crc = 0xFF;
  uint8_t d[2] = {a, b};
  for (int i = 0; i < 2; i++) {
    crc ^= d[i];
    for (int bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
  }
  return crc;
}

bool senSend(uint16_t cmd, const uint16_t* words, int n) {
  Wire.beginTransmission(SEN66_ADDR);
  Wire.write(cmd >> 8);
  Wire.write(cmd & 0xFF);
  for (int i = 0; i < n; i++) {
    uint8_t hi = words[i] >> 8, lo = words[i] & 0xFF;
    Wire.write(hi); Wire.write(lo); Wire.write(senCrc(hi, lo));
  }
  return Wire.endTransmission() == 0;
}

bool senReceive(uint16_t* out, int n) {
  size_t want = n * 3;
  if (Wire.requestFrom((uint16_t)SEN66_ADDR, want) != want) return false;
  for (int i = 0; i < n; i++) {
    uint8_t hi = Wire.read(), lo = Wire.read(), c = Wire.read();
    if (senCrc(hi, lo) != c) return false;
    out[i] = (hi << 8) | lo;
  }
  return true;
}

bool senStop()  { bool ok = senSend(0x0104, nullptr, 0); delay(1100); return ok; }
bool senStart() { return sen.startContinuousMeasurement() == 0; }

bool senSetAsc(bool on) {
  uint16_t w = on ? 1 : 0;
  bool ok = senSend(0x6711, &w, 1);
  delay(30);
  return ok;
}

void senSetPressure(float hPa) {
  if (isnan(hPa) || hPa < 700 || hPa > 1200) return;
  uint16_t w = (uint16_t)lroundf(hPa);
  senSend(0x6720, &w, 1);                  // ambient pressure for CO2 compensation
  delay(30);
}

bool senReadStatus(uint32_t& status) {
  if (!senSend(0xD206, nullptr, 0)) return false;
  delay(30);
  uint16_t w[2];
  if (!senReceive(w, 2)) return false;
  status = ((uint32_t)w[0] << 16) | w[1];
  return true;
}

bool sensorFault()   { return (deviceStatus & 0x0000FFFF) != 0; }
bool fanWarning()    { return (deviceStatus & (1UL << 21)) != 0; }

// The SEN66 reports "not ready yet" as out-of-range sentinel values; map them to NAN.
float validOr(float v, float lo, float hi) {
  return (isnan(v) || v < lo || v > hi) ? NAN : v;
}

bool startSensor() {
  sen.begin(Wire, SEN66_I2C_ADDR_6B);
  if (sen.deviceReset() != 0) {
    Serial.println("SEN66 not responding");
    return false;
  }
  delay(1200);
  senSetAsc(settings.asc);
  if (!senStart()) {
    Serial.println("SEN66 start failed");
    return false;
  }
  Serial.println("SEN66 measuring");
  failCount = 0;
  return true;
}

void readSensor() {
  float pm1, pm25, pm4, pm10, rh, t, voc, nox;
  uint16_t co2;
  int16_t err = sen.readMeasuredValues(pm1, pm25, pm4, pm10, rh, t, voc, nox, co2);
  if (err != 0) {
    Serial.printf("SEN66 read error %d\n", err);
    if (++failCount >= 3) {
      sensorOk = false;
      cur = Reading();
      lastRetry = millis();
    }
    return;
  }
  failCount = 0;
  cur.v[M_PM25] = validOr(pm25, 0, 1000);
  cur.v[M_RH]   = validOr(rh, 0, 100);
  cur.v[M_TEMP] = validOr(t, -10, 60);
  if (!isnan(cur.v[M_TEMP])) cur.v[M_TEMP] += settings.tempOffset;
  cur.v[M_VOC]  = validOr(voc, 1, 500);
  cur.v[M_NOX]  = validOr(nox, 1, 500);
  cur.v[M_CO2]  = (co2 == 0 || co2 == 0xFFFF) ? NAN : (float)co2;

  Serial.printf("CO2 %.0f | PM2.5 %.1f | T %.1f | RH %.0f | VOC %.0f | NOx %.0f\n",
                cur.v[M_CO2], cur.v[M_PM25], cur.v[M_TEMP], cur.v[M_RH], cur.v[M_VOC], cur.v[M_NOX]);
}

// ============================================================================
//  24-hour history (5-minute averages)
// ============================================================================
const int HIST_N = 288;
const uint32_t HIST_STEP_MS = 5UL * 60000;
float hist[M_COUNT][HIST_N];
int histCount = 0, histHead = 0;
double accSum[M_COUNT];
int accN[M_COUNT];
uint32_t lastHistPush = 0;

void histAccumulate() {
  for (int m = 0; m < M_COUNT; m++)
    if (!isnan(cur.v[m])) { accSum[m] += cur.v[m]; accN[m]++; }
}

bool histPushIfDue() {
  if (millis() - lastHistPush < HIST_STEP_MS) return false;
  lastHistPush = millis();
  for (int m = 0; m < M_COUNT; m++) {
    hist[m][histHead] = accN[m] ? (float)(accSum[m] / accN[m]) : NAN;
    accSum[m] = 0; accN[m] = 0;
  }
  histHead = (histHead + 1) % HIST_N;
  if (histCount < HIST_N) histCount++;
  return true;
}

// ============================================================================
//  Network state
// ============================================================================
WiFiManager wm;
WiFiManagerParameter townParam("town", "Town or city (for outdoor weather)", "", 40);
bool portalActive = false;
bool geoPending = false;

struct Outdoor {
  bool  valid = false;
  float temp = NAN, pm25 = NAN, pollen = NAN, pressure = NAN;
  uint32_t fetchedAt = 0;
} outdoor;

uint32_t lastOutdoorTry = 0;
uint32_t wifiConnectedAt = 0;
bool     firstUpdateCheckDone = false;
int      lastUpdateDay = -1;
uint32_t lastUpdateCheck = 0;

bool timeSynced() { return time(nullptr) > 1700000000; }

String urlEncode(const String& s) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') out += c;
    else { out += '%'; out += hex[(c >> 4) & 0xF]; out += hex[c & 0xF]; }
  }
  return out;
}

bool fetchJson(const String& url, JsonDocument& doc) {
  WiFiClientSecure client;
  client.setInsecure();   // public, non-sensitive data
  HTTPClient http;
  http.setTimeout(8000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != 200) {
    Serial.printf("HTTP %d for %s\n", code, url.c_str());
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  return !deserializeJson(doc, body);
}

void geocodeTown() {
  geoPending = false;
  if (settings.town.length() == 0) return;
  String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&countryCode=";
  url += GEO_COUNTRY;
  url += "&name=" + urlEncode(settings.town);
  JsonDocument doc;
  if (!fetchJson(url, doc) || doc["results"].isNull()) {
    Serial.println("Town not found");
    return;
  }
  settings.lat = doc["results"][0]["latitude"]  | NAN;
  settings.lon = doc["results"][0]["longitude"] | NAN;
  const char* name = doc["results"][0]["name"] | "";
  if (strlen(name)) settings.town = name;
  saveSettings();
  outdoor = Outdoor();
  lastOutdoorTry = 0;
  Serial.printf("Location: %s (%.3f, %.3f)\n", settings.town.c_str(), settings.lat, settings.lon);
}

void fetchOutdoor() {
  lastOutdoorTry = millis();
  if (isnan(settings.lat) || isnan(settings.lon)) return;
  char url[256];
  JsonDocument w;
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,surface_pressure&timezone=auto",
           settings.lat, settings.lon);
  if (!fetchJson(url, w)) return;

  JsonDocument a;
  snprintf(url, sizeof url,
           "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
           "&current=pm2_5,alder_pollen,birch_pollen,grass_pollen&timezone=auto",
           settings.lat, settings.lon);
  bool haveAq = fetchJson(url, a);

  outdoor.temp     = w["current"]["temperature_2m"]   | NAN;
  outdoor.pressure = w["current"]["surface_pressure"] | NAN;
  outdoor.pm25     = haveAq ? (a["current"]["pm2_5"] | NAN) : NAN;
  float pollen = NAN;
  if (haveAq) {
    const char* keys[3] = {"alder_pollen", "birch_pollen", "grass_pollen"};
    for (const char* k : keys) {
      float p = a["current"][k] | NAN;
      if (!isnan(p) && (isnan(pollen) || p > pollen)) pollen = p;
    }
  }
  outdoor.pollen    = pollen;
  outdoor.valid     = !isnan(outdoor.temp);
  outdoor.fetchedAt = millis();

  if (sensorOk) senSetPressure(outdoor.pressure);
  Serial.printf("Outdoor: %.1f C, PM2.5 %.1f, pollen %.0f, %.0f hPa\n",
                outdoor.temp, outdoor.pm25, outdoor.pollen, outdoor.pressure);
}

// Returns a short result message
String checkForUpdate() {
  lastUpdateCheck = millis();
  if (strlen(UPDATE_MANIFEST_URL) == 0) return "Updates are not set up";
  if (WiFi.status() != WL_CONNECTED)   return "No Wi-Fi connection";

  JsonDocument doc;
  if (!fetchJson(UPDATE_MANIFEST_URL, doc)) return "Could not reach update server";
  int v = doc["version"] | 0;
  String url = doc["url"] | "";
  if (v <= FW_VERSION || url.length() == 0) return "Software is up to date";

  drawMessage("Updating software", "Please don't unplug", "This takes about a minute");
  WiFiClientSecure client;
  client.setInsecure();
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(client, url);
  // Only reached if the update failed (success reboots)
  Serial.printf("Update failed: %s\n", httpUpdate.getLastErrorString().c_str());
  return (r == HTTP_UPDATE_NO_UPDATES) ? "Software is up to date" : "Update failed - will retry tonight";
}

void onPortalSave() {
  String t = townParam.getValue();
  t.trim();
  if (t.length() && t != settings.town) {
    settings.town = t;
    settings.lat = NAN;
    settings.lon = NAN;
    saveSettings();
  }
  geoPending = settings.town.length() > 0;
}

void startPortal() {
  townParam.setValue(settings.town.c_str(), 40);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(900);
  wm.startConfigPortal(SETUP_AP_NAME);
  portalActive = true;
}

void stopPortal() {
  if (portalActive) wm.stopConfigPortal();
  portalActive = false;
}

// ============================================================================
//  Screens
// ============================================================================
Screen screen = SCR_MAIN;
int graphMetric = 0;
uint32_t lastInteraction = 0;
String toast;                 // short result message shown on the settings page
uint32_t toastAt = 0;

// ---------------- Main screen ----------------
const int TILE_W = 256, TILE_H = 155, TILE_GAP = 8, TILE_X0 = 8, TILE_Y0 = 154;
String lastTile[M_COUNT];
String lastBanner, lastStatusBar;

void invalidateMain() {
  for (auto& s : lastTile) s = "";
  lastBanner = "";
  lastStatusBar = "";
}

void drawStatusBar() {
  char left[40] = "";
  struct tm tmv;
  if (timeSynced() && getLocalTime(&tmv, 0)) {
    static const char* days[7]    = {"Sun","Mon","Tue","Wed","Thu","Fri","Sat"};
    static const char* months[12] = {"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    snprintf(left, sizeof left, "%02d:%02d   %s %d %s",
             tmv.tm_hour, tmv.tm_min, days[tmv.tm_wday], tmv.tm_mday, months[tmv.tm_mon]);
  }

  String warn;
  if (portalActive)       warn = "Wi-Fi setup mode";
  else if (sensorFault()) warn = "Sensor fault - see settings";
  else if (fanWarning())  warn = "Sensor fan needs attention";

  String partA, partB;
  if (outdoor.valid) {
    char b[48];
    snprintf(b, sizeof b, "Outside %.0f", outdoor.temp);
    partA = b;
    if (!isnan(outdoor.pm25)) { snprintf(b, sizeof b, "   PM2.5 %.0f", outdoor.pm25); partB += b; }
    if (!isnan(outdoor.pollen)) { partB += "   Pollen "; partB += pollenWord(outdoor.pollen); }
  }

  String sig = String(left) + "|" + warn + "|" + partA + partB;
  if (sig == lastStatusBar) return;
  lastStatusBar = sig;

  pushElement(8, 4, 784, 30, [&](LGFX_Sprite& s, int ox, int oy) {
    s.setFont(&fonts::FreeSans12pt7b);
    s.setTextSize(1);
    s.setTextDatum(textdatum_t::baseline_left);
    s.setTextColor(COL_LABEL);
    s.drawString(left, 4 - ox, 22 - oy);

    if (warn.length()) {
      s.setTextColor(COL_FAIR);
      s.setTextDatum(textdatum_t::baseline_center);
      s.drawString(warn.c_str(), 392 - ox, 22 - oy);
      s.setTextDatum(textdatum_t::baseline_left);
    }

    if (partA.length()) {
      int wA = s.textWidth(partA.c_str());
      int wB = partB.length() ? s.textWidth(partB.c_str()) : 0;
      int xA = 780 - wB - 10 - wA;
      s.setTextColor(COL_LABEL);
      s.drawString(partA.c_str(), xA - ox, 22 - oy);
      s.drawCircle(xA + wA + 5 - ox, 8 - oy, 3, COL_LABEL);     // degree sign
      if (wB) s.drawString(partB.c_str(), xA + wA + 10 - ox, 22 - oy);
    }
  });
}

void drawBanner(uint32_t bg, uint32_t fg, const char* title, const char* advice) {
  String sig = String(title) + "|" + advice;
  if (sig == lastBanner) return;
  lastBanner = sig;
  pushElement(8, 38, 784, 108, [&](LGFX_Sprite& s, int ox, int oy) {
    s.fillRoundRect(-ox, -oy, 784, 108, 16, bg);
    s.setTextColor(fg);
    s.setTextDatum(textdatum_t::baseline_left);
    s.setFont(&fonts::FreeSansBold24pt7b);
    s.setTextSize(1);
    s.drawString(title, 24 - ox, 52 - oy);
    s.setFont(&fonts::FreeSans18pt7b);
    s.drawString(advice, 24 - ox, 94 - oy);
  });
}

void drawTile(int m) {
  int col = m % 3, row = m / 3;
  float v = cur.v[m];
  Level lvl = metricLevel(m, v);
  const char* word = (m == M_TEMP) ? tempWord(v) : (m == M_RH) ? rhWord(v) : levelWord(lvl);

  char value[12];
  int dec = METRICS[m].decimals;
  if (m == M_PM25 && !isnan(v) && v >= 10) dec = 0;
  fmtVal(value, sizeof value, v, dec);

  String sig = String(value) + "|" + word + "|" + (int)lvl;
  if (sig == lastTile[m]) return;
  lastTile[m] = sig;

  int x = TILE_X0 + col * (TILE_W + TILE_GAP);
  int y = TILE_Y0 + row * (TILE_H + TILE_GAP);
  uint32_t lc = levelColour(lvl);
  const char* label = METRICS[m].label;
  const char* unit = METRICS[m].unit;
  bool degree = (m == M_TEMP);

  pushElement(x, y, TILE_W, TILE_H, [&](LGFX_Sprite& s, int ox, int oy) {
    s.fillRoundRect(-ox, -oy, TILE_W, TILE_H, 14, COL_TILE);
    s.fillCircle(TILE_W - 22 - ox, 26 - oy, 9, lc);

    s.setFont(&fonts::FreeSans12pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_LABEL);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString(label, 16 - ox, 34 - oy);

    s.setFont(&fonts::Font8);                 // native 75px digits - crisp
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::top_left);
    s.drawString(value, 14 - ox, 42 - oy);

    s.setFont(&fonts::FreeSans12pt7b);
    s.setTextColor(COL_LABEL);
    s.setTextDatum(textdatum_t::baseline_left);
    int ux = 16;
    if (degree) {
      s.fillCircle(ux + 5 - ox, 129 - oy, 5, COL_LABEL);
      s.fillCircle(ux + 5 - ox, 129 - oy, 2, COL_TILE);
      ux += 14;
    }
    s.drawString(unit, ux - ox, 142 - oy);

    s.setTextColor(lc);
    s.setTextDatum(textdatum_t::baseline_right);
    s.drawString(word, TILE_W - 16 - ox, 142 - oy);
  });
}

void renderMain() {
  drawStatusBar();

  Level air[4] = { metricLevel(M_CO2, cur.v[M_CO2]), metricLevel(M_PM25, cur.v[M_PM25]),
                   metricLevel(M_VOC, cur.v[M_VOC]), metricLevel(M_NOX, cur.v[M_NOX]) };
  Level overall = LV_NA;
  for (Level l : air) if (l > overall) overall = l;
  int culprit = -1;
  for (int i = 0; i < 4; i++) if (air[i] == overall) { culprit = i; break; }

  static const char* fairAdvice[4] = {
    "Getting stuffy - open a window soon",
    "Some smoke or dust - ventilate if you can",
    "Some odours or fumes - ventilate if you can",
    "Some gas fumes - ventilate (gas hob on?)"
  };
  static const char* poorAdvice[4] = {
    "Stuffy air - open a window now",
    "Smoke or dust - open a window, extractor on",
    "Strong odours or fumes - ventilate now",
    "Gas fumes - ventilate now (gas hob or fire?)"
  };

  bool outsidePoor   = outdoor.valid && !isnan(outdoor.pm25) && outdoor.pm25 > PM25_FAIR;
  bool outsidePollen = outdoor.valid && !isnan(outdoor.pollen) && outdoor.pollen >= POLLEN_HIGH;
  float t = cur.v[M_TEMP], h = cur.v[M_RH];

  if (!sensorOk && millis() < 20000) {
    drawBanner(COL_NA, COL_TEXT, "Starting up", "Connecting to the sensor...");
  } else if (!sensorOk) {
    drawBanner(COL_NA, COL_TEXT, "No sensor", "Check the sensor cable, then press RESET");
  } else if (overall == LV_NA) {
    drawBanner(COL_NA, COL_TEXT, "Starting up", "Sensor is warming up - about a minute");
  } else if (overall == LV_GOOD) {
    const char* advice = "Air is fresh";
    if      (!isnan(t) && t < TEMP_GOOD_LO) advice = "Air is fresh, but the room is cold";
    else if (!isnan(t) && t > TEMP_GOOD_HI) advice = "Air is fresh, but the room is warm";
    else if (!isnan(h) && h > RH_GOOD_HI)   advice = "Air is fresh, but it is humid";
    else if (!isnan(h) && h < RH_GOOD_LO)   advice = "Air is fresh, but it is dry";
    drawBanner(COL_GOOD, COL_DARK, "Good", advice);
  } else {
    const char* advice = (overall == LV_FAIR) ? fairAdvice[culprit] : poorAdvice[culprit];
    if (culprit == 0 && outsidePoor)        advice = "Stuffy - air out briefly, outside air is poor";
    else if (culprit == 0 && outsidePollen) advice = "Stuffy - air out briefly, pollen is high";
    if (overall == LV_FAIR) drawBanner(COL_FAIR, COL_DARK, "Fair", advice);
    else                    drawBanner(COL_POOR, COL_TEXT, "Poor", advice);
  }

  for (int m = 0; m < M_COUNT; m++) drawTile(m);
}

// ---------------- Graph screen ----------------
void renderGraph() {
  const int m = graphMetric;
  const MetricDef& d = METRICS[m];

  // Collect history in time order, plus the stats we need
  static float pts[HIST_N];
  int n = histCount;
  float lo = INFINITY, hi = -INFINITY;
  for (int i = 0; i < n; i++) {
    float v = hist[m][(histHead - n + i + HIST_N) % HIST_N];
    pts[i] = v;
    if (!isnan(v)) { lo = min(lo, v); hi = max(hi, v); }
  }
  bool haveData = n >= 2 && lo <= hi;
  if (haveData) {
    float span = max(hi - lo, d.minSpan);
    float mid = (hi + lo) / 2;
    lo = mid - span * 0.6f;
    hi = mid + span * 0.6f;
    if (lo < 0 && m != M_TEMP) { hi -= lo; lo = 0; }
  }

  char nowVal[24];
  fmtVal(nowVal, sizeof nowVal, cur.v[m], d.decimals);

  pushElement(0, 0, 800, 480, [&](LGFX_Sprite& s, int ox, int oy) {
    s.fillRoundRect(8 - ox, 8 - oy, 784, 464, 16, COL_TILE);

    s.setFont(&fonts::FreeSansBold18pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    String title = String(d.label) + " - last 24 hours";
    s.drawString(title.c_str(), 32 - ox, 52 - oy);

    String now = String("Now ") + nowVal + " " + d.unit;
    s.setTextDatum(textdatum_t::baseline_right);
    s.setFont(&fonts::FreeSans18pt7b);
    s.setTextColor(levelColour(metricLevel(m, cur.v[m])));
    s.drawString(now.c_str(), 768 - ox, 52 - oy);

    const int px0 = 96, px1 = 760, py0 = 80, py1 = 400;

    s.setFont(&fonts::FreeSans12pt7b);
    s.setTextColor(COL_LABEL);

    if (!haveData) {
      s.setTextDatum(textdatum_t::middle_center);
      s.drawString("Not enough data yet - check back in about 10 minutes", 400 - ox, 240 - oy);
    } else {
      auto Y = [&](float v) { return (int)lroundf(py1 - (v - lo) / (hi - lo) * (py1 - py0)); };

      // Grid + y labels
      s.setTextDatum(textdatum_t::middle_right);
      for (int g = 0; g <= 4; g++) {
        float v = lo + (hi - lo) * g / 4.0f;
        int yy = Y(v);
        s.drawFastHLine(px0 - ox, yy - oy, px1 - px0, COL_GRID);
        char b[12];
        fmtVal(b, sizeof b, v, (hi - lo) < 10 ? 1 : 0);
        s.drawString(b, px0 - 10 - ox, yy - oy);
      }

      // Threshold lines (dashed)
      float th[4]; uint32_t tc[4]; int nt = 0;
      if (d.band) { th[nt] = d.a; tc[nt++] = COL_FAIR; th[nt] = d.b; tc[nt++] = COL_FAIR; }
      else        { th[nt] = d.a; tc[nt++] = COL_FAIR; th[nt] = d.b; tc[nt++] = COL_POOR; }
      for (int i = 0; i < nt; i++) {
        if (th[i] <= lo || th[i] >= hi) continue;
        int yy = Y(th[i]);
        for (int xx = px0; xx < px1; xx += 14) s.drawFastHLine(xx - ox, yy - oy, 7, tc[i]);
      }

      // X axis: 6-hour markers
      static const char* xl[5] = {"24h ago", "18h", "12h", "6h", "now"};
      for (int k = 0; k <= 4; k++) {
        int xx = px0 + (px1 - px0) * k / 4;
        s.drawFastVLine(xx - ox, py0 - oy, py1 - py0, COL_GRID);
        s.setTextDatum(k == 0 ? textdatum_t::top_left : k == 4 ? textdatum_t::top_right : textdatum_t::top_center);
        s.drawString(xl[k], xx - ox, py1 + 10 - oy);
      }

      // Data line (2px)
      for (int i = 1; i < n; i++) {
        if (isnan(pts[i - 1]) || isnan(pts[i])) continue;
        int k0 = HIST_N - n + i - 1, k1 = k0 + 1;
        int x0 = px0 + (long)(px1 - px0) * k0 / (HIST_N - 1);
        int x1 = px0 + (long)(px1 - px0) * k1 / (HIST_N - 1);
        int y0 = Y(pts[i - 1]), y1 = Y(pts[i]);
        s.drawLine(x0 - ox, y0 - oy, x1 - ox, y1 - oy, COL_LINE);
        s.drawLine(x0 - ox, y0 + 1 - oy, x1 - ox, y1 + 1 - oy, COL_LINE);
      }
    }

    s.setFont(&fonts::FreeSans9pt7b);
    s.setTextColor(COL_LABEL);
    s.setTextDatum(textdatum_t::baseline_right);
    s.drawString("Tap anywhere to go back", 768 - ox, 460 - oy);
  });
}

// ---------------- Settings screen ----------------
// Layout (screen coordinates, used for drawing and touch)
const int BTN_BACK[4]   = {624, 16, 160, 56};
const int BTN_CLEAN[4]  = {16, 80, 376, 60};
const int BTN_CAL[4]    = {408, 80, 376, 60};
const int BTN_ASC[4]    = {16, 148, 376, 60};
const int BOX_TOFF[4]   = {408, 148, 376, 60};
const int BTN_TMINUS[4] = {408, 148, 80, 60};
const int BTN_TPLUS[4]  = {704, 148, 80, 60};
const int BTN_WIFI[4]   = {16, 216, 376, 60};
const int BTN_UPDATE[4] = {408, 216, 376, 60};
const int BTN_NIGHT[4]  = {16, 284, 376, 60};
const int BTN_SCROFF[4] = {408, 284, 376, 60};

bool hit(int x, int y, const int r[4]) { return inRect(x, y, r[0], r[1], r[2], r[3]); }

String ageText(uint32_t hours) {
  if (hours < 1)  return "less than an hour ago";
  if (hours < 48) return String(hours) + " hours ago";
  return String(hours / 24) + " days ago";
}

void renderSettings() {
  char ascLabel[40], toffLabel[32], nightLabel[40];
  const NightPreset& np = NIGHT_PRESETS[settings.night];
  if (np.start < 0) snprintf(nightLabel, sizeof nightLabel, "Night off: never");
  else              snprintf(nightLabel, sizeof nightLabel, "Night off: %02d:00-%02d:00", np.start, np.end);
  snprintf(ascLabel, sizeof ascLabel, "Auto CO2 calibration: %s", settings.asc ? "On" : "Off");
  snprintf(toffLabel, sizeof toffLabel, "Temp offset %+.1f", settings.tempOffset);

  String l1 = String("Sensor: ") + (!sensorOk ? "not connected" : sensorFault() ? "FAULT" : fanWarning() ? "check fan" : "OK");
  if (deviceStatus) { char b[20]; snprintf(b, sizeof b, " (code %08lX)", (unsigned long)deviceStatus); l1 += b; }
  String l2 = "Fan last cleaned " + ageText(settings.runHours - settings.lastCleanHours) + " (automatic every 7 days)";
  String l3 = "Wi-Fi: ";
  if (WiFi.status() == WL_CONNECTED) l3 += "connected to " + WiFi.SSID();
  else if (wm.getWiFiIsSaved())      l3 += "not connected";
  else                               l3 += "not set up";
  if (np.start >= 0 && !timeSynced()) l3 += " (night mode needs it for the clock)";
  String l4 = "Location: " + (settings.town.length() ? settings.town : String("not set (enter it in Wi-Fi setup)"));
  if (settings.town.length() && isnan(settings.lat)) l4 += " (looking up...)";
  String l5 = String("Software version ") + FW_VERSION + "   Updates: " + (strlen(UPDATE_MANIFEST_URL) ? "nightly" : "not set up");

  bool showToast = toast.length() && millis() - toastAt < 8000;

  pushElement(0, 0, 800, 480, [&](LGFX_Sprite& s, int ox, int oy) {
    s.setFont(&fonts::FreeSansBold24pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString("Settings", 24 - ox, 60 - oy);

    drawButton(s, ox, oy, BTN_BACK[0], BTN_BACK[1], BTN_BACK[2], BTN_BACK[3], "Back", COL_ACCENT, COL_TEXT);
    drawButton(s, ox, oy, BTN_CLEAN[0], BTN_CLEAN[1], BTN_CLEAN[2], BTN_CLEAN[3], "Clean sensor fan", COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_CAL[0], BTN_CAL[1], BTN_CAL[2], BTN_CAL[3], "Calibrate CO2...", COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_ASC[0], BTN_ASC[1], BTN_ASC[2], BTN_ASC[3], ascLabel, COL_BUTTON, COL_TEXT);

    // Temperature offset: [-]  label  [+]
    s.fillRoundRect(BOX_TOFF[0] - ox, BOX_TOFF[1] - oy, BOX_TOFF[2], BOX_TOFF[3], 12, COL_TILE);
    drawButton(s, ox, oy, BTN_TMINUS[0], BTN_TMINUS[1], BTN_TMINUS[2], BTN_TMINUS[3], "-", COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_TPLUS[0],  BTN_TPLUS[1],  BTN_TPLUS[2],  BTN_TPLUS[3],  "+", COL_BUTTON, COL_TEXT);
    s.setFont(&fonts::FreeSansBold12pt7b);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::middle_center);
    s.drawString(toffLabel, BOX_TOFF[0] + BOX_TOFF[2] / 2 - ox, BOX_TOFF[1] + BOX_TOFF[3] / 2 - oy);
    s.fillCircle(BOX_TOFF[0] + BOX_TOFF[2] / 2 + s.textWidth(toffLabel) / 2 + 7 - ox,
                 BOX_TOFF[1] + BOX_TOFF[3] / 2 - 8 - oy, 3, COL_TEXT);   // degree sign

    drawButton(s, ox, oy, BTN_WIFI[0], BTN_WIFI[1], BTN_WIFI[2], BTN_WIFI[3], "Wi-Fi setup...", COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_UPDATE[0], BTN_UPDATE[1], BTN_UPDATE[2], BTN_UPDATE[3], "Check for update", COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_NIGHT[0], BTN_NIGHT[1], BTN_NIGHT[2], BTN_NIGHT[3], nightLabel, COL_BUTTON, COL_TEXT);
    drawButton(s, ox, oy, BTN_SCROFF[0], BTN_SCROFF[1], BTN_SCROFF[2], BTN_SCROFF[3], "Screen off now", COL_BUTTON, COL_TEXT);

    const char* lines[5] = { l1.c_str(), l2.c_str(), l3.c_str(), l4.c_str(), l5.c_str() };
    drawLines(s, ox, oy, 24, 372, lines, 5, 24, COL_LABEL);

    if (showToast) {
      s.setFont(&fonts::FreeSansBold12pt7b);
      s.setTextColor(COL_FAIR);
      s.setTextDatum(textdatum_t::baseline_right);
      s.drawString(toast.c_str(), 608 - ox, 56 - oy);
    }
  });
}

// ---------------- CO2 calibration screen ----------------
const int BTN_DOCAL[4]  = {16, 384, 376, 80};
const int BTN_CANCEL[4] = {408, 384, 376, 80};

void renderCal() {
  char co2[40];
  if (isnan(cur.v[M_CO2])) snprintf(co2, sizeof co2, "Current reading: --");
  else                     snprintf(co2, sizeof co2, "Current reading: %.0f ppm", cur.v[M_CO2]);
  pushElement(0, 0, 800, 480, [&](LGFX_Sprite& s, int ox, int oy) {
    s.setFont(&fonts::FreeSansBold24pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString("Calibrate CO2", 24 - ox, 60 - oy);
    static const char* lines[5] = {
      "1. Take the monitor outdoors (on a power bank), or put it",
      "    right next to a wide-open window.",
      "2. Leave it there for 5 minutes, away from people's breath.",
      "3. Press Calibrate. The CO2 reading is set to 420 ppm,",
      "    the level of fresh outdoor air."
    };
    drawLines(s, ox, oy, 24, 116, lines, 5, 34, COL_LABEL);
    s.setFont(&fonts::FreeSansBold18pt7b);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString(co2, 24 - ox, 330 - oy);
    drawButton(s, ox, oy, BTN_DOCAL[0], BTN_DOCAL[1], BTN_DOCAL[2], BTN_DOCAL[3], "Calibrate now", COL_GOOD, COL_DARK);
    drawButton(s, ox, oy, BTN_CANCEL[0], BTN_CANCEL[1], BTN_CANCEL[2], BTN_CANCEL[3], "Cancel", COL_BUTTON, COL_TEXT);
  });
}

// ---------------- Wi-Fi setup screen ----------------
void renderWifi() {
  String st;
  if (WiFi.status() == WL_CONNECTED) st = "Connected to " + WiFi.SSID() + " - press Done";
  else                               st = "Waiting for setup...";
  pushElement(0, 0, 800, 480, [&](LGFX_Sprite& s, int ox, int oy) {
    s.setFont(&fonts::FreeSansBold24pt7b);
    s.setTextSize(1);
    s.setTextColor(COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString("Wi-Fi setup", 24 - ox, 60 - oy);
    String l1 = String("1. On a phone, join the Wi-Fi network \"") + SETUP_AP_NAME + "\".";
    const char* lines[6] = {
      l1.c_str(),
      "2. A setup page should open. If not, open a browser and",
      "    go to 192.168.4.1",
      "3. Tap 'Configure WiFi', pick the home network, enter its",
      "    password and the town name, then tap Save.",
      "4. The phone will drop off the setup network - that's normal."
    };
    drawLines(s, ox, oy, 24, 116, lines, 6, 34, COL_LABEL);
    s.setFont(&fonts::FreeSansBold18pt7b);
    s.setTextColor(WiFi.status() == WL_CONNECTED ? COL_GOOD : COL_TEXT);
    s.setTextDatum(textdatum_t::baseline_left);
    s.drawString(st.c_str(), 24 - ox, 350 - oy);
    drawButton(s, ox, oy, BTN_CANCEL[0], BTN_CANCEL[1], BTN_CANCEL[2], BTN_CANCEL[3],
               WiFi.status() == WL_CONNECTED ? "Done" : "Cancel", COL_ACCENT, COL_TEXT);
  });
}

// ---------------- Screen switching ----------------
// Touch state lives here because goTo() resets it
bool touching = false, longFired = false, waitRelease = false;
uint32_t touchStart = 0, lastTouchPoll = 0, lastDownAt = 0, ignoreUntil = 0;
int touchX = 0, touchY = 0;

void renderCurrent() {
  switch (screen) {
    case SCR_MAIN:     renderMain();     break;
    case SCR_GRAPH:    renderGraph();    break;
    case SCR_SETTINGS: renderSettings(); break;
    case SCR_CAL:      renderCal();      break;
    case SCR_WIFI:     renderWifi();     break;
  }
}

void goTo(Screen s) {
  screen = s;
  lcd.fillScreen(COL_BG);
  if (s == SCR_MAIN) invalidateMain();
  renderCurrent();
  // Ignore the touch that got us here: wait for the finger to lift, plus a short lockout
  touching = false;
  waitRelease = true;
  ignoreUntil = millis() + 350;
  lastInteraction = millis();
}

void showToast(const String& msg) {
  toast = msg;
  toastAt = millis();
}

// ============================================================================
//  Night mode: backlight off overnight, a tap lights it for a minute
// ============================================================================
bool screenOff = false;      // backlight currently off
bool manualOff = false;      // switched off with "Screen off now" (until touched or morning)
bool wasNight  = false;
uint32_t lastNightCheck = 0;

bool isNightNow() {
  const NightPreset& np = NIGHT_PRESETS[settings.night];
  if (np.start < 0) return false;
  struct tm t;
  if (!timeSynced() || !getLocalTime(&t, 0)) return false;   // no clock = never dark
  int h = t.tm_hour;
  return np.start < np.end ? (h >= np.start && h < np.end)
                           : (h >= np.start || h < np.end);   // window crosses midnight
}

void screenSleep() {
  if (screenOff) return;
  if (screen != SCR_MAIN) goTo(SCR_MAIN);   // so a wake-up always shows the readings
  backlight(false);
  screenOff = true;
}

void screenWake() {
  backlight(true);
  screenOff = false;
  manualOff = false;
  lastInteraction = millis();
}

// ============================================================================
//  Actions
// ============================================================================
void doFanClean() {
  drawMessage("Cleaning sensor fan", "The fan runs at full speed", "for about 10 seconds");
  bool ok = senStop() && senSend(0x5607, nullptr, 0);
  delay(11000);
  senStart();
  if (ok) {
    settings.lastCleanHours = settings.runHours;
    saveSettings();
  }
  cur = Reading();
  showToast(ok ? "Fan cleaned" : "Fan clean failed");
}

void doCalibrate() {
  drawMessage("Calibrating CO2", "Please wait...", "");
  bool ok = false;
  int16_t correction = 0;
  if (senStop()) {
    uint16_t target = 420, result = 0xFFFF;
    if (senSend(0x6707, &target, 1)) {
      delay(600);
      ok = senReceive(&result, 1) && result != 0xFFFF;
      correction = (int16_t)(result - 0x8000);
    }
  }
  senStart();
  cur = Reading();
  if (ok) {
    char b[48];
    snprintf(b, sizeof b, "CO2 calibrated (adjusted %+d ppm)", correction);
    showToast(b);
  } else {
    showToast("Calibration failed - try again");
  }
}

void toggleAsc() {
  settings.asc = !settings.asc;
  saveSettings();
  drawMessage("Saving", "Please wait...", "");
  senStop();
  senSetAsc(settings.asc);
  senStart();
}

// ============================================================================
//  Touch handling
// ============================================================================

void onTap(int x, int y) {
  lastInteraction = millis();
  switch (screen) {
    case SCR_MAIN:
      if (y >= TILE_Y0) {
        int col = min(2, max(0, (x - TILE_X0) / (TILE_W + TILE_GAP)));
        int row = min(1, max(0, (y - TILE_Y0) / (TILE_H + TILE_GAP)));
        graphMetric = row * 3 + col;
        goTo(SCR_GRAPH);
      }
      break;

    case SCR_GRAPH:
      goTo(SCR_MAIN);
      break;

    case SCR_SETTINGS:
      if (hit(x, y, BTN_BACK))        { goTo(SCR_MAIN); }
      else if (hit(x, y, BTN_CLEAN))  { if (sensorOk) doFanClean(); else showToast("No sensor connected"); goTo(SCR_SETTINGS); }
      else if (hit(x, y, BTN_CAL))    { goTo(SCR_CAL); }
      else if (hit(x, y, BTN_ASC))    { toggleAsc(); goTo(SCR_SETTINGS); }
      else if (hit(x, y, BTN_TMINUS)) { settings.tempOffset = max(-5.0f, settings.tempOffset - 0.5f); saveSettings(); renderSettings(); }
      else if (hit(x, y, BTN_TPLUS))  { settings.tempOffset = min(5.0f, settings.tempOffset + 0.5f);  saveSettings(); renderSettings(); }
      else if (hit(x, y, BTN_WIFI))   { startPortal(); goTo(SCR_WIFI); }
      else if (hit(x, y, BTN_NIGHT))  { settings.night = (settings.night + 1) % NIGHT_PRESET_COUNT; saveSettings(); renderSettings(); }
      else if (hit(x, y, BTN_SCROFF)) { manualOff = true; screenSleep(); }
      else if (hit(x, y, BTN_UPDATE)) {
        drawMessage("Checking for updates", "Please wait...", "");
        showToast(checkForUpdate());
        goTo(SCR_SETTINGS);
      }
      break;

    case SCR_CAL:
      if (hit(x, y, BTN_DOCAL))       { if (sensorOk) doCalibrate(); else showToast("No sensor connected"); goTo(SCR_SETTINGS); }
      else if (hit(x, y, BTN_CANCEL)) { goTo(SCR_SETTINGS); }
      break;

    case SCR_WIFI:
      if (hit(x, y, BTN_CANCEL)) {
        if (WiFi.status() != WL_CONNECTED) stopPortal();
        goTo(SCR_SETTINGS);
      }
      break;
  }
}

void pollTouch() {
  if (millis() - lastTouchPoll < 20) return;
  lastTouchPoll = millis();
  int x, y;
  bool down = touchRead(x, y);
  uint32_t now = millis();

  if (down) lastDownAt = now;
  bool fingerUp = !down && now - lastDownAt >= 100;   // debounce: must stay lifted 100 ms

  // Screen dark: a touch only turns it back on, it doesn't press anything
  if (screenOff) {
    if (down) {
      screenWake();
      touching = false;
      waitRelease = true;
      ignoreUntil = now + 350;
    }
    return;
  }

  // After a screen change, ignore everything until the finger is off the glass
  if (waitRelease) {
    if (fingerUp && now >= ignoreUntil) waitRelease = false;
    return;
  }
  if (now < ignoreUntil) return;

  if (down && !touching) {
    touching = true; longFired = false;
    touchStart = now; touchX = x; touchY = y;
  }
  if (touching && down && !longFired && screen == SCR_MAIN && now - touchStart >= 3000) {
    longFired = true;
    goTo(SCR_SETTINGS);
    return;
  }
  if (touching && fingerUp) {
    touching = false;
    if (!longFired && now - touchStart < 1500) onTap(touchX, touchY);
  }
}

// ============================================================================
//  Setup / loop
// ============================================================================
uint32_t lastHourTick = 0, lastClockCheck = 0, lastWifiRender = 0;
bool wasConnected = false;

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\nAir quality monitor v%d starting\n", FW_VERSION);

  for (int m = 0; m < M_COUNT; m++)
    for (int i = 0; i < HIST_N; i++) hist[m][i] = NAN;

  loadSettings();
  // Time zone now, so a restart overnight (e.g. a 3am update) can tell it's night:
  // the clock keeps running through a software restart.
  setenv("TZ", TZ_INFO, 1);
  tzset();

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  expanderInit();
  touchInit();
  lcd.init();
  lcd.fillScreen(COL_BG);
  renderMain();
  wasNight = isNightNow();
  if (wasNight) screenOff = true;          // restarted overnight: stay dark until touched
  else          backlight(true);

  // Wi-Fi (optional): reconnect to saved network in the background
  wm.addParameter(&townParam);
  wm.setSaveConfigCallback(onPortalSave);
  wm.setSaveParamsCallback(onPortalSave);
  std::vector<const char*> menu = {"wifi", "exit"};
  wm.setMenu(menu);
  wm.setTitle("Air Monitor");
  WiFi.mode(WIFI_STA);
  if (wm.getWiFiIsSaved()) {
    WiFi.setAutoReconnect(true);
    WiFi.begin();
  }
  configTzTime(TZ_INFO, "pool.ntp.org", "time.google.com");

  sensorOk = startSensor();
  lastRetry = lastStatus = lastHourTick = lastHistPush = millis();
  lastInteraction = millis();
  renderMain();
}

void loop() {
  uint32_t now = millis();

  pollTouch();
  if (portalActive) {
    wm.process();
    if (!wm.getConfigPortalActive()) portalActive = false;
  }

  // ---- Sensor ----
  if (!sensorOk) {
    if (now - lastRetry >= RETRY_INTERVAL_MS) {
      lastRetry = now;
      sensorOk = startSensor();
      if (screen == SCR_MAIN) renderMain();
    }
  } else if (now - lastRead >= READ_INTERVAL_MS) {
    lastRead = now;
    readSensor();
    histAccumulate();
    if (screen == SCR_MAIN) renderMain();
    else if (screen == SCR_CAL) renderCal();
  }

  if (sensorOk && now - lastStatus >= STATUS_INTERVAL_MS) {
    lastStatus = now;
    uint32_t st;
    if (senReadStatus(st)) deviceStatus = st;
  }

  if (histPushIfDue() && screen == SCR_GRAPH) renderGraph();

  // ---- Hourly: running hours + automatic fan clean ----
  if (now - lastHourTick >= 3600000UL) {
    lastHourTick = now;
    settings.runHours++;
    saveSettings();
    if (sensorOk && screen == SCR_MAIN && !isNightNow() && settings.runHours - settings.lastCleanHours >= FAN_CLEAN_HOURS) {
      doFanClean();
      goTo(SCR_MAIN);
    }
  }

  // ---- Clock tick (status bar shows minutes) ----
  if (screen == SCR_MAIN && now - lastClockCheck >= 1000) {
    lastClockCheck = now;
    drawStatusBar();
  }

  // ---- Network jobs ----
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) wifiConnectedAt = now;
  wasConnected = connected;

  if (screen == SCR_WIFI && now - lastWifiRender >= 2000) {
    lastWifiRender = now;
    renderWifi();
  }

  if (connected && !portalActive) {
    if (geoPending) {
      geocodeTown();
      if (screen == SCR_SETTINGS) renderSettings();
    } else if (!isnan(settings.lat) &&
               (lastOutdoorTry == 0 || millis() - lastOutdoorTry >= OUTDOOR_INTERVAL_MS)) {
      fetchOutdoor();
      if (screen == SCR_MAIN) renderMain();
    } else if (settings.town.length() && isnan(settings.lat) && millis() - lastOutdoorTry >= OUTDOOR_INTERVAL_MS) {
      lastOutdoorTry = now;
      geoPending = true;                    // retry a failed town lookup later
    }

    // Software update: 3 minutes after connecting, then nightly around 3am
    if (strlen(UPDATE_MANIFEST_URL)) {
      bool due = false;
      if (!firstUpdateCheckDone && millis() - wifiConnectedAt >= 180000UL) { due = true; firstUpdateCheckDone = true; }
      struct tm tmv;
      if (timeSynced() && getLocalTime(&tmv, 0)) {
        if (tmv.tm_hour == 3 && tmv.tm_yday != lastUpdateDay) { due = true; lastUpdateDay = tmv.tm_yday; }
      } else if (millis() - lastUpdateCheck >= 24UL * 3600000UL && firstUpdateCheckDone) {
        due = true;
      }
      if (due && screen == SCR_MAIN) {
        String r = checkForUpdate();
        Serial.println(r);
        goTo(SCR_MAIN);
      }
    }
  }

  // ---- Night mode ----
  if (millis() - lastNightCheck >= 1000) {
    lastNightCheck = millis();
    bool night = isNightNow();
    if (wasNight && !night) {              // morning: back on, and forget a manual switch-off
      manualOff = false;
      if (screenOff) screenWake();
    }
    wasNight = night;
    if (!screenOff && !portalActive && screen != SCR_WIFI && (night || manualOff) &&
        millis() - lastInteraction >= NIGHT_WAKE_MS) {
      screenSleep();
    }
  }

  // ---- Leave graph/settings after a while untouched ----
  // Use a fresh millis(): lastInteraction may have been set after 'now' was read
  // this pass, and unsigned subtraction would then wrap to a huge number.
  if (screen != SCR_MAIN && screen != SCR_WIFI && millis() - lastInteraction >= PAGE_TIMEOUT_MS) {
    goTo(SCR_MAIN);
  }

  delay(5);
}
