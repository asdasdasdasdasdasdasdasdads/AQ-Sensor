// ============================================================================
//  Screen output
// ============================================================================
// Everything is drawn with LovyanGFX into small off-screen pieces first (see
// pushElement in draw.ino). This file is the part that puts them on the panel.
//
// Display modes (switch them on the display test: tap the version line in
// settings, then "Next mode"):
//   A: Espressif's RGB driver, bounce buffers, double-buffered (default).
//      A screen is drawn into a hidden frame buffer and swapped in whole
//      between two refreshes, so the pieces never appear one by one.
//   B: as A but single-buffered: pieces show as they are drawn.
//   C: the LovyanGFX driver, the old way, kept as a fallback.
// Bounce buffers: the driver copies the next few lines from PSRAM into fast
// internal RAM just ahead of the display, so busy PSRAM can't starve the
// picture. Without them (tried earlier) the screen flickered.
// If the screen ever shows nothing usable, hold a finger on it for 10 seconds:
// it switches to mode C and restarts.
// ============================================================================
const int DISP_W = 800, DISP_H = 480;

// Called by the driver (in its interrupt) each time it has finished reading a
// whole frame buffer. Frame buffers switch exactly at that point.
static bool IRAM_ATTR onFrameRead(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t*, void*) {
  rgbFrames = rgbFrames + 1;              // (++ on a volatile is deprecated in C++20)
  return false;
}

// Start Espressif's driver with Waveshare's timings. False if it won't start.
bool espInit(bool doubleBuffer) {
  esp_lcd_rgb_panel_config_t c = {};
  c.clk_src = LCD_CLK_SRC_DEFAULT;
  c.timings.pclk_hz = 16000000;
  c.timings.h_res = DISP_W;
  c.timings.v_res = DISP_H;
  c.timings.hsync_pulse_width = 4;
  c.timings.hsync_back_porch  = 8;
  c.timings.hsync_front_porch = 8;
  c.timings.vsync_pulse_width = 4;
  c.timings.vsync_back_porch  = 8;
  c.timings.vsync_front_porch = 8;
  c.timings.flags.pclk_active_neg = 1;
  c.data_width     = 16;
  c.bits_per_pixel = 16;
  c.num_fbs        = doubleBuffer ? 2 : 1;
  c.bounce_buffer_size_px = DISP_W * 10;
  c.dma_burst_size = 64;
  c.hsync_gpio_num = 46;
  c.vsync_gpio_num = 3;
  c.de_gpio_num    = 5;
  c.pclk_gpio_num  = 7;
  c.disp_gpio_num  = -1;
  // Bit 0 (blue LSB) first, red MSB last, as on Waveshare's schematic
  static const int DATA[16] = {14, 38, 18, 17, 10,          // B0-B4
                               39, 0, 45, 48, 47, 21,       // G0-G5
                               1, 2, 42, 41, 40};           // R0-R4
  for (int i = 0; i < 16; i++) c.data_gpio_nums[i] = DATA[i];
  c.flags.fb_in_psram = 1;

  if (esp_lcd_new_rgb_panel(&c, &rgbPanel) != ESP_OK) { rgbPanel = nullptr; return false; }
  esp_lcd_rgb_panel_event_callbacks_t cbs = {};
  cbs.on_frame_buf_complete = onFrameRead;
  void* fb0 = nullptr;
  void* fb1 = nullptr;
  bool ok = esp_lcd_rgb_panel_register_event_callbacks(rgbPanel, &cbs, nullptr) == ESP_OK &&
            esp_lcd_panel_reset(rgbPanel) == ESP_OK && esp_lcd_panel_init(rgbPanel) == ESP_OK;
  if (ok) ok = (doubleBuffer ? esp_lcd_rgb_panel_get_frame_buffer(rgbPanel, 2, &fb0, &fb1)
                             : esp_lcd_rgb_panel_get_frame_buffer(rgbPanel, 1, &fb0)) == ESP_OK &&
               fb0 && (!doubleBuffer || fb1);
  if (!ok) {
    esp_lcd_panel_del(rgbPanel);
    rgbPanel = nullptr;
    return false;
  }
  rgbFbs[0] = (uint16_t*)fb0;
  rgbFbs[1] = (uint16_t*)fb1;
  rgbDouble = doubleBuffer;
  rgbBack   = doubleBuffer ? 1 : 0;         // the driver starts out showing buffer 0
  rgbFb     = rgbFbs[rgbBack];
  rgbBounce = true;
  return true;
}

void dispInit(int mode) {
  useLgfx    = mode == 2;
  piecePause = false;
  if (!useLgfx && !espInit(mode == 0)) {
    Serial.println("Espressif display driver didn't start: using LovyanGFX");
    useLgfx = true;
    settings.lcdMode = 2;             // shown as mode C (not saved)
  }
  if (useLgfx) {
    lcd.setTiming();
    lcd.init();
    piecePause = true;                // that driver flickers without it
  }
  edgeX = useLgfx ? 796 : 800;        // black right edge only with LovyanGFX (see edgeX)
  Serial.printf("Display: mode %c, %s\n", 'A' + settings.lcdMode,
                useLgfx ? "LovyanGFX" : (rgbDouble ? "Espressif, double buffer" : "Espressif"));
}

