// ============================================================================
//  Daylight: a verdict pill and advice along the top, and a 3 x 2 grid of
//  instrument-style dials. Areas: sig[0] top bar, sig[1..6] dial cards.
// ============================================================================
const int DL_X0 = 22, DL_Y0 = 84, DL_W = 244, DL_H = 182, DL_STEP_X = 256, DL_STEP_Y = 194;

void renderDaylight() {
  // ---- Top bar: verdict pill + advice | date, outside, clock, settings button
  String word = airWord(), advice = adviceLine(), clock = clockText(), warn = warningText();
  String right = dateShort();
  if (outdoor.valid) {
    if (right.length()) right += " · ";
    right += outdoorTemp();
  }
  int lvl = overall == LV_NA ? -1 : (int)overall;
  String s0 = word + "|" + advice + "|" + clock + "|" + right + "|" + warn + "|" + lvl;
  if (s0 != sig[0]) {
    sig[0] = s0;
    pushElement(22, 18, 756, 52, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      // Right side first, so we know how much room the advice has
      drawGearButton(s, 708 - ox, 2 - oy, pal.card, pal.border);
      s.setTextDatum(textdatum_t::middle_right);
      int x = 696;
      if (clock.length()) {
        useFont(s, R_TIME);
        s.setTextColor(pal.text, pal.bg);
        s.drawString(clock.c_str(), x - ox, 26 - oy);
        x -= s.textWidth(clock.c_str()) + 12;
      }
      useFont(s, R_LABEL);
      s.setTextColor(warn.length() ? pal.word[1] : pal.faint, pal.bg);
      String r = warn.length() ? warn : right;
      s.drawString(r.c_str(), x - ox, 27 - oy);
      int rightEdge = x - s.textWidth(r.c_str()) - 16;

      // Pill
      useFont(s, R_PILL);
      int pw = s.textWidth(word.c_str()) + 36;
      uint32_t pb = lvl < 0 ? pal.border : pal.pillBg[lvl];
      uint32_t pf = lvl < 0 ? pal.text : pal.pillFg[lvl];
      aaRoundRect(s, -ox, 7 - oy, pw, 38, 19, pb);
      s.setTextColor(pf, pb);
      s.setTextDatum(textdatum_t::middle_center);
      s.drawString(word.c_str(), pw / 2 - ox, 26 - oy);

      // Advice, smaller if it's long
      s.setTextColor(pal.advice, pal.bg);
      s.setTextDatum(textdatum_t::middle_left);
      drawFit(s, advice.c_str(), pw + 14 - ox, 26 - oy, rightEdge - pw - 14, R_SUB, R_LABEL);
    });
  }

  // ---- Six dial cards
  for (int i = 0; i < M_COUNT; i++) {
    int m = SHOW_ORDER[i];
    float v = cur.v[m];
    Level l = metricLevel(m, v);
    String val = fmtMetric(m, v), w = upperText(metricWord(m, v));
    String s1 = val + "|" + w + "|" + (int)l;
    if (s1 == sig[1 + i]) continue;
    sig[1 + i] = s1;
    int cx = DL_X0 + (i % 3) * DL_STEP_X, cy = DL_Y0 + (i / 3) * DL_STEP_Y;
    pushElement(cx, cy, DL_W, DL_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      aaRoundRect(s, -ox, -oy, DL_W, DL_H, 18, pal.border);
      aaRoundRect(s, 1 - ox, 1 - oy, DL_W - 2, DL_H - 2, 17, pal.card);

      useFont(s, R_LABELB);
      s.setTextDatum(textdatum_t::top_left);
      s.setTextColor(pal.sub, pal.card);
      s.drawString(upperText(metricShort(m)).c_str(), 14 - ox, 13 - oy);
      s.setTextDatum(textdatum_t::top_right);
      s.setTextColor(l == LV_NA ? pal.faint : pal.word[l], pal.card);
      s.drawString(w.c_str(), DL_W - 14 - ox, 13 - oy);

      useFont(s, R_VAL);
      s.setTextColor(pal.text, pal.card);
      s.setTextDatum(textdatum_t::baseline_center);
      s.drawString(val.c_str(), 122 - ox, 150 - oy);
      useFont(s, R_LABEL);
      s.setTextColor(pal.faint, pal.card);
      s.drawString(metricUnit(m), 122 - ox, 169 - oy);

      useFont(s, R_SCALE);
      s.setTextColor(pal.faint, pal.card);
      s.setTextDatum(textdatum_t::baseline_left);
      s.drawString(fmtNum(METRICS[m].gLo, 0).c_str(), 30 - ox, 174 - oy);
      s.setTextDatum(textdatum_t::baseline_right);
      s.drawString(fmtNum(METRICS[m].gHi, 0).c_str(), 214 - ox, 174 - oy);

      // Dial last: text paints its own background box, which mustn't cover it
      drawDial(s, 122.0f - ox, 152.0f - oy, 82, 10, m, v, pal.card);
    });
  }
}

int daylightHit(int x, int y) {
  if (y < DL_Y0 || x < DL_X0) return -1;
  int c = (x - DL_X0) / DL_STEP_X, r = (y - DL_Y0) / DL_STEP_Y;
  if (c > 2 || r > 1) return -1;
  return r * 3 + c;
}
