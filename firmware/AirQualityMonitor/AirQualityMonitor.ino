/*
  Standalone Air Quality Monitor  -  v4
  -------------------------------------
  Waveshare ESP32-S3-Touch-LCD-4.3  +  Sensirion SEN66 (via Adafruit SEN6x breakout)
  https://github.com/asdasdasdasdasdasdasdasdads/AQ-Sensor

  Screens
    - Five screen styles (Glance, Halo, Daylight, Okno, Zegar), each in light and dark.
      Theme can follow sunrise/sunset at the saved location.
    - Polish (default) or English.
    - Tap a reading for its 24-hour graph; the gear (top right) opens Settings.
    - Optional "Tryb chamski" (rude mode, Polish only). Off by default.
    - If the air stays bad for 15 minutes the screen blinks once a second
      (never during the night screen-off window).

  The sketch is split into tabs:
    AirQualityMonitor  settings, shared data, setup() and loop()
    board              display backlight, IO expander, touch
    draw               fonts, colours and drawing helpers
    net                Wi-Fi, outdoor data, updates over Wi-Fi
    sensor             SEN66, 24 h history, "is it getting better/worse"
    sun                sunrise/sunset for the automatic theme
    text               all on-screen text, Polish and English
    ui_daylight / ui_glance / ui_halo / ui_okno / ui_zegar   the main screen styles
    ui_pages           graph, settings and other pages, touch handling

  Arduino IDE  ->  Tools menu:
    Board:             ESP32S3 Dev Module      (core: "esp32 by Espressif Systems" 3.x)
    Flash Size:        16MB (128Mb)
    PSRAM:             OPI PSRAM
    Partition Scheme:  16M Flash (3MB APP/9.9MB FATFS)   <-- has the two app slots updates need
    USB CDC On Boot:   Disabled                (use the "UART" USB-C port)

  Libraries (Library Manager):
    LovyanGFX, Sensirion I2C SEN66 (+ Sensirion Core), WiFiManager (tzapu), ArduinoJson (v7)
*/

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <esp_lcd_panel_rgb.h>       // Espressif's RGB panel driver (see display.ino)
#include <esp_lcd_panel_ops.h>
#include <esp_cache.h>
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

#include "fonts_glance.h"
#include "fonts_halo.h"
#include "fonts_daylight.h"
#include "fonts_okno.h"
#include "fonts_zegar.h"

// ============================================================================
//  Your settings
// ============================================================================
const int   FW_VERSION = 15;   // bump this, then publish a GitHub release named v<number>

// Updates over Wi-Fi: the board asks GitHub for the latest release of this repo
// and installs it if its tag (v5, v6, ...) is newer than FW_VERSION.
// Leave empty to disable.
const char* UPDATE_REPO  = "asdasdasdasdasdasdasdasdads/AQ-Sensor";
const char* UPDATE_ASSET = "AirQualityMonitor.ino.bin";

const char* TZ_INFO       = "GMT0BST,M3.5.0/1,M10.5.0";   // UK time with BST
const char* SETUP_AP_NAME = "AirMonitor-Setup";
const char* GEO_COUNTRY   = "GB";                         // used to look up the town name
const float DEFAULT_LAT   = 51.5074f, DEFAULT_LON = -0.1278f;   // London, until a town is set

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

const float CO2_FURIOUS = 2000;                      // "worse" straight away above this

