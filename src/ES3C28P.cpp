#include "ES3C28P.h"
#include <Wire.h>


struct ES3C28P::Internals {
  ES3C28P& owner;

  explicit Internals(ES3C28P& owner) : owner(owner) {}

  void begin();
  void loop();

  void initBacklight();
  void initLcd();
  void applyPanelInitCommands();
  void initLvglDisplay();
  void initTouch();
  void initLvglTouch();

  bool readTouch(int32_t &x, int32_t &y);
  static void flushCallback(lv_display_t *display,
                            const lv_area_t *area,
                            uint8_t *pixels);

  static void touchReadCallback(lv_indev_t *indev, lv_indev_data_t *data);

  void setRotation(uint8_t rotation, bool repaint = true);

  static constexpr uint32_t BUF_LINES = 80;
  static constexpr size_t DRAW_BUF_BYTES =
    DISP_HOR_RES * BUF_LINES * sizeof(lv_color_t);

  TFT_eSPI tft;
  lv_display_t *display = nullptr;
  lv_indev_t *touch_indev = nullptr;
  
  uint32_t last_tick_ms = 0;
  uint8_t rotation_ = 0;
  uint8_t brightness = 255;

  uint32_t lastTouchMillis = 0;
  uint32_t lightSleepTimeout = 0;
  uint32_t deepSleepTimeout = 0;

  std::function<bool(SleepMode)> sleepNotifyCallback = nullptr;
  std::function<void()> lightSleepWakeNotifyCallback = nullptr;
};

ES3C28P::ES3C28P() : internals(std::make_unique<Internals>(*this)) {}

ES3C28P::~ES3C28P() = default;

ES3C28P &ES3C28P::getInstance() {
  static ES3C28P instance;

  return instance;
}

lv_display_t *ES3C28P::getDisplay() {
  return internals->display;
}

lv_indev_t *ES3C28P::getTouchDev() {
  return internals->touch_indev;
}

void ES3C28P::setRotation(uint8_t rotation, bool repaint) {
  internals->setRotation(rotation, repaint);
}

void ES3C28P::Internals::setRotation(uint8_t rotation, bool repaint) {
  rotation_ = rotation % 4;
  tft.setRotation(rotation_);

  // Override ILI9341 MADCTL (0x36) for ES3C28P panel wiring
  // Bits: MY=0x80, MX=0x40, MV=0x20, BGR=0x08
  tft.startWrite();
  tft.writecommand(0x36);
  switch(rotation_) {
    case 0: // Portrait (USB bottom)
      tft.writedata(0x08); // BGR only (fixes horizontal mirror)
      break;
    case 1: // Landscape (USB right)
      tft.writedata(0xA8); // MY | MV | BGR
      break;
    case 2: // Portrait inverted (USB top)
      tft.writedata(0xC8); // MY | MX | BGR
      break;
    case 3: // Landscape inverted (USB left)
      tft.writedata(0x68); // MX | MV | BGR
      break;
  }
  tft.endWrite();

  if(display != nullptr) {
    if(rotation_ == 1 || rotation_ == 3) {
      lv_display_set_resolution(display, TFT_HEIGHT, TFT_WIDTH);
    } else {
      lv_display_set_resolution(display, TFT_WIDTH, TFT_HEIGHT);
    }
    if(repaint) {
      lv_obj_invalidate(lv_screen_active());
    }
  }
}

uint8_t ES3C28P::getRotation() const {
  return internals->rotation_;
}

void ES3C28P::begin() {
  internals->begin();
  setBrightness(255); // Default to 100% brightness at startup
}

void ES3C28P::Internals::begin() {
  lastTouchMillis = millis();

  initLcd();
  initBacklight();
  initLvglDisplay();

  initTouch();
  initLvglTouch();

  last_tick_ms = millis();
}

void ES3C28P::loop() {
  internals->loop();
}

void ES3C28P::Internals::loop() {
  const uint32_t now = millis();
  lv_tick_inc(now - last_tick_ms);
  last_tick_ms = now;

  // Call the LVGL loop if we were able to create the display
  if(display != nullptr) lv_timer_handler();

  bool deepSleepReady  = (deepSleepTimeout > 0) && (owner.inactivityMillis() > deepSleepTimeout);
  bool lightSleepReady = (lightSleepTimeout > 0) && (owner.inactivityMillis() > lightSleepTimeout);

  if(deepSleepReady || lightSleepReady) {
    if(!sleepNotifyCallback || sleepNotifyCallback(deepSleepReady ? DEEP : LIGHT)) { // Check that we are allowed to go to sleep
        if(deepSleepReady) {
            owner.goToDeepSleep(); // Does not return
        } else {
            owner.goToLightSleep();
            lastTouchMillis = millis(); // Prevent immediate re-trigger on wake
        }
    } else {
        // Sleep vetoed. Back off until next timeout interval.
        lastTouchMillis = millis();
    }
  }
}

