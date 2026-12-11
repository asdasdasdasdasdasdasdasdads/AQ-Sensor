// ============================================================================
//  Levels
// ============================================================================
Level levelHigherWorse(float v, float good, float fair) {
  if (isnan(v)) return LV_NA;
  if (v <= good) return LV_GOOD;
  if (v <= fair) return LV_FAIR;
  return LV_POOR;
}

Level levelBand(float v, float gLo, float gHi, float fLo, float fHi) {
  if (isnan(v)) return LV_NA;
  if (v >= gLo && v <= gHi) return LV_GOOD;
  if (v >= fLo && v <= fHi) return LV_FAIR;
  return LV_POOR;
}

Level metricLevel(int m, float v) {
  const MetricDef& d = METRICS[m];
  return d.band ? levelBand(v, d.a, d.b, d.c, d.d) : levelHigherWorse(v, d.a, d.b);
}

// Comfort note when the air itself is fine
Comfort comfortNote() {
  float t = cur.v[M_TEMP], h = cur.v[M_RH];
  if (!isnan(t) && t < TEMP_GOOD_LO) return CF_COLD;
  if (!isnan(t) && t > TEMP_GOOD_HI) return CF_WARM;
  if (!isnan(h) && h > RH_GOOD_HI)   return CF_HUMID;
  if (!isnan(h) && h < RH_GOOD_LO)   return CF_DRY;
  return CF_OK;
}

// ============================================================================
//  SEN66 sensor
// ============================================================================
uint8_t senCrc(uint8_t a, uint8_t b) {
  uint8_t crc = 0xFF;
  uint8_t d[2] = {a, b};
  for (int i = 0; i < 2; i++) {
    crc ^= d[i];
    for (int bit = 0; bit < 8; bit++) crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
  }
  return crc;
}

bool senSend(uint16_t cmd, const uint16_t* words, int n) {
  Wire.beginTransmission(SEN66_ADDR);
  Wire.write(cmd >> 8);
  Wire.write(cmd & 0xFF);
  for (int i = 0; i < n; i++) {
    uint8_t hi = words[i] >> 8, lo = words[i] & 0xFF;
    Wire.write(hi); Wire.write(lo); Wire.write(senCrc(hi, lo));
  }
  return Wire.endTransmission() == 0;
}

bool senReceive(uint16_t* out, int n) {
  size_t want = n * 3;
  if (Wire.requestFrom((uint16_t)SEN66_ADDR, want) != want) return false;
  for (int i = 0; i < n; i++) {
    uint8_t hi = Wire.read(), lo = Wire.read(), c = Wire.read();
    if (senCrc(hi, lo) != c) return false;
    out[i] = (hi << 8) | lo;
  }
  return true;
}

bool senStop()  { bool ok = senSend(0x0104, nullptr, 0); delay(1100); return ok; }
bool senStart() { return sen.startContinuousMeasurement() == 0; }

bool senSetAsc(bool on) {
  uint16_t w = on ? 1 : 0;
  bool ok = senSend(0x6711, &w, 1);
  delay(30);
  return ok;
}

void senSetPressure(float hPa) {
  if (isnan(hPa) || hPa < 700 || hPa > 1200) return;
  uint16_t w = (uint16_t)lroundf(hPa);
  senSend(0x6720, &w, 1);                  // ambient pressure for CO2 compensation
  delay(30);
}

bool senReadStatus(uint32_t& status) {
  if (!senSend(0xD206, nullptr, 0)) return false;
  delay(30);
  uint16_t w[2];
  if (!senReceive(w, 2)) return false;
  status = ((uint32_t)w[0] << 16) | w[1];
  return true;
}

bool sensorFault() { return (deviceStatus & 0x0000FFFF) != 0; }
bool fanWarning()  { return (deviceStatus & (1UL << 21)) != 0; }

// The SEN66 reports "not ready yet" as out-of-range sentinel values; map them to NAN.
float validOr(float v, float lo, float hi) {
  return (isnan(v) || v < lo || v > hi) ? NAN : v;
}

bool startSensor() {
  sen.begin(Wire, SEN66_I2C_ADDR_6B);
  if (sen.deviceReset() != 0) {
    Serial.println("SEN66 not responding");
    return false;
  }
  delay(1200);
  senSetAsc(settings.asc);
  if (!senStart()) {
    Serial.println("SEN66 start failed");
    return false;
  }
  Serial.println("SEN66 measuring");
  failCount = 0;
  return true;
}

void readSensor() {
  float pm1, pm25, pm4, pm10, rh, t, voc, nox;
  uint16_t co2;
  int16_t err = sen.readMeasuredValues(pm1, pm25, pm4, pm10, rh, t, voc, nox, co2);
  if (err != 0) {
    Serial.printf("SEN66 read error %d\n", err);
    if (++failCount >= 3) {
      sensorOk = false;
      cur = Reading();
      stage = STG_NA;
      overall = LV_NA;
      lastRetry = millis();
    }
    return;
  }
  failCount = 0;
  cur.v[M_PM25] = validOr(pm25, 0, 1000);
  cur.v[M_RH]   = validOr(rh, 0, 100);
  cur.v[M_TEMP] = validOr(t, -10, 60);
  if (!isnan(cur.v[M_TEMP])) cur.v[M_TEMP] += settings.tempOffset;
  cur.v[M_VOC]  = validOr(voc, 1, 500);
  cur.v[M_NOX]  = validOr(nox, 1, 500);
  cur.v[M_CO2]  = (co2 == 0 || co2 == 0xFFFF) ? NAN : (float)co2;

  Serial.printf("CO2 %.0f | PM2.5 %.1f | T %.1f | RH %.0f | VOC %.0f | NOx %.0f\n",
                cur.v[M_CO2], cur.v[M_PM25], cur.v[M_TEMP], cur.v[M_RH], cur.v[M_VOC], cur.v[M_NOX]);
}