const uint32_t READ_INTERVAL_MS    = 2000;
const uint32_t RETRY_INTERVAL_MS   = 10000;
const uint32_t STATUS_INTERVAL_MS  = 60000;          // sensor health check
const uint32_t OUTDOOR_INTERVAL_MS = 30UL * 60000;   // outdoor data refresh
const uint32_t PAGE_TIMEOUT_MS     = 120000;         // graph/settings return to main screen
const uint32_t FAN_CLEAN_HOURS     = 168;            // automatic fan clean every 7 days of running
const uint32_t NIGHT_WAKE_MS       = 60000;          // a tap at night lights the screen for this long
const uint32_t WORSE_AFTER_MS      = 15UL * 60000;   // poor and not improving for this long = "worse"
const uint32_t RUDE_REPICK_MS      = 15UL * 60000;   // pick a fresh rude line this often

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
      c.pclk_idle_high  = 1;   // LovyanGFX: this sets the output clock edge (see setTiming)
      _bus.config(c);
    }
    _panel.setBus(&_bus);
    setPanel(&_panel);
  }

  // Only used in display mode D (the LovyanGFX driver, kept as a fallback).
  // LovyanGFX 1.3.1 ignores pclk_active_neg and sets the output clock edge
  // from pclk_idle_high instead, so that is the flag to set. (ESP-IDF sets the
  // same register from pclk_active_neg, which Waveshare sets to 1.)
  void setTiming() {
    auto c = _bus.config();
    c.freq_write     = 16000000;
    c.pclk_idle_high = 1;
    _bus.config(c);
  }
};

LGFX lcd;                          // the LovyanGFX driver, used only in display mode D

// --- Screen output (display.ino)
esp_lcd_panel_handle_t rgbPanel = nullptr;   // Espressif's driver (display modes A and B)
uint16_t* rgbFb      = nullptr;    // the frame buffer we draw into (PSRAM, RGB565 as the panel reads it)
uint16_t* rgbFbs[2]  = {nullptr, nullptr};   // both buffers when double-buffered
int       rgbBack    = 1;          // which of rgbFbs we draw into (the other is on screen)
bool      rgbDouble  = false;      // double-buffered: draw out of sight, swap in whole
volatile uint32_t rgbFrames = 0;   // frames the driver has finished reading (counted in its interrupt)
bool      useLgfx    = false;      // true: mode C, or Espressif's driver failed to start
bool      rgbBounce  = false;      // Espressif's driver runs with bounce buffers
bool      piecePause = false;      // short pause between screen pieces (LovyanGFX driver only)
// Parts of the screen drawn since the last swap, to copy across afterwards
int16_t   dirtyRects[32][4];
int       nDirty = 0;
bool      dirtyOverflow = false;
int       dirtyBox[4] = {0, 0, 0, 0};   // x0, y0, x1, y1 of everything drawn
// With the LovyanGFX driver the panel shows a faint speckled column a few
// pixels in from the right edge on busy dark screens (a plain screen is
// clean), so in mode C the last 4 columns stay black. 800 = no black edge.
int       edgeX = 800;
bool      edgeMarkers = false;     // true only while drawing the display test
int       testPlain = -1;          // display test: -1 = test pattern, 0-2 = plain dark screen
bool      holding = false;         // finger down, for the 10-second display reset
uint32_t  holdStart = 0;
LGFX_Sprite piece;         // small reusable off-screen buffer (see pushElement)
LGFX_Sprite textBuf;       // one line of text at a time (see drawText)

// ============================================================================
//  Types. Everything used in a function signature is declared here, before
//  the first function, because the Arduino IDE adds prototypes at that point.
// ============================================================================
enum Screen    { SCR_MAIN, SCR_GRAPH, SCR_SETTINGS, SCR_CAL, SCR_WIFI, SCR_TEST };
enum Style     { ST_GLANCE = 0, ST_HALO, ST_DAYLIGHT, ST_OKNO, ST_ZEGAR, ST_COUNT };
enum ThemeMode { TM_AUTO = 0, TM_LIGHT, TM_DARK, TM_COUNT };
enum Lang      { L_PL = 0, L_EN, L_COUNT };
enum Level : int8_t { LV_NA = -1, LV_GOOD = 0, LV_FAIR = 1, LV_POOR = 2 };
enum Stage     { STG_NA, STG_GOOD, STG_FAIR, STG_POOR, STG_WORSE, STG_BETTER };
enum Comfort   { CF_OK, CF_COLD, CF_WARM, CF_DRY, CF_HUMID };

// Metric storage order (also the order of the history arrays)
enum { M_CO2 = 0, M_PM25, M_TEMP, M_RH, M_VOC, M_NOX, M_COUNT };
// Order the readings are shown in on every screen style
const int SHOW_ORDER[M_COUNT] = { M_CO2, M_PM25, M_VOC, M_NOX, M_TEMP, M_RH };
// The four "air" readings, in the order used to pick what's causing a problem
const int AIR_METRICS[4] = { M_CO2, M_PM25, M_VOC, M_NOX };

