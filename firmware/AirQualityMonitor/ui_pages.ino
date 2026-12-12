// ============================================================================
//  Main screen dispatcher
// ============================================================================
void invalidateMain() {
  for (auto& s : sig) s = "";
  frameKey = "";
}

void renderMain() {
  refreshPal();
  char key[32];
  int lv = settings.style == ST_GLANCE ? (sensorOk ? (int)overall : 0) : 0;
  snprintf(key, sizeof key, "%d/%d/%d/%d/%d", settings.style, darkNow ? 1 : 0, settings.lang,
           settings.rude ? 1 : 0, lv);
  bool full = frameKey != key;             // style, theme, language or Glance tint changed
  if (full) {
    frameKey = key;
    for (auto& s : sig) s = "";
    recordRects = true;                    // redraw every part, then fill the gaps between them
    nDrawnRects = 0;
  }
  switch (settings.style) {
    case ST_HALO:     renderHalo();     break;
    case ST_DAYLIGHT: renderDaylight(); break;
    case ST_OKNO:     renderOkno();     break;
    case ST_ZEGAR:    renderZegar();    break;
    default:          renderGlance();   break;
  }
  if (full) {
    recordRects = false;
    fillOutsideRects(pal.bg);
    if (flashOn) drawFlashFrame(true);     // the gap fill just painted over it
  }
}

// ============================================================================
//  Shared page pieces
// ============================================================================
void pageTitle(LGFX_Sprite& s, int ox, int oy, const char* title) {
  useFont(s, R_TITLE);
  s.setTextColor(pal.text, pal.bg);
  s.setTextDatum(textdatum_t::middle_left);
  drawText(s, title, 24 - ox, 44 - oy);
}

void drawLines(LGFX_Sprite& s, int ox, int oy, int x, int y, const char* const* lines, int n, int step, uint32_t colour) {
  useFont(s, R_BODY);
  s.setTextColor(colour, pal.bg);
  s.setTextDatum(textdatum_t::middle_left);
  for (int i = 0; i < n; i++) drawText(s, lines[i], x - ox, y + i * step - oy);
}

uint32_t graphLineColour() {
  if (settings.style == ST_HALO) return darkNow ? 0x38BDF8 : 0x2563EB;
  return pal.text;
}

