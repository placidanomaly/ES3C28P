#pragma once

// The TFT_eSPI library relies on preprocessor flags at compile time to match
// the display hardware on the ES3C28P.
//
// PlatformIO:
//   Add the build_flags and lib_deps below to your platformio.ini file.
//
// Arduino IDE (2.x or newer):
//   1. Copy build_opt.h from one of this library's example folders into
//      your sketch folder (the same folder as your .ino file).
//   2. Set Tools > PSRAM to "OPI PSRAM".
//   3. Set Tools > USB CDC On Boot to "Enabled" (for Type-C Serial output).
/*
build_flags =
  ; USB Type-C Serial support
  -D ARDUINO_USB_MODE=1
  -D ARDUINO_USB_CDC_ON_BOOT=1
  ; We're fine with the default lv_conf.h from LVGL 9.6. REMOVE THIS LINE
  ; if you want to customize LVGL by including a custom lv_conf.h header
  ; in the compilation
  -D LV_CONF_SKIP
  ; TFT_eSPI hardware configuration
  -D USER_SETUP_LOADED=1
  -D ILI9341_DRIVER=1
  -D TFT_WIDTH=240
  -D TFT_HEIGHT=320
  -D TFT_MISO=13
  -D TFT_MOSI=11
  -D TFT_SCLK=12
  -D TFT_CS=10
  -D TFT_DC=46
  -D TFT_RST=-1
  -D TFT_BL=45
  -D TFT_BACKLIGHT_ON=HIGH
  -D TFT_INVERSION_ON=1
  -D USE_HSPI_PORT=1
  -D SPI_FREQUENCY=27000000
  -D SPI_READ_FREQUENCY=16000000
  ; Optional: uncomment if drawing text directly via TFT_eSPI instead of LVGL
  ; -D LOAD_GLCD=1
  ; -D LOAD_FONT2=1

lib_deps =
  bodmer/TFT_eSPI
  lvgl/lvgl @ ^9.6.0
*/

#if !defined(USER_SETUP_LOADED)
  #ifdef PLATFORMIO
    #error "ES3C28P requires TFT_eSPI build flags. Add the required build_flags to platformio.ini (PlatformIO). See esp32_2.8.h for details."
  #else
    #error "ES3C28P requires TFT_eSPI build flags. Copy build_opt.h from one of the library's example programs to your sketch folder."
  #endif
#endif

#include <Arduino.h>

// We suppress a warning from TFT_eSPI about a touch variable
// not being defined because we do not use TFT_eSPI for touch,
// we use an I2C connection to the FT6336 touch module which
// is then wired into LVGL
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcpp"
#include <TFT_eSPI.h>
#pragma GCC diagnostic pop

#include <lvgl.h>

#ifndef TFT_WIDTH
  #define TFT_WIDTH 240
#endif

#ifndef TFT_HEIGHT
  #define TFT_HEIGHT 320
#endif

class ES3C28P {
  public:
<<<<<<< HEAD
    static constexpr uint32_t DISP_HOR_RES = TFT_WIDTH;
    static constexpr uint32_t DISP_VER_RES = TFT_HEIGHT;
=======
    static constexpr uint32_t DISP_HOR_RES = 240;
    static constexpr uint32_t DISP_VER_RES = 320;
>>>>>>> b51efadf71e2d149e5a9ed2c96a78d3851674c6a

    // Touchscreen GPIO pin assignment and I2C address
    static constexpr uint8_t  TP_SDA_PIN = 16;
    static constexpr uint8_t  TP_SCL_PIN = 15;
    static constexpr uint8_t  TP_RST_PIN = 18;
    static constexpr uint8_t  TP_INT_PIN = 17;    
    static constexpr uint8_t  FT6336_ADDR = 0x38;

    // LCD pins & PWM
    static constexpr uint8_t  LCD_CS          = 10;
    static constexpr uint8_t  LCD_SPI_MOSI    = 11;
    static constexpr uint8_t  LCD_SPI_SCK     = 12;
    static constexpr uint8_t  LCD_SPI_MISO    = 13;
    static constexpr uint8_t  LCD_DC_RS       = 46;    
    static constexpr uint8_t  LCD_BL_PIN      = 45;
    static constexpr uint32_t LCD_BL_PWM_FREQ = 5000;
    static constexpr uint8_t  LCD_BL_PWM_RES  = 8; // 8-bit (0-255)
    static constexpr uint8_t  LCD_BL_PWM_CH   = 0; // Used only on Core 2.x