uint32_t ES3C28P::inactivityMillis() const {
  return millis() - internals->lastTouchMillis;
}

void ES3C28P::setBrightness(uint8_t brightness) {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcWrite(LCD_BL_PIN, brightness);
#else
  ledcWrite(LCD_BL_PWM_CH, brightness);
#endif
  internals->brightness = brightness;
}

uint8_t ES3C28P::getBrightness() const {
  return internals->brightness;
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
    if(internals->lightSleepWakeNotifyCallback) {
        internals->lightSleepWakeNotifyCallback();
    }
}

bool ES3C28P::wokeUpFromDeepSleep() {
    return esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
}

void ES3C28P::setLightSleepTimeout(uint32_t timeoutMillis) {
    internals->lastTouchMillis = millis();
    internals->lightSleepTimeout = timeoutMillis;
}

void ES3C28P::setDeepSleepTimeout(uint32_t timeoutMillis) {
    internals->lastTouchMillis = millis();
    internals->deepSleepTimeout = timeoutMillis;
}

void ES3C28P::setSleepNotifyCallback(std::function<bool(ES3C28P::SleepMode)> callback) {
    internals->sleepNotifyCallback = callback;    
}

void ES3C28P::setLightSleepWakeNotifyCallback(std::function<void()> callback) {
    internals->lightSleepWakeNotifyCallback = callback;
}

void ES3C28P::Internals::initBacklight() {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcAttach(LCD_BL_PIN, LCD_BL_PWM_FREQ, LCD_BL_PWM_RES);
#else
  ledcSetup(LCD_BL_PWM_CH, LCD_BL_PWM_FREQ, LCD_BL_PWM_RES);
  ledcAttachPin(LCD_BL_PIN, LCD_BL_PWM_CH);
#endif
  owner.setBrightness(255); // Default to 100% brightness at startup
}

void ES3C28P::Internals::initLcd() {
  tft.init();
  tft.setSwapBytes(true);
  applyPanelInitCommands();
  tft.fillScreen(TFT_BLACK);
}

void ES3C28P::Internals::applyPanelInitCommands() {
  tft.startWrite();

  tft.writecommand(static_cast<uint8_t>(0xCF));
  tft.writedata(static_cast<uint8_t>(0x00));
  tft.writedata(static_cast<uint8_t>(0xC1));
  tft.writedata(static_cast<uint8_t>(0x30));

  tft.writecommand(static_cast<uint8_t>(0xED));
  tft.writedata(static_cast<uint8_t>(0x64));
  tft.writedata(static_cast<uint8_t>(0x03));
  tft.writedata(static_cast<uint8_t>(0x12));
  tft.writedata(static_cast<uint8_t>(0x81));

  tft.writecommand(static_cast<uint8_t>(0xE8));
  tft.writedata(static_cast<uint8_t>(0x85));
  tft.writedata(static_cast<uint8_t>(0x00));
  tft.writedata(static_cast<uint8_t>(0x78));

  tft.writecommand(static_cast<uint8_t>(0xCB));
  tft.writedata(static_cast<uint8_t>(0x39));
  tft.writedata(static_cast<uint8_t>(0x2C));
  tft.writedata(static_cast<uint8_t>(0x00));
  tft.writedata(static_cast<uint8_t>(0x34));
  tft.writedata(static_cast<uint8_t>(0x02));

  tft.writecommand(static_cast<uint8_t>(0xF7));
  tft.writedata(static_cast<uint8_t>(0x20));

  tft.writecommand(static_cast<uint8_t>(0xEA));
  tft.writedata(static_cast<uint8_t>(0x00));
  tft.writedata(static_cast<uint8_t>(0x00));

  tft.writecommand(static_cast<uint8_t>(0xC0));
  tft.writedata(static_cast<uint8_t>(0x13));

  tft.writecommand(static_cast<uint8_t>(0xC1));
  tft.writedata(static_cast<uint8_t>(0x13));

  tft.writecommand(static_cast<uint8_t>(0xC5));
  tft.writedata(static_cast<uint8_t>(0x22));
  tft.writedata(static_cast<uint8_t>(0x35));

  tft.writecommand(static_cast<uint8_t>(0xC7));
  tft.writedata(static_cast<uint8_t>(0xBD));

  tft.writecommand(static_cast<uint8_t>(0x21));
  tft.writecommand(static_cast<uint8_t>(0x36));
  tft.writedata(static_cast<uint8_t>(0x08));

  tft.writecommand(static_cast<uint8_t>(0xB6));
  tft.writedata(static_cast<uint8_t>(0x0A));
  tft.writedata(static_cast<uint8_t>(0xA2));

  tft.writecommand(static_cast<uint8_t>(0x3A));
  tft.writedata(static_cast<uint8_t>(0x55));

  tft.writecommand(static_cast<uint8_t>(0xF6));
  tft.writedata(static_cast<uint8_t>(0x01));
  tft.writedata(static_cast<uint8_t>(0x30));

  tft.writecommand(static_cast<uint8_t>(0xB1));
  tft.writedata(static_cast<uint8_t>(0x00));
  tft.writedata(static_cast<uint8_t>(0x1B));

  tft.writecommand(static_cast<uint8_t>(0xF2));
  tft.writedata(static_cast<uint8_t>(0x00));

  tft.writecommand(static_cast<uint8_t>(0x26));
  tft.writedata(static_cast<uint8_t>(0x01));

  tft.writecommand(static_cast<uint8_t>(0xE0));
  const uint8_t gammaPos[] = {
      0x0F, 0x35, 0x31, 0x0B, 0x0E, 0x06, 0x49, 0xA7,
      0x33, 0x07, 0x0F, 0x03, 0x0C, 0x0A, 0x00};
  for (uint8_t b : gammaPos) {
    tft.writedata(b);
  }

  tft.writecommand(static_cast<uint8_t>(0xE1));
  const uint8_t gammaNeg[] = {
      0x00, 0x0A, 0x0F, 0x04, 0x11, 0x08, 0x36, 0x58,
      0x4D, 0x07, 0x10, 0x0C, 0x32, 0x34, 0x0F};
  for (uint8_t b : gammaNeg) {
    tft.writedata(b);
  }

  tft.writecommand(static_cast<uint8_t>(0x11));
  tft.endWrite();
  delay(120);

  tft.startWrite();
  tft.writecommand(static_cast<uint8_t>(0x29));
  tft.endWrite();
}

