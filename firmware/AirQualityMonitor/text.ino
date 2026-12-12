// ============================================================================
//  On-screen text, Polish and English. All strings are UTF-8.
// ============================================================================
#define PE(pl, en) (settings.lang == L_EN ? (en) : (pl))

const char* tr(StrId id) {
  switch (id) {
    case S_SETTINGS:           return PE("Ustawienia", "Settings");
    case S_BACK:               return PE("Wstecz", "Back");
    case S_TAB_DISPLAY:        return PE("Ekran", "Display");
    case S_TAB_SENSOR:         return PE("Czujnik i sieć", "Sensor & network");
    case S_STYLE:              return PE("Wygląd", "Style");
    case S_THEME:              return PE("Motyw", "Theme");
    case S_THEME_AUTO:         return PE("auto", "auto");
    case S_THEME_LIGHT:        return PE("jasny", "light");
    case S_THEME_DARK:         return PE("ciemny", "dark");
    case S_LANGUAGE:           return PE("Język", "Language");
    case S_LANG_NAME:          return PE("polski", "English");
    case S_NIGHT:              return PE("Noc", "Night off");
    case S_NIGHT_NEVER:        return PE("nigdy", "never");
    case S_SCREEN_OFF:         return PE("Wyłącz ekran", "Screen off now");
    case S_RUDE:               return PE("Tryb chamski", "Rude mode");
    case S_RUDE_ON:            return PE("wł.", "on");
    case S_RUDE_OFF:           return PE("wył.", "off");
    case S_RUDE_PL_ONLY:       return PE("", " (Polish)");
    case S_CLEAN_FAN:          return PE("Wyczyść wentylator", "Clean sensor fan");
    case S_CALIBRATE:          return PE("Kalibracja CO₂…", "Calibrate CO₂…");
    case S_ASC:                return PE("Autokalibracja CO₂", "Auto CO₂ calibration");
    case S_ON:                 return PE("wł.", "on");
    case S_OFF:                return PE("wył.", "off");
    case S_TEMP_OFFSET:        return PE("Korekta temp.", "Temp offset");
    case S_WIFI_SETUP:         return PE("Wi-Fi…", "Wi-Fi setup…");
    case S_CHECK_UPDATE:       return PE("Sprawdź aktualizację", "Check for update");
    case S_SENSOR:             return PE("Czujnik", "Sensor");
    case S_SENSOR_OK:          return PE("działa", "OK");
    case S_SENSOR_NONE:        return PE("nie podłączony", "not connected");
    case S_SENSOR_FAULT:       return PE("BŁĄD", "FAULT");
    case S_SENSOR_FAN:         return PE("sprawdź wentylator", "check fan");
    case S_FAN_CLEANED:        return PE("Wentylator czyszczony", "Fan last cleaned");
    case S_FAN_AUTO:           return PE("(automatycznie co 7 dni)", "(automatic every 7 days)");
    case S_WIFI:               return PE("Wi-Fi", "Wi-Fi");
    case S_WIFI_CONNECTED:     return PE("połączono z", "connected to");
    case S_WIFI_NOT_CONNECTED: return PE("brak połączenia", "not connected");
    case S_WIFI_NOT_SET:       return PE("nieskonfigurowane", "not set up");
    case S_NEEDS_WIFI_CLOCK:   return PE("(potrzebne do zegara)", "(needed for the clock)");
    case S_LOCATION:           return PE("Lokalizacja", "Location");
    case S_LOCATION_UNSET:     return PE("nie ustawiono (wpisz w konfiguracji Wi-Fi)", "not set (enter it in Wi-Fi setup)");
    case S_LOOKING_UP:         return PE(" (szukam…)", " (looking up…)");
    case S_VERSION:            return PE("Wersja oprogramowania", "Software version");
    case S_DISPLAY_MODE:       return PE("Tryb ekranu", "Display mode");
    case S_RESTARTING:         return PE("Uruchamiam ponownie...", "Restarting...");
    case S_TEST_TITLE:         return PE("Test ekranu", "Display test");
    case S_TEST_HINT:          return PE("Dotknij tytułu: jednolite ekrany. Przytrzymaj ekran 10 s: stary sterownik.",
                                         "Tap the title: plain screens. Hold the screen 10 s: old driver.");
    case S_TEST_NEXT:          return PE("Następny tryb", "Next mode");
    case S_DRV_A:              return PE("Espressif, podwójny bufor", "Espressif, double buffer");
    case S_DRV_B:              return PE("Espressif, pojedynczy bufor", "Espressif, single buffer");
    case S_DRV_C:              return PE("stary sterownik LovyanGFX", "old LovyanGFX driver");
    case S_UPDATES_ON:         return PE("aktualizacje: co noc", "updates: nightly");
    case S_UPDATES_OFF:        return PE("aktualizacje: wyłączone", "updates: off");
    case S_AUTO_THEME_INFO:    return PE("Motyw auto: jasny od wschodu (%s) do zachodu słońca (%s)",
                                         "Auto theme: light from sunrise (%s) to sunset (%s)");
    case S_AUTO_THEME_NOCLOCK: return PE("Motyw auto: czeka na zegar (Wi-Fi)", "Auto theme: waiting for the clock (Wi-Fi)");
    case S_OUTSIDE:            return PE("na zewnątrz", "outside");
    case S_OUTSIDE_LABEL:      return PE("Na zewnątrz", "Outside");
    case S_POLLEN:             return PE("Pyłki", "Pollen");
    case S_NOW:                return PE("Teraz", "Now");
    case S_PAST24:             return PE("Ostatnie 24 godziny", "Past 24 hours");
    case S_TAP_BACK:           return PE("Dotknij, aby wrócić", "Tap anywhere to go back");
    case S_NOT_ENOUGH_DATA:    return PE("Za mało danych – sprawdź za ok. 10 minut", "Not enough data yet – check back in about 10 minutes");
    case S_H24_AGO:            return PE("24 h temu", "24h ago");
    case S_H18:                return PE("18 h", "18h");
    case S_H12:                return PE("12 h", "12h");
    case S_H6:                 return PE("6 h", "6h");
    case S_HNOW:               return PE("teraz", "now");
    case S_STARTING:           return PE("Uruchamianie", "Starting up");
    case S_CONNECTING:         return PE("Łączenie z czujnikiem…", "Connecting to the sensor…");
    case S_NO_SENSOR:          return PE("Brak czujnika", "No sensor");
    case S_CHECK_CABLE:        return PE("Sprawdź kabel czujnika i naciśnij RESET", "Check the sensor cable, then press RESET");
    case S_WARMING:            return PE("Rozgrzewanie", "Warming up");
    case S_WARMING_MINUTE:     return PE("Czujnik się rozgrzewa – ok. minuty", "Sensor is warming up – about a minute");
    case S_CLEANING_FAN:       return PE("Czyszczenie wentylatora", "Cleaning sensor fan");
    case S_CLEANING_1:         return PE("Wentylator pracuje na pełnych obrotach", "The fan runs at full speed");
    case S_CLEANING_2:         return PE("przez ok. 10 sekund", "for about 10 seconds");
    case S_FAN_CLEANED_TOAST:  return PE("Wentylator wyczyszczony", "Fan cleaned");
    case S_FAN_CLEAN_FAILED:   return PE("Czyszczenie nie powiodło się", "Fan clean failed");
    case S_NO_SENSOR_TOAST:    return PE("Brak czujnika", "No sensor connected");
    case S_CAL_TITLE:          return PE("Kalibracja CO₂", "Calibrate CO₂");
    case S_CAL_1:              return PE("1. Wynieś monitor na zewnątrz (na powerbanku) lub postaw go",
                                         "1. Take the monitor outdoors (on a power bank), or put it");
    case S_CAL_2:              return PE("    tuż przy szeroko otwartym oknie.", "    right next to a wide-open window.");
    case S_CAL_3:              return PE("2. Zostaw go na 5 minut, z dala od oddechu ludzi.",
                                         "2. Leave it there for 5 minutes, away from people's breath.");
    case S_CAL_4:              return PE("3. Naciśnij Kalibruj. Odczyt CO₂ zostanie ustawiony na 420 ppm,",
                                         "3. Press Calibrate. The CO₂ reading is set to 420 ppm,");
    case S_CAL_5:              return PE("    czyli poziom świeżego powietrza na zewnątrz.", "    the level of fresh outdoor air.");
    case S_CAL_READING:        return PE("Aktualny odczyt", "Current reading");
    case S_CAL_NOW:            return PE("Kalibruj teraz", "Calibrate now");
    case S_CANCEL:             return PE("Anuluj", "Cancel");
    case S_DONE:               return PE("Gotowe", "Done");
    case S_CALIBRATING:        return PE("Kalibracja CO₂", "Calibrating CO₂");
    case S_PLEASE_WAIT:        return PE("Proszę czekać…", "Please wait…");
    case S_CAL_OK:             return PE("Skalibrowano CO₂ (korekta %+d ppm)", "CO₂ calibrated (adjusted %+d ppm)");
    case S_CAL_FAILED:         return PE("Kalibracja nie powiodła się – spróbuj ponownie", "Calibration failed – try again");
    case S_SAVING:             return PE("Zapisywanie", "Saving");
    case S_WIFI_TITLE:         return PE("Konfiguracja Wi-Fi", "Wi-Fi setup");
    case S_WIFI_1:             return PE("1. W telefonie połącz się z siecią Wi-Fi „%s”.", "1. On a phone, join the Wi-Fi network \"%s\".");
    case S_WIFI_2:             return PE("2. Powinna otworzyć się strona konfiguracji. Jeśli nie,", "2. A setup page should open. If not, open a browser and");
    case S_WIFI_3:             return PE("    otwórz przeglądarkę i wejdź na 192.168.4.1", "    go to 192.168.4.1");
    case S_WIFI_4:             return PE("3. Wybierz „Configure WiFi”, sieć domową, wpisz hasło", "3. Tap 'Configure WiFi', pick the home network, enter its");
    case S_WIFI_5:             return PE("    i nazwę miasta, potem „Save”.", "    password and the town name, then tap Save.");
    case S_WIFI_6:             return PE("4. Telefon rozłączy się z siecią konfiguracji – to normalne.", "4. The phone will drop off the setup network – that's normal.");
    case S_WIFI_WAITING:       return PE("Czekam na konfigurację…", "Waiting for setup…");
    case S_WIFI_PRESS_DONE:    return PE("Połączono z %s – naciśnij Gotowe", "Connected to %s – press Done");
    case S_UPDATING:           return PE("Aktualizacja oprogramowania", "Updating software");
    case S_DONT_UNPLUG:        return PE("Nie odłączaj zasilania", "Please don't unplug");
    case S_TAKES_MINUTE:       return PE("To potrwa około minuty", "This takes about a minute");
    case S_CHECKING_UPDATES:   return PE("Sprawdzam aktualizacje", "Checking for updates");
    case S_UP_TO_DATE:         return PE("Oprogramowanie jest aktualne", "Software is up to date");
    case S_UPDATES_NOT_SET:    return PE("Aktualizacje nie są skonfigurowane", "Updates are not set up");
    case S_NO_WIFI:            return PE("Brak połączenia Wi-Fi", "No Wi-Fi connection");
    case S_UPDATE_UNREACHABLE: return PE("Brak połączenia z serwerem aktualizacji", "Could not reach the update server");
    case S_UPDATE_FAILED:      return PE("Aktualizacja nie powiodła się – spróbuję w nocy", "Update failed – will retry tonight");
    case S_WARN_PORTAL:        return PE("Tryb konfiguracji Wi-Fi", "Wi-Fi setup mode");
    case S_WARN_FAULT:         return PE("Błąd czujnika – zobacz ustawienia", "Sensor fault – see settings");
    case S_WARN_FAN:           return PE("Wentylator czujnika wymaga uwagi", "Sensor fan needs attention");
    default:                   return "";
  }
}