struct MetricDef {
  int   decimals;
  bool  band;          // false: higher is worse (a = good, b = fair)  true: comfort band
  float a, b, c, d;    // band: a..b good, c..d fair
  float minSpan;       // smallest y-range on the graph
  float gLo, gHi;      // dial scale
};

const MetricDef METRICS[M_COUNT] = {
  {0, false, CO2_GOOD,  CO2_FAIR,  0, 0, 300, 400, 2000},
  {1, false, PM25_GOOD, PM25_FAIR, 0, 0, 10,  0,   75},
  {1, true,  TEMP_GOOD_LO, TEMP_GOOD_HI, TEMP_FAIR_LO, TEMP_FAIR_HI, 3, 10, 30},
  {0, true,  RH_GOOD_LO, RH_GOOD_HI, RH_FAIR_LO, RH_FAIR_HI, 10, 0, 100},
  {0, false, VOC_GOOD,  VOC_FAIR,  0, 0, 50,  0,   500},
  {0, false, NOX_GOOD,  NOX_FAIR,  0, 0, 10,  0,   300},
};

// Colours for the current style + theme (RGB888)
struct Pal {
  uint32_t bg, card, border, text, sub, faint, advice, line;
  uint32_t btn, btnText, accentBg, accentFg, accent;
  uint32_t zone[3], word[3], pillBg[3], pillFg[3];
  uint32_t knobFill, knobStroke;
  float    dim;          // strength of the dial zones the reading isn't in
};

// Fonts: one table of every font, and a role -> font map per style
enum FontId {
  FG_HEAD72, FG_HEAD50, FG_TITLE, FG_TIME, FG_VAL, FG_SUB, FG_BODY, FG_BODYB, FG_LABEL, FG_LABELB, FG_SMALL,
  FH_STATUS54, FH_STATUS40, FH_TITLE, FH_TIME, FH_VAL, FH_BODY, FH_BODYB, FH_MED, FH_LABEL, FH_TINY,
  FD_TITLE, FD_PILL, FD_ADVICE, FD_TIME, FD_VAL, FD_BODY, FD_BODYB, FD_MED, FD_LABEL, FD_SCALE,
  FO_VAL40,
  FZ_HEAD64, FZ_HEAD46, FZ_VAL84, FZ_LABEL26, FZ_SUB22, FZ_BODY18,
  FONT_COUNT
};
enum FontRole { R_HEAD_L, R_HEAD_M, R_TITLE, R_TIME, R_VAL, R_SUB, R_BODY, R_BODYB, R_LABEL, R_LABELB, R_SMALL, R_SCALE, R_PILL, ROLE_COUNT };

struct VFont {
  const uint8_t* data;
  size_t len;
  lgfx::PointerWrapper wrap;
  lgfx::VLWfont font;
  bool ok;
};

