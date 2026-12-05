// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Freenove ESP32-S3 Display 2.8" (FNK0104AB; LCDWiki ES3C28P): ESP32-S3, 16 MB flash, 8 MB
// octal PSRAM. Pins from the ES3C28P spec (Freenove_ESP32_S3_Display/Datasheet) and
// Freenove's sketches (FNK0104AB_2P8_240x320_ILI9341 blocks).
#include "driver/gpio.h"

#define BOARD_NAME        "Freenove ESP32-S3 Display 2.8 (FNK0104AB)"

// ILI9341 IPS, 240x320, SPI. Reset is tied to the chip's EN.
#define LCD_W             240
#define LCD_H             320
#define LCD_SCK           GPIO_NUM_12
#define LCD_MOSI          GPIO_NUM_11
#define LCD_MISO          GPIO_NUM_13
#define LCD_CS            GPIO_NUM_10
#define LCD_DC            GPIO_NUM_46
#define LCD_BL            GPIO_NUM_45        // high = on

// I2C: FT6336 touch (0x38) and the ES8311 codec (0x18), shared
#define I2C_SDA           GPIO_NUM_16
#define I2C_SCL           GPIO_NUM_15
#define TOUCH_ADDR        0x38
#define TOUCH_RST         GPIO_NUM_18
#define TOUCH_INT         GPIO_NUM_17
#define CODEC_ADDR        0x18

// ES8311 codec into an FM8002E speaker amp
#define I2S_MCK           GPIO_NUM_4
#define I2S_BCK           GPIO_NUM_5
#define I2S_WS            GPIO_NUM_7
#define I2S_DOUT          GPIO_NUM_8         // to the codec's DAC
#define I2S_DIN           GPIO_NUM_6         // from its ADC (mic)
#define AMP_EN            GPIO_NUM_1         // low = amp on

// microSD, 4-bit SDMMC
#define SD_WIDTH          4
#define SD_CLK            GPIO_NUM_38
#define SD_CMD            GPIO_NUM_40
#define SD_D0             GPIO_NUM_39
#define SD_D1             GPIO_NUM_41
#define SD_D2             GPIO_NUM_48
#define SD_D3             GPIO_NUM_47

#define RGB_LED           GPIO_NUM_42        // WS2812
#define BAT_ADC_GPIO      GPIO_NUM_9         // through a 1:2 divider
