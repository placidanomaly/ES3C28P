#include "ES3C28P.h"
#include <Wire.h>


ES3C28P::ES3C28P() {}

ES3C28P &ES3C28P::getInstance() {
  static ES3C28P instance;

  return instance;
}

lv_display_t *ES3C28P::getDisplay() {
  return display_;
}

lv_indev_t *ES3C28P::getTouchDev() {
  return touch_indev_;
}

void ES3C28P::setRotation(uint8_t rotation) {
  rotation_ = rotation % 4;
  tft_.setRotation(rotation_);

  // Override ILI9341 MADCTL (0x36) for ES3C28P panel wiring
  // Bits: MY=0x80, MX=0x40, MV=0x20, BGR=0x08
  tft_.startWrite();
  tft_.writecommand(0x36);
  switch (rotation_) {
    case 0: // Portrait (USB bottom)
      tft_.writedata(0x08); // BGR only (fixes horizontal mirror)
      break;
    case 1: // Landscape (USB right)
      tft_.writedata(0xA8); // MY | MV | BGR
      break;
    case 2: // Portrait inverted (USB top)
      tft_.writedata(0xC8); // MY | MX | BGR
      break;
    case 3: // Landscape inverted (USB left)
      tft_.writedata(0x68); // MX | MV | BGR
      break;
  }
  tft_.endWrite();

  if (display_ != nullptr) {
    if (rotation_ == 1 || rotation_ == 3) {
      lv_display_set_resolution(display_, TFT_HEIGHT, TFT_WIDTH);
    } else {
      lv_display_set_resolution(display_, TFT_WIDTH, TFT_HEIGHT);
    }
  }
}

uint8_t ES3C28P::getRotation() const {
  return rotation_;
}

void ES3C28P::begin() {
  lastTouchMillis = millis();

  initLcd();
  initBacklight();
  initLvglDisplay();

  initTouch();
  initLvglTouch();

  setBrightness(255); // Default to 100% brightness at startup

  last_tick_ms_ = millis();
}

void ES3C28P::loop() {
  const uint32_t now = millis();
  lv_tick_inc(now - last_tick_ms_);
  last_tick_ms_ = now;

  // Call the LVGL loop if we were able to create the display
  if(display_ != nullptr) lv_timer_handler();

  bool deepSleepReady  = (deepSleepTimeout > 0) && (inactivityMillis() > deepSleepTimeout);
  bool lightSleepReady = (lightSleepTimeout > 0) && (inactivityMillis() > lightSleepTimeout);

  if(deepSleepReady || lightSleepReady) {
    if(!sleepNotifyCallback || sleepNotifyCallback(deepSleepReady ? DEEP : LIGHT)) { // Check that we are allowed to go to sleep
        if(deepSleepReady) {
            goToDeepSleep(); // Does not return
        } else {
            goToLightSleep();
            lastTouchMillis = millis(); // Prevent immediate re-trigger on wake
        }
    } else {
        // Sleep vetoed. Back off until next timeout interval.
        lastTouchMillis = millis();
    }
  }
}

uint32_t ES3C28P::inactivityMillis() const {
  return millis() - lastTouchMillis;
}

void ES3C28P::initBacklight() {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcAttach(LCD_BL_PIN, LCD_BL_PWM_FREQ, LCD_BL_PWM_RES);
#else
  ledcSetup(LCD_BL_PWM_CH, LCD_BL_PWM_FREQ, LCD_BL_PWM_RES);
  ledcAttachPin(LCD_BL_PIN, LCD_BL_PWM_CH);
#endif
  setBrightness(255); // Default to 100% brightness at startup
}

void ES3C28P::setBrightness(uint8_t brightness) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcWrite(LCD_BL_PIN, brightness);
#else
  ledcWrite(LCD_BL_PWM_CH, brightness);
#endif
  brightness_ = brightness;
}

uint8_t ES3C28P::getBrightness() const {
  return brightness_;
}