// ---------------- Readings ----------------
const char* metricShort(int m) {
  switch (m) {
    case M_CO2:  return "CO₂";
    case M_PM25: return "PM2.5";
    case M_VOC:  return "VOC";
    case M_NOX:  return "NOx";
    case M_TEMP: return PE("Temp.", "Temp");
    default:     return PE("Wilgotność", "Humidity");
  }
}

const char* metricLong(int m) {
  switch (m) {
    case M_CO2:  return "CO₂";
    case M_PM25: return "PM2.5";
    case M_VOC:  return PE("Indeks VOC", "VOC index");
    case M_NOX:  return PE("Indeks NOx", "NOx index");
    case M_TEMP: return PE("Temperatura", "Temperature");
    default:     return PE("Wilgotność", "Humidity");
  }
}

const char* metricTitle(int m) {
  switch (m) {
    case M_CO2:  return PE("Dwutlenek węgla (CO₂)", "Carbon dioxide (CO₂)");
    case M_PM25: return PE("Pył zawieszony (PM2.5)", "Fine particles (PM2.5)");
    case M_VOC:  return PE("Lotne związki, zapachy (VOC)", "Odours (VOC)");
    case M_NOX:  return PE("Tlenki azotu, spaliny (NOx)", "Gas fumes (NOx)");
    case M_TEMP: return PE("Temperatura", "Temperature");
    default:     return PE("Wilgotność", "Humidity");
  }
}

