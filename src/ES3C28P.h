/**
 * @file ES3C28P.h
 * @brief Hardware abstraction layer for the ES3C28P (2.8" IPS ESP32-S3) display board.
 *
 * The TFT_eSPI and LVGL libraries need to be configured through several
 * build flags in order for the device to work properly. Under Arduino IDE,
 * the parameters are defined in a build_opt.h file while PlatformIO relies
 * on flags defined in platformio.ini.
 *
 * PlatformIO Configuration
 * ------------------------
 * Add the build_flags and lib_deps below to your platformio.ini file:
 * @code{.ini}
 * build_flags =
 *   ; USB Type-C Serial support
 *   -D ARDUINO_USB_MODE=1
 *   -D ARDUINO_USB_CDC_ON_BOOT=1
 *   ; We're fine with the default lv_conf.h from LVGL 9.6. REMOVE THE LINE
 *   ; after this comment if you want to customize LVGL by including a
 *   ; custom lv_conf.h header in the compilation
 *   -D LV_CONF_SKIP
 *   ; TFT_eSPI hardware configuration
 *   -D USER_SETUP_LOADED=1
 *   -D ILI9341_DRIVER=1
 *   -D TFT_WIDTH=240
 *   -D TFT_HEIGHT=320
 *   -D TFT_MISO=13
 *   -D TFT_MOSI=11
 *   -D TFT_SCLK=12
 *   -D TFT_CS=10
 *   -D TFT_DC=46
 *   -D TFT_RST=-1
 *   -D TFT_BL=45
 *   -D TFT_BACKLIGHT_ON=HIGH
 *   -D TFT_INVERSION_ON=1
 *   -D USE_HSPI_PORT=1
 *   -D SPI_FREQUENCY=27000000
 *   -D SPI_READ_FREQUENCY=16000000
 *   ; Optional: uncomment if drawing text directly via TFT_eSPI instead of LVGL
 *   ; in order to activate a couple of fonts
 *   ; -D LOAD_GLCD=1
 *   ; -D LOAD_FONT2=1
 *
 * lib_deps =
 *   bodmer/TFT_eSPI
 *   lvgl/lvgl @ ^9.6.0
 * @endcode
 *
 * Arduino IDE (2.x or newer)
 * --------------------------
 * 1. Copy `build_opt.h` from one of this library's example folders into
 *    your sketch folder (the same folder as your `.ino` file). Arduino IDE
 *    will pick it up during compilation.
 *
 * 2. Set the following options in the Tools menu:
 *    - Board: ESP32S3 Dev Module
 *    - USB CDC On Boot: Enabled
 *    - CPU Frequency: 240MHz (WiFi)
 *    - Flash Mode: DIO 80MHz
 *    - Flash Size: 16MB (128Mb)
 *    - Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)
 *    - Upload Mode: UART0 / Hardware CDC
 *    - Upload Speed: 921600
 *    - USB Mode: Hardware CDC and JTAG
 */

#pragma once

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
#include <memory>

#ifndef TFT_WIDTH
  #define TFT_WIDTH 240
#endif

#ifndef TFT_HEIGHT
  #define TFT_HEIGHT 320
#endif

/**
 * @brief Represents an 8-bit-per-channel RGB color, used to drive the onboard LED.
 */
struct RgbColor {
    uint8_t r; ///< Red channel intensity (0-255).
    uint8_t g; ///< Green channel intensity (0-255).
    uint8_t b; ///< Blue channel intensity (0-255).

    /**
     * @brief Default constructor; initializes the color to black (0, 0, 0).
     */
    constexpr RgbColor() : r(0), g(0), b(0) {}

    /**
     * @brief Constructs an RgbColor from individual 8-bit channel values.
     * @param[in] r Red channel value (0-255).
     * @param[in] g Green channel value (0-255).
     * @param[in] b Blue channel value (0-255).
     */
    constexpr RgbColor(uint8_t r, uint8_t g, uint8_t b) : r(r), g(g), b(b) {}