void ES3C28P::initLcd() {
  tft_.init();
  tft_.setSwapBytes(true);
  applyPanelInitCommands();
  tft_.fillScreen(TFT_BLACK);
}

void ES3C28P::applyPanelInitCommands() {
  tft_.startWrite();

  tft_.writecommand(static_cast<uint8_t>(0xCF));
  tft_.writedata(static_cast<uint8_t>(0x00));
  tft_.writedata(static_cast<uint8_t>(0xC1));
  tft_.writedata(static_cast<uint8_t>(0x30));

  tft_.writecommand(static_cast<uint8_t>(0xED));
  tft_.writedata(static_cast<uint8_t>(0x64));
  tft_.writedata(static_cast<uint8_t>(0x03));
  tft_.writedata(static_cast<uint8_t>(0x12));
  tft_.writedata(static_cast<uint8_t>(0x81));

  tft_.writecommand(static_cast<uint8_t>(0xE8));
  tft_.writedata(static_cast<uint8_t>(0x85));
  tft_.writedata(static_cast<uint8_t>(0x00));
  tft_.writedata(static_cast<uint8_t>(0x78));

  tft_.writecommand(static_cast<uint8_t>(0xCB));
  tft_.writedata(static_cast<uint8_t>(0x39));
  tft_.writedata(static_cast<uint8_t>(0x2C));
  tft_.writedata(static_cast<uint8_t>(0x00));
  tft_.writedata(static_cast<uint8_t>(0x34));
  tft_.writedata(static_cast<uint8_t>(0x02));

  tft_.writecommand(static_cast<uint8_t>(0xF7));
  tft_.writedata(static_cast<uint8_t>(0x20));

  tft_.writecommand(static_cast<uint8_t>(0xEA));
  tft_.writedata(static_cast<uint8_t>(0x00));
  tft_.writedata(static_cast<uint8_t>(0x00));

  tft_.writecommand(static_cast<uint8_t>(0xC0));
  tft_.writedata(static_cast<uint8_t>(0x13));

  tft_.writecommand(static_cast<uint8_t>(0xC1));
  tft_.writedata(static_cast<uint8_t>(0x13));

  tft_.writecommand(static_cast<uint8_t>(0xC5));
  tft_.writedata(static_cast<uint8_t>(0x22));
  tft_.writedata(static_cast<uint8_t>(0x35));

  tft_.writecommand(static_cast<uint8_t>(0xC7));
  tft_.writedata(static_cast<uint8_t>(0xBD));

  tft_.writecommand(static_cast<uint8_t>(0x21));
  tft_.writecommand(static_cast<uint8_t>(0x36));
  tft_.writedata(static_cast<uint8_t>(0x08));

  tft_.writecommand(static_cast<uint8_t>(0xB6));
  tft_.writedata(static_cast<uint8_t>(0x0A));
  tft_.writedata(static_cast<uint8_t>(0xA2));

  tft_.writecommand(static_cast<uint8_t>(0x3A));
  tft_.writedata(static_cast<uint8_t>(0x55));

  tft_.writecommand(static_cast<uint8_t>(0xF6));
  tft_.writedata(static_cast<uint8_t>(0x01));
  tft_.writedata(static_cast<uint8_t>(0x30));

  tft_.writecommand(static_cast<uint8_t>(0xB1));
  tft_.writedata(static_cast<uint8_t>(0x00));
  tft_.writedata(static_cast<uint8_t>(0x1B));

  tft_.writecommand(static_cast<uint8_t>(0xF2));
  tft_.writedata(static_cast<uint8_t>(0x00));

  tft_.writecommand(static_cast<uint8_t>(0x26));
  tft_.writedata(static_cast<uint8_t>(0x01));

  tft_.writecommand(static_cast<uint8_t>(0xE0));
  const uint8_t gammaPos[] = {
      0x0F, 0x35, 0x31, 0x0B, 0x0E, 0x06, 0x49, 0xA7,
      0x33, 0x07, 0x0F, 0x03, 0x0C, 0x0A, 0x00};
  for (uint8_t b : gammaPos) {
    tft_.writedata(b);
  }

  tft_.writecommand(static_cast<uint8_t>(0xE1));
  const uint8_t gammaNeg[] = {
      0x00, 0x0A, 0x0F, 0x04, 0x11, 0x08, 0x36, 0x58,
      0x4D, 0x07, 0x10, 0x0C, 0x32, 0x34, 0x0F};
  for (uint8_t b : gammaNeg) {
    tft_.writedata(b);
  }

  tft_.writecommand(static_cast<uint8_t>(0x11));
  tft_.endWrite();
  delay(120);

  tft_.startWrite();
  tft_.writecommand(static_cast<uint8_t>(0x29));
  tft_.endWrite();
}