void ES3C28P::Internals::initLvglDisplay() {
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

  display = lv_display_create(DISP_HOR_RES, DISP_VER_RES);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(display, flushCallback);

  // Pass buf1, buf2 (may be nullptr), and the actual allocated byte size
  uint32_t actual_buf_bytes = (buf2 != nullptr) ? DRAW_BUF_BYTES : (DRAW_BUF_BYTES / 2);
  lv_display_set_buffers(
      display,
      buf1,
      buf2,
      actual_buf_bytes,
      LV_DISPLAY_RENDER_MODE_PARTIAL);
}

void ES3C28P::Internals::flushCallback(lv_display_t *display,
                             const lv_area_t *area,
                             uint8_t *pixels) {
  
  uint32_t width     = static_cast<uint32_t>(area->x2 - area->x1 + 1);
  uint32_t height    = static_cast<uint32_t>(area->y2 - area->y1 + 1);
  uint16_t *buffer16 = reinterpret_cast<uint16_t *>(pixels);

  TFT_eSPI tft = getInstance().internals->tft;
  tft.startWrite();
  tft.setAddrWindow(area->x1, area->y1, width, height);
  tft.pushPixels(buffer16, width * height);
  tft.endWrite();

  lv_display_flush_ready(display);
}

void ES3C28P::Internals::initTouch() {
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

bool ES3C28P::Internals::readTouch(int32_t &x, int32_t &y) {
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

void ES3C28P::Internals::touchReadCallback(lv_indev_t *indev, lv_indev_data_t *data) {
  LV_UNUSED(indev);
  int32_t raw_x = 0;
  int32_t raw_y = 0;

  auto& i = *ES3C28P::getInstance().internals;

  if(i.readTouch(raw_x, raw_y)) {    
    int32_t mapped_x = raw_x;
    int32_t mapped_y = raw_y;

    switch (i.rotation_) {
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

    data->point.x = constrain(mapped_x, 0, i.tft.width() - 1);
    data->point.y = constrain(mapped_y, 0, i.tft.height() - 1);
    data->state = LV_INDEV_STATE_PRESSED;
    
    // Reset inactivity timeout
    i.lastTouchMillis = millis();

  } else {
    data->state = LV_INDEV_STATE_RELEASED;
  }  
}

void ES3C28P::Internals::initLvglTouch() {
    touch_indev = lv_indev_create();
    lv_indev_set_type(touch_indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(touch_indev, touchReadCallback);
}  