    /**
     * @brief Constructs an RgbColor from a packed 24-bit RGB value (0xRRGGBB).
     * @details Upper bits (24-31) are ignored.
     * @param[in] rgb Packed 24-bit color with red in bits 16-23, green in bits 8-15,
     * and blue in bits 0-7.
     */
    constexpr RgbColor(uint32_t rgb)
      : r(static_cast<uint8_t>((rgb >> 16) & 0xFF)),
        g(static_cast<uint8_t>((rgb >> 8) & 0xFF)),
        b(static_cast<uint8_t>(rgb & 0xFF)) {}

    /**
     * @brief Explicitly converts the RgbColor to a packed 24-bit RGB value (0x00RRGGBB).
     * @return The 24-bit representation as a `uint32_t`, i.e., `0b00000000'rrrrrrrr'gggggggg'bbbbbbbb`.
     */
    explicit constexpr operator uint32_t() const {
        return (static_cast<uint32_t>(r) << 16) |
               (static_cast<uint32_t>(g) << 8)  |
                static_cast<uint32_t>(b);
    }

    /**
     * @brief Compares an RgbColor with a packed 24-bit RGB hex value.
     * @details Only the lower 24 bits of @p hex are compared (upper bits are masked off).
     * In C++20, this single overload also enables `hex == color`, `color != hex`, and `hex != color`.
     * @param[in] color The RgbColor object to compare.
     * @param[in] hex The packed 24-bit color value to compare.
     * @return `true` if the colors match, `false` otherwise.
     */
    friend constexpr bool operator==(const RgbColor& color, uint32_t hex) {
        return static_cast<uint32_t>(color) == (hex & 0x00FFFFFF);
    }

#if defined(__cpp_impl_three_way_comparison) && __cpp_impl_three_way_comparison >= 201907L
    /**
     * @brief Defaulted member-wise equality operator (C++20).
     * @details Compares @p r, @p g, and @p b for equality. C++20 automatically
     * synthesizes `operator!=` from this definition.
     * @param[in] rhs The RgbColor to compare this object with.
     * @return `true` if all three channels are equal, `false` otherwise.
     */
    constexpr bool operator==(const RgbColor& rhs) const = default;
#else
    /**
     * @brief Member-wise equality operator (C++17 and earlier).
     * @param[in] rhs The RgbColor to compare this object with.
     * @return `true` if all three channels are equal, `false` otherwise.
     */
    constexpr bool operator==(const RgbColor& rhs) const {
        return r == rhs.r && g == rhs.g && b == rhs.b;
    }

    /**
     * @brief Compares a packed 24-bit RGB hex value with an RgbColor (C++17 and earlier).
     * @param[in] hex The packed 24-bit color value to compare.
     * @param[in] color The RgbColor object to compare.
     * @return `true` if the colors match, `false` otherwise.
     */
    friend constexpr bool operator==(uint32_t hex, const RgbColor& color) {
        return color == hex;
    }

    /**
     * @brief Inequality operator for two RgbColor objects (C++17 and earlier).
     * @param[in] lhs Left-hand side RgbColor.
     * @param[in] rhs Right-hand side RgbColor.
     * @return `true` if the colors differ, `false` otherwise.
     */
    friend constexpr bool operator!=(const RgbColor& lhs, const RgbColor& rhs) {
        return !(lhs == rhs);
    }

    /**
     * @brief Inequality operator for an RgbColor and a packed 24-bit RGB hex value (C++17 and earlier).
     * @param[in] color The RgbColor object to compare.
     * @param[in] hex The packed 24-bit color value to compare.
     * @return `true` if the colors differ, `false` otherwise.
     */
    friend constexpr bool operator!=(const RgbColor& color, uint32_t hex) {
        return !(color == hex);
    }

    /**
     * @brief Inequality operator for a packed 24-bit RGB hex value and an RgbColor (C++17 and earlier).
     * @param[in] hex The packed 24-bit color value to compare.
     * @param[in] color The RgbColor object to compare.
     * @return `true` if the colors differ, `false` otherwise.
     */
    friend constexpr bool operator!=(uint32_t hex, const RgbColor& color) {
        return !(color == hex);
    }
#endif
};

/**
 * @brief Predefined common RGB color constants.
 */
