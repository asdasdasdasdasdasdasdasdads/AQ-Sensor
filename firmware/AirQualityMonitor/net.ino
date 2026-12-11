// ============================================================================
//  Wi-Fi, outdoor data (Open-Meteo), updates over Wi-Fi (GitHub releases)
// ============================================================================
bool timeSynced() { return time(nullptr) > 1700000000; }

String urlEncode(const String& s) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') out += c;
    else { out += '%'; out += hex[(c >> 4) & 0xF]; out += hex[c & 0xF]; }
  }
  return out;
}

// GET a JSON document. 'filter' (may be null) keeps only the fields we need.
bool fetchJson(const String& url, JsonDocument& doc, JsonDocument* filter) {
  WiFiClientSecure client;
  client.setInsecure();   // public, non-sensitive data
  HTTPClient http;
  http.setTimeout(8000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  if (!http.begin(client, url)) return false;
  http.setUserAgent("AQ-Sensor/" + String(FW_VERSION));
  http.addHeader("Accept", "application/json");
  int code = http.GET();
  if (code != 200) {
    Serial.printf("HTTP %d for %s\n", code, url.c_str());
    http.end();
    return false;
  }
  String body = http.getString();
  http.end();
  DeserializationError err = filter
    ? deserializeJson(doc, body, DeserializationOption::Filter(*filter))
    : deserializeJson(doc, body);
  return !err;
}

void geocodeTown() {
  geoPending = false;
  if (settings.town.length() == 0) return;
  String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&countryCode=";
  url += GEO_COUNTRY;
  url += "&name=" + urlEncode(settings.town);
  JsonDocument doc;
  if (!fetchJson(url, doc, nullptr) || doc["results"].isNull()) {
    Serial.println("Town not found");
    return;
  }
  settings.lat = doc["results"][0]["latitude"]  | NAN;
  settings.lon = doc["results"][0]["longitude"] | NAN;
  const char* name = doc["results"][0]["name"] | "";
  if (strlen(name)) settings.town = name;
  saveSettings();
  outdoor = Outdoor();
  lastOutdoorTry = 0;
  Serial.printf("Location: %s (%.3f, %.3f)\n", settings.town.c_str(), settings.lat, settings.lon);
}

void fetchOutdoor() {
  lastOutdoorTry = millis();
  if (isnan(settings.lat) || isnan(settings.lon)) return;
  char url[256];
  JsonDocument w;
  snprintf(url, sizeof url,
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,surface_pressure&timezone=auto",
           settings.lat, settings.lon);
  if (!fetchJson(url, w, nullptr)) return;

  JsonDocument a;
  snprintf(url, sizeof url,
           "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
           "&current=pm2_5,alder_pollen,birch_pollen,grass_pollen&timezone=auto",
           settings.lat, settings.lon);
  bool haveAq = fetchJson(url, a, nullptr);

  outdoor.temp     = w["current"]["temperature_2m"]   | NAN;
  outdoor.pressure = w["current"]["surface_pressure"] | NAN;
  outdoor.pm25     = haveAq ? (a["current"]["pm2_5"] | NAN) : NAN;
  float pollen = NAN;
  if (haveAq) {
    const char* keys[3] = {"alder_pollen", "birch_pollen", "grass_pollen"};
    for (const char* k : keys) {
      float p = a["current"][k] | NAN;
      if (!isnan(p) && (isnan(pollen) || p > pollen)) pollen = p;
    }
  }
  outdoor.pollen    = pollen;
  outdoor.valid     = !isnan(outdoor.temp);
  outdoor.fetchedAt = millis();

  if (sensorOk) senSetPressure(outdoor.pressure);
  Serial.printf("Outdoor: %.1f C, PM2.5 %.1f, pollen %.0f, %.0f hPa\n",
                outdoor.temp, outdoor.pm25, outdoor.pollen, outdoor.pressure);
}

// Ask GitHub for the latest release; install it if its tag (v5, v6, ...) is newer.
// Returns a short result message.
String checkForUpdate() {
  lastUpdateCheck = millis();
  if (strlen(UPDATE_REPO) == 0)      return tr(S_UPDATES_NOT_SET);
  if (WiFi.status() != WL_CONNECTED) return tr(S_NO_WIFI);

  JsonDocument filter;
  filter["tag_name"] = true;
  filter["assets"][0]["name"] = true;
  filter["assets"][0]["browser_download_url"] = true;
  JsonDocument doc;
  String api = String("https://api.github.com/repos/") + UPDATE_REPO + "/releases/latest";
  if (!fetchJson(api, doc, &filter)) return tr(S_UPDATE_UNREACHABLE);

  String tag = doc["tag_name"] | "";
  int v = tag.startsWith("v") || tag.startsWith("V") ? tag.substring(1).toInt() : tag.toInt();
  String url;
  for (JsonObject a : doc["assets"].as<JsonArray>()) {
    if (String(a["name"] | "") == UPDATE_ASSET) { url = a["browser_download_url"] | ""; break; }
  }
  Serial.printf("Latest release %s (v%d), running v%d\n", tag.c_str(), v, FW_VERSION);
  if (v <= FW_VERSION || url.length() == 0) return tr(S_UP_TO_DATE);

  drawMessage(tr(S_UPDATING), tr(S_DONT_UNPLUG), tr(S_TAKES_MINUTE));
  WiFiClientSecure client;
  client.setInsecure();
  httpUpdate.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
  httpUpdate.rebootOnUpdate(true);
  t_httpUpdate_return r = httpUpdate.update(client, url);
  // Only reached if the update failed (success reboots)
  Serial.printf("Update failed: %s\n", httpUpdate.getLastErrorString().c_str());
  return (r == HTTP_UPDATE_NO_UPDATES) ? tr(S_UP_TO_DATE) : tr(S_UPDATE_FAILED);
}

void onPortalSave() {
  String t = townParam.getValue();
  t.trim();
  if (t.length() && t != settings.town) {
    settings.town = t;
    settings.lat = NAN;
    settings.lon = NAN;
    saveSettings();
  }
  geoPending = settings.town.length() > 0;
}

void startPortal() {
  townParam.setValue(settings.town.c_str(), 40);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(900);
  wm.startConfigPortal(SETUP_AP_NAME);
  portalActive = true;
}

void stopPortal() {
  if (portalActive) wm.stopConfigPortal();
  portalActive = false;
}