// Plain names for the big themes (Okno, Zegar); withCode adds the sensor's name
const char* plainName(int m, bool withCode) {
  switch (m) {
    case M_CO2:  return "CO₂";
    case M_PM25: return PE("Pył PM2.5", "PM2.5 dust");
    case M_VOC:  return withCode ? PE("Zapachy (VOC)", "Odours (VOC)") : PE("Zapachy", "Odours");
    case M_NOX:  return withCode ? PE("Spaliny (NOx)", "Fumes (NOx)") : PE("Spaliny", "Fumes");
    case M_TEMP: return PE("Temperatura", "Temperature");
    default:     return PE("Wilgotność", "Humidity");
  }
}

// The unit beside a big reading; the two index readings show none
const char* plainUnit(int m) { return (m == M_VOC || m == M_NOX) ? "" : metricUnit(m); }

const char* metricUnit(int m) {
  switch (m) {
    case M_CO2:  return "ppm";
    case M_PM25: return "µg/m³";
    case M_TEMP: return "°C";
    case M_RH:   return "%";
    default:     return PE("indeks", "index");
  }
}

// How a single reading is doing, in a word
const char* metricWord(int m, float v) {
  if (isnan(v)) return PE("czekaj…", "wait…");
  if (m == M_TEMP) {
    if (v < TEMP_FAIR_LO)  return PE("Zimno", "Cold");
    if (v < TEMP_GOOD_LO)  return PE("Chłodno", "Cool");
    if (v <= TEMP_GOOD_HI) return PE("Dobrze", "Comfy");
    if (v <= TEMP_FAIR_HI) return PE("Ciepło", "Warm");
    return PE("Gorąco", "Hot");
  }
  if (m == M_RH) {
    if (v < RH_GOOD_LO)  return PE("Sucho", "Dry");
    if (v <= RH_GOOD_HI) return PE("Dobrze", "Comfy");
    return PE("Wilgotno", "Humid");
  }
  switch (metricLevel(m, v)) {
    case LV_GOOD: return PE("Dobrze", "Good");
    case LV_FAIR: return PE("Średnio", "Fair");
    default:      return PE("Źle", "Poor");
  }
}

