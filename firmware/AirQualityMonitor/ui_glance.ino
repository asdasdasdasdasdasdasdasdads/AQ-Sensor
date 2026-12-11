// ============================================================================
//  Glance: big plain-language headline, background tinted by the air, and a
//  row of six small dials. Areas: sig[0] top bar, sig[1] headline, sig[2..7] dials.
// ============================================================================
const int GL_CHIP_X0 = 30, GL_CHIP_Y = 304, GL_CHIP_W = 115, GL_CHIP_H = 152, GL_CHIP_STEP = 125;

String warningText() {
  if (portalActive)  return tr(S_WARN_PORTAL);
  if (sensorFault()) return tr(S_WARN_FAULT);
  if (fanWarning())  return tr(S_WARN_FAN);
  return "";
}

void renderGlance() {
  // ---- Top bar: clock, date (or a warning), outside, settings button
  String clock = clockText(), date = dateLong(), warn = warningText();
  String outside;
  if (outdoor.valid) {
    outside = outdoorTemp() + " " + tr(S_OUTSIDE);
    if (!isnan(outdoor.pollen)) outside += String("  ·  ") + tr(S_POLLEN) + ": " + pollenWord(outdoor.pollen);
  }
  String s0 = clock + "|" + date + "|" + warn + "|" + outside;
  if (s0 != sig[0]) {
    sig[0] = s0;
    pushElement(28, 22, 748, 48, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      s.setTextDatum(textdatum_t::middle_left);
      int x = 0;
      if (clock.length()) {
        useFont(s, R_TIME);
        s.setTextColor(pal.text, pal.bg);
        s.drawString(clock.c_str(), x - ox, 24 - oy);
        x += s.textWidth(clock.c_str()) + 12;
      }
      useFont(s, R_BODY);
      s.setTextColor(warn.length() ? pal.word[1] : pal.sub, pal.bg);
      s.drawString((warn.length() ? warn : date).c_str(), x - ox, 25 - oy);
      if (outside.length()) {
        s.setTextColor(pal.sub, pal.bg);
        s.setTextDatum(textdatum_t::middle_right);
        s.drawString(outside.c_str(), 684 - ox, 25 - oy);
      }
      drawGearButton(s, 700 - ox, 0 - oy, pal.card, pal.card);
    });
  }

  // ---- Headline area
  Line2 lines = airLines();
  String word = upperText(airWord().c_str());
  String s1 = word + "|" + lines.head + "|" + lines.sub;
  if (s1 != sig[1]) {
    sig[1] = s1;
    pushElement(28, 76, 748, 224, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      const int W = 744;
      // Pick the biggest headline that fits on one line, else wrap the medium size
      FontRole hf = R_HEAD_L;
      useFont(s, R_HEAD_L);
      String hl[2]; int nh = 1; hl[0] = lines.head;
      if (s.textWidth(lines.head) > W) {
        hf = R_HEAD_M;
        useFont(s, R_HEAD_M);
        if (s.textWidth(lines.head) > W) nh = wrapText(s, String(lines.head), W, hl, 2);
      }
      int lineH = hf == R_HEAD_L ? 74 : 54;
      useFont(s, R_SUB);
      FontRole sf = s.textWidth(lines.sub) > W ? R_BODY : R_SUB;
      int total = 18 + 12 + nh * lineH + 12 + 28;
      int top = max(0, (224 - total) / 2);

      // Small coloured word above the headline
      aaCircle(s, 6 - ox, top + 9 - oy, 6, pal.accent);
      useFont(s, R_LABELB);
      s.setTextColor(pal.accent, pal.bg);
      s.setTextDatum(textdatum_t::middle_left);
      s.drawString(word.c_str(), 22 - ox, top + 9 - oy);

      useFont(s, hf);
      s.setTextColor(pal.text, pal.bg);
      s.setTextDatum(textdatum_t::top_left);
      for (int i = 0; i < nh; i++) s.drawString(hl[i].c_str(), 0 - ox, top + 30 + i * lineH - oy);

      useFont(s, sf);
      s.setTextColor(pal.advice, pal.bg);
      s.drawString(lines.sub, 0 - ox, top + 30 + nh * lineH + 12 - oy);
    });
  }

  // ---- Six dials
  int culpritMetric = AIR_METRICS[culprit];
  for (int i = 0; i < M_COUNT; i++) {
    int m = SHOW_ORDER[i];
    float v = cur.v[m];
    Level l = metricLevel(m, v);
    bool ring = sensorOk && overall > LV_GOOD && stage != STG_NA && m == culpritMetric;
    String val = fmtMetric(m, v), w = metricWord(m, v);
    String s2 = val + "|" + w + "|" + (int)l + "|" + (ring ? 1 : 0);
    if (s2 == sig[2 + i]) continue;
    sig[2 + i] = s2;
    pushElement(GL_CHIP_X0 + i * GL_CHIP_STEP, GL_CHIP_Y, GL_CHIP_W, GL_CHIP_H, pal.bg, [&](LGFX_Sprite& s, int ox, int oy) {
      if (ring) {
        aaRoundRect(s, -ox, -oy, GL_CHIP_W, GL_CHIP_H, 16, pal.accent);
        aaRoundRect(s, 2 - ox, 2 - oy, GL_CHIP_W - 4, GL_CHIP_H - 4, 14, pal.card);
      } else {
        aaRoundRect(s, -ox, -oy, GL_CHIP_W, GL_CHIP_H, 16, pal.card);
      }
      useFont(s, R_LABEL);
      s.setTextColor(pal.sub, pal.card);
      s.setTextDatum(textdatum_t::top_left);
      s.drawString(metricShort(m), 12 - ox, 10 - oy);

      // Reading and unit, centred
      useFont(s, R_VAL);
      int vw = s.textWidth(val.c_str());
      useFont(s, R_SMALL);
      int uw = s.textWidth(metricUnit(m));
      int x0 = (GL_CHIP_W - (vw + 4 + uw)) / 2;
      s.setTextDatum(textdatum_t::baseline_left);
      useFont(s, R_VAL);
      s.setTextColor(pal.text, pal.card);
      s.drawString(val.c_str(), x0 - ox, 114 - oy);
      useFont(s, R_SMALL);
      s.setTextColor(pal.sub, pal.card);
      s.drawString(metricUnit(m), x0 + vw + 4 - ox, 114 - oy);

      // Dot + word
      uint32_t wc = l == LV_NA ? pal.faint : pal.word[l];
      uint32_t dc = l == LV_NA ? pal.faint : pal.zone[l];
      int ww = s.textWidth(w.c_str());
      int x1 = (GL_CHIP_W - (6 + 5 + ww)) / 2;
      aaCircle(s, x1 + 3 - ox, 134 - oy, 3, dc);
      s.setTextColor(wc, pal.card);
      s.setTextDatum(textdatum_t::middle_left);
      s.drawString(w.c_str(), x1 + 11 - ox, 134 - oy);

      // Dial last: text paints its own background box, which mustn't cover it
      drawDial(s, 57.5f - ox, 80.0f - oy, 38, 7, m, v, pal.card);
    });
  }
}

// Which reading (index into SHOW_ORDER) a tap on the Glance screen hit, or -1
int glanceHit(int x, int y) {
  if (y < GL_CHIP_Y || y >= GL_CHIP_Y + GL_CHIP_H) return -1;
  int i = (x - GL_CHIP_X0) / GL_CHIP_STEP;
  return (i >= 0 && i < M_COUNT) ? i : -1;
}