// Make CPU writes to the frame buffer visible to the display. With bounce
// buffers the driver reads it through the CPU cache, so there's nothing to do.
void dispSync(const void* p, size_t bytes) {
  if (!rgbBounce && bytes) esp_cache_msync((void*)p, bytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
}

// Remember a drawn area, to copy into the other buffer after the next swap
void markDirty(int x0, int y0, int x1, int y1) {
  if (!rgbDouble) return;
  if (nDirty == 0 && !dirtyOverflow) {
    dirtyBox[0] = x0; dirtyBox[1] = y0; dirtyBox[2] = x1; dirtyBox[3] = y1;
  } else {
    dirtyBox[0] = min(dirtyBox[0], x0); dirtyBox[1] = min(dirtyBox[1], y0);
    dirtyBox[2] = max(dirtyBox[2], x1); dirtyBox[3] = max(dirtyBox[3], y1);
  }
  if (nDirty < 32) {
    int16_t* r = dirtyRects[nDirty++];
    r[0] = x0; r[1] = y0; r[2] = x1; r[3] = y1;
  } else {
    dirtyOverflow = true;             // too many: copy the box around them all instead
  }
}

void copyArea(uint16_t* dst, const uint16_t* src, int x0, int y0, int x1, int y1) {
  for (int y = y0; y < y1; y++)
    memcpy(dst + (size_t)y * DISP_W + x0, src + (size_t)y * DISP_W + x0, (size_t)(x1 - x0) * 2);
}

// Show everything drawn since the last call, all at once. Hands the hidden
// buffer to the driver, waits until it has really switched over (it only
// switches between frames), then copies what changed into the buffer we now
// draw into, so both hold the same picture.
void dispCommit() {
  if (!rgbDouble || !rgbPanel || (nDirty == 0 && !dirtyOverflow)) return;
  uint32_t seen = rgbFrames;
  esp_lcd_panel_draw_bitmap(rgbPanel, 0, 0, DISP_W, DISP_H, rgbFbs[rgbBack]);   // a buffer of its own: switch, no copy
  // Two frame ends: the first may already have been under way when we asked
  uint32_t t0 = millis();
  while (rgbFrames - seen < 2 && millis() - t0 < 250) vTaskDelay(1);
  const uint16_t* shown = rgbFbs[rgbBack];
  rgbBack ^= 1;
  rgbFb = rgbFbs[rgbBack];
  if (dirtyOverflow) {
    copyArea(rgbFb, shown, dirtyBox[0], dirtyBox[1], dirtyBox[2], dirtyBox[3]);
  } else {
    for (int i = 0; i < nDirty; i++)
      copyArea(rgbFb, shown, dirtyRects[i][0], dirtyRects[i][1], dirtyRects[i][2], dirtyRects[i][3]);
  }
  nDirty = 0;
  dirtyOverflow = false;
}

// Copy a 16-bit sprite to the screen at (x, y). LovyanGFX keeps sprite pixels
// byte-swapped; the panel wants them the other way round.
void dispPush(LGFX_Sprite& sp, int x, int y) {
  if (useLgfx) { sp.pushSprite(&lcd, x, y); return; }
  const int w = sp.width(), h = sp.height();
  const uint16_t* src = (const uint16_t*)sp.getBuffer();
  if (!src || !rgbFb) return;
  const int x0 = max(0, x), y0 = max(0, y);
  const int x1 = min(DISP_W, x + w), y1 = min(DISP_H, y + h);
  if (x0 >= x1 || y0 >= y1) return;
  const int cw = x1 - x0;
  for (int yy = y0; yy < y1; yy++) {
    const uint16_t* s = src + (size_t)(yy - y) * w + (x0 - x);
    uint16_t* d = rgbFb + (size_t)yy * DISP_W + x0;
    for (int i = 0; i < cw; i++) d[i] = __builtin_bswap16(s[i]);
  }
  dispSync(rgbFb + (size_t)y0 * DISP_W + x0, ((size_t)(y1 - 1 - y0) * DISP_W + cw) * 2);
  markDirty(x0, y0, x1, y1);
}

// Solid rectangle straight onto the screen (colour as 0xRRGGBB)
void dispFill(int x, int y, int w, int h, uint32_t rgb) {
  if (useLgfx) { lcd.fillRect(x, y, w, h, rgb); return; }
  if (!rgbFb) return;
  const int x0 = max(0, x), y0 = max(0, y);
  const int x1 = min(DISP_W, x + w), y1 = min(DISP_H, y + h);
  if (x0 >= x1 || y0 >= y1) return;
  const uint16_t c = (uint16_t)((((rgb >> 16) & 0xF8) << 8) | (((rgb >> 8) & 0xFC) << 3) | ((rgb & 0xFF) >> 3));
  const int cw = x1 - x0;
  for (int yy = y0; yy < y1; yy++) {
    uint16_t* d = rgbFb + (size_t)yy * DISP_W + x0;
    for (int i = 0; i < cw; i++) d[i] = c;
  }
  dispSync(rgbFb + (size_t)y0 * DISP_W + x0, ((size_t)(y1 - 1 - y0) * DISP_W + cw) * 2);
  markDirty(x0, y0, x1, y1);
}

void dispFillScreen(uint32_t rgb) { dispFill(0, 0, DISP_W, DISP_H, rgb); }

// Writing to flash (settings) briefly stops PSRAM reads, which can knock the
// picture sideways with bounce buffers. Restarting the feed puts it back.
void dispAfterFlashWrite() {
  if (rgbPanel && rgbBounce) esp_lcd_rgb_panel_restart(rgbPanel);
}