namespace Colors {
    constexpr RgbColor
        Black{0x000000},      White{0xFFFFFF},
        Red{0xFF0000},        Lime{0x00FF00},
        Blue{0x0000FF},       Yellow{0xFFFF00},
        Cyan{0x00FFFF},       Magenta{0xFF00FF},
        Silver{0xC0C0C0},     Gray{0x808080},
        Maroon{0x800000},     Olive{0x808000},
        Green{0x008000},      Purple{0x800080},
        Teal{0x008080},       Navy{0x000080},
        Orange{0xFFA500},     DarkOrange{0xFF8C00},
        Gold{0xFFD700},       Coral{0xFF7F50},
        Salmon{0xFA8072},     Crimson{0xDC143C},
        Pink{0xFFC0CB},       HotPink{0xFF69B4},
        Indigo{0x4B0082},     Violet{0xEE82EE},
        Turquoise{0x40E0D0},  SkyBlue{0x87CEEB},
        Brown{0xA52A2A},      DarkGray{0xA9A9A9};
}

/**
 * @brief Singleton board support class for the ES3C28P ESP32-S3 display module.
 * @details Encapsulates LCD initialization (TFT_eSPI/ILI9341), capacitive touch (FT6336 over I2C),
 * LVGL display/input integration, backlight PWM, onboard RGB LED control, and sleep management.
 */
class ES3C28P {
  public:
    /** @brief Display resolution constants derived from TFT_WIDTH / TFT_HEIGHT. */
    static constexpr uint32_t DISP_HOR_RES = TFT_WIDTH;
    static constexpr uint32_t DISP_VER_RES = TFT_HEIGHT;

    /** @name Touchscreen GPIO Pin Assignment & I2C Address @{ */
    static constexpr uint8_t  TP_SDA_PIN  = 16;
    static constexpr uint8_t  TP_SCL_PIN  = 15;
    static constexpr uint8_t  TP_RST_PIN  = 18;
    static constexpr uint8_t  TP_INT_PIN  = 17;
    static constexpr uint8_t  FT6336_ADDR = 0x38;
    /** @} */

    /** @name LCD Pins & Backlight PWM Configuration @{ */
    static constexpr uint8_t  LCD_CS          = 10;
    static constexpr uint8_t  LCD_SPI_MOSI    = 11;
    static constexpr uint8_t  LCD_SPI_SCK     = 12;
    static constexpr uint8_t  LCD_SPI_MISO    = 13;
    static constexpr uint8_t  LCD_DC_RS       = 46;
    static constexpr uint8_t  LCD_BL_PIN      = 45;
    static constexpr uint32_t LCD_BL_PWM_FREQ = 5000;
    static constexpr uint8_t  LCD_BL_PWM_RES  = 8; ///< 8-bit PWM resolution (0-255).
    static constexpr uint8_t  LCD_BL_PWM_CH   = 0; ///< Used only on ESP32 Arduino Core 2.x.
    /** @} */

    /** @name USB & UART Pins @{ */
    static constexpr uint8_t  UART_TX0   = 43;
    static constexpr uint8_t  UART_RX0   = 44;
    static constexpr uint8_t  USB_DPLUS  = 20;
    static constexpr uint8_t  USB_DMINUS = 19;
    /** @} */

    /** @name Audio (I2S / Codec) Pins @{ */
    static constexpr uint8_t  AUDIO_ENABLE = 1;
    static constexpr uint8_t  I2S_MCLK     = 4;
    static constexpr uint8_t  I2S_SCK      = 5;
    static constexpr uint8_t  I2S_DOUT     = 6;
    static constexpr uint8_t  I2S_CHANNEL  = 7;
    static constexpr uint8_t  I2S_DIN      = 8;
    static constexpr uint8_t  CODEC_SDA    = 16; ///< Shared with TP_SDA_PIN.
    static constexpr uint8_t  CODEC_SCL    = 15; ///< Shared with TP_SCL_PIN.
    /** @} */

    /** @name SD Card (SDIO) Pins @{ */
    static constexpr uint8_t  SDIO_SCK   = 38;
    static constexpr uint8_t  SDIO_CMD   = 40;
    static constexpr uint8_t  SDIO_DATA0 = 39;
    static constexpr uint8_t  SDIO_DATA1 = 41;
    static constexpr uint8_t  SDIO_DATA2 = 48;
    static constexpr uint8_t  SDIO_DATA3 = 47;
    /** @} */

