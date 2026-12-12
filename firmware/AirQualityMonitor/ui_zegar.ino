// ============================================================================
//  Zegar: a station clock whose ring shows the last 12 hours of air, hour by
//  hour (thicker and warmer when that hour was stuffier), a big verdict, and
//  a ticker that shows one reading at a time, large.
//  Areas: sig[0] date bar, sig[1] clock, sig[2] verdict, sig[3] ticker, sig[4] legend.
// ============================================================================
const int ZG_CLOCK_X = 10, ZG_CLOCK_Y = 10, ZG_CLOCK_S = 460;   // centre on (240, 240)
const int ZG_COL_X = 496, ZG_COL_W = 280;
const int ZG_TICK_Y = 236, ZG_TICK_H = 164;
const uint32_t ZG_TICK_MS = 4000;

// How bad a reading is, 0..1: the good range fills the first 0.375, fair up
// to 0.69, and poor beyond that (so CO₂ 400 ppm is thin and 2000 ppm is full)
float airSeverity(int m, float v) {
  if (isnan(v)) return -1;
  const MetricDef& d = METRICS[m];
  float a = d.a, b = d.b;
  if (v <= a) return 0.375f * max(0.0f, v) / a;
  if (v <= b) return 0.375f + 0.3125f * (v - a) / (b - a);
  return 0.6875f + 0.3125f * min(1.0f, (v - b) / (b - a));
}

// Minutes past 12 or 0 o'clock now; with no clock, "now" sits at 12
int zegarNowMin(bool& synced) {
  struct tm t;
  synced = localNow(t);
  return synced ? (t.tm_hour % 12) * 60 + t.tm_min : 719;
}

void zegarRing(ZegarRing& r, int nowMin) {
  static float pts[4][144];                  // 12 hours of 5-minute averages
  float sev[12];
  for (int i = 0; i < 12; i++) { r.lvl[i] = -1; r.th[i] = 0; sev[i] = -1; }
  int k = 0;
  for (int j = 0; j < 4; j++) k = histTail(AIR_METRICS[j], pts[j], 144);
  float since = (millis() - lastHistPush) / 60000.0f;
  float keep = 660 + nowMin % 60;            // older than this would land on the current hour
  for (int i = 0; i <= k; i++) {
    float ago = i < k ? since + (k - 1 - i) * 5 + 2.5f : 0;   // i == k: the reading now
    if (ago >= keep) continue;
    float s = -1; int l = -1;
    for (int j = 0; j < 4; j++) {
      int m = AIR_METRICS[j];
      float v = i < k ? pts[j][i] : cur.v[m];
      if (isnan(v)) continue;
      s = max(s, airSeverity(m, v));
      l = max(l, (int)metricLevel(m, v));
    }
    if (l < 0) continue;
    int pos = (int)floorf(fmodf(nowMin - ago + 1440.0f, 720.0f) / 60.0f) % 12;
    sev[pos] = max(sev[pos], s);
    r.lvl[pos] = max((int)r.lvl[pos], l);
  }
  for (int i = 0; i < 12; i++) if (r.lvl[i] >= 0) r.th[i] = (uint8_t)lroundf(6 + constrain(sev[i], 0.0f, 1.0f) * 26);
}

// Which reading the ticker shows now. When the air isn't good, the reading
// causing it comes round every other step.
int zegarTick() {
  uint32_t step = millis() / ZG_TICK_MS;
  if (sensorOk && stage != STG_NA && overall > LV_GOOD) {
    int ci = 0;
    for (int i = 0; i < M_COUNT; i++) if (SHOW_ORDER[i] == AIR_METRICS[culprit]) ci = i;
    if (step % 2 == 0) return ci;
    int k = (step / 2) % (M_COUNT - 1);
    return k >= ci ? k + 1 : k;
  }
  return step % M_COUNT;
}

// When the air turned bad, as a clock time ("17:40"), from the history
String badSince() {
  int m = AIR_METRICS[culprit];
  static float pts[HIST_N];
  int k = histTail(m, pts, HIST_N), n = 0;
  while (n < k && !isnan(pts[k - 1 - n]) && metricLevel(m, pts[k - 1 - n]) >= LV_FAIR) n++;
  if (n == 0 || !timeSynced()) return "";
  time_t t = time(nullptr) - (time_t)((millis() - lastHistPush) / 1000) - (time_t)n * 300;
  t -= t % 300;
  struct tm lt;
  localtime_r(&t, &lt);
  char b[12];
  snprintf(b, sizeof b, "%d:%02d", lt.tm_hour, lt.tm_min);
  return b;
}

