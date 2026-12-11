// ============================================================================
//  CH422G IO expander (backlight / resets)
// ============================================================================
void exioWrite(uint8_t v) {
  exioState = v;
  Wire.beginTransmission(CH422G_ADDR_OUT);
  Wire.write(v);
  Wire.endTransmission();
}

void expanderInit() {
  Wire.beginTransmission(CH422G_ADDR_SYS);
  Wire.write(0x01);                       // enable EXIO outputs
  Wire.endTransmission();

  // Reset LCD and touch together. Holding the touch INT pin low during reset
  // makes the GT911 touch chip use I2C address 0x5D.
  pinMode(TOUCH_INT, OUTPUT);
  digitalWrite(TOUCH_INT, LOW);
  exioWrite(EXIO_SD_CS);                  // both in reset, backlight off
  delay(20);
  exioWrite(EXIO_SD_CS | EXIO_TP_RST | EXIO_LCD_RST);
  delay(60);
  pinMode(TOUCH_INT, INPUT);
  delay(50);
}

// The backlight can only be on or off on this board (no dimming without a hardware mod)
void setBacklightLocked(bool on) {
  if (on == backlightOn) return;
  backlightOn = on;
  exioWrite(on ? (exioState | EXIO_DISP) : (exioState & ~EXIO_DISP));
}

void setBacklight(bool on) {
  if (blLock) xSemaphoreTake(blLock, portMAX_DELAY);
  setBacklightLocked(on);
  if (blLock) xSemaphoreGive(blLock);
}

// ============================================================================
//  Touch (GT911, read directly over the shared I2C bus)
// ============================================================================
bool gtRead(uint16_t reg, uint8_t* buf, size_t n) {
  Wire.beginTransmission(gtAddr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint16_t)gtAddr, n) != n) return false;
  for (size_t i = 0; i < n; i++) buf[i] = Wire.read();
  return true;
}

void gtWrite(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(gtAddr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  Wire.write(v);
  Wire.endTransmission();
}

void touchInit() {
  const uint8_t candidates[2] = {0x5D, 0x14};
  for (uint8_t a : candidates) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { gtAddr = a; break; }
  }
  Serial.printf("Touch controller: %s\n", gtAddr ? "found" : "not found");
}

// Returns true while a finger is on the screen
bool touchRead(int& x, int& y) {
  static bool lastDown = false;
  static int lastX = 0, lastY = 0;
  if (!gtAddr) return false;
  uint8_t st;
  if (!gtRead(0x814E, &st, 1)) return lastDown;
  if (st & 0x80) {                         // new data ready
    uint8_t n = st & 0x0F;
    if (n > 0) {
      uint8_t p[4];
      if (gtRead(0x8150, p, 4)) {
        lastX = p[0] | (p[1] << 8);
        lastY = p[2] | (p[3] << 8);
      }
    }
    lastDown = n > 0;
    gtWrite(0x814E, 0);
  }
  x = lastX; y = lastY;
  return lastDown;
}

// ============================================================================
//  Night mode: backlight off overnight, a tap lights it for a minute
// ============================================================================
bool isNightNow() {
  const NightPreset& np = NIGHT_PRESETS[settings.night];
  if (np.start < 0) return false;
  struct tm t;
  if (!timeSynced() || !getLocalTime(&t, 0)) return false;   // no clock = never dark
  int h = t.tm_hour;
  return np.start < np.end ? (h >= np.start && h < np.end)
                           : (h >= np.start || h < np.end);   // window crosses midnight
}

void screenSleep() {
  if (screenOff) return;
  if (screen != SCR_MAIN) goTo(SCR_MAIN);   // so a wake-up always shows the readings
  screenOff = true;                         // first, so the blink task stops lighting it
  setBacklight(false);
}

void screenWake() {
  setBacklight(true);
  screenOff = false;
  manualOff = false;
  lastInteraction = millis();
}

// "Worse" stage: blink the backlight once a second (on 750 ms, off 250 ms).
// Slow on purpose: nothing faster than three flashes a second, which can
// trigger seizures in people with photosensitive epilepsy.
// loop() only decides whether to blink; blinkTask() does the timing, because
// a full redraw or a sensor read can hold loop() up for a few hundred ms and
// that stretched the dark part of each blink (it measured ~500 ms, not 250).
void updateBlink() {
  bool want = stage == STG_WORSE && !screenOff && !isNightNow() && screen == SCR_MAIN;
  if (want) {
    blinking = true;
    blinkWanted = true;
  } else if (blinking) {
    blinking = false;
    blinkWanted = false;
    if (!screenOff) setBacklight(true);
  }
}

void blinkTask(void*) {
  for (;;) {
    xSemaphoreTake(blLock, portMAX_DELAY);
    if (blinkWanted && !screenOff) setBacklightLocked((millis() % 1000) < 750);
    xSemaphoreGive(blLock);
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
