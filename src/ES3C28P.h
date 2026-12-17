#pragma once

/**
 * The TFT_eSPI and LVGL libraries need to be configured through several
 * build flags in order for the device to work properly. Under Arduino IDE,
 * the parameters are defined in a build_opt.h file while PlatformIO relies
 * on flags defined in platformio.ini.
 *
 * PlatformIO Configuration
 * ------------------------
 *   Add the build_flags and lib_deps below to your platformio.ini file.
 
 build_flags =
  ; USB Type-C Serial support
  -D ARDUINO_USB_MODE=1
  -D ARDUINO_USB_CDC_ON_BOOT=1
  ; We're fine with the default lv_conf.h from LVGL 9.6. REMOVE THE LINE
  ; after this comment if you want to customize LVGL by including a 
  ; custom lv_conf.h header in the compilation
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
  ; in order to activate a couple of fonts
  ; -D LOAD_GLCD=1
  ; -D LOAD_FONT2=1

lib_deps =
  bodmer/TFT_eSPI
  lvgl/lvgl @ ^9.6.0


 * Arduino IDE (2.x or newer)
 * --------------------------
 *   1. Copy build_opt.h from one of this library's example folders into
 *      your sketch folder (the same folder as your .ino file). Arduino IDE
 *      will pick it up during compilation
 * 
 *   2. Set the following options in the Tools menu:
 *      - Board: ESP32S3 Dev Module
 *      - USB CDC On Boot: Enabled
 *      - CPU Frequency: 240MHz (WiFi)
 *      - Flash Mode: DIO 80MHz
 *      - Flash Size: 16MB (128Mb)
 *      - Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)
 *      - Upload Mode: UART0 / Hardware CDC
 *      - Upload Speed: 921600
 *      - USB Mode: Hardware CDC and JTAG
 * 
*/

#if !defined(USER_SETUP_LOADED)
  #ifdef PLATFORMIO
    #error "ES3C28P requires TFT_eSPI build flags. Add the required build_flags to platformio.ini (PlatformIO). See ES3C28P.h for details."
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
#include <cstdint>
#include <functional>

#ifndef TFT_WIDTH
  #define TFT_WIDTH 240
#endif

#ifndef TFT_HEIGHT
  #define TFT_HEIGHT 320
#endif

struct RgbColor {
    uint8_t r, g, b;    
    
    constexpr RgbColor(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}
    constexpr RgbColor(uint32_t rgb) 
      : r(static_cast<uint8_t>((rgb >> 16) & 0xFF)),
        g(static_cast<uint8_t>((rgb >> 8) & 0xFF)),
        b(static_cast<uint8_t>(rgb & 0xFF)) {}
    
    constexpr operator uint32_t() const { 
        return (static_cast<uint32_t>(r) << 16) | 
               (static_cast<uint32_t>(g) << 8)  | 
                static_cast<uint32_t>(b); 
    }

    // 1. RgbColor == RgbColor
    friend constexpr bool operator==(const RgbColor& lhs, const RgbColor& rhs) {
        return lhs.r == rhs.r && lhs.g == rhs.g && lhs.b == rhs.b;
    }

    // 2. RgbColor == uint32_t
    friend constexpr bool operator==(const RgbColor& color, uint32_t hex) {
        return static_cast<uint32_t>(color) == (hex & 0x00FFFFFF);
    }

    // 3. uint32_t == RgbColor
    friend constexpr bool operator==(uint32_t hex, const RgbColor& color) {
        return color == hex;
    }

    // Inequality (!=) operators required for C++17 (harmless in C++20)
    friend constexpr bool operator!=(const RgbColor& lhs, const RgbColor& rhs) {
        return !(lhs == rhs);
    }
    friend constexpr bool operator!=(const RgbColor& color, uint32_t hex) {
        return !(color == hex);
    }
    friend constexpr bool operator!=(uint32_t hex, const RgbColor& color) {
        return !(color == hex);
    }

    // C++17 does not allow members of its own type to be initialized inside
    // the struct body, so the declarations are here, but the definitions are
    // outside the struct.
    static const RgbColor Black, White, Red, Lime, Blue, Yellow, Cyan, Magenta,
                          Silver, Gray, Maroon, Olive, Green, Purple, Teal, Navy,
                          Orange, DarkOrange, Gold, Coral, Salmon, Crimson, Pink,
                          HotPink, Indigo, Violet, Turquoise, SkyBlue, Brown, DarkGray;
};

