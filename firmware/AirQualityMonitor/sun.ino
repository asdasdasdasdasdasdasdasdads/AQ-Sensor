// ============================================================================
//  Sunrise / sunset (NOAA's simplified algorithm, accurate to a minute or two)
//  Used by the automatic theme: dark from sunset to sunrise.
// ============================================================================

// UTC hour (0..24) of sunrise (rising = true) or sunset on day-of-year 'doy'.
// Returns NAN when the sun doesn't rise or set that day.
float sunEventUtc(int doy, float lat, float lon, bool rising) {
  const float D2R = M_PI / 180.0f, R2D = 180.0f / M_PI;
  float lngHour = lon / 15.0f;
  float t = doy + ((rising ? 6.0f : 18.0f) - lngHour) / 24.0f;
  float M = 0.9856f * t - 3.289f;
  float L = M + 1.916f * sinf(M * D2R) + 0.020f * sinf(2 * M * D2R) + 282.634f;
  L = fmodf(L + 360.0f, 360.0f);
  float RA = R2D * atanf(0.91764f * tanf(L * D2R));
  RA = fmodf(RA + 360.0f, 360.0f);
  RA += floorf(L / 90.0f) * 90.0f - floorf(RA / 90.0f) * 90.0f;   // same quadrant as L
  RA /= 15.0f;
  float sinDec = 0.39782f * sinf(L * D2R);
  float cosDec = cosf(asinf(sinDec));
  float cosH = (cosf(90.833f * D2R) - sinDec * sinf(lat * D2R)) / (cosDec * cosf(lat * D2R));
  if (cosH > 1 || cosH < -1) return NAN;
  float H = rising ? 360.0f - R2D * acosf(cosH) : R2D * acosf(cosH);
  H /= 15.0f;
  float T = H + RA - 0.06571f * t - 6.622f;
  return fmodf(T - lngHour + 48.0f, 24.0f);
}

void sunLocation(float& lat, float& lon) {
  bool have = !isnan(settings.lat) && !isnan(settings.lon);
  lat = have ? settings.lat : DEFAULT_LAT;
  lon = have ? settings.lon : DEFAULT_LON;
}

// Minutes the local clock is ahead of UTC right now (0 or 60 in the UK)
int utcOffsetMinutes() {
  time_t now = time(nullptr);
  struct tm lt, gt;
  localtime_r(&now, &lt);
  gmtime_r(&now, &gt);
  int d = (lt.tm_hour * 60 + lt.tm_min) - (gt.tm_hour * 60 + gt.tm_min);
  if (d > 720) d -= 1440;
  if (d < -720) d += 1440;
  return d;
}

// Today's sunrise and sunset in local minutes after midnight. False without a clock.
bool sunTimesToday(int& riseMin, int& setMin) {
  if (!timeSynced()) return false;
  time_t now = time(nullptr);
  struct tm gt;
  gmtime_r(&now, &gt);
  float lat, lon;
  sunLocation(lat, lon);
  float r = sunEventUtc(gt.tm_yday + 1, lat, lon, true);
  float s = sunEventUtc(gt.tm_yday + 1, lat, lon, false);
  if (isnan(r) || isnan(s)) return false;
  int off = utcOffsetMinutes();
  riseMin = ((int)lroundf(r * 60) + off + 1440) % 1440;
  setMin  = ((int)lroundf(s * 60) + off + 1440) % 1440;
  return true;
}

bool sunIsUp() {
  int rise, set;
  if (!sunTimesToday(rise, set)) return false;
  struct tm lt;
  if (!getLocalTime(&lt, 0)) return false;
  int nowMin = lt.tm_hour * 60 + lt.tm_min;
  return nowMin >= rise && nowMin < set;
}

// Work out light or dark. Returns true if it changed (the caller redraws).
bool updateTheme(bool force) {
  bool dark;
  switch (settings.theme) {
    case TM_LIGHT: dark = false; break;
    case TM_DARK:  dark = true;  break;
    default:       dark = timeSynced() ? !sunIsUp() : true;   // no clock yet: stay dark
  }
  bool changed = dark != darkNow;
  darkNow = dark;
  refreshPal();
  return changed || force;
}
