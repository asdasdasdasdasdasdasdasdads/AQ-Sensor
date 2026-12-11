// ============================================================================
//  Fonts (smooth VLW fonts built by tools/make_fonts.py, with Polish letters)
// ============================================================================
void fontSlot(FontId id, const uint8_t* data, size_t len) {
  vfonts[id].data = data;
  vfonts[id].len = len;
  vfonts[id].ok = false;
}

void fontsInit() {
  fontSlot(FG_HEAD72, FONT_G_HEAD72, sizeof(FONT_G_HEAD72));
  fontSlot(FG_HEAD50, FONT_G_HEAD50, sizeof(FONT_G_HEAD50));
  fontSlot(FG_TITLE,  FONT_G_TITLE,  sizeof(FONT_G_TITLE));
  fontSlot(FG_TIME,   FONT_G_TIME,   sizeof(FONT_G_TIME));
  fontSlot(FG_VAL,    FONT_G_VAL,    sizeof(FONT_G_VAL));
  fontSlot(FG_SUB,    FONT_G_SUB,    sizeof(FONT_G_SUB));
  fontSlot(FG_BODY,   FONT_G_BODY,   sizeof(FONT_G_BODY));
  fontSlot(FG_BODYB,  FONT_G_BODYB,  sizeof(FONT_G_BODYB));
  fontSlot(FG_LABEL,  FONT_G_LABEL,  sizeof(FONT_G_LABEL));
  fontSlot(FG_LABELB, FONT_G_LABELB, sizeof(FONT_G_LABELB));
  fontSlot(FG_SMALL,  FONT_G_SMALL,  sizeof(FONT_G_SMALL));

  fontSlot(FH_STATUS54, FONT_H_STATUS54, sizeof(FONT_H_STATUS54));
  fontSlot(FH_STATUS40, FONT_H_STATUS40, sizeof(FONT_H_STATUS40));
  fontSlot(FH_TITLE,  FONT_H_TITLE,  sizeof(FONT_H_TITLE));
  fontSlot(FH_TIME,   FONT_H_TIME,   sizeof(FONT_H_TIME));
  fontSlot(FH_VAL,    FONT_H_VAL,    sizeof(FONT_H_VAL));
  fontSlot(FH_BODY,   FONT_H_BODY,   sizeof(FONT_H_BODY));
  fontSlot(FH_BODYB,  FONT_H_BODYB,  sizeof(FONT_H_BODYB));
  fontSlot(FH_MED,    FONT_H_MED,    sizeof(FONT_H_MED));
  fontSlot(FH_LABEL,  FONT_H_LABEL,  sizeof(FONT_H_LABEL));
  fontSlot(FH_TINY,   FONT_H_TINY,   sizeof(FONT_H_TINY));

  fontSlot(FD_TITLE,  FONT_D_TITLE,  sizeof(FONT_D_TITLE));
  fontSlot(FD_PILL,   FONT_D_PILL,   sizeof(FONT_D_PILL));
  fontSlot(FD_ADVICE, FONT_D_ADVICE, sizeof(FONT_D_ADVICE));
  fontSlot(FD_TIME,   FONT_D_TIME,   sizeof(FONT_D_TIME));
  fontSlot(FD_VAL,    FONT_D_VAL,    sizeof(FONT_D_VAL));
  fontSlot(FD_BODY,   FONT_D_BODY,   sizeof(FONT_D_BODY));
  fontSlot(FD_BODYB,  FONT_D_BODYB,  sizeof(FONT_D_BODYB));
  fontSlot(FD_MED,    FONT_D_MED,    sizeof(FONT_D_MED));
  fontSlot(FD_LABEL,  FONT_D_LABEL,  sizeof(FONT_D_LABEL));
  fontSlot(FD_SCALE,  FONT_D_SCALE,  sizeof(FONT_D_SCALE));
}

// Font tables are parsed the first time each font is used
const lgfx::IFont* fontPtr(FontId id) {
  VFont& f = vfonts[id];
  if (!f.ok) {
    f.wrap.set(f.data, f.len);
    f.ok = f.font.loadFont(&f.wrap);
    if (!f.ok) Serial.printf("Font %d failed to load\n", (int)id);
  }
  return f.ok ? (const lgfx::IFont*)&f.font : (const lgfx::IFont*)&lgfx::fonts::Font2;
}

