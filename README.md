# MTK_SDI_TFT

An Arduino library for the small 240×320 colour displays found in MTK feature phones,
for **ESP32** boards.

These displays use a **3-wire SPI** connection. They have no DC pin, so common
display libraries do not work with them. This library does.

## Features

- Works with 3-wire SPI displays (no DC pin)
- Fast drawing
- Shapes, text, fonts and pictures, using [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library)
- Ready-made settings for three displays
- Five examples to start from

## Installation

1. Download this repository as a ZIP file.
2. In the Arduino IDE: **Sketch → Include Library → Add .ZIP Library...**
3. Install **Adafruit GFX Library** from the Library Manager.

## Wiring

Only four signal wires are needed.

| Display pin | ESP32 pin |
|---|---|
| CS  | 19 |
| SDA | 23 |
| SCK | 18 |
| RST | 21 |

Connect the display's power and backlight pins as well.
You can use other pins for CS and RST. Keep SDA on 23 and SCK on 18 for the best speed.

## Quick start

```cpp
#include <MTK_SDI_TFT.h>

MTK_SDI_TFT tft(19, 23, 18, 21);   // CS, SDA, SCK, RST

void setup() {
  tft.init(240, 320);
  tft.setRotation(2);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_YELLOW);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("Hello!");
}

void loop() {}
```

## Supported displays

Displays that look the same can have different chips inside, and each chip needs
its own settings. Put the lines for your display right after `tft.init()`.

**ST7789** (14-pin)

```cpp
tft.setRotation(2);
```

**GC9306** (16-pin)

```cpp
tft.setPanelMADCTL(TFT_MADCTL_MX | TFT_MADCTL_BGR);
tft.setRotation(2);
```

**Unknown chip** (14-pin, ID `FF 89 01`)

```cpp
tft.setPanelMADCTL(TFT_MADCTL_MV);
tft.setRotation(2);
tft.invertDisplay(true);
const uint8_t gamma = 0x04;
tft.sendCommand(TFT_GAMSET, &gamma, 1);
tft.setSoftwareGamma(1.6);
```

Not sure which one you have? Run the **DisplayTest** example and try each block.
The right one shows a red screen first, and the picture is not mirrored.

## Examples

Open them from **File → Examples → MTK_SDI_TFT**.

| Example | What it shows |
|---|---|
| **DisplayTest** | Colours and colour bars. Run this first. |
| **Fonts** | Different fonts and sizes, and Bangla text |
| **BangladeshFlag** | The flag of Bangladesh, waving in the wind |
| **NationalMemorial** | The National Martyrs' Memorial with a reflecting pool |
| **RobotEyes** | Robot eyes that look around, blink and change mood |

## Functions

Everything from [Adafruit GFX](https://learn.adafruit.com/adafruit-gfx-graphics-library) works:
`fillScreen`, `drawLine`, `fillRect`, `drawCircle`, `print`, `setFont`, `drawRGBBitmap` and more.

The library adds:

| Function | What it does |
|---|---|
| `init(width, height)` | Starts the display |
| `setRotation(0..3)` | Rotates the picture |
| `invertDisplay(true)` | Inverts the colours |
| `setSPISpeed(hz)` | Sets the speed. Default 40000000 (40 MHz). |
| `color565(r, g, b)` | Makes a colour from red, green and blue (0 to 255) |

Colours: `TFT_BLACK`, `TFT_WHITE`, `TFT_RED`, `TFT_GREEN`, `TFT_BLUE`,
`TFT_CYAN`, `TFT_MAGENTA`, `TFT_YELLOW`, `TFT_ORANGE`.

### FPS counter

Shows the frame rate in a corner of the screen.

```cpp
FPSCounter fps(tft);

fps.begin();
while (true) {
  // draw one frame
  fps.frame();
}
```

## License

[MIT](LICENSE)