// Every piece of fixed on-screen text. tr() in the "text" tab gives it in the chosen language.
enum StrId {
  S_SETTINGS, S_BACK, S_TAB_DISPLAY, S_TAB_SENSOR, S_STYLE, S_THEME, S_THEME_AUTO, S_THEME_LIGHT, S_THEME_DARK,
  S_LANGUAGE, S_LANG_NAME, S_NIGHT, S_NIGHT_NEVER, S_SCREEN_OFF, S_RUDE, S_RUDE_ON, S_RUDE_OFF, S_RUDE_PL_ONLY,
  S_CLEAN_FAN, S_CALIBRATE, S_ASC, S_ON, S_OFF, S_TEMP_OFFSET, S_WIFI_SETUP, S_CHECK_UPDATE,
  S_SENSOR, S_SENSOR_OK, S_SENSOR_NONE, S_SENSOR_FAULT, S_SENSOR_FAN, S_FAN_CLEANED, S_FAN_AUTO,
  S_WIFI, S_WIFI_CONNECTED, S_WIFI_NOT_CONNECTED, S_WIFI_NOT_SET, S_NEEDS_WIFI_CLOCK,
  S_LOCATION, S_LOCATION_UNSET, S_LOOKING_UP, S_VERSION, S_DISPLAY_MODE, S_RESTARTING, S_TEST_TITLE, S_TEST_HINT, S_TEST_NEXT, S_DRV_A, S_DRV_B, S_DRV_C, S_UPDATES_ON, S_UPDATES_OFF,
  S_AUTO_THEME_INFO, S_AUTO_THEME_NOCLOCK,
  S_OUTSIDE, S_OUTSIDE_LABEL, S_POLLEN, S_NOW, S_PAST24, S_TAP_BACK, S_NOT_ENOUGH_DATA,
  S_H24_AGO, S_H18, S_H12, S_H6, S_HNOW,
  S_STARTING, S_CONNECTING, S_NO_SENSOR, S_CHECK_CABLE, S_WARMING, S_WARMING_MINUTE,
  S_CLEANING_FAN, S_CLEANING_1, S_CLEANING_2, S_FAN_CLEANED_TOAST, S_FAN_CLEAN_FAILED, S_NO_SENSOR_TOAST,
  S_CAL_TITLE, S_CAL_1, S_CAL_2, S_CAL_3, S_CAL_4, S_CAL_5, S_CAL_READING, S_CAL_NOW, S_CANCEL, S_DONE,
  S_CALIBRATING, S_PLEASE_WAIT, S_CAL_OK, S_CAL_FAILED, S_SAVING,
  S_WIFI_TITLE, S_WIFI_1, S_WIFI_2, S_WIFI_3, S_WIFI_4, S_WIFI_5, S_WIFI_6, S_WIFI_WAITING, S_WIFI_PRESS_DONE,
  S_UPDATING, S_DONT_UNPLUG, S_TAKES_MINUTE, S_CHECKING_UPDATES, S_UP_TO_DATE, S_UPDATES_NOT_SET,
  S_NO_WIFI, S_UPDATE_UNREACHABLE, S_UPDATE_FAILED,
  S_WARN_PORTAL, S_WARN_FAULT, S_WARN_FAN,
  STR_COUNT
};

typedef std::function<void(LGFX_Sprite&, int, int)> PaintFn;

// Okno (ui_okno): what the window is doing, and the view outside
enum WinState { WIN_SHUT, WIN_TILT, WIN_OPEN };
struct OknoSky { uint32_t sky, blocks, eye, sun, haze, star, lit; bool night, smog; };
// Zegar (ui_zegar): one ring piece per hour of the clock face, its worst level and thickness
struct ZegarRing { int8_t lvl[12]; uint8_t th[12]; };
struct Line2 { const char* head; const char* sub; };   // a headline and the line under it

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
  uint8_t  night = NIGHT_DEFAULT; // index into NIGHT_PRESETS (0 = never switch off)
  uint8_t  style = ST_GLANCE;
  uint8_t  theme = TM_AUTO;
  uint8_t  lang  = L_PL;
  bool     rude  = false;
  uint8_t  lcdMode = 0;           // display driver mode A-C, see display.ino
} settings;

// ============================================================================
//  Shared state
// ============================================================================
// --- fonts and colours
VFont vfonts[FONT_COUNT];
Pal   pal;                       // current colours (see makePal)
bool  darkNow = true;            // the theme actually showing
uint32_t lastThemeCheck = 0;

// --- sensor
SensirionI2cSen66 sen;
struct Reading { float v[M_COUNT] = {NAN, NAN, NAN, NAN, NAN, NAN}; } cur;
bool     sensorOk = false;
uint8_t  failCount = 0;
uint32_t deviceStatus = 0;
uint32_t lastRead = 0, lastRetry = 0, lastStatus = 0;

// --- 24-hour history (5-minute averages)
const int HIST_N = 288;
const uint32_t HIST_STEP_MS = 5UL * 60000;
float    hist[M_COUNT][HIST_N];
int      histCount = 0, histHead = 0;
double   accSum[M_COUNT];
int      accN[M_COUNT];
uint32_t lastHistPush = 0;