// ============================================================================
//  Graph page (tap a reading on the main screen)
// ============================================================================
void renderGraph() {
  const int m = graphMetric;
  const MetricDef& d = METRICS[m];

  static float pts[HIST_N];
  int n = histTail(m, pts, HIST_N);
  float lo = INFINITY, hi = -INFINITY;
  for (int i = 0; i < n; i++) if (!isnan(pts[i])) { lo = min(lo, pts[i]); hi = max(hi, pts[i]); }
  bool haveData = n >= 2 && lo <= hi;
  if (haveData) {
    float span = max(hi - lo, d.minSpan);
    float mid = (hi + lo) / 2;
    lo = mid - span * 0.6f;
    hi = mid + span * 0.6f;
    if (lo < 0 && m != M_TEMP) { hi -= lo; lo = 0; }
  }
  Level nowLv = metricLevel(m, cur.v[m]);
  String now = String(tr(S_NOW)) + " " + fmtMetric(m, cur.v[m]) + " " + metricUnit(m);

  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    aaRoundRect(s, 8 - ox, 8 - oy, 784, 464, 18, pal.card);
    useFont(s, R_TITLE);
    s.setTextColor(pal.text, pal.card);
    s.setTextDatum(textdatum_t::middle_left);
    drawText(s, metricTitle(m), 32 - ox, 44 - oy);
    useFont(s, R_LABEL);
    s.setTextColor(pal.sub, pal.card);
    drawText(s, tr(S_PAST24), 32 - ox, 76 - oy);

    useFont(s, R_BODYB);
    s.setTextColor(nowLv == LV_NA ? pal.sub : pal.word[nowLv], pal.card);
    s.setTextDatum(textdatum_t::middle_right);
    drawText(s, now.c_str(), 768 - ox, 44 - oy);

    const int px0 = 96, px1 = 760, py0 = 100, py1 = 400;
    useFont(s, R_LABEL);
    s.setTextColor(pal.faint, pal.card);

    if (!haveData) {
      s.setTextDatum(textdatum_t::middle_center);
      drawText(s, tr(S_NOT_ENOUGH_DATA), 400 - ox, 250 - oy);
    } else {
      auto Y = [&](float v) { return (int)lroundf(py1 - (v - lo) / (hi - lo) * (py1 - py0)); };
      uint32_t grid = blend(pal.text, pal.card, 0.14f);
      s.setTextDatum(textdatum_t::middle_right);
      for (int g = 0; g <= 4; g++) {
        float v = lo + (hi - lo) * g / 4.0f;
        int yy = Y(v);
        s.drawFastHLine(px0 - ox, yy - oy, px1 - px0, grid);
        drawText(s, fmtNum(v, (hi - lo) < 10 ? 1 : 0).c_str(), px0 - 10 - ox, yy - oy);
      }
      // Threshold lines (dashed)
      float th[2] = {d.a, d.b};
      uint32_t tc[2] = {pal.zone[1], d.band ? pal.zone[1] : pal.zone[2]};
      for (int i = 0; i < 2; i++) {
        if (th[i] <= lo || th[i] >= hi) continue;
        int yy = Y(th[i]);
        for (int xx = px0; xx < px1; xx += 14) s.drawFastHLine(xx - ox, yy - oy, 7, tc[i]);
      }
      const char* xl[5] = {tr(S_H24_AGO), tr(S_H18), tr(S_H12), tr(S_H6), tr(S_HNOW)};
      for (int k = 0; k <= 4; k++) {
        int xx = px0 + (px1 - px0) * k / 4;
        s.drawFastVLine(xx - ox, py0 - oy, py1 - py0, grid);
        s.setTextDatum(k == 0 ? textdatum_t::top_left : k == 4 ? textdatum_t::top_right : textdatum_t::top_center);
        drawText(s, xl[k], xx - ox, py1 + 10 - oy);
      }
      uint32_t lc = graphLineColour();
      for (int i = 1; i < n; i++) {
        if (isnan(pts[i - 1]) || isnan(pts[i])) continue;
        int k0 = HIST_N - n + i - 1, k1 = k0 + 1;
        int x0 = px0 + (long)(px1 - px0) * k0 / (HIST_N - 1);
        int x1 = px0 + (long)(px1 - px0) * k1 / (HIST_N - 1);
        aaLine(s, x0 - ox, Y(pts[i - 1]) - oy, x1 - ox, Y(pts[i]) - oy, 1.2f, lc);
      }
    }
    useFont(s, R_LABEL);
    s.setTextColor(pal.faint, pal.card);
    s.setTextDatum(textdatum_t::baseline_right);
    drawText(s, tr(S_TAP_BACK), 768 - ox, 458 - oy);
  });
}

// ============================================================================
//  Settings page: two tabs
// ============================================================================
const int BTN_BACK[4] = {624, 16, 160, 56};
const int TAB_RECT[2][4] = {{16, 84, 240, 48}, {264, 84, 300, 48}};

void settingsBtnRect(int row, int col, int* r) {
  r[0] = col ? 408 : 16;
  r[1] = 144 + row * 68;
  r[2] = 376;
  r[3] = 60;
}

bool hitRect(int x, int y, const int* r) { return inRect(x, y, r[0], r[1], r[2], r[3]); }

String nightLabel() {
  const NightPreset& np = NIGHT_PRESETS[settings.night];
  char b[48];
  if (np.start < 0) snprintf(b, sizeof b, "%s: %s", tr(S_NIGHT), tr(S_NIGHT_NEVER));
  else              snprintf(b, sizeof b, "%s: %02d:00–%02d:00", tr(S_NIGHT), np.start, np.end);
  return String(b);
}

String sensorStatusLine() {
  String l = String(tr(S_SENSOR)) + ": " +
             (!sensorOk ? tr(S_SENSOR_NONE) : sensorFault() ? tr(S_SENSOR_FAULT) : fanWarning() ? tr(S_SENSOR_FAN) : tr(S_SENSOR_OK));
  if (deviceStatus) { char b[20]; snprintf(b, sizeof b, " (%08lX)", (unsigned long)deviceStatus); l += b; }
  return l;
}

