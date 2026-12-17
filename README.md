# ES3C28P

ES3C28P is a compact ESP32-S3R8-based development board sold on AliExpress featuring a 2.8" SPI LCD display (ILI9341) and a capacitive touchscreen (FT6336).

![ES3C28P](./assets/ES3C28P.png)

The [vendor-supplied documentation](https://www.lcdwiki.com/res/ES3C28P/ES3C28P_ES2N28P_Specification_V1.0.pdf) for this board is cryptic and suggests dropping replacement files into standard Arduino libraries, which should really be avoided. This library provides a clean alternative without modifying any third-party library files. It configures the ILI9341 LCD with `TFT_eSPI`, initializes **LVGL 9.6**, and registers the FT6336 touchscreen as an LVGL input device. It supports all 4 possible screen orientations and has logic to put the device to light or deep sleep after a configurable amout of time of touchscreen inactivity.

In case you're not reading this on GitHub, the repo for this library is [here](https://github.com/placidanomaly/ES3C28P).

## Features

The library provides an easy way to set up LVGL 9.6 on the ES3C28P device including support for the LCD rendering, screen orientation, backlight intensity, on-board LED color, and touchscreen events. The details of the API are documented in Doxygen comments in [ES3C28P.h](src/ES3C28P.h) and the [Doxygen documentation](https://placidanomaly.github.io/ES3C28P/classES3C28P.html).

No special helper functions are needed to access the exposed UART or I2C pins on the back of the board—you can use standard Arduino `Serial` and `Wire` libraries directly using the pin assignment constants defined in the [header file](src/ES3C28P.h).

The board also includes a speaker output, battery input, and microphone input. While there are no immediate plans to implement helper functions for those peripherals, pull requests to add them are welcome.

## Arduino IDE Settings

Compiling sketches for this board requires the following settings under the **Tools** menu in Arduino IDE (2.x or better required):

- **Board:** ESP32S3 Dev Module
- **USB CDC On Boot:** Enabled
- **CPU Frequency:** 240MHz (WiFi)
- **Flash Mode:** DIO 80MHz
- **Flash Size:** 16MB (128Mb)
- **Partition Scheme:** Huge APP (3MB No OTA/1MB SPIFFS)
- **Upload Mode:** UART0 / Hardware CDC
- **Upload Speed:** 921600
- **USB Mode:** Hardware CDC and JTAG

## Usage

### Arduino IDE

1. Open the Arduino IDE **Library Manager**, search for **ES3C28P**, and install it in your library.
2. Copy the [`build_opt.h`](examples/basic/build_opt.h) file from this library's `examples/basic` folder into the same directory as your `.ino` sketch file.

Arduino IDE 2.x uses `build_opt.h` to pass compiler flags directly to `TFT_eSPI` and `LVGL` without editing library source files. It must contain the following definitions (see comments in `[es3c28p.h](src/ES3C28P.h)` for details):

```text
-DUSER_SETUP_LOADED=1
-DLV_CONF_SKIP
-DILI9341_DRIVER=1
-DTFT_WIDTH=240
-DTFT_HEIGHT=320
-DTFT_MISO=13
-DTFT_MOSI=11
-DTFT_SCLK=12
-DTFT_CS=10
-DTFT_DC=46
-DTFT_RST=-1
-DTFT_BL=45
-DTFT_BACKLIGHT_ON=HIGH
-DTFT_INVERSION_ON=1
-DUSE_HSPI_PORT=1
-DSPI_FREQUENCY=80000000 // Note: manufacturer examples use 27MHz, but 80MHz works fine
-DSPI_READ_FREQUENCY=16000000
```

### PlatformIO

If you are using PlatformIO, copy the `platformio.ini` from `examples_platformio/basic` into your project. It includes all required compiler flags under `build_flags` (since PlatformIO does not read Arduino IDE's `build_opt.h`) and pulls `ES3C28P` along with its `TFT_eSPI` and `LVGL` dependencies automatically via `lib_deps`.

### Minimal Arduino Sketch and PlatformIO program

This is the simplest program that will activate the LCD and enable LVGL functionality:

```cpp
#include <ES3C28P.h>

ES3C28P &board = ES3C28P::getInstance();

void setup() {
  Serial.begin(115200);
  delay(1000);

  board.begin();

  Serial.println("Board initialized");
}

void loop() {
  board.loop();
  vTaskDelay(pdMS_TO_TICKS(5));
}
```

> **IMPORTANT**: It is necessary to call ES3C28P::loop() from your program's main loop in order to process touchscreen events. Failure to do so will result in an non-responsive touchscreen. All the other functions will continue to work normally.

## Examples

Both examples below display a SquareLine Studio UI with a slider to control LCD backlight intensity and a button to change screen orientation. They draw a circle object using raw LVGL primitives and enable dragging and clicking on the screen to move that object around. The UI looks like this:

![examples screenshot](assets/screenshots/Screen1.png)

The SquareLine Studio UI design is the `assets/esp32_28.spj` file. It can be modified and the UI code can be re-generated and exported into the `src/ui` folder of the example programs. Depending on whether you use the Arduino IDE or PlatformIO examples, set the *UI Files Export Path* in **File->Project Settings** to match the `src/ui` folder of the example program you are using.

Here's how to run them under Arduino IDE and PlatformIO in VS Code.

### Arduino IDE

Open `examples/basic/basic.ino` in the Arduino IDE and click **Upload**. *(Note: The initial compilation will take several minutes while `LVGL` and `TFT_eSPI` compile).*

### PlatformIO

Open the `examples_platformio/basic` folder in VS Code with the PlatformIO extension. The included `platformio.ini` is pre-configured with all required build flags and libraries.

## Future Improvements

Contributions and pull requests are welcome. Suggestions for improvement include:

- Speaker (I2S) and microphone helper functions
- SD-Card helper functions
- Helper functions to control onboard LED blinking

## Contact Information

For questions, bug reports, or contributions, please open an issue on GitHub or contact [Charles Vaillancourt](mailto:charles.vaillancourt@gmail.com).
