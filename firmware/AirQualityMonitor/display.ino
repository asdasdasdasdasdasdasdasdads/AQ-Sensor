// ============================================================================
//  Screen output
// ============================================================================
// Everything is drawn with LovyanGFX into small off-screen pieces first (see
// pushElement in draw.ino). This file is the part that puts them on the panel.
//
// Display modes (switch them on the display test: tap the version line in
// settings, then "Next mode"):
//   A: Espressif's RGB driver with bounce buffers (Waveshare's own setup)
//   B: Espressif's driver, panel reads straight from PSRAM (no bounce buffers)
//   C: as A, without the pause between screen pieces (faster redraws)
//   D: the LovyanGFX driver, the old way, kept as a fallback
// If the screen ever shows nothing usable, hold a finger on it for 10 seconds:
// it switches to mode D and restarts.
// ============================================================================
const int DISP_W = 800, DISP_H = 480;

// Start Espressif's driver with Waveshare's timings. False if it won't start.
bool espInit(bool bounce) {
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
  c.num_fbs        = 1;
  // Bounce buffers: the CPU copies the next few lines from PSRAM into fast
  // internal RAM for the display, so busy PSRAM can't starve the picture.
  c.bounce_buffer_size_px = bounce ? DISP_W * 10 : 0;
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
  void* fb = nullptr;
  if (esp_lcd_panel_reset(rgbPanel) != ESP_OK || esp_lcd_panel_init(rgbPanel) != ESP_OK ||
      esp_lcd_rgb_panel_get_frame_buffer(rgbPanel, 1, &fb) != ESP_OK || fb == nullptr) {
    esp_lcd_panel_del(rgbPanel);
    rgbPanel = nullptr;
    return false;
  }
  rgbFb = (uint16_t*)fb;
  rgbBounce = bounce;
  return true;
}

void dispInit(int mode) {
  useLgfx    = mode == 3;
  piecePause = mode != 2;
  if (!useLgfx && !espInit(mode != 1)) {
    Serial.println("Espressif display driver didn't start: using LovyanGFX");
    useLgfx = true;
    settings.lcdMode = 3;             // shown as mode D (not saved)
  }
  if (useLgfx) {
    lcd.setTiming();
    lcd.init();
  }
  edgeX = useLgfx ? 796 : 800;        // black right edge only with LovyanGFX (see edgeX)
  Serial.printf("Display: mode %c, %s\n", 'A' + settings.lcdMode,
                useLgfx ? "LovyanGFX" : (rgbBounce ? "Espressif, bounce buffers" : "Espressif"));
}

// Make CPU writes to the frame buffer visible to the display DMA
void dispSync(const void* p, size_t bytes) {
  if (bytes) esp_cache_msync((void*)p, bytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M | ESP_CACHE_MSYNC_FLAG_UNALIGNED);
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
}

void dispFillScreen(uint32_t rgb) { dispFill(0, 0, DISP_W, DISP_H, rgb); }

// Writing to flash (settings) briefly stops PSRAM reads, which can knock the
// picture sideways with bounce buffers. Restarting the feed puts it back.
void dispAfterFlashWrite() {
  if (rgbPanel && rgbBounce) esp_lcd_rgb_panel_restart(rgbPanel);
}
