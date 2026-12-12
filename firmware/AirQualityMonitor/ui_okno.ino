// ============================================================================
//  Okno: a window on the wall. The view outside follows the time of day and
//  the smog, the window opens when the room needs air and stays shut when the
//  air outside is worse, and the six readings sit along the sill below.
//  Areas: sig[0] top bar, sig[1] window, sig[2] words, sig[3] sill.
// ============================================================================
const int OK_WIN_X = 24, OK_WIN_Y = 10, OK_WIN_W = 340, OK_WIN_H = 360;
const int OK_SILL_X = 18, OK_SILL_Y = 372, OK_SILL_W = 764, OK_SILL_H = 90;
const float OK_K = 324.0f / 336.0f;            // the window is drawn on a 336 x 352 grid

// What the window should be doing: open when the room needs air, tilted for a
// little air, shut when the air is fine or the air outside is worse
WinState oknoState() {
  if (!sensorOk || stage == STG_NA) return WIN_SHUT;
  int m = AIR_METRICS[culprit];
  if (smogOutside()) {
    if (stage == STG_GOOD || stage == STG_BETTER || m == M_PM25) return WIN_SHUT;
    return WIN_TILT;                           // stuffy but smoggy: air briefly
  }
  if (stage == STG_POOR || stage == STG_WORSE || stage == STG_BETTER) return WIN_OPEN;
  if (stage == STG_FAIR) return WIN_TILT;
  return WIN_SHUT;
}

// The six columns along the sill (relative widths, like the design)
const float OK_COL_FR[M_COUNT] = {1.3f, 1.2f, 0.85f, 0.85f, 1.1f, 1.0f};

void oknoColumns(int* x0, int* w) {
  const int PAD = 16, GAP = 6;
  float total = 0;
  for (int i = 0; i < M_COUNT; i++) total += OK_COL_FR[i];
  float avail = OK_SILL_W - 2 * PAD - GAP * (M_COUNT - 1), x = PAD;
  for (int i = 0; i < M_COUNT; i++) {
    float cw = avail * OK_COL_FR[i] / total;
    x0[i] = (int)lroundf(x);
    w[i] = (int)lroundf(cw);
    x += cw + GAP;
  }
}

uint32_t levelInk(Level l) {
  if (l == LV_POOR) return pal.word[2];
  if (l == LV_FAIR) return pal.word[1];
  return pal.text;
}

String oknoOutdoorLine() {
  if (!outdoor.valid) return "";
  char b[120];
  if (smogOutside()) {
    snprintf(b, sizeof b, PE("Pył PM2.5: na zewnątrz %s, w domu %s µg/m³.", "PM2.5: outside %s, inside %s µg/m³."),
             fmtNum(outdoor.pm25, 0).c_str(), fmtNum(cur.v[M_PM25], 0).c_str());
    return b;
  }
  String s = String(PE("Na zewnątrz ", "Outside ")) + outdoorTemp();
  if (!isnan(outdoor.pm25)) s += String(PE(", pył PM2.5 ", ", PM2.5 ")) + fmtNum(outdoor.pm25, 0) + " µg/m³";
  s += ".";
  if (!isnan(outdoor.pollen) && outdoor.pollen >= POLLEN_HIGH) s += PE(" Dużo pyłków.", " High pollen.");
  return s;
}

// ---------------------------------------------------------------- the window
OknoSky oknoSky(bool day, bool smog) {
  OknoSky k;
  k.night = !day; k.smog = smog;
  if (smog && day)  { k.sky = 0xCFC6B6; k.blocks = 0xABA08C; k.eye = 0xABA08C; k.sun = 0xEFE4CC; k.haze = 0xDCD4C6; k.star = k.sky; k.lit = k.sky; }
  else if (smog)    { k.sky = 0x1F2433; k.blocks = 0x0B1224; k.eye = 0x6A7390; k.sun = 0xB9B3A0; k.haze = 0x2C3244; k.star = k.sky; k.lit = 0xC9A75E; }
  else if (day)     { k.sky = 0xA9CFEA; k.blocks = 0x6F93B1; k.eye = 0x6F93B1; k.sun = 0xFFE29A; k.haze = k.sky; k.star = k.sky; k.lit = k.sky; }
  else              { k.sky = 0x17213B; k.blocks = 0x0B1224; k.eye = 0x8C9BC4; k.sun = 0xF1EBD6; k.haze = k.sky; k.star = 0xC9D2EA; k.lit = 0xF2CF77; }
  return k;
}

