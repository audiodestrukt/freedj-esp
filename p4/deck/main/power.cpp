// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#include "power.h"
#include <atomic>
#include <initializer_list>
#include "audio_out.h"
#include "board.h"
#include "display.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace power {

static const char* TAG = "power";
static constexpr gpio_num_t kKey = GPIO_NUM_0;      // BOOT
static constexpr int kKeyHoldMs = 2000, kPlayHoldMs = 3000;
static volatile bool s_cancel;
static std::atomic<bool> s_request{false}, s_confirm{false};

void cancelHold() { s_cancel = true; }
bool takeRequest() { return s_request.exchange(false); }
void confirm() { s_confirm = true; }

static void hold(gpio_num_t p, int level)
{
    if (p == GPIO_NUM_NC) return;
    gpio_set_direction(p, GPIO_MODE_OUTPUT);
    gpio_set_level(p, level);
    gpio_hold_en(p);
}

static void off()
{
    ESP_LOGI(TAG, "powering off (BOOT starts it again)");
    display::sleep();
    audio_out::powerDown();
    // FT6336 to hibernate (register 0xA5 = 3); its reset pulse on the next boot wakes it
    i2c_master_dev_handle_t tp = nullptr;
    i2c_device_config_t dc = {};
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = 0x38;
    dc.scl_speed_hz = 100000;
    if (audio_out::i2cBus() && i2c_master_bus_add_device(audio_out::i2cBus(), &dc, &tp) == ESP_OK) {
        const uint8_t w[2] = {0xA5, 0x03};
        i2c_master_transmit(tp, w, 2, 50);
    }
    // keep the amp and backlight off through deep sleep
    hold(board::PA_EN, board::PA_ACTIVE_LOW ? 1 : 0);
    hold(board::LCD_BL, 0);
    gpio_deep_sleep_hold_en();
    // let go first, or it wakes at once
    while (gpio_get_level(kKey) == 0 || (board::PANEL_PLAY != GPIO_NUM_NC && gpio_get_level(board::PANEL_PLAY) == 0))
        vTaskDelay(pdMS_TO_TICKS(20));
    vTaskDelay(pdMS_TO_TICKS(100));
    // wake on BOOT or PLAY going low (both RTC pins), pulled up through the sleep
    uint64_t mask = 1ULL << kKey;
    if (board::PANEL_PLAY != GPIO_NUM_NC) mask |= 1ULL << board::PANEL_PLAY;
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    for (int p = 0; p < 64; p++)
        if (mask >> p & 1) { rtc_gpio_pullup_en((gpio_num_t)p); rtc_gpio_pulldown_dis((gpio_num_t)p); }
    esp_sleep_enable_ext1_wakeup(mask, ESP_EXT1_WAKEUP_ANY_LOW);
    esp_deep_sleep_start();
}

static void task(void*)
{
    int key = 0, play = 0;
    bool asked = false;   // this hold already asked: not again until both are let go
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(20));
        if (s_confirm) off();
        const bool keyDown = gpio_get_level(kKey) == 0;
        key = keyDown ? key + 20 : 0;
        const bool playDown = board::PANEL_PLAY != GPIO_NUM_NC && gpio_get_level(board::PANEL_PLAY) == 0;
        if (!playDown) { play = 0; s_cancel = false; }
        else if (!s_cancel) play += 20;
        if (!keyDown && !playDown) asked = false;
        if (!asked && (key >= kKeyHoldMs || play >= kPlayHoldMs)) { asked = true; s_request = true; }
    }
}

void begin()
{
    // after a wake, the pins are still held from the power-off: let them go
    gpio_deep_sleep_hold_dis();
    for (gpio_num_t p : {board::PA_EN, board::LCD_BL}) if (p != GPIO_NUM_NC) gpio_hold_dis(p);
    gpio_config_t c = {};
    c.pin_bit_mask = 1ULL << kKey;
    c.mode = GPIO_MODE_INPUT;
    c.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&c);
    xTaskCreatePinnedToCore(task, "power", 3072, nullptr, 2, nullptr, 0);
    ESP_LOGI(TAG, "power off: hold PLAY %d s (jog still) or BOOT %d s, then OK; PLAY or BOOT wakes",
             kPlayHoldMs / 1000, kKeyHoldMs / 1000);
}

} // namespace power