FontId roleFont(FontRole r) {
  static const FontId MAP[ST_COUNT][ROLE_COUNT] = {
    // HEAD_L      HEAD_M       TITLE     TIME     VAL     SUB        BODY     BODYB     LABEL     LABELB     SMALL     SCALE     PILL
    { FG_HEAD72,   FG_HEAD50,   FG_TITLE, FG_TIME, FG_VAL, FG_SUB,    FG_BODY, FG_BODYB, FG_LABEL, FG_LABELB, FG_SMALL, FG_SMALL, FG_BODYB },
    { FH_STATUS54, FH_STATUS40, FH_TITLE, FH_TIME, FH_VAL, FH_MED,    FH_BODY, FH_BODYB, FH_LABEL, FH_LABEL,  FH_TINY,  FH_TINY,  FH_BODYB },
    { FD_TITLE,    FD_TITLE,    FD_TITLE, FD_TIME, FD_VAL, FD_ADVICE, FD_BODY, FD_BODYB, FD_MED,   FD_LABEL,  FD_LABEL, FD_SCALE, FD_PILL  },
  };
  return MAP[settings.style][r];
}

void useFont(LGFX_Sprite& s, FontRole r) {
  s.setFont(fontPtr(roleFont(r)));
  s.setTextSize(1);
}

void useFontId(LGFX_Sprite& s, FontId id) {
  s.setFont(fontPtr(id));
  s.setTextSize(1);
}

// ============================================================================
//  Colours
// ============================================================================
uint32_t blend(uint32_t a, uint32_t b, float t) {   // t = 1 -> a, t = 0 -> b
  int r = ((a >> 16) & 0xFF) * t + ((b >> 16) & 0xFF) * (1 - t);
  int g = ((a >> 8) & 0xFF) * t + ((b >> 8) & 0xFF) * (1 - t);
  int c = (a & 0xFF) * t + (b & 0xFF) * (1 - t);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)c;
}

Pal makePal(int style, bool dark, int level) {
  Pal p;
  int lv = level < 0 ? 0 : level;
  if (style == ST_GLANCE) {
    static const uint32_t BG_D[3] = {0x0E2620, 0x2B220B, 0x341416}, CH_D[3] = {0x173A30, 0x40331A, 0x4A1F22};
    static const uint32_t AC_D[3] = {0x6EE7B7, 0xFCD34D, 0xFCA5A5};
    static const uint32_t BG_L[3] = {0xE4F3EA, 0xFAF0D7, 0xFBE4E2}, CH_L[3] = {0xF6FBF8, 0xFFFAEE, 0xFFF5F4};
    static const uint32_t AC_L[3] = {0x1C7A4A, 0x8C5B00, 0xB42318};
    static const uint32_t ZN_L[3] = {0x2E9E62, 0xD99A1E, 0xD64B3F};
    p.bg   = dark ? BG_D[lv] : BG_L[lv];
    p.card = dark ? CH_D[lv] : CH_L[lv];
    p.text = dark ? 0xF7FAF8 : 0x17201C;
    p.accent = level < 0 ? blend(p.text, p.bg, 0.6f) : (dark ? AC_D[lv] : AC_L[lv]);
    p.border = p.card;
    for (int i = 0; i < 3; i++) { p.zone[i] = dark ? AC_D[i] : ZN_L[i]; p.word[i] = dark ? AC_D[i] : AC_L[i]; }
    p.dim = dark ? 0.25f : 0.3f;
    p.knobFill = dark ? 0xF7FAF8 : 0xFFFFFF;
    p.knobStroke = dark ? p.bg : p.text;
  } else if (style == ST_HALO) {
    p.bg   = dark ? 0x0B1020 : 0xF5F7FB;
    p.card = dark ? 0x161E31 : 0xE6EBF3;
    p.text = dark ? 0xF1F5F9 : 0x0F172A;
    p.border = dark ? 0x161E31 : 0xE3E8F0;
    static const uint32_t ZN_D[3] = {0x34D399, 0xFBBF24, 0xF87171}, ZN_L[3] = {0x10B981, 0xF59E0B, 0xEF4444};
    static const uint32_t WD_L[3] = {0x047857, 0xB45309, 0xB91C1C};
    for (int i = 0; i < 3; i++) { p.zone[i] = dark ? ZN_D[i] : ZN_L[i]; p.word[i] = dark ? ZN_D[i] : WD_L[i]; }
    p.accent = p.word[lv];
    p.dim = 0.25f;
    p.knobFill = p.text;
    p.knobStroke = p.bg;
  } else {
    p.bg   = dark ? 0x161616 : 0xECE8DF;
    p.card = dark ? 0x212121 : 0xF7F5F0;
    p.border = dark ? 0x2E2E2E : 0xDCD6CA;
    p.text = dark ? 0xEEEBE5 : 0x1C1B19;
    static const uint32_t K_D[3] = {0x5FB883, 0xE6AD45, 0xE46F57}, K_L[3] = {0x3C8D5A, 0xD69E2E, 0xC2452D};
    static const uint32_t W_D[3] = {0x5FB883, 0xE6AD45, 0xE8806A}, W_L[3] = {0x2F7A4B, 0x9A6211, 0xB83A26};
    static const uint32_t PB_L[3] = {0x2F7A4B, 0xE3A23B, 0xB83A26}, PF_L[3] = {0xFFFFFF, 0x1C1B19, 0xFFFFFF};
    static const uint32_t PF_D[3] = {0x0F1A13, 0x1A1406, 0x1A0D09};
    for (int i = 0; i < 3; i++) {
      p.zone[i] = dark ? K_D[i] : K_L[i];
      p.word[i] = dark ? W_D[i] : W_L[i];
      p.pillBg[i] = dark ? K_D[i] : PB_L[i];
      p.pillFg[i] = dark ? PF_D[i] : PF_L[i];
    }
    p.accent = p.word[lv];
    p.dim = dark ? 0.22f : 0.28f;
    p.knobFill = p.card;
    p.knobStroke = p.text;
  }
  if (style != ST_DAYLIGHT)
    for (int i = 0; i < 3; i++) { p.pillBg[i] = p.zone[i]; p.pillFg[i] = p.bg; }
  // Shared derived colours
  p.sub    = style == ST_HALO ? (dark ? 0x94A3B8 : 0x526075)
           : style == ST_DAYLIGHT ? (dark ? 0xA9A49B : 0x5B574F) : blend(p.text, p.bg, 0.8f);
  p.faint  = style == ST_HALO ? (dark ? 0x7C8BA1 : 0x6B7689)
           : style == ST_DAYLIGHT ? (dark ? 0x8E897F : 0x7A746A) : blend(p.text, p.bg, 0.62f);
  p.advice = style == ST_HALO ? (dark ? 0xCBD5E1 : 0x334155)
           : style == ST_DAYLIGHT ? (dark ? 0xCFCAC1 : 0x3A3833) : blend(p.text, p.bg, 0.88f);
  p.line   = style == ST_HALO ? p.border : blend(p.text, p.bg, 0.18f);
  p.btn    = p.card;
  p.btnText = p.text;
  p.accentBg = style == ST_HALO ? 0x2563EB : (style == ST_GLANCE ? p.accent : p.text);
  p.accentFg = style == ST_HALO ? 0xFFFFFF : p.bg;
  return p;
}