void drawOknoWindow(LGFX_Sprite& s, int ox, int oy, WinState ws, const OknoSky& k, bool hasT, float outT) {
  const bool dark = darkNow;
  const uint32_t frame = dark ? 0xC9D1DA : 0xFFFFFF, edge = dark ? 0x8F9BA8 : 0xB7C2CC;
  const uint32_t reflect = dark ? 0x2E3A49 : 0xE6ECF1, handle = dark ? 0xE9EDF2 : 0xFFFFFF;
  // Grid (design) units to piece pixels
  auto X = [&](float u) { return 16 + u * OK_K - ox; };
  auto Y = [&](float v) { return 10 + v * OK_K - oy; };
  auto box = [&](float x, float y, float w, float h, uint32_t c) { aaRectF(s, X(x), Y(y), X(x + w), Y(y + h), c); };
  auto tri = [&](float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c) {
    float xs[3] = {X(x0), X(x1), X(x2)}, ys[3] = {Y(y0), Y(y1), Y(y2)};
    aaPoly(s, xs, ys, 3, c);
  };
  auto quad = [&](const float* q, uint32_t c) {
    float xs[4], ys[4];
    for (int i = 0; i < 4; i++) { xs[i] = X(q[2 * i]); ys[i] = Y(q[2 * i + 1]); }
    aaPoly(s, xs, ys, 4, c);
  };
  // Rounded box with an outline: the outline colour, then the fill inset by its width
  auto rbox = [&](float x, float y, float w, float h, float r, uint32_t fill, uint32_t line, int lw) {
    int x0 = (int)lroundf(X(x)), y0 = (int)lroundf(Y(y)), x1 = (int)lroundf(X(x + w)), y1 = (int)lroundf(Y(y + h));
    int rr = (int)lroundf(r * OK_K);
    if (lw > 0) aaRoundRect(s, x0, y0, x1 - x0, y1 - y0, rr, line);
    aaRoundRect(s, x0 + lw, y0 + lw, x1 - x0 - 2 * lw, y1 - y0 - 2 * lw, max(0, rr - lw), fill);
  };
  auto disc = [&](float cx, float cy, float r, uint32_t c) { aaCircle(s, X(cx), Y(cy), r * OK_K - 0.5f, c); };

  bool open = ws == WIN_OPEN, tilt = ws == WIN_TILT;
  // Frame, left sash and its glass
  rbox(0, 0, 336, 352, 6, frame, edge, 2);
  rbox(12, 12, 152, 328, 3, frame, edge, 1);
  box(28, 28, 120, 296, k.sky);
  // Right side: the opening, a tilted sash with a gap at the top, or a shut sash
  if (open) {
    box(172, 12, 152, 328, k.sky);
  } else {
    if (tilt) {
      box(172, 12, 152, 12, k.sky);
      rbox(172, 22, 152, 318, 3, frame, edge, 1);
    } else {
      rbox(172, 12, 152, 328, 3, frame, edge, 1);
    }
    box(188, tilt ? 36 : 28, 120, tilt ? 288 : 296, k.sky);
  }

  // Haze bands on a smoggy day
  if (k.smog) {
    box(28, 150, 120, 26, k.haze); box(28, 214, 120, 20, k.haze);
    box(188, 150, 120, 26, k.haze); box(188, 214, 120, 20, k.haze);
  }
  // Sun, or the moon (a disc with a bite out of it) and stars at night
  if (k.night) {
    disc(112, 82, 17, k.sun);
    disc(120, 75, 15, k.sky);
    if (!k.smog) {
      static const int16_t ST[8][2] = {{52, 52}, {84, 118}, {136, 132}, {62, 170}, {214, 60}, {292, 96}, {236, 140}, {300, 180}};
      for (auto& p : ST) disc(p[0], p[1], 1.8f, k.star);
    }
  } else if (k.smog) {
    disc(76, 112, 22, k.sun);
  } else {
    disc(72, 92, 18, k.sun);
  }

  // London: Elizabeth Tower and Parliament on the left; the Eye, the Gherkin
  // and the Shard on the right (that view is wider with the window open).
  // Pieces overlap a little so their soft edges don't leave seams.
  float rx0 = open ? 172 : 188, rx1 = open ? 324 : 308;
  box(28, 312, 120, 12, k.blocks);
  box(rx0, 312, rx1 - rx0, 12, k.blocks);
  box(116, 225, 16, 88, k.blocks);                       // Elizabeth Tower
  tri(114, 226.5f, 134, 226.5f, 124, 194, k.blocks);
  box(122, 186, 4, 11, k.blocks);
  box(28, 284, 88, 29, k.blocks);                        // Parliament
  tri(36, 285, 44, 285, 40, 272, k.blocks);
  tri(62, 285, 70, 285, 66, 270, k.blocks);
  tri(92, 285, 100, 285, 96, 272, k.blocks);
  box(131, 296, 17, 17, k.blocks);
  // The Gherkin: a box with half an ellipse on top
  box(rx0 + 70, 271, 20, 42, k.blocks);
  {
    float xs[8], ys[8];
    for (int i = 0; i < 8; i++) {
      float a = (float)M_PI * i / 7;
      xs[i] = X(rx0 + 80 - 10 * cosf(a));
      ys[i] = Y(273 - 14 * sinf(a));
    }
    aaPoly(s, xs, ys, 8, k.blocks);
  }
  tri(rx1 - 30, 313, rx1 - 4, 313, rx1 - 18, 196, k.blocks);   // the Shard
  // The Eye: a rim, spokes and legs
  float ex = rx0 + 34, ey = 276;
  aaArc(s, X(ex), Y(ey), 30 * OK_K, 0, 2 * (float)M_PI, 3 * OK_K, k.eye);
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4;
    aaLine(s, X(ex), Y(ey), X(ex + 29 * cosf(a)), Y(ey + 29 * sinf(a)), 0.6f, k.eye);
  }
  tri(rx0 + 26, 313, rx0 + 42, 313, rx0 + 34, 282, k.blocks);
  // The tower's clock face, and lit windows in Parliament at night
  box(120, 232, 8, 8, k.lit);
  if (k.night) {
    static const int16_t LW[6][2] = {{52, 292}, {66, 292}, {80, 298}, {94, 292}, {106, 298}, {136, 300}};
    for (auto& p : LW) box(p[0], p[1], 5, 6, k.lit);
  }

  // The open sash, swung in towards the room
  if (open) {
    static const float SASH[8] = {324, 12, 324, 340, 250, 360, 250, -8};
    static const float SASH_IN[8] = {324 - 1.5f, 13.5f, 324 - 1.5f, 338.5f, 251.5f, 358, 251.5f, -6};
    static const float GLASS[8] = {312, 28, 312, 324, 264, 338, 264, 14};
    quad(SASH, edge);
    quad(SASH_IN, frame);
    quad(GLASS, reflect);
  }
  // Handle: the lever points down when shut, up when tilted, across when open
  float hx = open ? 252 : 176;
  rbox(hx, 160, 8, 26, 3, edge, edge, 0);
  if (open)      rbox(hx + 1, 177, 40, 7, 3, handle, edge, 1);
  else if (tilt) rbox(hx + 1, 134, 7, 40, 3, handle, edge, 1);
  else           rbox(hx + 1, 178, 7, 40, 3, handle, edge, 1);

  // A thermometer stuck on the glass, showing the outdoor temperature
  if (hasT) {
    const uint32_t red = 0xD2362C;
    rbox(36, 118, 12, 104, 6, 0xFFFFFF, edge, 1);
    float frac = constrain((outT + 20) / 50, 0.0f, 1.0f);
    float colH = 8 + frac * 90;
    box(40, 222 - colH, 4, colH + 2, red);
    disc(42, 226, 9, red);
    rbox(56, 152, 54, 34, 7, 0xFFFFFF, edge, 1);
    String t = fmtNum(outT, 0) + "°";
    useFont(s, R_TITLE);
    if (s.textWidth(t.c_str()) > 46 * OK_K) useFont(s, R_BODYB);
    s.setTextColor((uint32_t)0x1C2731, (uint32_t)0xFFFFFF);
    s.setTextDatum(textdatum_t::middle_center);
    drawText(s, t.c_str(), (int)lroundf(X(83)), (int)lroundf(Y(169)));
  }
}

