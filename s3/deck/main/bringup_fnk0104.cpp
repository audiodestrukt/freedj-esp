// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
// Bring-up for the Freenove 2.8" S3 board (S3_BOARD=fnk0104): backlight on, I2C probe (touch,
// codec), SD mounted 4-bit, rekordbox tracks listed and a read speed test. No deck yet.
#include <stdio.h>
#include "board_pins.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "rekordbox.h"
#include "sd.h"

static const char* TAG = "fnk0104";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "%s bring-up", BOARD_NAME);
    gpio_set_direction(LCD_BL, GPIO_MODE_OUTPUT);
    gpio_set_level(LCD_BL, 1);
    gpio_set_direction(AMP_EN, GPIO_MODE_OUTPUT);
    gpio_set_level(AMP_EN, 1);                           // amp off
    gpio_set_direction(TOUCH_RST, GPIO_MODE_OUTPUT);
    gpio_set_level(TOUCH_RST, 0); vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(TOUCH_RST, 1); vTaskDelay(pdMS_TO_TICKS(300));

    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t bc = {};
    bc.i2c_port = I2C_NUM_0;
    bc.sda_io_num = I2C_SDA;
    bc.scl_io_num = I2C_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &bus));
    for (int a = 0x08; a < 0x78; a++)
        if (i2c_master_probe(bus, a, 20) == ESP_OK) ESP_LOGI(TAG, "i2c 0x%02X found%s", a,
            a == TOUCH_ADDR ? " (FT6336 touch)" : a == CODEC_ADDR ? " (ES8311 codec)" : "");

    if (!sd::begin()) return;
    int n = 0;
    std::string first;
    int64_t t0 = esp_timer_get_time();
    rekordbox::scan(sd::kMount, [&](const char* audio, const char*, float bpm) {
        if (n < 10) ESP_LOGI(TAG, "  %6.2f BPM  %s", bpm, audio);
        if (first.empty()) first = audio;
        n++;
        return true;
    });
    ESP_LOGI(TAG, "rekordbox: %d tracks on the card (scan %lld ms)", n, (esp_timer_get_time() - t0) / 1000);

    if (!first.empty()) {                                // sequential read speed, 32 KB reads
        FILE* f = fopen(first.c_str(), "rb");
        static char buf[32768];
        size_t total = 0, got;
        t0 = esp_timer_get_time();
        while (f && (got = fread(buf, 1, sizeof buf, f)) > 0 && total < 4 * 1024 * 1024) total += got;
        const int64_t us = esp_timer_get_time() - t0;
        if (f) fclose(f);
        ESP_LOGI(TAG, "read %u KB in %lld ms: %.2f MB/s", (unsigned)(total / 1024), us / 1000, total / (us / 1e6) / 1048576);
    }
}