// Glance tints the whole screen by the air level; the other styles don't care
void refreshPal() {
  int level = (screen == SCR_MAIN && sensorOk) ? (int)overall : (settings.style == ST_GLANCE ? 0 : -1);
  pal = makePal(settings.style, darkNow, level);
}

// ============================================================================
//  Drawing through a small off-screen buffer, in pieces of at most 400x120,
//  so the RGB panel never sees one huge memory copy (that caused flicker).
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

void pushElement(int x, int y, int w, int h, uint32_t bg, const PaintFn& paint) {
  const int PW = 400, PH = 120;
  for (int oy = 0; oy < h; oy += PH) {
    for (int ox = 0; ox < w; ox += PW) {
      int pw = min(PW, w - ox), ph = min(PH, h - oy);
      if (!pieceBegin(pw, ph)) continue;
      piece.fillScreen(bg);
      paint(piece, ox, oy);
      piece.pushSprite(x + ox, y + oy);
      piece.deleteSprite();
      pushPause();
    }
  }
}

// ============================================================================
//  Shapes
// ============================================================================
// Thick anti-aliased arc from angle a0 to a1 (radians, maths convention:
// 0 = right, PI/2 = up), built from short smooth line segments with round ends.
void arcStroke(LGFX_Sprite& s, float cx, float cy, float r, float a0, float a1, float width, uint32_t col) {
  float span = fabsf(a1 - a0);
  int n = max(2, (int)ceilf(span * r / 6.0f));
  float px = cx + r * cosf(a0), py = cy - r * sinf(a0);
  for (int i = 1; i <= n; i++) {
    float a = a0 + (a1 - a0) * i / n;
    float x = cx + r * cosf(a), y = cy - r * sinf(a);
    s.drawWideLine((int32_t)lroundf(px), (int32_t)lroundf(py), (int32_t)lroundf(x), (int32_t)lroundf(y), width / 2, col);
    px = x; py = y;
  }
}

// Position t (0..1) along a half-circle dial, left to right over the top
float dialAngle(float t) { return (float)M_PI * (1.0f - t); }

