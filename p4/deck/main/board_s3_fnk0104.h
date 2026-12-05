// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Freenove ESP32-S3 Display 2.8" (FNK0104AB; LCDWiki ES3C28P): ESP32-S3, 16 MB flash, 8 MB octal
// PSRAM, the same ILI9341V IPS panel + FT6336 touch as the MSP2834, ES8311 codec into an FM8002E
// amp, 4-bit microSD. Pins from the ES3C28P spec's pin table and Freenove's sketches
// (github.com/Freenove/Freenove_ESP32_S3_Display, FNK0104AB_2P8_240x320_ILI9341 blocks).
#include "driver/gpio.h"

namespace board {
// I2C: ES8311 (0x18), FT6336 touch (0x38), and the 4-pin I2C connector (an AS5600 jog: 0x36).
constexpr gpio_num_t I2C_SDA = GPIO_NUM_16;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_15;
constexpr gpio_num_t I2S_MCLK = GPIO_NUM_4;
constexpr gpio_num_t I2S_BCLK = GPIO_NUM_5;
constexpr gpio_num_t I2S_WS   = GPIO_NUM_7;
constexpr gpio_num_t I2S_DOUT = GPIO_NUM_8;    // S3 -> codec DSDIN
constexpr gpio_num_t I2S_DIN  = GPIO_NUM_6;    // codec ASDOUT -> S3 (mic)
constexpr gpio_num_t PA_EN    = GPIO_NUM_1;    // FM8002E shutdown: low = amp on
constexpr bool       PA_ACTIVE_LOW = true;
// microSD, 4-bit (any pins on the S3: GPIO matrix)
constexpr gpio_num_t SD_CLK = GPIO_NUM_38, SD_CMD = GPIO_NUM_40;
constexpr gpio_num_t SD_D0 = GPIO_NUM_39, SD_D1 = GPIO_NUM_41, SD_D2 = GPIO_NUM_48, SD_D3 = GPIO_NUM_47;

// ILI9341V 240x320 on SPI; reset is tied to the S3's EN.
constexpr gpio_num_t LCD_SCK  = GPIO_NUM_12;
constexpr gpio_num_t LCD_MOSI = GPIO_NUM_11;
constexpr gpio_num_t LCD_MISO = GPIO_NUM_NC;   // GPIO13 is wired; not read
constexpr gpio_num_t LCD_CS   = GPIO_NUM_10;
constexpr gpio_num_t LCD_DC   = GPIO_NUM_46;
constexpr gpio_num_t LCD_RST  = GPIO_NUM_NC;
constexpr gpio_num_t LCD_BL   = GPIO_NUM_45;   // high = on
constexpr gpio_num_t TP_RST   = GPIO_NUM_18;
constexpr gpio_num_t TP_INT   = GPIO_NUM_17;   // not used (polled)
// Touch calibration: screen = affine(rotated touch). The FT6336's area doesn't match the panel's
// (taps landed ~21 px off on average, squeezed most top to bottom); fitted from five crosshairs
// tapped three times each (ui::touchTest, long-press MENU), leaving ~7 px (a fingertip's wobble).
// x' = a x + b y + c,  y' = d x + e y + f
constexpr float TOUCH_CAL[6] = {1.0827f, -0.0140f, -8.35f, 0.0450f, 1.2576f, -39.99f};

// Panel controls on the 4-pin expansion header (GPIO 2, 3, 14, 21): buttons to GND.
constexpr gpio_num_t PANEL_CUE   = GPIO_NUM_21;
constexpr gpio_num_t PANEL_PLAY  = GPIO_NUM_14;
constexpr gpio_num_t PANEL_PITCH = GPIO_NUM_2;   // ADC1 ch 1: the pot's wiper (floats, and wanders, if not wired)
constexpr gpio_num_t JOG_ADC     = GPIO_NUM_NC;  // the AS5600 goes on I2C

// Battery: voltage through a 200k/200k divider (ADC1 ch 8). CHRG: the TP4054's charge pin, not
// wired on the stock board; a wire from it to GPIO3 (expansion pin 2) makes the bolt exact.
constexpr gpio_num_t BAT_ADC  = GPIO_NUM_9;
constexpr gpio_num_t BAT_CHRG = GPIO_NUM_3;
} // namespace board