    /** @name Onboard LED & BOOT Button @{ */
    static constexpr uint8_t  BOARD_LED = 42;
    static constexpr uint8_t  BTN_BOOT  = 0;
    /** @} */

    /**
     * @brief Sleep modes passed to the sleep notification callback.
     */
    enum SleepMode {
        LIGHT, ///< Light sleep (resumes execution on touch wake-up).
        DEEP   ///< Deep sleep (reboots the device on touch wake-up).
    };

    /**
     * @brief Returns a reference to the singleton ES3C28P instance.
     * @details Because there can only be a single ES3C28P board in any given program,
     * this class is implemented as a singleton. This method manages the singleton
     * lifecycle and returns a reference to it.
     *
     * Note that no member function should be called on this object before `setup()`
     * is invoked by the Arduino framework.
     *
     * Typical usage:
     * @code{.cpp}
     * ES3C28P &board = ES3C28P::getInstance();
     *
     * void setup() {
     *   board.begin();
     * }
     *
     * void loop() {
     *   board.loop();
     *   vTaskDelay(pdMS_TO_TICKS(5));
     * }
     * @endcode
     *
     * @return A reference to the singleton ES3C28P object (its address can be
     * obtained with `&ES3C28P::getInstance()`).
     */
    static ES3C28P &getInstance();

    /**
     * @brief Deleted copy constructor to prevent copying the singleton instance.
     * @details Prevents accidental copies such as:
     * @code{.cpp}
     * auto board = ES3C28P::getInstance(); // Compile error
     * @endcode
     * Always bind to a reference (recommended) or pointer:
     * @code{.cpp}
     * ES3C28P &board = ES3C28P::getInstance();  // Recommended
     * ES3C28P *board = &ES3C28P::getInstance(); // Works, but not recommended
     * @endcode
     */
    ES3C28P(const ES3C28P&) = delete;

    /**
     * @brief Deleted copy assignment operator to prevent invoking the copy constructor
     * on the singleton instance, e.g. ES3C28P board& = ES3C28P::getInstance();
     */
    ES3C28P& operator=(const ES3C28P&) = delete;

    /**
     * @brief Initializes the board hardware and LVGL integration.
     * @details MUST be called in the sketch's `setup()` function. Initializes the LCD
     * driver, backlight PWM, touch controller, and connects both display and touch
     * input to LVGL. No other member function should be called before `begin()`.
     */
    void begin();

    /**
     * @brief Services LVGL rendering, timers, touch input, and sleep timeouts.
     * @details MUST be called regularly from the sketch's `loop()` function.
     * If not called, LVGL rendering, touchscreen events, and inactivity timeouts
     * will not function.
     */
    void loop();

    /**
     * @brief Returns a pointer to the underlying LVGL display object.
     * @return Pointer to the `lv_display_t` instance, or `nullptr` if not yet initialized.
     */
    lv_display_t *getDisplay();

    /**
     * @brief Returns a pointer to the underlying LVGL touch input device.
     * @return Pointer to the `lv_indev_t` instance, or `nullptr` if not yet initialized.
     */
    lv_indev_t *getTouchDev();

    /**
     * @brief Sets the orientation of the LCD display.
     * @param[in] rotation Orientation index (0-3). A value of `0` sets portrait mode
     * (short side horizontal) with the USB Type-C connector pointing down. Each
     * subsequent value (`1`, `2`, `3`) rotates the display 90 degrees counterclockwise
     * relative to the previous value.
     * @param[in] repaint If `true` (default), invalidates the active LVGL screen so it
     * is repainted in the new orientation. Pass `false` if a different screen will be
     * loaded immediately after rotating.
     */
    void setRotation(uint8_t rotation, bool repaint = true);

    /**
     * @brief Returns the current rotation setting of the display.
     * @return The active orientation index (0-3). See setRotation() for details.
     */
    uint8_t getRotation() const;