// Half-circle dial for metric m: coloured good/fair/poor zones, the zone the
// reading is in drawn strong, and a knob at the reading.
void drawDial(LGFX_Sprite& s, float cx, float cy, float r, float width, int m, float v, uint32_t bg) {
  const MetricDef& d = METRICS[m];
  float lo = d.gLo, hi = d.gHi;
  float zs[6]; int zl[5]; int nz = 0;
  if (d.band) {
    float b[6] = {lo, d.c, d.a, d.b, d.d, hi};
    int   l[5] = {2, 1, 0, 1, 2};
    for (int i = 0; i < 6; i++) zs[i] = b[i];
    for (int i = 0; i < 5; i++) zl[i] = l[i];
    nz = 5;
  } else {
    zs[0] = lo; zs[1] = d.a; zs[2] = d.b; zs[3] = hi;
    zl[0] = 0; zl[1] = 1; zl[2] = 2;
    nz = 3;
  }
  int at = -1;
  if (!isnan(v)) {
    at = nz - 1;
    for (int i = 0; i < nz; i++) if (v < zs[i + 1]) { at = i; break; }
  }
  // Round line ends overlap the next zone, so pull each zone in by its half-width + 1 px
  float inset = (width / 2 + 1) / r;
  for (int pass = 0; pass < 2; pass++) {             // dim zones first, the active one on top
    for (int i = 0; i < nz; i++) {
      bool active = i == at;
      if ((pass == 0) == active) continue;
      float t0 = (zs[i] - lo) / (hi - lo), t1 = (zs[i + 1] - lo) / (hi - lo);
      float a0 = dialAngle(t0) - inset, a1 = dialAngle(t1) + inset;
      if (a0 <= a1) { float mid = (a0 + a1) / 2; a0 = mid + 0.001f; a1 = mid - 0.001f; }
      uint32_t c = active ? pal.zone[zl[i]] : blend(pal.zone[zl[i]], bg, pal.dim);
      arcStroke(s, cx, cy, r, a0, a1, width, c);
    }
  }
  if (!isnan(v)) {
    float t = constrain((v - lo) / (hi - lo), 0.0f, 1.0f);
    float a = dialAngle(t);
    float kx = cx + r * cosf(a), ky = cy - r * sinf(a);
    float kr = width * 0.8f;
    s.fillSmoothCircle((int32_t)lroundf(kx), (int32_t)lroundf(ky), (int32_t)lroundf(kr), pal.knobStroke);
    s.fillSmoothCircle((int32_t)lroundf(kx), (int32_t)lroundf(ky), (int32_t)lroundf(kr - 2.5f), pal.knobFill);
  }
}

// Settings gear icon, centred at (cx, cy)
void drawGear(LGFX_Sprite& s, int cx, int cy, uint32_t fg, uint32_t bg) {
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4;
    s.drawWideLine(cx + (int)lroundf(7 * cosf(a)), cy + (int)lroundf(7 * sinf(a)),
                   cx + (int)lroundf(11 * cosf(a)), cy + (int)lroundf(11 * sinf(a)), 2.4f, fg);
  }
  s.fillSmoothCircle(cx, cy, 9, fg);
  s.fillSmoothCircle(cx, cy, 4, bg);
}

// The rounded settings button in the top right corner of every main screen
void drawGearButton(LGFX_Sprite& s, int x, int y, uint32_t btnBg, uint32_t border) {
  if (border != btnBg) s.fillSmoothRoundRect(x - 1, y - 1, 50, 50, 15, border);
  s.fillSmoothRoundRect(x, y, 48, 48, 14, btnBg);
  drawGear(s, x + 24, y + 24, pal.text, btnBg);
}

void drawButton(LGFX_Sprite& s, int ox, int oy, int x, int y, int w, int h,
                const char* label, uint32_t bg, uint32_t fg) {
  s.fillSmoothRoundRect(x - ox, y - oy, w, h, 14, bg);
  useFont(s, R_BODYB);
  s.setTextColor(fg);
  s.setTextDatum(textdatum_t::middle_center);
  s.drawString(label, x - ox + w / 2, y - oy + h / 2);
}