    // USB & UART
    static constexpr uint8_t  UART_TX0         = 43;
    static constexpr uint8_t  UART_RX0         = 44;
    static constexpr uint8_t  USB_DPLUS        = 20;
    static constexpr uint8_t  USB_DMINUS       = 19;
 
    // Audio
    static constexpr uint8_t  AUDIO_ENABLE     = 1;
    static constexpr uint8_t  I2S_MCLK         = 4;
    static constexpr uint8_t  I2S_SCK          = 5;
    static constexpr uint8_t  I2S_DOUT         = 6;
    static constexpr uint8_t  I2S_CHANNEL      = 7;
    static constexpr uint8_t  I2S_DIN          = 8;
    static constexpr uint8_t  CODEC_SDA        = 16; // Shared with TS_SDA_PIN
    static constexpr uint8_t  CODEC_SCL        = 15; // Shared with TS_SCL_PIN

    // SD Card
    static constexpr uint8_t  SDIO_SCK         = 38;
    static constexpr uint8_t  SDIO_CMD         = 40;
    static constexpr uint8_t  SDIO_DATA0       = 39;
    static constexpr uint8_t  SDIO_DATA1       = 41;
    static constexpr uint8_t  SDIO_DATA2       = 48;
    static constexpr uint8_t  SDIO_DATA3       = 47;
    
    // Board LED and BOOT button
    static constexpr uint8_t  BOARD_LED        = 42;
    static constexpr uint8_t  BTN_BOOT         = 0;

    /**
     * @brief Returns a reference to a singleton of the ES3C28P
     * @details Because there can only be a single ES3C28P board in any
     * given program, the class has to be a singleton. This method
     * takes care of creating the first instance of the ES3C28P object and,
     * if it already exists, returns a reference to it.
     * @return A reference to the singleton ES3C28P object (which can be
     * dereferenced to a pointer with &)
    */
    static ES3C28P &getInstance();
    
    /**
     * @brief MUST be called by the main program's setup() function
     * @details Initializes the LCD driver chip, the LCD display, the touch 
     * controller, and connects all of those to the LVGL framework.
     */
    void begin();

    /**
     * @brief MUST be called by the main program's loop() function
     * @details If not called, the entire LVGL framework, including rendering,
     * touchscreen events, etc., will not work.
     */
    void loop();

    /**
     * @brief Returns a pointer to the low-level LVGL display object
     * @returns A lv_display_t * pointer to the LVGL display 
     */
    lv_display_t *getDisplay();
    
    /**
     * @brief Returns a pointer to the LVGL touch device
     * @returns A lv_indev_t * pointer to the LVGL touch input device
     */
    lv_indev_t *getTouchDev();


    /**
     * @brief Sets the rotation of the LCD display
     * @details  Whenever called, the UI must be recreated. For Squareline 
     * Studio-generated UIs, this means calling ui_init() after setRotation().
     * @param[in] rotation A value of 0 sets the orientation to portrait mode (i.e.
     * short side of LCD horizontal) with the USB type C connector pointing
     * down. Higher values of 1, 2, and 3, each rotate the screen 90 degrees
     * counterclockwise relative to the previous value.
     */
    void setRotation(uint8_t rotation);

    /**
     * @brief Returns the current rotation setting of the display
     * @returns The value corresponding to the current orientation of the
     * display. See setRotation() for the meaning of possible return values.
     */
    uint8_t getRotation() const;

    /**
     * @brief Sets the brightness of the LCD backlight
     * @param[in] brightness A value of 0 (backlight turned OFF) to 255
     * (100% intensity) 
     */
    void setBrightness(uint8_t brightness);

    /**
     * @brief Returns the current backlight brightness setting
     * @returns A value between 0 and 255 corresponding to the current brightness
     * of the LCD backlight
     */
    uint8_t getBrightness() const;

