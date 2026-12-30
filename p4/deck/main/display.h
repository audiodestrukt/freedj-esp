// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// The deck screen, picked at build time (menuconfig "freedj deck" > Screen):
//   4"   MSP4021: ST7796S 480x320 (landscape) over SPI, FT6336U touch
//   2.8" MSP2834: ILI9341V 320x240 (landscape) over SPI, FT6336G touch
//   4.3" JC4880P443: ST7701S 800x480 (landscape) over MIPI-DSI, GT911 touch
#include "sdkconfig.h"
#include "lvgl.h"

namespace display {

#if CONFIG_FREEDJ_SCREEN_ST7701
constexpr int W = 800, H = 480;             // landscape UI resolution
constexpr int PANEL_W = 480, PANEL_H = 800; // native portrait panel resolution
#elif CONFIG_FREEDJ_SCREEN_28
constexpr int W = 320, H = 240;
constexpr int PANEL_W = CONFIG_FREEDJ_SCREEN_PREVIEW ? 480 : 320;
constexpr int PANEL_H = CONFIG_FREEDJ_SCREEN_PREVIEW ? 320 : 240;
#else
constexpr int W = 480, H = 320;
constexpr int PANEL_W = 480, PANEL_H = 320;
#endif

lv_display_t* begin();
void addTouch();
void backlight(bool on);
void sleep();

} // namespace display