String wifiLine() {
  String l = String(tr(S_WIFI)) + ": ";
  if (WiFi.status() == WL_CONNECTED) l += String(tr(S_WIFI_CONNECTED)) + " " + WiFi.SSID();
  else if (wm.getWiFiIsSaved())      l += tr(S_WIFI_NOT_CONNECTED);
  else                               l += tr(S_WIFI_NOT_SET);
  return l;
}

String locationLine() {
  String l = String(tr(S_LOCATION)) + ": " + (settings.town.length() ? settings.town : String(tr(S_LOCATION_UNSET)));
  if (settings.town.length() && isnan(settings.lat)) l += tr(S_LOOKING_UP);
  return l;
}

String versionLine() {
  return String(tr(S_VERSION)) + " " + FW_VERSION + "  ·  " + (strlen(UPDATE_REPO) ? tr(S_UPDATES_ON) : tr(S_UPDATES_OFF))
         + "  ·  " + tr(S_DISPLAY_MODE) + " " + (char)('A' + settings.lcdMode);
}

String themeInfoLine() {
  int rise, set;
  if (!sunTimesToday(rise, set)) return tr(S_AUTO_THEME_NOCLOCK);
  char b[120];
  snprintf(b, sizeof b, tr(S_AUTO_THEME_INFO), minutesText(rise).c_str(), minutesText(set).c_str());
  return String(b);
}

void renderSettings() {
  bool showToast = toast.length() && millis() - toastAt < 8000;
  String labels[3][2];
  String info[5];
  int ni = 0;
  if (settingsTab == 0) {
    labels[0][0] = String(tr(S_STYLE)) + ": " + styleName(settings.style);
    labels[0][1] = String(tr(S_THEME)) + ": " + themeName(settings.theme);
    labels[1][0] = String(tr(S_LANGUAGE)) + ": " + tr(S_LANG_NAME);
    labels[1][1] = nightLabel();
    labels[2][0] = String(tr(S_RUDE)) + tr(S_RUDE_PL_ONLY) + ": " + (settings.rude ? tr(S_RUDE_ON) : tr(S_RUDE_OFF));
    labels[2][1] = tr(S_SCREEN_OFF);
    info[ni++] = themeInfoLine();
    info[ni++] = locationLine();
    if (!timeSynced()) info[ni++] = String(tr(S_WIFI)) + " " + tr(S_NEEDS_WIFI_CLOCK);
    info[ni++] = versionLine();
  } else {
    labels[0][0] = tr(S_CLEAN_FAN);
    labels[0][1] = tr(S_CALIBRATE);
    labels[1][0] = String(tr(S_ASC)) + ": " + (settings.asc ? tr(S_ON) : tr(S_OFF));
    String off = settings.tempOffset >= 0 ? "+" : "";
    off += fmtNum(settings.tempOffset, 1);
    labels[1][1] = String(tr(S_TEMP_OFFSET)) + " " + off + "°";
    labels[2][0] = tr(S_WIFI_SETUP);
    labels[2][1] = tr(S_CHECK_UPDATE);
    info[ni++] = sensorStatusLine();
    info[ni++] = String(tr(S_FAN_CLEANED)) + " " + ageText(settings.runHours - settings.lastCleanHours) + " " + tr(S_FAN_AUTO);
    info[ni++] = wifiLine();
    info[ni++] = locationLine();
    info[ni++] = versionLine();
  }

  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    pageTitle(s, ox, oy, tr(S_SETTINGS));
    drawButton(s, ox, oy, BTN_BACK[0], BTN_BACK[1], BTN_BACK[2], BTN_BACK[3], tr(S_BACK), pal.accentBg, pal.accentFg);
    if (showToast) {
      useFont(s, R_BODYB);
      s.setTextColor(pal.word[1], pal.bg);
      s.setTextDatum(textdatum_t::middle_right);
      drawText(s, toast.c_str(), 608 - ox, 44 - oy);
    }
    for (int t = 0; t < 2; t++) {
      bool sel = t == settingsTab;
      drawButton(s, ox, oy, TAB_RECT[t][0], TAB_RECT[t][1], TAB_RECT[t][2], TAB_RECT[t][3],
                 tr(t ? S_TAB_SENSOR : S_TAB_DISPLAY), sel ? pal.accentBg : pal.btn, sel ? pal.accentFg : pal.btnText);
    }
    for (int row = 0; row < 3; row++) {
      for (int col = 0; col < 2; col++) {
        int r[4];
        settingsBtnRect(row, col, r);
        drawButton(s, ox, oy, r[0], r[1], r[2], r[3], labels[row][col].c_str(), pal.btn, pal.btnText);
        if (settingsTab == 1 && row == 1 && col == 1) {          // temp offset: - and + ends
          uint32_t pm = blend(pal.text, pal.btn, 0.14f);
          aaRoundRect(s, r[0] - ox, r[1] - oy, 72, r[3], 14, pm);
          aaRoundRect(s, r[0] + r[2] - 72 - ox, r[1] - oy, 72, r[3], 14, pm);
          useFont(s, R_TITLE);
          s.setTextColor(pal.btnText, pm);
          s.setTextDatum(textdatum_t::middle_center);
          drawText(s, "-", r[0] + 36 - ox, r[1] + r[3] / 2 - oy);
          drawText(s, "+", r[0] + r[2] - 36 - ox, r[1] + r[3] / 2 - oy);
          useFont(s, R_BODYB);
          s.setTextColor(pal.btnText, pal.btn);
          drawText(s, labels[row][col].c_str(), r[0] + r[2] / 2 - ox, r[1] + r[3] / 2 - oy);
        }
      }
    }
    useFont(s, R_LABEL);
    s.setTextColor(pal.sub, pal.bg);
    s.setTextDatum(textdatum_t::middle_left);
    for (int i = 0; i < ni; i++) drawText(s, info[i].c_str(), 24 - ox, 362 + i * 24 - oy);
    versionLineY = 362 + (ni - 1) * 24;     // the version line is always last
  });
}

