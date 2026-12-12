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

  fontSlot(FO_VAL40,   FONT_O_VAL40,   sizeof(FONT_O_VAL40));

  fontSlot(FZ_HEAD64,  FONT_Z_HEAD64,  sizeof(FONT_Z_HEAD64));
  fontSlot(FZ_HEAD46,  FONT_Z_HEAD46,  sizeof(FONT_Z_HEAD46));
  fontSlot(FZ_VAL84,   FONT_Z_VAL84,   sizeof(FONT_Z_VAL84));
  fontSlot(FZ_LABEL26, FONT_Z_LABEL26, sizeof(FONT_Z_LABEL26));
  fontSlot(FZ_SUB22,   FONT_Z_SUB22,   sizeof(FONT_Z_SUB22));
  fontSlot(FZ_BODY18,  FONT_Z_BODY18,  sizeof(FONT_Z_BODY18));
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
    { FG_HEAD72,   FG_HEAD50,   FG_TITLE, FG_TIME, FG_VAL, FG_SUB,    FG_BODY, FG_BODYB, FG_LABEL, FG_LABELB, FG_SMALL, FG_SMALL, FG_BODYB },   // Okno
    { FZ_HEAD64,   FZ_HEAD46,   FD_TITLE, FD_TIME, FD_VAL, FZ_SUB22,  FD_BODY, FD_BODYB, FD_MED,   FD_LABEL,  FD_LABEL, FD_SCALE, FD_PILL  },   // Zegar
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

  if (style == ST_OKNO) {            // a pale wall round a white window frame
    p.bg   = dark ? 0x1A222C : 0xDCE3E9;
    p.card = dark ? 0x232D39 : 0xF4F6F8;
    p.border = dark ? 0x3A4757 : 0xC7D0D8;
    p.text = dark ? 0xEEF2F6 : 0x1C2731;
    p.sub  = dark ? 0xAEB9C5 : 0x4E5C69;
    p.faint = dark ? 0x8794A3 : 0x6B7885;
    p.advice = p.text;
    static const uint32_t Z_D[3] = {0x6EE7B7, 0xFCD34D, 0xFF8A7A}, Z_L[3] = {0x2E9E62, 0xD99A1E, 0xD64B3F};
    static const uint32_t W_L[3] = {0x1C7A4A, 0x8C5B00, 0xB8322A};
    for (int i = 0; i < 3; i++) { p.zone[i] = dark ? Z_D[i] : Z_L[i]; p.word[i] = dark ? Z_D[i] : W_L[i]; }
    p.btn = dark ? 0x2A3542 : 0xC9D3DC;
  } else if (style == ST_ZEGAR) {    // a deep blue wall with a white station clock
    p.bg   = dark ? 0x0D1422 : 0x1E3D6E;
    p.card = dark ? 0x1C2738 : 0x2B4F87;
    p.border = p.card;
    p.text = dark ? 0xE9EEF6 : 0xFFFFFF;
    p.sub  = dark ? 0x9AA7BC : 0xC3CEE0;
    p.faint = dark ? 0x75839A : 0x9DB0CE;
    p.advice = p.text;
    static const uint32_t Z_D[3] = {0x5DBFA0, 0xE9B44C, 0xFF6B5B}, Z_L[3] = {0xBDEBD7, 0xFFC857, 0xFF6B5B};
    for (int i = 0; i < 3; i++) { p.zone[i] = dark ? Z_D[i] : Z_L[i]; p.word[i] = p.zone[i]; }
    p.btn = p.card;
  }
  if (style == ST_OKNO || style == ST_ZEGAR) {
    p.accent = p.word[lv];
    p.line = blend(p.text, p.bg, 0.18f);
    p.btnText = p.text;
    p.accentBg = p.text;
    p.accentFg = p.bg;
    p.dim = 0.28f;
    p.knobFill = p.card;
    p.knobStroke = p.text;
    for (int i = 0; i < 3; i++) { p.pillBg[i] = p.zone[i]; p.pillFg[i] = p.bg; }
  }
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
void pushPause() { if (piecePause) delay(25); }   // LovyanGFX driver only (see display.ino)