// ---------------------------------------------------------------- the screen
void renderOkno() {
  // ---- Top bar: clock and date (or a warning), settings button
  String clock = clockText(), date = dateLong(), warn = warningText();
  String s0 = clock + "|" + date + "|" + warn;
  if (s0 != sig[0]) {
    sig[0] = s0;
    pushElement(400, 16, 376, 50, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      s.setTextDatum(textdatum_t::baseline_left);
      int x = 4;
      if (clock.length()) {
        useFont(s, R_TIME);
        s.setTextColor(pal.text, pal.bg);
        drawText(s, clock.c_str(), x - ox, 35 - oy);
        x += s.textWidth(clock.c_str()) + 12;
      }
      useFont(s, R_BODY);
      String d = warn.length() ? warn : date;
      if (!warn.length() && s.textWidth(d.c_str()) > 318 - x) d = dateShort();
      s.setTextColor(warn.length() ? pal.word[2] : pal.sub, pal.bg);
      drawText(s, d.c_str(), x - ox, 34 - oy);
      drawGearButton(s, 328 - ox, 0 - oy, pal.btn, pal.btn);
    });
  }

  // ---- The window
  WinState ws = oknoState();
  bool smog = smogOutside();
  bool day = timeSynced() ? sunIsUp() : !darkNow;
  bool hasT = outdoor.valid && !isnan(outdoor.temp);
  float outT = hasT ? outdoor.temp : 0;
  String s1 = String((int)ws) + "|" + (smog ? 1 : 0) + "|" + (day ? 1 : 0) + "|" + (hasT ? fmtNum(outT, 0) : "-");
  if (s1 != sig[1]) {
    sig[1] = s1;
    OknoSky k = oknoSky(day, smog);
    pushElement(OK_WIN_X, OK_WIN_Y, OK_WIN_W, OK_WIN_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      drawOknoWindow(s, ox, oy, ws, k, hasT, outT);
    });
  }

  // ---- Headline, the line under it, and the air outside
  Line2 lines = airLines();
  String outLine = oknoOutdoorLine();
  String s2 = String(lines.head) + "|" + lines.sub + "|" + outLine;
  if (s2 != sig[2]) {
    sig[2] = s2;
    pushElement(400, 84, 376, 284, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      const int W = 372;
      String hl[3], sl[4], ol[2];
      useFont(s, R_HEAD_M);
      int nh = wrapText(s, String(lines.head), W, hl, 2);
      useFont(s, R_SUB);
      FontRole sf = R_SUB;
      int ns = wrapText(s, String(lines.sub), W, sl, 4);
      if (ns > 3) { sf = R_BODY; useFont(s, R_BODY); ns = wrapText(s, String(lines.sub), W, sl, 4); }
      int subH = sf == R_SUB ? 31 : 24;
      useFont(s, R_BODY);
      int no = outLine.length() ? wrapText(s, outLine, W, ol, 2) : 0;

      int y = 4;
      s.setTextDatum(textdatum_t::top_left);
      useFont(s, R_HEAD_M);
      s.setTextColor(pal.text, pal.bg);
      for (int i = 0; i < nh; i++) { drawText(s, hl[i].c_str(), 0 - ox, y - oy); y += 54; }
      y += 12;
      useFont(s, sf);
      s.setTextColor(pal.advice, pal.bg);
      for (int i = 0; i < ns; i++) { drawText(s, sl[i].c_str(), 0 - ox, y - oy); y += subH; }
      y += 12;
      useFont(s, R_BODY);
      s.setTextColor(smogOutside() ? pal.word[2] : pal.sub, pal.bg);
      for (int i = 0; i < no; i++) { drawText(s, ol[i].c_str(), 0 - ox, y - oy); y += 25; }
    });
  }

  // ---- The six readings along the sill
  String s3;
  for (int i = 0; i < M_COUNT; i++) {
    int m = SHOW_ORDER[i];
    s3 += fmtMetric(m, cur.v[m]) + "/" + (int)metricLevel(m, cur.v[m]) + "|";
  }
  if (s3 != sig[3]) {
    sig[3] = s3;
    int cx[M_COUNT], cw[M_COUNT];
    oknoColumns(cx, cw);
    pushElement(OK_SILL_X, OK_SILL_Y, OK_SILL_W, OK_SILL_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      aaRoundRect(s, -ox, -oy, OK_SILL_W, OK_SILL_H, 10, pal.border);     // the sill's front edge
      aaRoundRect(s, -ox, 3 - oy, OK_SILL_W, OK_SILL_H - 3, 9, pal.card);
      for (int i = 0; i < M_COUNT; i++) {
        int m = SHOW_ORDER[i];
        float v = cur.v[m];
        String val = fmtMetric(m, v);
        const char* unit = plainUnit(m);
        useFont(s, R_BODY);
        s.setTextColor(pal.sub, pal.card);
        s.setTextDatum(textdatum_t::top_left);
        drawText(s, plainName(m, false), cx[i] - ox, 13 - oy);
        useFontId(s, FO_VAL40);
        int vw = s.textWidth(val.c_str());
        useFont(s, R_BODY);
        bool showUnit = unit[0] && vw + 4 + s.textWidth(unit) <= cw[i];
        s.setTextDatum(textdatum_t::baseline_left);
        useFontId(s, FO_VAL40);
        s.setTextColor(levelInk(metricLevel(m, v)), pal.card);
        drawText(s, val.c_str(), cx[i] - ox, 76 - oy);
        if (showUnit) {
          useFont(s, R_BODY);
          s.setTextColor(pal.sub, pal.card);
          drawText(s, unit, cx[i] + vw + 4 - ox, 76 - oy);
        }
      }
    });
  }
}

// Which reading (index into SHOW_ORDER) a tap hit: one on the sill, or CO₂ for the window
int oknoHit(int x, int y) {
  if (y >= OK_SILL_Y && y < OK_SILL_Y + OK_SILL_H) {
    int cx[M_COUNT], cw[M_COUNT];
    oknoColumns(cx, cw);
    for (int i = M_COUNT - 1; i >= 0; i--) if (x >= OK_SILL_X + cx[i] - 3) return i;
    return 0;
  }
  if (x >= OK_WIN_X && x < OK_WIN_X + OK_WIN_W && y >= OK_WIN_Y && y < OK_SILL_Y) return 0;
  return -1;
}