inline constexpr RgbColor 
  RgbColor::Black{0x000000},      RgbColor::White{0xFFFFFF},
  RgbColor::Red{0xFF0000},        RgbColor::Lime{0x00FF00},
  RgbColor::Blue{0x0000FF},       RgbColor::Yellow{0xFFFF00},
  RgbColor::Cyan{0x00FFFF},       RgbColor::Magenta{0xFF00FF},
  RgbColor::Silver{0xC0C0C0},     RgbColor::Gray{0x808080},
  RgbColor::Maroon{0x800000},     RgbColor::Olive{0x808000},
  RgbColor::Green{0x008000},      RgbColor::Purple{0x800080},
  RgbColor::Teal{0x008080},       RgbColor::Navy{0x000080},
  RgbColor::Orange{0xFFA500},     RgbColor::DarkOrange{0xFF8C00},
  RgbColor::Gold{0xFFD700},       RgbColor::Coral{0xFF7F50},
  RgbColor::Salmon{0xFA8072},     RgbColor::Crimson{0xDC143C},
  RgbColor::Pink{0xFFC0CB},       RgbColor::HotPink{0xFF69B4},
  RgbColor::Indigo{0x4B0082},     RgbColor::Violet{0xEE82EE},
  RgbColor::Turquoise{0x40E0D0},  RgbColor::SkyBlue{0x87CEEB},
  RgbColor::Brown{0xA52A2A},      RgbColor::DarkGray{0xA9A9A9};

class ES3C28P {
  public:
    static constexpr uint32_t DISP_HOR_RES = TFT_WIDTH;
    static constexpr uint32_t DISP_VER_RES = TFT_HEIGHT;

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
     * 
     * Note that no function should be called on this object before setup()
     * is invoked by the Arduino framework.
     * 
     * A typical program would look like this:
      
            ES3C28P &board = ES3C28P::getInstance();
            
            void setup() {
              board.begin();
            }
            
            void loop() {
              board.loop();
              vTaskDelay(pdMS_TO_TICKS(5));
            }
            
     * @return A reference to the singleton ES3C28P object (which can be
     * dereferenced to a pointer with &)
    */
    static ES3C28P &getInstance();

    /**
     * @brief Prevent copying the singleton object
     * @details This can happen with a declaration like this:
     * 
     *    auto board = ES3C28P::getInstance();
     * 
     * where the program will attempt to copy the ES3C28P object instead
     * of creating a reference to it. The proper way to use the singleton
     * is to keep a pointer or a reference to it:
     * 
     *    ES3C28P &board = ES3C28P::getInstance();   // Recommended
     *    ES3C28P *board = &ES3C28P::getInstance();  // Not recommended
     */
    ES3C28P(const ES3C28P&) = delete;
    ES3C28P& operator=(const ES3C28P&) = delete;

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
     * @brief Sets the LED color using an RgbColor struct
     * @details This can be used to set the color using 3 8-bit values for R, G, and B,
     * or a single 24-bit HTML-like color value:
     * 
     *    // Using 3 8-bit values
     *    setLEDColor({64, 128, 32});
     * 
     *    // Using a single 24-bit value
     *    setLEDColor(0x283456);
     * 
     *    // Using one of the predefined values
     *    setLEDColor(RgbColor::Red);
     * 
     * @param[in] color An RgbColor struct that can be implicitly instantiated using a list initializer
     * for RGB values, e.g. {r, g, b}, or a single 24-bit value, e.g. 0x123456.
     */
    inline void setLEDColor(const RgbColor &color) { rgbLedWrite(BOARD_LED, color.r, color.g, color.b); }

    /**
     * @brief Allows setting the RGB LED color without an RgbColor object
     * @details This is merely to avoid compiler errors in case curly braces are
     * omitted when calling setLEDColor. It will instantiate an RgbColor object
     * and call the setLEDColor(RgbColor &) function.
     */
    inline void setLEDColor(uint8_t r, uint8_t g, uint8_t b) { setLEDColor({r, g, b}); }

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
    void setLightSleepWakeNotifyCallback(std::function<void()> callback);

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