const char* pollenWord(float p) {
  if (isnan(p)) return "";
  if (p < POLLEN_MODERATE)  return PE("niskie", "low");
  if (p < POLLEN_HIGH)      return PE("umiarkowane", "moderate");
  if (p < POLLEN_VERY_HIGH) return PE("wysokie", "high");
  return PE("bardzo wysokie", "very high");
}

bool rudeActive() { return settings.rude && settings.lang == L_PL; }

// Smog outside: the outdoor fine dust (Open-Meteo) is over the "fair" limit and
// worse than the air indoors, so opening a window would let the worse air in.
bool smogOutside() {
  if (!outdoor.valid || isnan(outdoor.pm25) || outdoor.pm25 <= PM25_FAIR) return false;
  float in = cur.v[M_PM25];
  return isnan(in) || outdoor.pm25 > in;
}

// ---------------- What the air is like, in a word ----------------
String airWord() {
  if (!sensorOk)          return tr(S_NO_SENSOR);
  if (stage == STG_NA)    return PE("Rozruch", "Starting");
  if (stage == STG_BETTER) return PE("Coraz lepiej", "Improving");
  int m = AIR_METRICS[culprit];
  int l = overall == LV_POOR ? 2 : overall == LV_FAIR ? 1 : 0;
  if (l == 0) return PE("Świeże", "Fresh");
  switch (m) {
    case M_CO2:  return l == 1 ? PE("Duszno", "Stuffy") : PE("Zaduch", "Very stuffy");
    case M_PM25: return PE("Dym", "Smoky");
    case M_VOC:  return (l == 2 && rudeActive()) ? "Śmierdzi" : PE("Zapachy", "Odours");
    default:     return PE("Spaliny", "Fumes");
  }
}