    /**
     * @brief Sets the brightness of the LCD backlight.
     * @param[in] brightness Duty cycle value from `0` (off) to `255` (100% intensity).
     */
    void setBrightness(uint8_t brightness);

    /**
     * @brief Returns the current backlight brightness setting.
     * @return Value between `0` (off) and `255` (100% intensity).
     */
    uint8_t getBrightness() const;

    /**
     * @brief Sets the onboard RGB LED color using an RgbColor object.
     * @details Accepts an `RgbColor`, a braced `{r, g, b}` initializer list, a
     * packed 24-bit hex value, or a constant from the `Colors` namespace:
     * @code{.cpp}
     * setLEDColor({64, 128, 32});
     * setLEDColor(0x283456);
     * setLEDColor(Colors::Red);
     * @endcode
     * @param[in] color The desired RGB color.
     */
    inline void setLEDColor(const RgbColor &color) { rgbLedWrite(BOARD_LED, color.r, color.g, color.b); }

    /**
     * @brief Sets the onboard RGB LED color from individual 8-bit channel values.
     * @details Convenience overload that avoids requiring braces around `{r, g, b}`.
     * Forwards to `setLEDColor(const RgbColor&)`.
     * @param[in] r Red channel intensity (0-255).
     * @param[in] g Green channel intensity (0-255).
     * @param[in] b Blue channel intensity (0-255).
     */
    inline void setLEDColor(uint8_t r, uint8_t g, uint8_t b) { setLEDColor({r, g, b}); }

    /**
     * @brief Puts the ESP32 into deep sleep mode with touch wake-up enabled.
     * @details This function does not return. When the screen is touched, the device
     * wakes up and restarts from boot.
     * @see wokeUpFromDeepSleep()
     */
    void goToDeepSleep();

    /**
     * @brief Registers a callback invoked just before entering light or deep sleep.
     * @details Triggered when the inactivity timeout expires (or before sleep entry).
     * Can be used to persist state to non-volatile memory or to veto the sleep transition.
     * @param[in] callback A callable taking a `SleepMode` (`LIGHT` or `DEEP`) and
     * returning `true` to allow sleep, or `false` to veto sleep and reset the
     * inactivity timeout.
     * 
     * Your callback method signature should look like this:
     * 
     * `bool mySleepNotificationCallbac(ES3C28P::SleepMode mode);`
     */
    void setSleepNotifyCallback(std::function<bool(SleepMode)> callback);

    /**
     * @brief Puts the ESP32 into light sleep mode with touch wake-up enabled.
     * @details Execution pauses and resumes where it left off when the touchscreen is touched.
     */
    void goToLightSleep();

    /**
     * @brief Registers a callback invoked after waking up from light sleep.
     * @details Useful for restoring peripherals or connections that are dropped during
     * light sleep, such as the Serial port or network links.
     * @param[in] callback A callable taking no arguments and returning `void`.
     */
    void setLightSleepWakeNotifyCallback(std::function<void()> callback);

    /**
     * @brief Reports whether the device booted as a result of waking from deep sleep.
     * @details Useful for deciding whether to restore UI or application state after wake-up.
     * @return `true` if the device woke from deep sleep, `false` otherwise.
     */
    bool wokeUpFromDeepSleep();

    /**
     * @brief Sets the inactivity timeout before entering light sleep.
     * @details The inactivity timer resets on every touchscreen event.
     * @param[in] timeoutMillis Timeout in milliseconds. Pass `0` to disable (default).
     */
    void setLightSleepTimeout(uint32_t timeoutMillis);

    /**
     * @brief Sets the inactivity timeout before entering deep sleep.
     * @details The inactivity timer resets on every touchscreen event.
     * @param[in] timeoutMillis Timeout in milliseconds. Pass `0` to disable (default).
     */
    void setDeepSleepTimeout(uint32_t timeoutMillis);

    /**
     * @brief Returns the elapsed time since the last touchscreen event.
     * @return Inactivity duration in milliseconds.
     */
    uint32_t inactivityMillis() const;

  private:
    ES3C28P();
    ~ES3C28P(); // Defined in implementation file where Internals is complete.

    struct Internals;
    std::unique_ptr<Internals> internals;
};