bool pieceBegin(int w, int h) {
  piece.deleteSprite();
  piece.setColorDepth(16);
  piece.setPsram(false);                       // fast internal RAM first
  if (piece.createSprite(w, h)) return true;
  piece.setPsram(true);                        // fall back to PSRAM if RAM is tight
  return piece.createSprite(w, h) != nullptr;
}

void pushElement(int x, int y, int w, int h, uint32_t bg, const PaintFn& paint) {
  if (recordRects && nDrawnRects < 32) {
    int16_t* r = drawnRects[nDrawnRects++];
    r[0] = x; r[1] = y; r[2] = w; r[3] = h;
  }
  const int PW = 400, PH = 120;
  for (int oy = 0; oy < h; oy += PH) {
    for (int ox = 0; ox < w; ox += PW) {
      int pw = min(PW, w - ox), ph = min(PH, h - oy);
      if (!pieceBegin(pw, ph)) continue;
      piece.fillScreen(bg);
      paint(piece, ox, oy);
      if (!edgeMarkers && edgeX < 800 && x + ox + pw > edgeX) piece.fillRect(edgeX - (x + ox), 0, 800 - edgeX, ph, 0x000000);
      dispPush(piece, x + ox, y + oy);
      piece.deleteSprite();
      pushPause();
    }
  }
}

// ============================================================================
//  "Worse" air: a red frame round the edge of the screen, lit or not. Four
//  thin strips straight to the screen, so it switches at once. Every screen
//  layout keeps at least 18 px clear at the edges.
// ============================================================================
const int FLASH_FRAME = 10;
// The frame stops short of the black right edge (edgeX) so it is the same
// width all round, and so it never paints red into that edge for an instant
// (that showed as a small red block flickering on the edge at each flash).
void drawFlashFrame(bool on) {
  uint32_t c = on ? (darkNow ? 0xEF4444 : 0xDC2626) : pal.bg;
  dispFill(0, 0, edgeX, FLASH_FRAME, c);
  dispFill(0, 480 - FLASH_FRAME, edgeX, FLASH_FRAME, c);
  dispFill(0, FLASH_FRAME, FLASH_FRAME, 480 - 2 * FLASH_FRAME, c);
  dispFill(edgeX - FLASH_FRAME, FLASH_FRAME, FLASH_FRAME, 480 - 2 * FLASH_FRAME, c);
}

// ============================================================================
//  Fill everything on screen that the recorded rectangles don't cover, in
//  horizontal bands. Used after a full redraw so the screen never goes blank.
// ============================================================================
void fillOutsideRects(uint32_t col) {
  int ys[2 + 2 * 32], ny = 0;
  ys[ny++] = 0; ys[ny++] = 480;
  for (int i = 0; i < nDrawnRects; i++) {
    ys[ny++] = constrain((int)drawnRects[i][1], 0, 480);
    ys[ny++] = constrain((int)(drawnRects[i][1] + drawnRects[i][3]), 0, 480);
  }
  std::sort(ys, ys + ny);
  for (int k = 0; k + 1 < ny; k++) {
    int y0 = ys[k], y1 = ys[k + 1];
    if (y1 <= y0) continue;
    int xa[32], xb[32], nx = 0;                // covered x ranges in this band
    for (int i = 0; i < nDrawnRects; i++) {
      const int16_t* r = drawnRects[i];
      if (r[1] <= y0 && r[1] + r[3] >= y1) { xa[nx] = r[0]; xb[nx] = r[0] + r[2]; nx++; }
    }
    for (int i = 1; i < nx; i++)               // sort by left edge (few items)
      for (int j = i; j > 0 && xa[j] < xa[j - 1]; j--) { std::swap(xa[j], xa[j - 1]); std::swap(xb[j], xb[j - 1]); }
    int x = 0;
    for (int i = 0; i < nx; i++) {
      int e = min(xa[i], edgeX);                 // never paint the black edge another colour
      if (e > x) dispFill(x, y0, e - x, y1 - y0, col);
      x = max(x, xb[i]);
    }
    if (x < edgeX) dispFill(x, y0, edgeX - x, y1 - y0, col);
  }
  if (edgeX < 800) dispFill(edgeX, 0, 800 - edgeX, 480, 0x000000);
}