// ---------------- Rude mode lines (Polish only) ----------------

const Line2 RUDE_GOOD[] = {
  {"Świeżo jak w Zakopanem", "Czysto jak łza. Tylko tego nie spierdolcie."},
  {"Czysto, kurde", "Nawet teściowa by się nie przyczepiła."},
  {"Powietrze jak marzenie", "Oddychajcie, póki za darmo."},
};
const Line2 RUDE_FAIR[] = {
  {"Niech to szlag, duszno", "Uchyl okno, zanim będzie jak w autobusie w lipcu."},
  {"A niech to kaczka kopnie", "Robi się duszno. Okno by się przydało."},
  {"Duszno, do cholery", "Psia krew, przewietrz trochę."},
};
const Line2 RUDE_POOR[] = {
  {"Otwórz, kurwa, okno", "Zaduch jak w szatni po WF-ie."},
  {"Ja pierdolę, ale zaduch", "Czym tu się, kurwa, oddycha?"},
  {"Kurwa, okno!", "Taki zaduch, że siekierę można zawiesić."},
};
const Line2 RUDE_WORSE[] = {
  {"DO KURWY NĘDZY, OTWÓRZ TE JEBANE OKNO!", "Wciąż źle od kwadransa. Ile można?!"},
  {"KURWA MAĆ! OKNO! NATYCHMIAST!", "Kwadrans i nic. Serio?"},
  {"OTWIERAJ TO PIERDOLONE OKNO!", "Bo się tu wszyscy udusimy."},
};
const Line2 RUDE_BETTER[] = {
  {"No w końcu, kurwa", "Powietrze się poprawia. Dziękuję, tak trzymać."},
  {"No, kurwa, da się?", "Coraz lepiej. Jeszcze chwilę wietrzenia."},
};
const Line2 RUDE_SMOKE[] = {
  {"Kto tu, kurwa, coś przypalił?", "Dym jak w Krakowie w styczniu."},
  {"Dym jak w wędzarni", "Otwórz okno i włącz okap, do cholery."},
};
const Line2 RUDE_SMELL[] = {
  {"Co tu tak, kurwa, jebie?", "Ktoś pierdnął czy farbę otworzył?"},
  {"Śmierdzi jak cholera", "Przewietrz, zanim sąsiedzi zadzwonią."},
};
const Line2 RUDE_FUMES[] = {
  {"Gaz, kurwa!", "Kuchenka wyłączona? Otwórz okno."},
  {"Spaliny jak na Marszałkowskiej", "Przewietrz, do cholery."},
};
const Line2 RUDE_SMOG[] = {
  {"Nie otwieraj, kurwa, okna", "Na dworze smog jak w Krakowie w styczniu."},
  {"Okno zostaje zamknięte", "Tam na zewnątrz to dopiero jest syf."},
};
const Line2 RUDE_SMOG_AIR[] = {
  {"Duszno, a na dworze smog", "Uchyl okno na dwie minuty i zamykaj, do cholery."},
  {"Kurwa, wybór jak w PRL-u", "Zaduch albo smog. Wietrz krótko, 2–3 minuty."},
};
const Line2 RUDE_COMFORT[] = {
  {"Ziąb jak w psiarni", "Powietrze świeże, ale zimno jak cholera."},
  {"Gorąco jak w saunie", "Powietrze świeże, ale można by tu chleb piec."},
  {"Sucho jak w gardle po weselu", "Powietrze świeże, ale strasznie sucho."},
  {"Wilgoć jak w piwnicy u babci", "Powietrze świeże, ale wilgotno."},
};

