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
        drawText(s, clock.c_str(), -ox, 22 - oy);
        x = s.textWidth(clock.c_str()) + 12;
      }
      useFont(s, warn.length() ? R_LABEL : R_SUB);
      s.setTextColor(warn.length() ? pal.word[1] : pal.sub, pal.bg);
      drawText(s, (warn.length() ? warn : date).c_str(), x - ox, 26 - oy);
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
      s.setTextDatum(textdatum_t::top_left);     drawText(s, metricShort(M_CO2), 2 - ox, 6 - oy);
      s.setTextDatum(textdatum_t::top_right);    drawText(s, metricShort(M_PM25), 278 - ox, 6 - oy);
      s.setTextDatum(textdatum_t::bottom_right); drawText(s, metricShort(M_VOC), 278 - ox, 274 - oy);
      s.setTextDatum(textdatum_t::bottom_left);  drawText(s, metricShort(M_NOX), 2 - ox, 274 - oy);

      // Verdict word and advice, centred inside the ring. Try the big word on
      // one line, then the smaller size, then the smaller size split onto two
      // lines; the advice is wrapped narrower until every line clears the ring
      // ("Coraz lepiej" didn't fit and was cut off).
      const float RIN = r - w / 2 - 6;                     // usable radius inside the ring
      auto fits = [&](int y0, int y1, int width) {          // y in element coordinates
        float dy = max(fabsf(y0 - 140.0f), fabsf(y1 - 140.0f));
        return dy < RIN && width <= 2 * sqrtf(RIN * RIN - dy * dy);
      };
      struct Opt { FontRole f; int h; bool split; };
      const Opt opts[5] = {{R_HEAD_L, 54, false}, {R_HEAD_M, 40, false}, {R_HEAD_M, 40, true},
                           {R_TITLE, 30, false}, {R_TITLE, 30, true}};
      String wl[2], al[4];
      int nw = 1, na = 0, top = 0, wordH = 54;
      FontRole wf = R_HEAD_L;
      bool placed = false;
      for (int k = 0; k < 5 && !placed; k++) {
        wf = opts[k].f; wordH = opts[k].h;
        int sp = word.indexOf(' ');
        if (opts[k].split && sp > 0) { wl[0] = word.substring(0, sp); wl[1] = word.substring(sp + 1); nw = 2; }
        else                         { wl[0] = word; nw = 1; }
        if (opts[k].split && sp <= 0 && k < 4) continue;  // nothing to split
        useFont(s, wf);
        int ww[2] = {s.textWidth(wl[0].c_str()), nw > 1 ? s.textWidth(wl[1].c_str()) : 0};
        useFont(s, R_SUB);
        for (int aw = 160; aw >= 100 && !placed; aw -= 15) {
          na = wrapText(s, advice, aw, al, 4);
          int used = na - 1;                                // did every word make it in?
          for (int i = 0; i < na; i++) used += al[i].length();
          int total = nw * wordH + (nw - 1) * 2 + 8 + na * 20;
          top = 140 - total / 2;
          bool ok = used >= (int)advice.length();
          for (int i = 0; i < nw; i++) {
            int y0 = top + i * (wordH + 2);
            ok = ok && fits(y0 + 6, y0 + wordH, ww[i]);
          }
          int ay = top + nw * (wordH + 2) - 2 + 8;
          for (int i = 0; i < na; i++) ok = ok && fits(ay + i * 20, ay + i * 20 + 18, s.textWidth(al[i].c_str()));
          placed = ok;
        }
      }
      useFont(s, wf);
      s.setTextColor(overall == LV_NA ? pal.sub : pal.word[overall], pal.bg);
      s.setTextDatum(textdatum_t::top_center);
      for (int i = 0; i < nw; i++) drawText(s, wl[i].c_str(), 140 - ox, top + i * (wordH + 2) - oy);
      useFont(s, R_SUB);
      s.setTextColor(pal.advice, pal.bg);
      int ay = top + nw * (wordH + 2) - 2 + 8;
      for (int i = 0; i < na; i++) drawText(s, al[i].c_str(), 140 - ox, ay + i * 20 - oy);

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
      drawText(s, upperText(tr(S_OUTSIDE_LABEL)).c_str(), -ox, 2 - oy);
      useFont(s, R_BODY);
      s.setTextColor(pal.text, pal.bg);
      drawText(s, outLine.c_str(), -ox, 20 - oy);
    });
  }

  // ---- Header over the rows, with the settings button
  if (sig[3].length() == 0) {
    sig[3] = "x";
    pushElement(HA_RX, 24, HA_RW, 48, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      useFont(s, R_SMALL);
      s.setTextColor(pal.faint, pal.bg);
      s.setTextDatum(textdatum_t::middle_left);
      drawText(s, tr(S_NOW), -ox, 26 - oy);
      s.setTextDatum(textdatum_t::middle_right);
      drawText(s, tr(S_PAST24), HA_RW - 48 - 14 - ox, 26 - oy);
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
      drawText(s, label, -ox, 14 - oy);
      int lx = s.textWidth(label) + 8;
      aaCircle(s, lx + 3 - ox, 14 - oy, 3, zc);
      s.setTextColor(wc, pal.bg);
      drawText(s, w.c_str(), lx + 14 - ox, 14 - oy);

      useFont(s, R_VAL);
      s.setTextColor(pal.text, pal.bg);
      s.setTextDatum(textdatum_t::baseline_left);
      drawText(s, val.c_str(), -ox, 54 - oy);
      int vx = s.textWidth(val.c_str()) + 6;
      const char* unit = (m == M_VOC || m == M_NOX) ? "" : metricUnit(m);
      useFont(s, R_SUB);
      s.setTextColor(pal.sub, pal.bg);
      drawText(s, unit, vx - ox, 54 - oy);

      drawSpark(s, HA_RW - 132 - ox, 12 - oy, 132, 40, m, zc);
      s.drawFastHLine(-ox, HA_ROW_H - 1 - oy, HA_RW, pal.border);
    });
  }
}

int haloHit(int x, int y) {
  if (x < HA_RX || y < HA_ROW_Y0 || y >= HA_ROW_Y0 + M_COUNT * HA_ROW_H) return -1;
  return (y - HA_ROW_Y0) / HA_ROW_H;
}