// ============================================================================
//  CO2 calibration page
// ============================================================================
const int BTN_DOCAL[4]  = {16, 384, 376, 80};
const int BTN_CANCEL[4] = {408, 384, 376, 80};

void renderCal() {
  String reading = String(tr(S_CAL_READING)) + ": " + fmtMetric(M_CO2, cur.v[M_CO2]) + " ppm";
  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    pageTitle(s, ox, oy, tr(S_CAL_TITLE));
    const char* lines[5] = { tr(S_CAL_1), tr(S_CAL_2), tr(S_CAL_3), tr(S_CAL_4), tr(S_CAL_5) };
    drawLines(s, ox, oy, 24, 110, lines, 5, 34, pal.sub);
    useFont(s, R_TITLE);
    s.setTextColor(pal.text, pal.bg);
    s.setTextDatum(textdatum_t::middle_left);
    drawText(s, reading.c_str(), 24 - ox, 324 - oy);
    drawButton(s, ox, oy, BTN_DOCAL[0], BTN_DOCAL[1], BTN_DOCAL[2], BTN_DOCAL[3], tr(S_CAL_NOW), pal.zone[0], pal.bg);
    drawButton(s, ox, oy, BTN_CANCEL[0], BTN_CANCEL[1], BTN_CANCEL[2], BTN_CANCEL[3], tr(S_CANCEL), pal.btn, pal.btnText);
  });
}

// ============================================================================
//  Wi-Fi setup page
// ============================================================================
void renderWifi() {
  bool conn = WiFi.status() == WL_CONNECTED;
  char st[96];
  if (conn) snprintf(st, sizeof st, tr(S_WIFI_PRESS_DONE), WiFi.SSID().c_str());
  else      snprintf(st, sizeof st, "%s", tr(S_WIFI_WAITING));
  char l1[96];
  snprintf(l1, sizeof l1, tr(S_WIFI_1), SETUP_AP_NAME);
  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    pageTitle(s, ox, oy, tr(S_WIFI_TITLE));
    const char* lines[6] = { l1, tr(S_WIFI_2), tr(S_WIFI_3), tr(S_WIFI_4), tr(S_WIFI_5), tr(S_WIFI_6) };
    drawLines(s, ox, oy, 24, 110, lines, 6, 34, pal.sub);
    useFont(s, R_BODYB);
    s.setTextColor(conn ? pal.word[0] : pal.text, pal.bg);
    s.setTextDatum(textdatum_t::middle_left);
    drawText(s, st, 24 - ox, 340 - oy);
    drawButton(s, ox, oy, BTN_CANCEL[0], BTN_CANCEL[1], BTN_CANCEL[2], BTN_CANCEL[3],
               conn ? tr(S_DONE) : tr(S_CANCEL), pal.accentBg, pal.accentFg);
  });
}

