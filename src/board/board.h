#pragma once
// The board's fixed hardware: display, touch and backlight. Picked with
// -DBOARD_CYD or -DBOARD_FNK0104 in platformio.ini. Display and touch values
// come from D:\repo2\genesis, where both boards were brought up and measured.

#include "driver/gpio.h"
#include "driver/spi_common.h"

#if defined(BOARD_CYD)
// Cheap Yellow Display (ESP32-2432S028R), see
// https://github.com/witnessmenow/ESP32-Cheap-Yellow-Display/blob/main/PINS.md
#define BOARD_NAME "Cheap Yellow Display"

// ILI9341, 240 x 320, BGR. Some newer CYDs have an ST7789 that needs
// LCD_INVERT true.
#define LCD_HOST       SPI2_HOST
#define LCD_SCK        GPIO_NUM_14
#define LCD_MOSI       GPIO_NUM_13
#define LCD_MISO       GPIO_NUM_12
#define LCD_CS         GPIO_NUM_15
#define LCD_DC         GPIO_NUM_2
#define LCD_RST        GPIO_NUM_NC
#define LCD_BL         GPIO_NUM_21
#define LCD_INVERT     false
#define LCD_PCLK_HZ    (40 * 1000 * 1000)
// Landscape: rows and columns swapped, then mirrored as set here. Both true
// turns the picture by 180 degrees (USB on the other side).
#define LCD_MIRROR_X   false
#define LCD_MIRROR_Y   false

// XPT2046 resistive touch on its own pins, read by bit-banging
#define TOUCH_XPT2046
#define TOUCH_CLK      GPIO_NUM_25
#define TOUCH_MOSI     GPIO_NUM_32
#define TOUCH_MISO     GPIO_NUM_39
#define TOUCH_CS       GPIO_NUM_33
#define TOUCH_IRQ      GPIO_NUM_36
// The XPT2046's X channel runs along the screen's short side in landscape, so
// screen x comes from its Y channel and screen y from its X channel.
#define TOUCH_SWAP_XY  true
// Raw readings at the screen's edges, after the swap: left/right, top/bottom.
// Swap a pair if touches come out mirrored.
#define TOUCH_RAW_X_MIN 350
#define TOUCH_RAW_X_MAX 3650
#define TOUCH_RAW_Y_MIN 330
#define TOUCH_RAW_Y_MAX 3820

#elif defined(BOARD_FNK0104)
// Freenove FNK0104B (2.8" ESP32-S3 display), from Freenove's schematic and
// TFT_eSPI setup (FNK0104AB_2.8_240x320_ILI9341.h)
#define BOARD_NAME "Freenove FNK0104"

// ILI9341, 240 x 320, BGR, inverted colors. Its reset is the chip's EN.
#define LCD_HOST       SPI2_HOST
#define LCD_SCK        GPIO_NUM_12
#define LCD_MOSI       GPIO_NUM_11
#define LCD_MISO       GPIO_NUM_13
#define LCD_CS         GPIO_NUM_10
#define LCD_DC         GPIO_NUM_46
#define LCD_RST        GPIO_NUM_NC
#define LCD_BL         GPIO_NUM_45
#define LCD_INVERT     true
#define LCD_PCLK_HZ    (40 * 1000 * 1000)
// Landscape: rows and columns swapped, then mirrored as set here
#define LCD_MIRROR_X   false
#define LCD_MIRROR_Y   false

// FT6336 capacitive touch, I2C address 0x38 (shared with the ES8311 codec).
// It reports portrait coordinates; these turn them into the screen's
// (measured on an FNK0104B: screen x = raw y, screen y = 239 - raw x).
#define TOUCH_FT6336
#define TOUCH_SWAP_XY  true
#define TOUCH_INVERT_X false
#define TOUCH_INVERT_Y true
#define TOUCH_SDA      GPIO_NUM_16
#define TOUCH_SCL      GPIO_NUM_15
#define TOUCH_INT      GPIO_NUM_17
#define TOUCH_RST      GPIO_NUM_18

#else
#error "Set BOARD_CYD or BOARD_FNK0104 in platformio.ini"
#endif

#define LCD_H_RES 320  // landscape
#define LCD_V_RES 240