// --- "getting better / worse": one sample a minute of the four air readings
const int TREND_N = 16;          // 15 minutes back plus now
float    trend[4][TREND_N];
int      trendCount = 0, trendHead = 0;
uint32_t lastTrendPush = 0;
uint32_t poorSince = 0;          // millis() when the air turned poor (0 = not poor)
Stage    stage = STG_NA;
int      culprit = 0;            // index into AIR_METRICS of what's causing the problem
Level    overall = LV_NA;
uint8_t  rudePick = 0;           // which rude line is showing
uint32_t rudePickedAt = 0;
Stage    rudePickStage = STG_NA;
int      rudePickCulprit = -1;

// --- network
WiFiManager wm;
WiFiManagerParameter townParam("town", "Town or city / Miasto", "", 40);
bool     portalActive = false;
bool     geoPending = false;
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
bool     wasConnected = false;

// --- screens
Screen   screen = SCR_MAIN;
int      graphMetric = 0;
int      settingsTab = 0;        // 0 = display, 1 = sensor & network
int      versionLineY = -100;    // where the version line was drawn (tap it for the display test)
RTC_NOINIT_ATTR uint32_t bootToTest;   // survives ESP.restart(): reopen the display test after a mode change
const uint32_t BOOT_TO_TEST = 0x7E57AB1Eu;
uint32_t lastInteraction = 0;
String   toast;                  // short result message shown on the settings page
uint32_t toastAt = 0;
String   sig[24];                // what each main-screen area last showed (redraw only changes)
String   frameKey;               // style/theme/language the main screen was last drawn for
uint32_t lastClockCheck = 0, lastWifiRender = 0, lastHourTick = 0;

// --- touch
bool     touching = false, waitRelease = false;
uint32_t touchStart = 0, lastTouchPoll = 0, lastDownAt = 0, ignoreUntil = 0;
int      touchX = 0, touchY = 0;

// --- IO expander, backlight, night mode, flashing
uint8_t  exioState = 0;
uint8_t  gtAddr = 0;
bool     backlightOn = false;
bool     screenOff = false;          // backlight off on purpose (night or "screen off now")
bool     manualOff = false;      // switched off with "Screen off now" (until touched or morning)
bool     wasNight  = false;
uint32_t lastNightCheck = 0;
bool     flashOn   = false;      // "worse" stage: the red frame round the screen is lit

// Rectangles drawn during a full redraw of the main screen, so the gaps between
// them can be filled afterwards instead of blanking the whole screen first
bool     recordRects = false;
int16_t  drawnRects[32][4];
int      nDrawnRects = 0;