// ============================================================================
//  Screen switching
// ============================================================================
void renderCurrent() {
  switch (screen) {
    case SCR_MAIN:     renderMain();     break;
    case SCR_GRAPH:    renderGraph();    break;
    case SCR_SETTINGS: renderSettings(); break;
    case SCR_CAL:      renderCal();      break;
    case SCR_WIFI:     renderWifi();     break;
    case SCR_TEST:     renderTest();     break;
  }
}

void goTo(Screen s) {
  screen = s;
  refreshPal();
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
//  Actions
// ============================================================================
void doFanClean() {
  drawMessage(tr(S_CLEANING_FAN), tr(S_CLEANING_1), tr(S_CLEANING_2));
  bool ok = senStop() && senSend(0x5607, nullptr, 0);
  delay(11000);
  senStart();
  if (ok) {
    settings.lastCleanHours = settings.runHours;
    saveSettings();
  }
  cur = Reading();
  showToast(ok ? tr(S_FAN_CLEANED_TOAST) : tr(S_FAN_CLEAN_FAILED));
}

void doCalibrate() {
  drawMessage(tr(S_CALIBRATING), tr(S_PLEASE_WAIT), "");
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
    char b[64];
    snprintf(b, sizeof b, tr(S_CAL_OK), correction);
    showToast(b);
  } else {
    showToast(tr(S_CAL_FAILED));
  }
}

void toggleAsc() {
  settings.asc = !settings.asc;
  saveSettings();
  drawMessage(tr(S_SAVING), tr(S_PLEASE_WAIT), "");
  senStop();
  senSetAsc(settings.asc);
  senStart();
}

// ============================================================================
//  Display test (tap the version line in settings). Everything is drawn with
//  plain solid pixels, no smoothing, to separate a wiring or signal problem
//  from a drawing one:
//   - boxes 1-3: grey solid, grey striped with black, grey chequered with black
//     (same colour, just darker, if the signals are clean; pinker if not)
//   - boxes 4-6: the same in white
//   - ramps: grey, red, green, blue, each step one value brighter; any jump
//     or wrong-coloured band means a data line is out of place
//  "Next mode" tries the next signal setting (LGFX::setTiming).
// ============================================================================
void testBox(LGFX_Sprite& s, int x, int y, int w, int h, uint32_t c, int kind) {
  if (kind == 0) { s.fillRect(x, y, w, h, c); return; }
  for (int yy = 0; yy < h; yy++)
    for (int xx = 0; xx < w; xx++) {
      bool on = kind == 1 ? (xx & 1) == 0 : ((xx + yy) & 1) == 0;
      if (on) s.drawPixel(x + xx, y + yy, c);
    }
}