#define PICK(arr) (arr[rudePick % (sizeof(arr) / sizeof(arr[0]))])

Line2 rudeLines() {
  if (smogOutside()) {
    int mc = AIR_METRICS[culprit];
    if (stage == STG_GOOD || (stage != STG_BETTER && mc == M_PM25)) return PICK(RUDE_SMOG);
    if (stage == STG_FAIR || stage == STG_POOR || stage == STG_WORSE) return PICK(RUDE_SMOG_AIR);
  }
  if (stage == STG_WORSE)  return PICK(RUDE_WORSE);
  if (stage == STG_BETTER) return PICK(RUDE_BETTER);
  if (stage == STG_GOOD) {
    Comfort c = comfortNote();
    if (c == CF_COLD)  return RUDE_COMFORT[0];
    if (c == CF_WARM)  return RUDE_COMFORT[1];
    if (c == CF_DRY)   return RUDE_COMFORT[2];
    if (c == CF_HUMID) return RUDE_COMFORT[3];
    return PICK(RUDE_GOOD);
  }
  int m = AIR_METRICS[culprit];
  if (m == M_PM25) return PICK(RUDE_SMOKE);
  if (m == M_VOC)  return PICK(RUDE_SMELL);
  if (m == M_NOX)  return PICK(RUDE_FUMES);
  return stage == STG_POOR ? PICK(RUDE_POOR) : PICK(RUDE_FAIR);
}

// ---------------- Headline + line under it (Glance) ----------------
Line2 airLines() {
  if (!sensorOk && millis() < 20000) return { tr(S_STARTING), tr(S_CONNECTING) };
  if (!sensorOk)                     return { tr(S_NO_SENSOR), tr(S_CHECK_CABLE) };
  if (stage == STG_NA)               return { tr(S_WARMING), tr(S_WARMING_MINUTE) };
  if (rudeActive())                  return rudeLines();

  int m = AIR_METRICS[culprit];
  bool outsidePoor   = smogOutside();
  bool outsidePollen = outdoor.valid && !isnan(outdoor.pollen) && outdoor.pollen >= POLLEN_HIGH;

  // Smog outside changes the advice: keep the windows shut, or air only briefly
  static char smogSub[96];
  if (outsidePoor) {
    snprintf(smogSub, sizeof smogSub, PE("Na zewnątrz smog: pył PM2.5 %s µg/m³. W domu jest lepiej.",
                                        "Smog outside: PM2.5 %s µg/m³. It's better indoors."),
             fmtNum(outdoor.pm25, 0).c_str());
    if (stage == STG_GOOD)
      return { PE("Nie otwieraj okna", "Keep the windows shut"), smogSub };
    if (m == M_PM25 && stage != STG_BETTER)
      return { PE("Zamknij okna", "Close the windows"), PE("Smog z zewnątrz wchodzi do domu.", "Smog from outside is getting in.") };
    if (stage == STG_FAIR || stage == STG_POOR || stage == STG_WORSE)
      return { stage == STG_FAIR ? PE("Robi się duszno", "Getting stuffy") : PE("Przewietrz krótko", "Air out briefly"),
               PE("Na zewnątrz smog. Otwórz okno tylko na 2–3 minuty.", "Smog outside. Open a window for 2–3 minutes only.") };
  }

  switch (stage) {
    case STG_GOOD: {
      const char* head = PE("Świeże powietrze", "Fresh air");
      switch (comfortNote()) {
        case CF_COLD:  return { head, PE("Powietrze świeże, ale w pokoju jest zimno.", "Air is fresh, but the room is cold.") };
        case CF_WARM:  return { head, PE("Powietrze świeże, ale w pokoju jest ciepło.", "Air is fresh, but the room is warm.") };
        case CF_DRY:   return { head, PE("Powietrze świeże, ale suche.", "Air is fresh, but it is dry.") };
        case CF_HUMID: return { head, PE("Powietrze świeże, ale jest wilgotno.", "Air is fresh, but it is humid.") };
        default:       return { head, PE("Wszystkie odczyty są dobre. Nic nie trzeba robić.", "All readings are good. Nothing to do.") };
      }
    }
    case STG_BETTER:
      return { PE("Tak trzymać", "That's better"), PE("Powietrze się poprawia. Jeszcze kilka minut.", "The air is improving. A few more minutes.") };
    case STG_WORSE:
      if (m == M_CO2) return { PE("Otwórz okno teraz", "Open a window now"), PE("CO₂ rośnie od kwadransa. Przewietrz pokój.", "CO₂ has been rising for 15 minutes.") };
      return { PE("Przewietrz teraz", "Ventilate now"), PE("Wciąż źle od kwadransa.", "Still bad after 15 minutes.") };
    case STG_FAIR:
      switch (m) {
        case M_CO2:  return { PE("Robi się duszno", "Getting stuffy"), PE("Poziom CO₂ rośnie. Wkrótce otwórz okno.", "CO₂ is rising. Open a window soon.") };
        case M_PM25: return { PE("Trochę dymu lub kurzu", "Some smoke or dust"), PE("Przewietrz, jeśli możesz.", "Ventilate if you can.") };
        case M_VOC:  return { PE("Jakieś zapachy", "Some odours"), PE("Przewietrz, jeśli możesz.", "Ventilate if you can.") };
        default:     return { PE("Trochę spalin", "Some fumes"), PE("Kuchenka gazowa włączona? Przewietrz.", "Gas hob on? Ventilate.") };
      }
    default:   // STG_POOR
      switch (m) {
        case M_CO2:
          if (outsidePoor)   return { PE("Otwórz okno", "Open a window"), PE("Przewietrz krótko – na zewnątrz też jest smog.", "Air out briefly – the outside air is poor too.") };
          if (outsidePollen) return { PE("Otwórz okno", "Open a window"), PE("Przewietrz krótko – na zewnątrz dużo pyłków.", "Air out briefly – pollen is high outside.") };
          return { PE("Otwórz okno", "Open a window"), PE("Wysoki poziom CO₂. Przewietrz pokój przez 10 minut.", "CO₂ is high. Air the room for 10 minutes.") };
        case M_PM25: return { PE("Dym lub kurz", "Smoke or dust"), PE("Otwórz okno i włącz okap.", "Open a window, extractor on.") };
        case M_VOC:  return { PE("Silne zapachy", "Strong odours"), PE("Przewietrz teraz.", "Ventilate now.") };
        default:     return { PE("Spaliny", "Gas fumes"), PE("Przewietrz teraz. Kuchenka gazowa lub kominek?", "Ventilate now. Gas hob or fire?") };
      }
  }
}