// The line under the verdict: what to do, and since when
String zegarSub() {
  Line2 L = airLines();
  if (rudeActive() || !sensorOk || stage == STG_NA || stage == STG_BETTER) return L.sub;
  bool smog = smogOutside();
  if (stage == STG_GOOD && !smog) return L.sub;
  String s = String(L.head) + ".";
  if (smog) return s + PE(" Na zewnątrz smog.", " Smog outside.");
  String since = badSince();
  if (since.length()) s += String(PE(" Trwa od ", " Since ")) + since + ".";
  else s += String(" ") + L.sub;
  return s;
}

// ---------------------------------------------------------------- the clock
void drawZegarClock(LGFX_Sprite& s, int ox, int oy, const ZegarRing& ring, bool synced, int nowMin) {
  const bool dark = darkNow;
  const uint32_t face = dark ? 0x172133 : 0xFFFFFF, ink = dark ? 0xE9EEF6 : 0x121820;
  const float cx = 240 - ZG_CLOCK_X - ox, cy = 240 - ZG_CLOCK_Y - oy;
  auto P = [&](float r, float deg, float& x, float& y) {
    float a = deg * (float)M_PI / 180;
    x = cx + r * sinf(a); y = cy - r * cosf(a);
  };
  // A straight bar along a radius, with square ends
  auto bar = [&](float r0, float r1, float deg, float w, uint32_t c) {
    float a = deg * (float)M_PI / 180, ux = sinf(a), uy = -cosf(a), nx = -uy * w / 2, ny = ux * w / 2;
    float xs[4] = {cx + ux * r0 + nx, cx + ux * r1 + nx, cx + ux * r1 - nx, cx + ux * r0 - nx};
    float ys[4] = {cy + uy * r0 + ny, cy + uy * r1 + ny, cy + uy * r1 - ny, cy + uy * r0 - ny};
    aaPoly(s, xs, ys, 4, c);
  };

  // Ring: one piece per hour
  for (int i = 0; i < 12; i++) {
    if (ring.lvl[i] < 0) continue;
    aaSector(s, cx, cy, 186, 186 + ring.th[i], i * 30 + 1.5f, i * 30 + 28.5f, pal.zone[ring.lvl[i]]);
  }
  aaCircle(s, cx, cy, 178, face);
  for (int i = 0; i < 60; i++) {
    if (i % 15 == 0)     bar(134, 170, i * 6, 10, ink);
    else if (i % 5 == 0) bar(140, 170, i * 6, 6, ink);
    else                 bar(160, 170, i * 6, 2, ink);
  }
  float hourDeg = nowMin / 2.0f, minDeg = (nowMin % 60) * 6.0f;
  if (synced) {
    float x0, y0, x1, y1;
    P(-18, hourDeg, x0, y0); P(100, hourDeg, x1, y1);
    aaLine(s, x0, y0, x1, y1, 7.5f, ink);
    P(-24, minDeg, x0, y0); P(150, minDeg, x1, y1);
    aaLine(s, x0, y0, x1, y1, 4.5f, ink);
    aaCircle(s, cx, cy, 10, ink);
  }
  // A gap in the ring at the hour hand: now on one side, 12 hours ago on the other
  bar(181, 222, hourDeg, 4, pal.bg);
}