void renderTest() {
  if (testPlain >= 0) {
    // Plain screen: every pixel the same dark colour in one fill, the edge
    // included. Nothing drawn, blended or pieced together, so anything odd
    // still showing (like the speckled column near the right edge) is the panel.
    static const uint32_t PLAIN[3] = {0x161E31, 0x161616, 0x0E2620};   // Halo, Daylight, Glance dark
    dispFillScreen(PLAIN[testPlain % 3]);
    return;
  }
  static const StrId PORCH[3] = {S_DRV_A, S_DRV_B, S_DRV_C};
  char title[80];
  snprintf(title, sizeof title, "%s  -  %s %c (%s)", tr(S_TEST_TITLE), tr(S_DISPLAY_MODE),
           'A' + settings.lcdMode, tr(PORCH[settings.lcdMode]));
  edgeMarkers = true;
  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    useFont(s, R_BODYB);
    s.setTextColor(pal.text, pal.bg);
    s.setTextDatum(textdatum_t::middle_left);
    drawText(s, title, 24 - ox, 32 - oy);
    useFont(s, R_LABEL);
    s.setTextColor(pal.sub, pal.bg);
    drawText(s, tr(S_TEST_HINT), 24 - ox, 64 - oy);

    s.fillRect(24 - ox, 88 - oy, 752, 280, 0x000000);
    // Boxes 1-6
    const uint32_t BOXC[2] = {0x808080, 0xFFFFFF};
    useFont(s, R_LABEL);
    s.setTextColor(0xFFFFFF, 0x000000);
    s.setTextDatum(textdatum_t::top_center);
    for (int i = 0; i < 6; i++) {
      int bx = 44 + i * 122;
      testBox(s, bx - ox, 100 - oy, 102, 60, BOXC[i / 3], i % 3);
      char n[2] = {(char)('1' + i), 0};
      drawText(s, n, bx + 51 - ox, 164 - oy);
    }
    // Ramps: grey, red, green, blue
    for (int i = 0; i < 32; i++) {
      int x = 44 + i * 22;
      uint32_t v5 = (i << 3) | (i >> 2);                 // 5-bit step as 8-bit
      uint32_t g6 = ((i * 2) << 2) | ((i * 2) >> 4);      // matching 6-bit green
      s.fillRect(x - ox, 196 - oy, 22, 36, (v5 << 16) | (g6 << 8) | v5);
      s.fillRect(x - ox, 238 - oy, 22, 36, v5 << 16);
      s.fillRect(x - ox, 322 - oy, 22, 36, v5);
    }
    for (int j = 0; j < 64; j++) {
      uint32_t g8 = (j << 2) | (j >> 4);
      s.fillRect(44 + j * 11 - ox, 280 - oy, 11, 36, g8 << 8);
    }

    drawButton(s, ox, oy, BTN_DOCAL[0], BTN_DOCAL[1], BTN_DOCAL[2], BTN_DOCAL[3], tr(S_TEST_NEXT), pal.accentBg, pal.accentFg);
    drawButton(s, ox, oy, BTN_CANCEL[0], BTN_CANCEL[1], BTN_CANCEL[2], BTN_CANCEL[3], tr(S_BACK), pal.btn, pal.btnText);

    // Edge markers, one pixel wide, in the last two columns:
    //   column 799 (rightmost): white / red / green, top to bottom
    //   column 798 (next in):   green / white / red
    // What they turn into shows how those columns get scrambled.
    const uint32_t C799[3] = {0xFFFFFF, 0xFF0000, 0x00FF00};
    const uint32_t C798[3] = {0x00FF00, 0xFFFFFF, 0xFF0000};
    for (int k = 0; k < 3; k++) {
      s.drawFastVLine(799 - ox, k * 160 - oy, 160, C799[k]);
      s.drawFastVLine(798 - ox, k * 160 - oy, 160, C798[k]);
    }
  });
  edgeMarkers = false;
}