// ---------------- One-line advice (Halo, Daylight) ----------------
String adviceLine() {
  if (!sensorOk && millis() < 20000) return tr(S_CONNECTING);
  if (!sensorOk)                     return tr(S_CHECK_CABLE);
  if (stage == STG_NA)               return tr(S_WARMING_MINUTE);
  if (rudeActive())                  return rudeLines().head;
  int m = AIR_METRICS[culprit];
  if (smogOutside()) {
    if (stage == STG_GOOD)                       return PE("Smog na zewnątrz. Nie otwieraj okna", "Smog outside. Keep windows shut");
    if (m == M_PM25 && stage != STG_BETTER)      return PE("Smog wchodzi do domu. Zamknij okna", "Smog is getting in. Close windows");
    if (stage != STG_BETTER)                     return PE("Smog na zewnątrz. Wietrz 2–3 minuty", "Smog outside. Air out 2–3 minutes");
  }
  switch (stage) {
    case STG_GOOD:
      switch (comfortNote()) {
        case CF_COLD:  return PE("Świeże, ale zimno", "Fresh, but the room is cold");
        case CF_WARM:  return PE("Świeże, ale ciepło", "Fresh, but the room is warm");
        case CF_DRY:   return PE("Świeże, ale sucho", "Fresh, but it's dry");
        case CF_HUMID: return PE("Świeże, ale wilgotno", "Fresh, but it's humid");
        default:       return PE("Powietrze jest świeże", "Air is fresh");
      }
    case STG_BETTER: return PE("Coraz lepiej. Tak trzymać", "Improving. Keep it up");
    case STG_WORSE:  return PE("Wciąż źle. Otwórz okno teraz!", "Still bad. Open a window now!");
    case STG_FAIR:
      switch (m) {
        case M_CO2:  return PE("Robi się duszno. Wkrótce otwórz okno", "Getting stuffy. Open a window soon");
        case M_PM25: return PE("Trochę dymu. Przewietrz, jeśli możesz", "Some smoke. Ventilate if you can");
        case M_VOC:  return PE("Jakieś zapachy. Przewietrz", "Some odours. Ventilate");
        default:     return PE("Trochę spalin. Kuchenka gazowa?", "Some fumes. Gas hob on?");
      }
    default:
      switch (m) {
        case M_CO2:  return PE("Duszno. Otwórz okno teraz", "Stuffy. Open a window now");
        case M_PM25: return PE("Dym lub kurz. Otwórz okno", "Smoke or dust. Open a window");
        case M_VOC:  return PE("Silne zapachy. Przewietrz teraz", "Strong odours. Ventilate now");
        default:     return PE("Spaliny! Przewietrz teraz", "Gas fumes! Ventilate now");
      }
  }
}