// ---------------------------------------------------------------- the screen
void renderZegar() {
  // ---- Date (or a warning) and the settings button
  String date = dateLong(), warn = warningText();
  String s0 = date + "|" + warn;
  if (s0 != sig[0]) {
    sig[0] = s0;
    pushElement(ZG_COL_X, 16, ZG_COL_W, 50, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      useFontId(s, FZ_SUB22);
      String d = warn.length() ? warn : date;
      if (!warn.length() && s.textWidth(d.c_str()) > 222) d = dateShort();
      if (warn.length() && s.textWidth(d.c_str()) > 222) useFontId(s, FZ_BODY18);
      s.setTextColor(warn.length() ? pal.word[2] : pal.sub, pal.bg);
      s.setTextDatum(textdatum_t::middle_left);
      drawText(s, d.c_str(), 0 - ox, 24 - oy);
      drawGearButton(s, 232 - ox, 0 - oy, pal.btn, pal.btn);
    });
  }

  // ---- The clock
  bool synced;
  int nowMin = zegarNowMin(synced);
  ZegarRing ring;
  zegarRing(ring, nowMin);
  String s1 = String(nowMin) + (synced ? "s" : "u");
  for (int i = 0; i < 12; i++) s1 += String("|") + ring.lvl[i] + "/" + ring.th[i];
  if (s1 != sig[1]) {
    sig[1] = s1;
    pushElement(ZG_CLOCK_X, ZG_CLOCK_Y, ZG_CLOCK_S, ZG_CLOCK_S, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      drawZegarClock(s, ox, oy, ring, synced, nowMin);
    });
  }

  // ---- Verdict and what to do
  String verdict = airWord(), sub = zegarSub();
  String s2 = verdict + "|" + sub;
  if (s2 != sig[2]) {
    sig[2] = s2;
    pushElement(ZG_COL_X, 70, ZG_COL_W, 162, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      const int W = ZG_COL_W - 4;
      String vl[2], sl[3];
      FontId vf = FZ_HEAD64;
      useFontId(s, vf);
      int nv = 1; vl[0] = verdict;
      if (s.textWidth(verdict.c_str()) > W) {
        vf = FZ_HEAD46;
        useFontId(s, vf);
        if (s.textWidth(verdict.c_str()) > W) nv = wrapText(s, verdict, W, vl, 2);
      }
      int lineH = vf == FZ_HEAD64 ? 66 : 48;
      useFontId(s, FZ_SUB22);
      int maxSub = nv == 1 ? 3 : 2;
      int ns = wrapText(s, sub, W, sl, maxSub);
      int y = 2;
      s.setTextDatum(textdatum_t::top_left);
      useFontId(s, vf);
      s.setTextColor(pal.text, pal.bg);
      for (int i = 0; i < nv; i++) { drawText(s, vl[i].c_str(), 0 - ox, y - oy); y += lineH; }
      y += 6;
      useFontId(s, FZ_SUB22);
      s.setTextColor(pal.advice, pal.bg);
      for (int i = 0; i < ns; i++) { drawText(s, sl[i].c_str(), 0 - ox, y - oy); y += 28; }
    });
  }

  // ---- Ticker: one reading at a time, large
  int ti = zegarTick();
  int tm = SHOW_ORDER[ti];
  float tv = cur.v[tm];
  String tval = fmtMetric(tm, tv);
  Level tl = metricLevel(tm, tv);
  String s3 = String(ti) + "|" + tval + "|" + (int)tl;
  if (s3 != sig[3]) {
    sig[3] = s3;
    pushElement(ZG_COL_X, ZG_TICK_Y, ZG_COL_W, ZG_TICK_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      aaRoundRect(s, -ox, -oy, ZG_COL_W, ZG_TICK_H, 16, pal.card);
      s.setTextDatum(textdatum_t::top_left);
      useFontId(s, FZ_LABEL26);
      s.setTextColor(pal.sub, pal.card);
      drawText(s, plainName(tm, true), 18 - ox, 12 - oy);
      useFontId(s, FZ_VAL84);
      int vw = s.textWidth(tval.c_str());
      s.setTextDatum(textdatum_t::baseline_left);
      s.setTextColor(tl == LV_GOOD || tl == LV_NA ? pal.text : pal.zone[tl], pal.card);
      drawText(s, tval.c_str(), 18 - ox, 118 - oy);
      const char* unit = plainUnit(tm);
      useFontId(s, FZ_LABEL26);
      if (unit[0] && 18 + vw + 8 + s.textWidth(unit) <= ZG_COL_W - 12) {
        s.setTextColor(pal.sub, pal.card);
        drawText(s, unit, 18 + vw + 8 - ox, 118 - oy);
      }
      for (int i = 0; i < M_COUNT; i++)
        aaCircle(s, 22 + i * 16 - ox, 142 - oy, 4, i == ti ? pal.text : blend(pal.text, pal.card, 0.3f));
    });
  }

  // ---- What the ring means
  String s4 = String((int)settings.lang);
  if (s4 != sig[4]) {
    sig[4] = s4;
    pushElement(ZG_COL_X, 410, ZG_COL_W, 56, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      useFontId(s, FZ_BODY18);
      s.setTextColor(pal.sub, pal.bg);
      s.setTextDatum(textdatum_t::baseline_left);
      drawText(s, PE("Pierścień: ostatnie 12 godzin", "Ring: the last 12 hours"), 0 - ox, 18 - oy);
      const char* words[3] = {PE("świeże", "fresh"), PE("duszno", "stuffy"), PE("zaduch", "poor")};
      int x = 0;
      for (int i = 0; i < 3; i++) {
        int h = 6 + 6 * i;
        aaRoundRect(s, x - ox, 46 - h - oy, 20, h, 2, pal.zone[i]);
        drawText(s, words[i], x + 26 - ox, 46 - oy);
        x += 26 + s.textWidth(words[i]) + 16;
      }
    });
  }
}

// Which reading (index into SHOW_ORDER) a tap hit: the ticker's, or CO₂ for the clock
int zegarHit(int x, int y) {
  if (x >= ZG_COL_X && y >= ZG_TICK_Y && y < ZG_TICK_Y + ZG_TICK_H) return zegarTick();
  if (x < ZG_CLOCK_X + ZG_CLOCK_S && y >= ZG_CLOCK_Y) return 0;
  return -1;
}