// ============================================================================
//  Anti-aliased shapes, drawn straight into the piece's pixel buffer
// ============================================================================
// LovyanGFX's own smooth shapes, and smooth text drawn without a background
// colour, blend their soft edges by reading pixels back from the sprite. On this
// board that read-back comes out with red and blue swapped, which turned grey
// text pink and green text yellow, and put coloured fringes round shapes.
// These do the blending themselves on the 16-bit buffer, and all text is drawn
// with its background colour given, so nothing relies on the read-back.

// Blend colour c (0xRRGGBB) into pixel x, y with coverage a (0..256)
static inline void aaPut(LGFX_Sprite& s, int x, int y, uint32_t c, int a) {
  if (a <= 0 || x < 0 || y < 0 || x >= s.width() || y >= s.height()) return;
  uint16_t* p = (uint16_t*)s.getBuffer() + (size_t)y * s.width() + x;
  uint32_t r = (c >> 16) & 0xFF, g = (c >> 8) & 0xFF, b = c & 0xFF;
  if (a < 256) {
    uint16_t v = __builtin_bswap16(*p);                   // sprite keeps RGB565 big-endian
    uint32_t br = (v >> 11) & 0x1F, bg = (v >> 5) & 0x3F, bb = v & 0x1F;
    br = (br << 3) | (br >> 2); bg = (bg << 2) | (bg >> 4); bb = (bb << 3) | (bb >> 2);
    r = (r * a + br * (256 - a)) >> 8;
    g = (g * a + bg * (256 - a)) >> 8;
    b = (b * a + bb * (256 - a)) >> 8;
  }
  *p = __builtin_bswap16((uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)));
}

// Coverage 0..256 from a signed distance to the edge (negative = inside)
static inline int aaCov(float d) {
  if (d <= -0.5f) return 256;
  if (d >= 0.5f) return 0;
  return (int)((0.5f - d) * 256.0f);
}

// Clip a box to the sprite; false if nothing is left
static inline bool aaBox(LGFX_Sprite& s, float x0, float y0, float x1, float y1,
                         int& ix0, int& iy0, int& ix1, int& iy1) {
  ix0 = max(0, (int)floorf(x0)); iy0 = max(0, (int)floorf(y0));
  ix1 = min((int)s.width() - 1, (int)ceilf(x1)); iy1 = min((int)s.height() - 1, (int)ceilf(y1));
  return ix0 <= ix1 && iy0 <= iy1;
}

// Filled circle centred on pixel (cx, cy) - same size as fillSmoothCircle,
// which reaches half a pixel past r
void aaCircle(LGFX_Sprite& s, float cx, float cy, float r, uint32_t c) {
  r += 0.5f;
  int x0, y0, x1, y1;
  if (!aaBox(s, cx - r - 1, cy - r - 1, cx + r + 1, cy + r + 1, x0, y0, x1, y1)) return;
  float in2 = max(0.0f, r - 0.5f); in2 *= in2;
  float out2 = (r + 0.5f) * (r + 0.5f);
  for (int y = y0; y <= y1; y++) {
    float dy = y - cy;
    for (int x = x0; x <= x1; x++) {
      float dx = x - cx, d2 = dx * dx + dy * dy;
      if (d2 >= out2) continue;
      aaPut(s, x, y, c, d2 <= in2 ? 256 : aaCov(sqrtf(d2) - r));
    }
  }
}

// Filled rounded rectangle covering pixels x..x+w-1, y..y+h-1 - like fillSmoothRoundRect.
// The straight parts are plain fills; only the four corners are blended.
void aaRoundRect(LGFX_Sprite& s, int x, int y, int w, int h, int r, uint32_t c) {
  if (w <= 0 || h <= 0) return;
  r = max(0, min(r, min(w, h) / 2));
  s.fillRect(x, y + r, w, h - 2 * r, c);
  s.fillRect(x + r, y, w - 2 * r, r, c);
  s.fillRect(x + r, y + h - r, w - 2 * r, r, c);
  if (r == 0) return;
  float cx = x + (w - 1) / 2.0f, cy = y + (h - 1) / 2.0f;
  float hx = w / 2.0f - r, hy = h / 2.0f - r;
  const int cxs[2] = {x, x + w - r}, cys[2] = {y, y + h - r};
  for (int k = 0; k < 4; k++) {
    int bx = cxs[k & 1], by = cys[k >> 1];
    int x0, y0, x1, y1;
    if (!aaBox(s, bx, by, bx + r - 1, by + r - 1, x0, y0, x1, y1)) continue;
    for (int py = y0; py <= y1; py++) {
      float qy = max(fabsf(py - cy) - hy, 0.0f);
      for (int px = x0; px <= x1; px++) {
        float qx = max(fabsf(px - cx) - hx, 0.0f);
        aaPut(s, px, py, c, aaCov(sqrtf(qx * qx + qy * qy) - r));
      }
    }
  }
}

