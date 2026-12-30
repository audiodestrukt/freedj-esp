// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#include "sdkconfig.h"
#include "esp_rom_gpio.h"
#include "hal/gpio_ll.h"

#if CONFIG_FREEDJ_BOARD_JC4880P443
#define LCD_BL_GPIO 23
#else
#define LCD_BL_GPIO 3
#endif

void bootloader_hooks_include(void) {}

void bootloader_before_init(void)
{
    esp_rom_gpio_pad_select_gpio(LCD_BL_GPIO);
    gpio_ll_output_enable(&GPIO, LCD_BL_GPIO);
    gpio_ll_set_level(&GPIO, LCD_BL_GPIO, 0);
}
