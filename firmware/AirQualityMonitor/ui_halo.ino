// ============================================================================
//  Halo: a ring split into the four air readings, the verdict in the middle,
//  and the six readings with 24-hour trend lines down the right.
//  Areas: sig[0] clock, sig[1] ring, sig[2] outside, sig[3] header, sig[4..9] rows.
// ============================================================================
const int HA_RX = 332, HA_RW = 444, HA_ROW_Y0 = 72, HA_ROW_H = 64;

void renderHalo() {
  // ---- Clock and date (or a warning)
  String clock = clockText(), date = dateShort(), warn = warningText();
  String s0 = clock + "|" + date + "|" + warn;
  if (s0 != sig[0]) {
    sig[0] = s0;
    pushElement(24, 24, 280, 48, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      s.setTextDatum(textdatum_t::middle_left);
      int x = 0;
      if (clock.length()) {
        useFont(s, R_TIME);
        s.setTextColor(pal.text, pal.bg);
        s.drawString(clock.c_str(), -ox, 22 - oy);
        x = s.textWidth(clock.c_str()) + 12;
      }
      useFont(s, warn.length() ? R_LABEL : R_SUB);
      s.setTextColor(warn.length() ? pal.word[1] : pal.sub, pal.bg);
      s.drawString((warn.length() ? warn : date).c_str(), x - ox, 26 - oy);
    });
  }

  // ---- Ring with the verdict in the middle
  Level lv[4];
  for (int k = 0; k < 4; k++) lv[k] = metricLevel(AIR_METRICS[k], cur.v[AIR_METRICS[k]]);
  String word = airWord(), advice = adviceLine();
  String s1 = word + "|" + advice + "|" + (int)lv[0] + (int)lv[1] + (int)lv[2] + (int)lv[3] + "|" + (int)overall;
  if (s1 != sig[1]) {
    sig[1] = s1;
    pushElement(24, 99, 280, 280, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      const float cx = 140 - ox, cy = 140 - oy, r = 104, w = 16;
      useFont(s, R_SMALL);
      s.setTextColor(pal.sub, pal.bg);
      s.setTextDatum(textdatum_t::top_left);     s.drawString(metricShort(M_CO2), 2 - ox, 6 - oy);
      s.setTextDatum(textdatum_t::top_right);    s.drawString(metricShort(M_PM25), 278 - ox, 6 - oy);
      s.setTextDatum(textdatum_t::bottom_right); s.drawString(metricShort(M_VOC), 278 - ox, 274 - oy);
      s.setTextDatum(textdatum_t::bottom_left);  s.drawString(metricShort(M_NOX), 2 - ox, 274 - oy);

      // Verdict word (smaller font if it's a long one) and advice, centred
      FontRole wf = R_HEAD_L;
      useFont(s, R_HEAD_L);
      if (s.textWidth(word.c_str()) > 176) { wf = R_HEAD_M; useFont(s, R_HEAD_M); }
      int wordH = wf == R_HEAD_L ? 54 : 40;
      useFont(s, R_SUB);
      String al[3];
      int na = wrapText(s, advice, 160, al, 3);
      int total = wordH + 8 + na * 20;
      int top = 140 - total / 2;
      useFont(s, wf);
      s.setTextColor(overall == LV_NA ? pal.sub : pal.word[overall], pal.bg);
      s.setTextDatum(textdatum_t::top_center);
      s.drawString(word.c_str(), 140 - ox, top - oy);
      useFont(s, R_SUB);
      s.setTextColor(pal.advice, pal.bg);
      for (int i = 0; i < na; i++) s.drawString(al[i].c_str(), 140 - ox, top + wordH + 8 + i * 20 - oy);

      // Ring last: text paints its own background box, which mustn't cover it
      arcStroke(s, cx, cy, r, 0, 2 * (float)M_PI, w, pal.border);          // track
      // Quarter arcs centred on the diagonals: CO2 top-left, PM2.5 top-right, VOC bottom-right, NOx bottom-left
      const float clockCentre[4] = {315, 45, 135, 225};
      for (int k = 0; k < 4; k++) {
        float c = (90 - clockCentre[k]) * (float)M_PI / 180;              // to maths angle
        float half = 37 * (float)M_PI / 180;
        uint32_t col = lv[k] == LV_NA ? pal.faint : pal.zone[lv[k]];
        arcStroke(s, cx, cy, r, c + half, c - half, w, col);
      }
    });
  }

  // ---- Outside
  String outLine;
  if (outdoor.valid) {
    outLine = outdoorTemp();
    if (!isnan(outdoor.pm25))   outLine += "  ·  PM2.5: " + fmtNum(outdoor.pm25, 0);
    if (!isnan(outdoor.pollen)) outLine += String("  ·  ") + tr(S_POLLEN) + " " + pollenWord(outdoor.pollen);
  }
  String s2 = outLine.length() ? outLine : String("-");
  if (s2 != sig[2]) {
    sig[2] = s2;
    pushElement(24, 410, 280, 46, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      if (!outLine.length()) return;
      useFont(s, R_SMALL);
      s.setTextColor(pal.sub, pal.bg);
      s.setTextDatum(textdatum_t::top_left);
      s.drawString(upperText(tr(S_OUTSIDE_LABEL)).c_str(), -ox, 2 - oy);
      useFont(s, R_BODY);
      s.setTextColor(pal.text, pal.bg);
      s.drawString(outLine.c_str(), -ox, 20 - oy);
    });
  }

  // ---- Header over the rows, with the settings button
  if (sig[3].length() == 0) {
    sig[3] = "x";
    pushElement(HA_RX, 24, HA_RW, 48, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      useFont(s, R_SMALL);
      s.setTextColor(pal.faint, pal.bg);
      s.setTextDatum(textdatum_t::middle_left);
      s.drawString(tr(S_NOW), -ox, 26 - oy);
      s.setTextDatum(textdatum_t::middle_right);
      s.drawString(tr(S_PAST24), HA_RW - 48 - 14 - ox, 26 - oy);
      drawGearButton(s, HA_RW - 48 - ox, -oy, pal.card, pal.card);
    });
  }

  // ---- Six rows
  for (int i = 0; i < M_COUNT; i++) {
    int m = SHOW_ORDER[i];
    float v = cur.v[m];
    Level l = metricLevel(m, v);
    String val = fmtMetric(m, v), w = metricWord(m, v);
    String s4 = val + "|" + w + "|" + (int)l + "|" + histHead + "|" + histCount;
    if (s4 == sig[4 + i]) continue;
    sig[4 + i] = s4;
    pushElement(HA_RX, HA_ROW_Y0 + i * HA_ROW_H, HA_RW, HA_ROW_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      uint32_t zc = l == LV_NA ? pal.faint : pal.zone[l];
      uint32_t wc = l == LV_NA ? pal.faint : pal.word[l];
      useFont(s, R_LABEL);
      s.setTextDatum(textdatum_t::middle_left);
      s.setTextColor(pal.sub, pal.bg);
      const char* label = metricLong(m);
      s.drawString(label, -ox, 14 - oy);
      int lx = s.textWidth(label) + 8;
      aaCircle(s, lx + 3 - ox, 14 - oy, 3, zc);
      s.setTextColor(wc, pal.bg);
      s.drawString(w.c_str(), lx + 14 - ox, 14 - oy);

      useFont(s, R_VAL);
      s.setTextColor(pal.text, pal.bg);
      s.setTextDatum(textdatum_t::baseline_left);
      s.drawString(val.c_str(), -ox, 54 - oy);
      int vx = s.textWidth(val.c_str()) + 6;
      const char* unit = (m == M_VOC || m == M_NOX) ? "" : metricUnit(m);
      useFont(s, R_SUB);
      s.setTextColor(pal.sub, pal.bg);
      s.drawString(unit, vx - ox, 54 - oy);

      drawSpark(s, HA_RW - 132 - ox, 12 - oy, 132, 40, m, zc);
      s.drawFastHLine(-ox, HA_ROW_H - 1 - oy, HA_RW, pal.border);
    });
  }
}

int haloHit(int x, int y) {
  if (x < HA_RX || y < HA_ROW_Y0 || y >= HA_ROW_Y0 + M_COUNT * HA_ROW_H) return -1;
  return (y - HA_ROW_Y0) / HA_ROW_H;
}