// Line with round ends, half-width hw - like drawWideLine
void aaLine(LGFX_Sprite& s, float xa, float ya, float xb, float yb, float hw, uint32_t c) {
  int x0, y0, x1, y1;
  if (!aaBox(s, min(xa, xb) - hw - 1, min(ya, yb) - hw - 1, max(xa, xb) + hw + 1, max(ya, yb) + hw + 1,
             x0, y0, x1, y1)) return;
  float vx = xb - xa, vy = yb - ya, len2 = vx * vx + vy * vy;
  float lim2 = (hw + 0.5f) * (hw + 0.5f);
  for (int py = y0; py <= y1; py++) {
    for (int px = x0; px <= x1; px++) {
      float wx = px - xa, wy = py - ya;
      float t = len2 > 0 ? constrain((wx * vx + wy * vy) / len2, 0.0f, 1.0f) : 0.0f;
      float dx = wx - vx * t, dy = wy - vy * t, d2 = dx * dx + dy * dy;
      if (d2 >= lim2) continue;
      aaPut(s, px, py, c, aaCov(sqrtf(d2) - hw));
    }
  }
}

// Thick arc between angles a0 and a1 (radians, maths convention: 0 = right,
// PI/2 = up, either order), with round ends. One pass, so no seams.
void aaArc(LGFX_Sprite& s, float cx, float cy, float r, float a0, float a1, float width, uint32_t c) {
  float hw = width / 2;
  int x0, y0, x1, y1;
  if (!aaBox(s, cx - r - hw - 1, cy - r - hw - 1, cx + r + hw + 1, cy + r + hw + 1, x0, y0, x1, y1)) return;
  const float TWO_PI_F = 2 * (float)M_PI;
  float lo = min(a0, a1), span = fabsf(a1 - a0);
  bool full = span >= TWO_PI_F - 1e-4f;
  float ex0 = cx + r * cosf(lo), ey0 = cy - r * sinf(lo);
  float ex1 = cx + r * cosf(lo + span), ey1 = cy - r * sinf(lo + span);
  float rin = max(0.0f, r - hw - 0.5f), rout = r + hw + 0.5f;
  float rin2 = rin * rin, rout2 = rout * rout;
  for (int py = y0; py <= y1; py++) {
    float dy = cy - py;
    for (int px = x0; px <= x1; px++) {
      float dx = px - cx, d2 = dx * dx + dy * dy;
      if (d2 >= rout2 || d2 <= rin2) continue;              // round ends stay inside this band too
      float d;
      bool inside = full;
      if (!inside) {
        float t = atan2f(dy, dx) - lo;
        t = fmodf(t, TWO_PI_F); if (t < 0) t += TWO_PI_F;
        inside = t <= span;
      }
      if (inside) d = fabsf(sqrtf(d2) - r) - hw;
      else {
        float d0 = (px - ex0) * (px - ex0) + (py - ey0) * (py - ey0);
        float d1 = (px - ex1) * (px - ex1) + (py - ey1) * (py - ey1);
        d = sqrtf(min(d0, d1)) - hw;
      }
      aaPut(s, px, py, c, aaCov(d));
    }
  }
}