// ============================================================================
//  24-hour history (5-minute averages)
// ============================================================================
void histAccumulate() {
  for (int m = 0; m < M_COUNT; m++)
    if (!isnan(cur.v[m])) { accSum[m] += cur.v[m]; accN[m]++; }
}

bool histPushIfDue() {
  if (millis() - lastHistPush < HIST_STEP_MS) return false;
  lastHistPush = millis();
  for (int m = 0; m < M_COUNT; m++) {
    hist[m][histHead] = accN[m] ? (float)(accSum[m] / accN[m]) : NAN;
    accSum[m] = 0; accN[m] = 0;
  }
  histHead = (histHead + 1) % HIST_N;
  if (histCount < HIST_N) histCount++;
  return true;
}

// Oldest-first copy of the last n history points of metric m (fewer if not collected yet)
int histTail(int m, float* out, int n) {
  int k = min(n, histCount);
  for (int i = 0; i < k; i++) out[i] = hist[m][(histHead - k + i + HIST_N) % HIST_N];
  return k;
}

// ============================================================================
//  Is it getting better or worse?
//  A sample of the four air readings every minute, kept for 15 minutes.
// ============================================================================
void trendPushIfDue() {
  if (trendCount > 0 && millis() - lastTrendPush < 60000UL) return;
  lastTrendPush = millis();
  for (int k = 0; k < 4; k++) trend[k][trendHead] = cur.v[AIR_METRICS[k]];
  trendHead = (trendHead + 1) % TREND_N;
  if (trendCount < TREND_N) trendCount++;
}

// Value of air reading k, 'back' minutes ago (NAN if not collected yet)
float trendAgo(int k, int back) {
  if (back >= trendCount) return NAN;
  return trend[k][(trendHead - 1 - back + TREND_N * 2) % TREND_N];
}

float trendPeak(int k) {
  float p = NAN;
  for (int b = 0; b < trendCount; b++) {
    float v = trendAgo(k, b);
    if (!isnan(v) && (isnan(p) || v > p)) p = v;
  }
  return p;
}

// How much a reading must fall from its 15-minute peak to count as "improving"
float improveDrop(int k, float peak) {
  switch (AIR_METRICS[k]) {
    case M_CO2:  return 100;
    case M_PM25: return max(5.0f, peak * 0.3f);
    case M_VOC:  return max(20.0f, peak * 0.2f);
    default:     return max(10.0f, peak * 0.2f);
  }
}

// Allowed wobble when deciding a reading "hasn't fallen" over 15 minutes
float flatTolerance(int k) {
  switch (AIR_METRICS[k]) {
    case M_CO2:  return 25;
    case M_PM25: return 2;
    case M_VOC:  return 10;
    default:     return 5;
  }
}

void updateStage() {
  // Overall level and what's causing it
  overall = LV_NA;
  for (int k = 0; k < 4; k++) {
    Level l = metricLevel(AIR_METRICS[k], cur.v[AIR_METRICS[k]]);
    if (l > overall) overall = l;
  }
  culprit = 0;
  for (int k = 0; k < 4; k++)
    if (metricLevel(AIR_METRICS[k], cur.v[AIR_METRICS[k]]) == overall) { culprit = k; break; }

  if (overall == LV_POOR) { if (!poorSince) poorSince = millis(); }
  else poorSince = 0;

  if (overall == LV_NA) { stage = STG_NA; return; }

  float now   = cur.v[AIR_METRICS[culprit]];
  float ago15 = trendAgo(culprit, 15);
  float peak  = trendPeak(culprit);

  bool worse = overall == LV_POOR &&
               ((poorSince && millis() - poorSince >= WORSE_AFTER_MS && !isnan(ago15) &&
                 now >= ago15 - flatTolerance(culprit)) ||
                (AIR_METRICS[culprit] == M_CO2 && now >= CO2_FURIOUS));
  bool better = !worse && overall >= LV_FAIR && !isnan(peak) && peak - now >= improveDrop(culprit, peak);

  stage = worse ? STG_WORSE : better ? STG_BETTER
        : overall == LV_GOOD ? STG_GOOD : overall == LV_FAIR ? STG_FAIR : STG_POOR;

  // Rude mode: a fresh line when the situation changes, and every 15 minutes
  if (stage != rudePickStage || culprit != rudePickCulprit || millis() - rudePickedAt >= RUDE_REPICK_MS) {
    rudePickStage = stage;
    rudePickCulprit = culprit;
    rudePickedAt = millis();
    rudePick = (uint8_t)(esp_random() & 0xFF);
  }
}