// ============================================================================
//  Touch handling
// ============================================================================
void onTap(int x, int y) {
  lastInteraction = millis();
  switch (screen) {
    case SCR_MAIN: {
      if (x >= 690 && y < 84) { settingsTab = 0; goTo(SCR_SETTINGS); break; }   // gear, top right
      int i = settings.style == ST_HALO ? haloHit(x, y)
            : settings.style == ST_DAYLIGHT ? daylightHit(x, y)
            : settings.style == ST_OKNO ? oknoHit(x, y)
            : settings.style == ST_ZEGAR ? zegarHit(x, y) : glanceHit(x, y);
      if (i >= 0) { graphMetric = SHOW_ORDER[i]; goTo(SCR_GRAPH); }
      break;
    }

    case SCR_GRAPH:
      goTo(SCR_MAIN);
      break;

    case SCR_SETTINGS: {
      if (hitRect(x, y, BTN_BACK)) { goTo(SCR_MAIN); break; }
      if (x < 560 && abs(y - versionLineY) <= 12) { testPlain = -1; goTo(SCR_TEST); break; }   // display test
      for (int t = 0; t < 2; t++)
        if (hitRect(x, y, TAB_RECT[t])) { settingsTab = t; renderSettings(); return; }
      for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 2; col++) {
          int r[4];
          settingsBtnRect(row, col, r);
          if (!hitRect(x, y, r)) continue;
          int b = row * 2 + col;
          if (settingsTab == 0) {
            switch (b) {
              case 0: settings.style = (settings.style + 1) % ST_COUNT; saveSettings(); goTo(SCR_SETTINGS); break;
              case 1: settings.theme = (settings.theme + 1) % TM_COUNT; saveSettings(); updateTheme(true); goTo(SCR_SETTINGS); break;
              case 2: settings.lang = (settings.lang + 1) % L_COUNT; saveSettings(); goTo(SCR_SETTINGS); break;
              case 3: settings.night = (settings.night + 1) % NIGHT_PRESET_COUNT; saveSettings(); renderSettings(); break;
              case 4: settings.rude = !settings.rude; saveSettings(); renderSettings(); break;
              case 5: manualOff = true; screenSleep(); break;
            }
          } else {
            switch (b) {
              case 0: if (sensorOk) doFanClean(); else showToast(tr(S_NO_SENSOR_TOAST)); goTo(SCR_SETTINGS); break;
              case 1: goTo(SCR_CAL); break;
              case 2: toggleAsc(); goTo(SCR_SETTINGS); break;
              case 3:
                if (x < r[0] + 90)             settings.tempOffset = max(-5.0f, settings.tempOffset - 0.5f);
                else if (x > r[0] + r[2] - 90) settings.tempOffset = min(5.0f, settings.tempOffset + 0.5f);
                else return;
                saveSettings();
                renderSettings();
                break;
              case 4: startPortal(); goTo(SCR_WIFI); break;
              case 5:
                drawMessage(tr(S_CHECKING_UPDATES), tr(S_PLEASE_WAIT), "");
                showToast(checkForUpdate());
                goTo(SCR_SETTINGS);
                break;
            }
          }
          return;
        }
      }
      break;
    }

    case SCR_CAL:
      if (hitRect(x, y, BTN_DOCAL))       { if (sensorOk) doCalibrate(); else showToast(tr(S_NO_SENSOR_TOAST)); goTo(SCR_SETTINGS); }
      else if (hitRect(x, y, BTN_CANCEL)) { goTo(SCR_SETTINGS); }
      break;

    case SCR_TEST:
      if (testPlain >= 0) {                              // plain screens: next colour, then back
        testPlain = testPlain < 2 ? testPlain + 1 : -1;
        renderTest();
        break;
      }
      if (y < 84) { testPlain = 0; renderTest(); break; } // tap the title: plain dark screens
      if (hitRect(x, y, BTN_DOCAL)) {                  // next display timing: save, restart, come back here
        settings.lcdMode = (settings.lcdMode + 1) % 3;
        saveSettings();
        char m[2] = {(char)('A' + settings.lcdMode), 0};
        drawMessage(tr(S_DISPLAY_MODE), m, tr(S_RESTARTING));
        bootToTest = BOOT_TO_TEST;
        delay(1200);
        ESP.restart();
      } else if (hitRect(x, y, BTN_CANCEL)) {
        settingsTab = 1;
        goTo(SCR_SETTINGS);
      }
      break;

    case SCR_WIFI:
      if (hitRect(x, y, BTN_CANCEL)) {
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

  // Safety net: a finger held on the glass for 10 seconds switches to display
  // mode C (the old driver) and restarts, in case a new mode shows nothing.
  if (down && !holding) { holding = true; holdStart = now; }
  if (fingerUp) holding = false;
  if (holding && now - holdStart >= 10000 && settings.lcdMode != 2) {
    settings.lcdMode = 2;
    saveSettings();
    bootToTest = BOOT_TO_TEST;
    delay(100);
    ESP.restart();
  }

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
    touching = true;
    touchStart = now; touchX = x; touchY = y;
  }
  if (touching && fingerUp) {
    touching = false;
    if (now - touchStart < 1500) onTap(touchX, touchY);
  }
}