void ES3C28P::initLvglDisplay() {
  lv_init();

  // Allocate two aligned buffers in DMA-capable internal RAM
  void *buf1 = heap_caps_aligned_alloc(
      LV_DRAW_BUF_ALIGN, DRAW_BUF_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  void *buf2 = heap_caps_aligned_alloc(
      LV_DRAW_BUF_ALIGN, DRAW_BUF_BYTES, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);

  // Fallback to single-buffered rendering if internal DMA RAM is fragmented
  if(buf1 == nullptr) {
    buf1 = heap_caps_aligned_alloc(
        LV_DRAW_BUF_ALIGN, DRAW_BUF_BYTES / 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    buf2 = nullptr;
  }

  // Exit if we were unable to allocate the memory (although we could attempt
  // to allocate an even smaller buffer)
  if(buf1 == nullptr) {
    ESP_LOGE("ES3C28P", "Failed to allocate LVGL draw buffer in DMA RAM");
    return;
  }

  display_ = lv_display_create(DISP_HOR_RES, DISP_VER_RES);
  lv_display_set_color_format(display_, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(display_, flushCallback);

  // Pass buf1, buf2 (may be nullptr), and the actual allocated byte size
  uint32_t actual_buf_bytes = (buf2 != nullptr) ? DRAW_BUF_BYTES : (DRAW_BUF_BYTES / 2);
  lv_display_set_buffers(
      display_,
      buf1,
      buf2,
      actual_buf_bytes,
      LV_DISPLAY_RENDER_MODE_PARTIAL);
}

void ES3C28P::flushCallback(lv_display_t *display,
                             const lv_area_t *area,
                             uint8_t *pixels) {
  
  
  uint32_t width     = static_cast<uint32_t>(area->x2 - area->x1 + 1);
  uint32_t height    = static_cast<uint32_t>(area->y2 - area->y1 + 1);
  uint16_t *buffer16 = reinterpret_cast<uint16_t *>(pixels);

  TFT_eSPI &tft = getInstance().tft_;
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, width, height);
  tft.pushPixels(buffer16, width * height);
  tft.endWrite();

  lv_display_flush_ready(display);
}

void ES3C28P::initTouch() {
  pinMode(TP_INT_PIN, INPUT_PULLUP);
  pinMode(TP_RST_PIN, OUTPUT);

  // In case the reset pin was set to hold HIGH during deep sleep,
  // we disable the hold so the reset pulse will cause the chip
  // to actually reset
  gpio_hold_dis(static_cast<gpio_num_t>(TP_RST_PIN));

  // Send reset pulse
  digitalWrite(TP_RST_PIN, LOW);
  delay(10);
  digitalWrite(TP_RST_PIN, HIGH);
  delay(100);

  Wire.begin(TP_SDA_PIN, TP_SCL_PIN, 400000); // 400 kHz Fast Mode I2C
}

bool ES3C28P::readTouch(int32_t &x, int32_t &y) {
  Wire.beginTransmission(FT6336_ADDR);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom(FT6336_ADDR, static_cast<uint8_t>(5)) != 5) {
    return false;
  }

  uint8_t points = Wire.read() & 0x0F;
  uint8_t xh = Wire.read();
  uint8_t xl = Wire.read();
  uint8_t yh = Wire.read();
  uint8_t yl = Wire.read();

  if (points == 0) {
    return false;
  }

  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return true;
}

void ES3C28P::touchReadCallback(lv_indev_t *indev, lv_indev_data_t *data) {
  LV_UNUSED(indev);
  int32_t raw_x = 0;
  int32_t raw_y = 0;

  ES3C28P &board = ES3C28P::getInstance();
  if(board.readTouch(raw_x, raw_y)) {    
    int32_t mapped_x = raw_x;
    int32_t mapped_y = raw_y;

    switch (board.rotation_) {
      case 0: // Portrait (USB bottom)
        mapped_x = raw_x;
        mapped_y = raw_y;
        break;
      case 1: // Landscape (USB right)
        mapped_x = (TFT_HEIGHT - 1) - raw_y;
        mapped_y = raw_x;
        break;
      case 2: // Portrait inverted (USB top)
        mapped_x = (TFT_WIDTH - 1) - raw_x;
        mapped_y = (TFT_HEIGHT - 1) - raw_y;
        break;
      case 3: // Landscape inverted (USB left)
        mapped_x = raw_y;
        mapped_y = (TFT_WIDTH - 1) - raw_x;
        break;
    }

    data->point.x = constrain(mapped_x, 0, board.tft_.width() - 1);
    data->point.y = constrain(mapped_y, 0, board.tft_.height() - 1);
    data->state = LV_INDEV_STATE_PRESSED;
    
    // Reset inactivity timeout
    board.lastTouchMillis = millis();

  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }  
}

void ES3C28P::initLvglTouch() {
    touch_indev_ = lv_indev_create();
    lv_indev_set_type(touch_indev_, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch_indev_, touchReadCallback);
}  

void ES3C28P::goToDeepSleep() {
    setBrightness(0);

    // Hold the FT6336 reset pin HIGH during deep sleep so the touch controller
    // stays out of reset and can trigger the wake interrupt when touched
    digitalWrite(TP_RST_PIN, HIGH);
    gpio_hold_en(static_cast<gpio_num_t>(TP_RST_PIN));
    gpio_deep_sleep_hold_en();
    
    // Configure the ESP32 to wake up on a touch event (FT6336 INT pin goes LOW)
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(TP_INT_PIN), 0);
    
    // Start deep sleep
    esp_deep_sleep_start();
}

