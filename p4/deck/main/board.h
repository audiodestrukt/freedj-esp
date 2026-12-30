// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "sdkconfig.h"
#if CONFIG_IDF_TARGET_ESP32
#include "board_a1s.h"
#elif CONFIG_IDF_TARGET_ESP32S3
#include "board_s3_fnk0104.h"
#elif CONFIG_FREEDJ_BOARD_JC4880P443
#include "board_p4_jc4880p443.h"
#else
// Waveshare ESP32-P4-Module-DEV-KIT pin map
#include "driver/gpio.h"

namespace board {
constexpr gpio_num_t I2C_SDA = GPIO_NUM_7;
constexpr gpio_num_t I2C_SCL = GPIO_NUM_8;
constexpr gpio_num_t I2S_MCLK = GPIO_NUM_13;
constexpr gpio_num_t I2S_BCLK = GPIO_NUM_12;
constexpr gpio_num_t I2S_WS   = GPIO_NUM_10;
constexpr gpio_num_t I2S_DOUT = GPIO_NUM_9;
constexpr gpio_num_t I2S_DIN  = GPIO_NUM_11;
constexpr gpio_num_t PA_EN    = GPIO_NUM_53;
constexpr gpio_num_t DAC_BCLK = GPIO_NUM_NC;
constexpr gpio_num_t DAC_DOUT = GPIO_NUM_NC;
constexpr gpio_num_t DAC_WS   = GPIO_NUM_NC;
constexpr bool       PA_ACTIVE_LOW = false;
constexpr gpio_num_t SD_CLK = GPIO_NUM_43, SD_CMD = GPIO_NUM_44;
constexpr gpio_num_t SD_D0 = GPIO_NUM_39, SD_D1 = GPIO_NUM_40, SD_D2 = GPIO_NUM_41, SD_D3 = GPIO_NUM_42;
constexpr gpio_num_t LCD_SCK  = GPIO_NUM_21;
constexpr gpio_num_t LCD_MOSI = GPIO_NUM_20;
constexpr gpio_num_t LCD_CS   = GPIO_NUM_6;
constexpr gpio_num_t LCD_DC   = GPIO_NUM_5;
constexpr gpio_num_t LCD_RST  = GPIO_NUM_4;
constexpr gpio_num_t LCD_BL   = GPIO_NUM_3;
constexpr gpio_num_t TP_RST   = GPIO_NUM_2;
constexpr gpio_num_t TP_INT   = GPIO_NUM_23;
constexpr gpio_num_t JOG_ADC  = GPIO_NUM_23;
constexpr gpio_num_t PANEL_CUE   = GPIO_NUM_24;
constexpr gpio_num_t PANEL_PLAY  = GPIO_NUM_25;
constexpr gpio_num_t PANEL_PITCH = GPIO_NUM_22;
constexpr gpio_num_t ETH_PHY_RST = GPIO_NUM_51;
constexpr int        ETH_PHY_ADDR = 1;
} // namespace board
#endif