// Filled convex polygon (points in either winding order), anti-aliased by the
// distance to its nearest edge. Used for the window's sash and London's spires.
void aaPoly(LGFX_Sprite& s, const float* xs, const float* ys, int n, uint32_t c) {
  if (n < 3) return;
  float bx0 = xs[0], by0 = ys[0], bx1 = xs[0], by1 = ys[0], area = 0;
  for (int i = 0; i < n; i++) {
    bx0 = min(bx0, xs[i]); bx1 = max(bx1, xs[i]); by0 = min(by0, ys[i]); by1 = max(by1, ys[i]);
    int j = (i + 1) % n;
    area += xs[i] * ys[j] - xs[j] * ys[i];
  }
  if (fabsf(area) < 1e-3f) return;
  float sign = area > 0 ? 1.0f : -1.0f;
  // Each edge as a line ex*x + ey*y + ec = signed distance, positive outside
  float ex[8], ey[8], ec[8];
  n = min(n, 8);
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    float dx = xs[j] - xs[i], dy = ys[j] - ys[i], len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-4f) { ex[i] = ey[i] = 0; ec[i] = -1e9f; continue; }
    ex[i] = sign * dy / len; ey[i] = sign * -dx / len;   // outward normal
    ec[i] = -(ex[i] * xs[i] + ey[i] * ys[i]);
  }
  int x0, y0, x1, y1;
  if (!aaBox(s, bx0 - 1, by0 - 1, bx1 + 1, by1 + 1, x0, y0, x1, y1)) return;
  for (int py = y0; py <= y1; py++) {
    for (int px = x0; px <= x1; px++) {
      float d = -1e9f;
      for (int i = 0; i < n; i++) d = max(d, ex[i] * px + ey[i] * py + ec[i]);
      if (d < 0.5f) aaPut(s, px, py, c, aaCov(d));
    }
  }
}

// Filled box with float corners (x0, y0)-(x1, y1), soft at its edges
void aaRectF(LGFX_Sprite& s, float x0, float y0, float x1, float y1, uint32_t c) {
  float xs[4] = {x0, x1, x1, x0}, ys[4] = {y0, y0, y1, y1};
  aaPoly(s, xs, ys, 4, c);
}

// Piece of a ring between radii r0 and r1 and clock angles d0..d1 (degrees,
// 0 = 12 o'clock, clockwise, less than 180 apart), with straight ends
void aaSector(LGFX_Sprite& s, float cx, float cy, float r0, float r1, float d0, float d1, uint32_t c) {
  float a0 = d0 * (float)M_PI / 180, a1 = d1 * (float)M_PI / 180;
  // Unit vectors along each end, in screen coordinates (y down)
  float u0x = sinf(a0), u0y = -cosf(a0), u1x = sinf(a1), u1y = -cosf(a1);
  // Tight box: the four corners, plus any of the four compass points inside the angle
  float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f;
  auto grow = [&](float x, float y) { bx0 = min(bx0, x); bx1 = max(bx1, x); by0 = min(by0, y); by1 = max(by1, y); };
  grow(cx + r0 * u0x, cy + r0 * u0y); grow(cx + r1 * u0x, cy + r1 * u0y);
  grow(cx + r0 * u1x, cy + r0 * u1y); grow(cx + r1 * u1x, cy + r1 * u1y);
  for (int k = 0; k < 4; k++) {
    float d = k * 90.0f;
    float t = fmodf(d - d0 + 720.0f, 360.0f);
    if (t <= d1 - d0) grow(cx + r1 * sinf(d * (float)M_PI / 180), cy - r1 * cosf(d * (float)M_PI / 180));
  }
  int x0, y0, x1, y1;
  if (!aaBox(s, bx0 - 1, by0 - 1, bx1 + 1, by1 + 1, x0, y0, x1, y1)) return;
  for (int py = y0; py <= y1; py++) {
    float dy = py - cy;
    for (int px = x0; px <= x1; px++) {
      float dx = px - cx;
      float r = sqrtf(dx * dx + dy * dy);
      float d = max(r0 - r, r - r1);
      // Distance past each straight end (positive = outside the angle)
      float e0 = -(u0x * dy - u0y * dx);   // left of the start edge is outside
      float e1 = (u1x * dy - u1y * dx);
      d = max(d, max(e0, e1));
      if (d < 0.5f) aaPut(s, px, py, c, aaCov(d));
    }
  }
}

// Thick anti-aliased arc from angle a0 to a1 (radians, maths convention:
// 0 = right, PI/2 = up), with round ends.
void arcStroke(LGFX_Sprite& s, float cx, float cy, float r, float a0, float a1, float width, uint32_t col) {
  aaArc(s, cx, cy, r, a0, a1, width, col);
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
    aaCircle(s, kx, ky, kr, pal.knobStroke);
    aaCircle(s, kx, ky, kr - 2.5f, pal.knobFill);
  }
}