void ES3C28P::goToLightSleep() {

    // Configure the ESP32 to wake up on a touch event (FT6336 INT pin goes LOW)
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(TP_INT_PIN), 0);
    
    // Turn off LCD and backlight
    uint8_t currentBrightness = getBrightness();
    setBrightness(0);

    // Start light sleep (RAM stays active, execution pauses here until woken up)    
    esp_light_sleep_start();    
    
    // Restore brightness after waking up
    setBrightness(currentBrightness);

    // Notify that we woke up from light sleep
    if(lightSleepWakeNotifyCallback) {
        lightSleepWakeNotifyCallback();
    }
}

bool ES3C28P::wokeUpFromDeepSleep() {
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
}

void ES3C28P::setLightSleepTimeout(uint32_t timeoutMillis) {
    lastTouchMillis = millis();
    lightSleepTimeout = timeoutMillis;
}

void ES3C28P::setDeepSleepTimeout(uint32_t timeoutMillis) {
    lastTouchMillis = millis();
    deepSleepTimeout = timeoutMillis;
}

void ES3C28P::setSleepNotifyCallback(std::function<bool(ES3C28P::SleepMode)> callback) {
    sleepNotifyCallback = callback;    
}

void ES3C28P::setLightSleepWakeNotifyCallback(std::function<void()> callback) {
    lightSleepWakeNotifyCallback = callback;
}