    /**
     * @brief Sets the color of the onboard LED to a 24-bit RGB value. Set 
     * (0, 0, 0) to turn it off     
     * @param[in] r Red component of the RGB color (0-255)
     * @param[in] g Green component of the RGB color (0-255)
     * @param[in] b Ble component of the RGB color (0-255)
     * 
     */
    inline void setLEDColor(uint8_t r, uint8_t g, uint8_t b) { rgbLedWrite(BOARD_LED, r, g, b); }

    /**
     * @brief Sets the color of the onboard LED to the 24-bit RGB value specified
     * @param[in] rgb A 24-bit value representing the color to use
     */
    inline void setLEDColor(uint32_t rgb) { rgbLedWrite(BOARD_LED, (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF); } 

    /**
     * @brief Instructs the ESP32 to go into deep sleep mode and to wake up on touch
     * @details The device will shut itself off and will never return from this 
     * function call. When touched, it will power up and boot up. 
     * 
     * See wokeUpFromDeepSleep().
     */
    void goToDeepSleep();

    /**
     * @brief Sets a callback function that will be called just before the device
     * goes into light or deep sleep mode and which can veto going to sleep.
     * @details This function is called when the inactivity timeout is triggered.
     * This can be used to save state to non-volatile memory before going to deep
     * sleep so the state can be restored when the device boots up. It can also
     * be used to veto going to sleep and reset the inactivity timeout.
     * @param[in] callback A pointer to a function that takes no arguments and
     * returns void. This function will be called just before the device goes
     * into deep sleep mode.
     * 
     * The callback function receives an argument indicating whether the device
     * is about to go to DEEP or LIGHT sleep. The callback function must return
     * true if sleep is allowed or false otherwise, in which case the inactivity
     * timeout will be reset.
     */
    enum SleepMode { LIGHT, DEEP };

    void setSleepNotifyCallback(std::function<bool(SleepMode)> callback);

    /**
     * @brief Instructs the ESP32 to go into light sleep mode. The device will wake 
     * up and resume execution where it left off when the user touches the touchscreen.
     */
    void goToLightSleep();

    /**
     * @brief Sets a callback function that will be called when the device wakes up from light sleep.
     * @param[in] callback A pointer to a function that takes no arguments and returns void. This 
     * function will be called when the device wakes up from light sleep. It can be used to manage
     * things that die in light sleep, such as the Serial port or network connections.
     */
    void setLightSleepWakeNofifyCallback(std::function<void()> callback);

    /**
     * @brief Checks if the device woke up from deep sleep. Useful for restoring the 
     * state of the UI and other objects after a deep sleep wakeup.
     * @returns true if the device woke up from deep sleep, false otherwise
     */
    bool wokeUpFromDeepSleep();

    /**
     * @brief Sets the sleep timeout for the device. The device will go to light or
     * deep sleep after the specified timeout of inactivity (no touchscreen events).
     * @details The timeout is reset whenever the user touches the touchscreen.
     * @param[in] timeoutMillis The timeout in milliseconds. Set to 0 to disable the timeout. 
     * The default is 0 (disabled).
     */
    void setLightSleepTimeout(uint32_t timeoutMillis);
    void setDeepSleepTimeout(uint32_t timeoutMillis);

    /**
     * @brief Returns the amount of time (in milliseconds) since the last touchscreen event.
     * @returns The inactivity time in milliseconds.
     */
    uint32_t inactivityMillis() const;

  private:
    ES3C28P();

    static constexpr uint32_t BUF_LINES = 80; //20;
    static constexpr size_t DRAW_BUF_BYTES =
        DISP_HOR_RES * BUF_LINES * sizeof(lv_color_t);

    TFT_eSPI tft_;
    lv_display_t *display_ = nullptr;
    lv_indev_t *touch_indev_ = nullptr;
    uint32_t last_tick_ms_ = 0;
    uint8_t rotation_ = 0;
    uint8_t brightness_ = 255;

    uint32_t lastTouchMillis = 0;
    uint32_t lightSleepTimeout = 0;
    uint32_t deepSleepTimeout = 0;
    std::function<bool(SleepMode)> sleepNotifyCallback = nullptr;
    std::function<void()> lightSleepWakeNotifyCallback = nullptr;

    inline static ES3C28P *instance_ = nullptr;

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
};