// Sparkline of the last 'n' history points of metric m inside a w x h box
void drawSpark(LGFX_Sprite& s, int x, int y, int w, int h, int m, uint32_t col) {
  static float pts[HIST_N];
  int n = histTail(m, pts, HIST_N);
  float lo = INFINITY, hi = -INFINITY;
  for (int i = 0; i < n; i++) if (!isnan(pts[i])) { lo = min(lo, pts[i]); hi = max(hi, pts[i]); }
  if (n < 2 || lo > hi) {
    s.drawFastHLine(x + 4, y + h / 2, w - 8, blend(col, pal.bg, 0.35f));
    return;
  }
  float span = max(hi - lo, METRICS[m].minSpan * 0.3f);
  float mid = (hi + lo) / 2;
  lo = mid - span / 2; hi = mid + span / 2;
  int step = max(1, n / 60);                         // at most ~60 segments
  int px = -1, py = -1;
  for (int i = 0; i < n; i += step) {
    if (isnan(pts[i])) { px = -1; continue; }
    int xx = x + 4 + (long)(w - 8) * (HIST_N - n + i) / (HIST_N - 1);
    int yy = y + h - 4 - (int)lroundf((pts[i] - lo) / (hi - lo) * (h - 8));
    if (px >= 0) s.drawWideLine(px, py, xx, yy, 1.0f, col);
    px = xx; py = yy;
  }
  if (px >= 0) s.fillSmoothCircle(px, py, 3, col);
}

// ============================================================================
//  Text helpers
// ============================================================================
bool inRect(int px, int py, int x, int y, int w, int h) {
  return px >= x && px < x + w && py >= y && py < y + h;
}

bool isPolish() { return settings.lang == L_PL; }

// Number with the right decimal mark (comma in Polish)
String fmtNum(float v, int decimals) {
  if (isnan(v)) return "--";
  char b[16];
  snprintf(b, sizeof b, "%.*f", decimals, v);
  if (isPolish()) for (char* c = b; *c; c++) if (*c == '.') *c = ',';
  return String(b);
}

String fmtMetric(int m, float v) {
  int dec = METRICS[m].decimals;
  if (m == M_PM25 && !isnan(v) && v >= 10) dec = 0;
  return fmtNum(v, dec);
}

// Upper-case including Polish letters (UTF-8)
String upperText(const char* in) {
  String out;
  const uint8_t* p = (const uint8_t*)in;
  while (*p) {
    uint8_t c = *p;
    if (c >= 'a' && c <= 'z') { out += (char)(c - 32); p++; continue; }
    if ((c == 0xC4 || c == 0xC5) && p[1]) {
      uint8_t n = p[1];
      bool lowerPl = (c == 0xC4 && (n == 0x85 || n == 0x87 || n == 0x99)) ||
                     (c == 0xC5 && (n == 0x82 || n == 0x84 || n == 0x9B || n == 0xBA || n == 0xBC));
      out += (char)c;
      out += (char)(lowerPl ? n - 1 : n);
      p += 2; continue;
    }
    if (c == 0xC3 && p[1] == 0xB3) { out += (char)0xC3; out += (char)0x93; p += 2; continue; }   // ó -> Ó
    out += (char)c; p++;
  }
  return out;
}

// Split text into at most maxLines lines that fit maxW with the sprite's current font
int wrapText(LGFX_Sprite& s, const String& text, int maxW, String* lines, int maxLines) {
  int n = 0;
  String line;
  int start = 0;
  while (start <= (int)text.length() && n < maxLines) {
    int sp = text.indexOf(' ', start);
    String word = sp < 0 ? text.substring(start) : text.substring(start, sp);
    String tryLine = line.length() ? line + " " + word : word;
    if (line.length() && s.textWidth(tryLine.c_str()) > maxW) {
      lines[n++] = line;
      line = word;
    } else {
      line = tryLine;
    }
    if (sp < 0) break;
    start = sp + 1;
  }
  if (n < maxLines && line.length()) lines[n++] = line;
  return n;
}

// Draw text with the first font that fits maxW (falling back to the last one)
void drawFit(LGFX_Sprite& s, const char* text, int x, int y, int maxW, FontRole a, FontRole b) {
  useFont(s, a);
  if (s.textWidth(text) > maxW) useFont(s, b);
  s.drawString(text, x, y);
}

// Full-screen message, used during blocking jobs (fan clean, update, ...)
void drawMessage(const char* title, const char* line1, const char* line2) {
  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    s.fillSmoothRoundRect(40 - ox, 120 - oy, 720, 240, 20, pal.card);
    s.setTextDatum(textdatum_t::middle_center);
    useFont(s, R_TITLE);
    s.setTextColor(pal.text);
    s.drawString(title, 400 - ox, 190 - oy);
    useFont(s, R_BODY);
    s.setTextColor(pal.sub);
    s.drawString(line1, 400 - ox, 258 - oy);
    s.drawString(line2, 400 - ox, 292 - oy);
  });
}