// ---------------- Dates, ages, settings labels ----------------
bool localNow(struct tm& t) { return timeSynced() && getLocalTime(&t, 0); }

String clockText() {
  struct tm t;
  if (!localNow(t)) return "";
  char b[8];
  snprintf(b, sizeof b, "%02d:%02d", t.tm_hour, t.tm_min);
  return String(b);
}

String dateLong() {
  struct tm t;
  if (!localNow(t)) return "";
  static const char* dPl[7] = {"niedziela", "poniedziałek", "wtorek", "środa", "czwartek", "piątek", "sobota"};
  static const char* mPl[12] = {"stycznia", "lutego", "marca", "kwietnia", "maja", "czerwca",
                                "lipca", "sierpnia", "września", "października", "listopada", "grudnia"};
  static const char* dEn[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
  static const char* mEn[12] = {"January", "February", "March", "April", "May", "June",
                                "July", "August", "September", "October", "November", "December"};
  char b[48];
  if (isPolish()) snprintf(b, sizeof b, "%s, %d %s", dPl[t.tm_wday], t.tm_mday, mPl[t.tm_mon]);
  else            snprintf(b, sizeof b, "%s %d %s", dEn[t.tm_wday], t.tm_mday, mEn[t.tm_mon]);
  return String(b);
}

String dateShort() {
  struct tm t;
  if (!localNow(t)) return "";
  static const char* dPl[7] = {"niedz.", "pon.", "wt.", "śr.", "czw.", "pt.", "sob."};
  static const char* mPl[12] = {"sty", "lut", "mar", "kwi", "maj", "cze", "lip", "sie", "wrz", "paź", "lis", "gru"};
  static const char* dEn[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char* mEn[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char b[32];
  snprintf(b, sizeof b, "%s %d %s", isPolish() ? dPl[t.tm_wday] : dEn[t.tm_wday], t.tm_mday,
           isPolish() ? mPl[t.tm_mon] : mEn[t.tm_mon]);
  return String(b);
}

String ageText(uint32_t hours) {
  if (isPolish()) {
    if (hours < 1)  return "mniej niż godzinę temu";
    if (hours < 48) return String(hours) + " godz. temu";
    return String(hours / 24) + " dni temu";
  }
  if (hours < 1)  return "less than an hour ago";
  if (hours < 48) return String(hours) + " hours ago";
  return String(hours / 24) + " days ago";
}

const char* styleName(int st) {
  switch (st) {
    case ST_HALO:     return "Halo";
    case ST_DAYLIGHT: return "Daylight";
    case ST_OKNO:     return PE("Okno", "Window");
    case ST_ZEGAR:    return PE("Zegar", "Clock");
    default:          return "Glance";
  }
}

const char* themeName(int tm) {
  switch (tm) {
    case TM_LIGHT: return tr(S_THEME_LIGHT);
    case TM_DARK:  return tr(S_THEME_DARK);
    default:       return tr(S_THEME_AUTO);
  }
}

String minutesText(int m) {
  char b[8];
  snprintf(b, sizeof b, "%02d:%02d", m / 60, m % 60);
  return String(b);
}

// Outside conditions, as each style shows them
String outdoorTemp() {
  if (!outdoor.valid) return "";
  return fmtNum(outdoor.temp, 0) + "°";
}