// Settings gear icon, centred at (cx, cy)
void drawGear(LGFX_Sprite& s, int cx, int cy, uint32_t fg, uint32_t bg) {
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4;
    aaLine(s, cx + (int)lroundf(7 * cosf(a)), cy + (int)lroundf(7 * sinf(a)),
                   cx + (int)lroundf(11 * cosf(a)), cy + (int)lroundf(11 * sinf(a)), 2.4f, fg);
  }
  aaCircle(s, cx, cy, 9, fg);
  aaCircle(s, cx, cy, 4, bg);
}

// The rounded settings button in the top right corner of every main screen
void drawGearButton(LGFX_Sprite& s, int x, int y, uint32_t btnBg, uint32_t border) {
  if (border != btnBg) aaRoundRect(s, x - 1, y - 1, 50, 50, 15, border);
  aaRoundRect(s, x, y, 48, 48, 14, btnBg);
  drawGear(s, x + 24, y + 24, pal.text, btnBg);
}

void drawButton(LGFX_Sprite& s, int ox, int oy, int x, int y, int w, int h,
                const char* label, uint32_t bg, uint32_t fg) {
  aaRoundRect(s, x - ox, y - oy, w, h, 14, bg);
  useFont(s, R_BODYB);
  s.setTextColor(fg, bg);
  s.setTextDatum(textdatum_t::middle_center);
  drawText(s, label, x - ox + w / 2, y - oy + h / 2);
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
    if (px >= 0) aaLine(s, px, py, xx, yy, 1.0f, col);
    px = xx; py = yy;
  }
  if (px >= 0) aaCircle(s, px, py, 3, col);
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

// Draw one line of text with the sprite's current font, colours and datum.
// The line is drawn on its own over a solid background box (so the smooth
// edges never need pixels read back, see aaPut) and then copied across with
// the box colour left out, so the box never covers anything next to it
// (it used to cut the tails off letters like g and j on the line above).
int drawText(LGFX_Sprite& s, const char* str, int x, int y) {
  const auto& ts = s.getTextStyle();
  int w = s.textWidth(str);
  if (w <= 0) return 0;
  int h = s.fontHeight();
  const int P = 6;
  int hd = ts.datum & 3;
  int ax = P + (hd == 1 ? w / 2 : hd == 2 ? w : 0);
  int ay = P + h;
  int tw = w + 2 * P, th = 2 * h + 2 * P;
  if (x - ax >= s.width() || x - ax + tw <= 0 || y - ay >= s.height() || y - ay + th <= 0) return w;
  textBuf.setColorDepth(16);
  textBuf.setPsram(false);
  if (!textBuf.createSprite(tw, th)) {
    textBuf.setPsram(true);
    if (!textBuf.createSprite(tw, th)) { s.drawString(str, x, y); return w; }
  }
  uint32_t bg = ts.back_rgb888, fg = ts.fore_rgb888;
  textBuf.fillScreen(bg);
  textBuf.setFont(s.getFont());
  textBuf.setTextColor(fg, bg);
  textBuf.setTextDatum(ts.datum);
  textBuf.drawString(str, ax, ay);
  textBuf.pushSprite(&s, x - ax, y - ay, bg);
  textBuf.deleteSprite();
  return w;
}

int drawText(LGFX_Sprite& s, const String& str, int x, int y) { return drawText(s, str.c_str(), x, y); }

// Draw text with the first font that fits maxW (falling back to the last one)
void drawFit(LGFX_Sprite& s, const char* text, int x, int y, int maxW, FontRole a, FontRole b) {
  useFont(s, a);
  if (s.textWidth(text) > maxW) useFont(s, b);
  drawText(s, text, x, y);
}

// Full-screen message, used during blocking jobs (fan clean, update, ...)
void drawMessage(const char* title, const char* line1, const char* line2) {
  pushElement(0, 0, 800, 480, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
    aaRoundRect(s, 40 - ox, 120 - oy, 720, 240, 20, pal.card);
    s.setTextDatum(textdatum_t::middle_center);
    useFont(s, R_TITLE);
    s.setTextColor(pal.text, pal.card);
    drawText(s, title, 400 - ox, 190 - oy);
    useFont(s, R_BODY);
    s.setTextColor(pal.sub, pal.card);
    drawText(s, line1, 400 - ox, 258 - oy);
    drawText(s, line2, 400 - ox, 292 - oy);
  });
  dispCommit();                            // shown now: a long job follows
}