// ============================================================================
//  Setup / loop
// ============================================================================
// Big headline glyphs are unpacked on the stack while drawing: give loop() room.
// (This macro defines a function, so it must come after the types above.)
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\nAir quality monitor v%d starting\n", FW_VERSION);

  for (int m = 0; m < M_COUNT; m++)
    for (int i = 0; i < HIST_N; i++) hist[m][i] = NAN;
  for (int k = 0; k < 4; k++)
    for (int i = 0; i < TREND_N; i++) trend[k][i] = NAN;

  loadSettings();
  // Time zone now, so a restart overnight (e.g. a 3am update) can tell it's night:
  // the clock keeps running through a software restart.
  setenv("TZ", TZ_INFO, 1);
  tzset();

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  expanderInit();
  touchInit();
  dispInit(settings.lcdMode);
  fontsInit();
  updateTheme(true);
  dispFillScreen(pal.bg);
  renderMain();
  if (bootToTest == BOOT_TO_TEST) {        // restarted from the display test: go back to it
    bootToTest = 0;
    goTo(SCR_TEST);
  }
  dispCommit();                            // put the first screen up before the backlight comes on
  wasNight = isNightNow();
  if (wasNight && screen != SCR_TEST) screenOff = true;   // restarted overnight: stay dark until touched
  else          setBacklight(true);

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
  lastRetry = lastStatus = lastHourTick = lastHistPush = lastTrendPush = millis();
  lastInteraction = millis();
  renderMain();
  dispCommit();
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
    trendPushIfDue();
    updateStage();
    if (screen == SCR_MAIN) renderMain();
    else if (screen == SCR_CAL) renderCal();
  }

  if (sensorOk && now - lastStatus >= STATUS_INTERVAL_MS) {
    lastStatus = now;
    uint32_t st;
    if (senReadStatus(st)) deviceStatus = st;
  }

  if (histPushIfDue()) {
    if (screen == SCR_GRAPH) renderGraph();
    else if (screen == SCR_MAIN) renderMain();     // Halo's trend lines
  }

  // ---- Hourly: running hours + automatic fan clean (never at night: it's noisy) ----
  if (now - lastHourTick >= 3600000UL) {
    lastHourTick = now;
    settings.runHours++;
    saveSettings();
    if (sensorOk && screen == SCR_MAIN && !isNightNow() &&
        settings.runHours - settings.lastCleanHours >= FAN_CLEAN_HOURS) {
      doFanClean();
      goTo(SCR_MAIN);
    }
  }

  // ---- Clock tick ----
  if (screen == SCR_MAIN && millis() - lastClockCheck >= 1000) {
    lastClockCheck = millis();
    renderMain();
  }

  // ---- Light/dark theme (automatic mode follows the sun) ----
  if (millis() - lastThemeCheck >= 30000) {
    lastThemeCheck = millis();
    if (updateTheme(false)) goTo(screen);
  }

  // ---- Network jobs ----
  bool connected = WiFi.status() == WL_CONNECTED;
  if (connected && !wasConnected) wifiConnectedAt = millis();
  wasConnected = connected;

  if (screen == SCR_WIFI && millis() - lastWifiRender >= 2000) {
    lastWifiRender = millis();
    renderWifi();
  }

  if (connected && !portalActive) {
    if (geoPending) {
      geocodeTown();
      updateTheme(false);
      if (screen == SCR_SETTINGS) renderSettings();
    } else if (!isnan(settings.lat) &&
               (lastOutdoorTry == 0 || millis() - lastOutdoorTry >= OUTDOOR_INTERVAL_MS)) {
      fetchOutdoor();
      if (screen == SCR_MAIN) renderMain();
    } else if (settings.town.length() && isnan(settings.lat) && millis() - lastOutdoorTry >= OUTDOOR_INTERVAL_MS) {
      lastOutdoorTry = millis();
      geoPending = true;                    // retry a failed town lookup later
    }

    // Software update: 3 minutes after connecting, then nightly around 3am
    if (strlen(UPDATE_REPO)) {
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

  // ---- Flash the background once a second while the air keeps getting worse ----
  updateBlink();

  // ---- Leave graph/settings after a while untouched ----
  // Use a fresh millis(): lastInteraction may have been set after 'now' was read
  // this pass, and unsigned subtraction would then wrap to a huge number.
  if (screen != SCR_MAIN && screen != SCR_WIFI && millis() - lastInteraction >= PAGE_TIMEOUT_MS) {
    goTo(SCR_MAIN);
  }

  dispCommit();                            // show whatever this pass drew, all at once
  delay(5);
}

// ============================================================================
//  Settings storage
// ============================================================================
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
  settings.style          = prefs.getUChar("style", ST_GLANCE);
  settings.theme          = prefs.getUChar("theme", TM_AUTO);
  settings.lang           = prefs.getUChar("lang", L_PL);
  settings.rude           = prefs.getBool("rude", false);
  settings.lcdMode        = prefs.getUChar("lcd5", 0) % 3;   // new key: earlier test modes meant something else
  if (settings.night >= NIGHT_PRESET_COUNT) settings.night = NIGHT_DEFAULT;
  if (settings.style >= ST_COUNT)           settings.style = ST_GLANCE;
  if (settings.theme >= TM_COUNT)           settings.theme = TM_AUTO;
  if (settings.lang  >= L_COUNT)            settings.lang  = L_PL;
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
  prefs.putUChar("style", settings.style);
  prefs.putUChar("theme", settings.theme);
  prefs.putUChar("lang", settings.lang);
  prefs.putBool("rude", settings.rude);
  prefs.putUChar("lcd5", settings.lcdMode);
  dispAfterFlashWrite();                   // flash writes can upset the screen feed
}
