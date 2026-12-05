// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
// Battery gauge + charging indicator. See battery.h.
#include "battery.h"
#include <algorithm>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/usb_serial_jtag.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "board.h"
#include "panel_gpio.h"

namespace battery {
namespace {
const char* TAG = "battery";

constexpr int kPeriodMs = 2000;
constexpr int kOver = 16;            // ADC reads averaged per sample
constexpr float kAlpha = 0.25f;      // sample low-pass (~8 s): the amp's load swings it
constexpr int kTrendN = 60;          // 2 min of samples for the rising-voltage guess
constexpr int kRiseMv = 25;          // climbed this much over kTrendN samples: charging
constexpr int kJumpMv = 60;          // a step this big, held two samples: charger plugged in or out
constexpr int kSettle = 5;           // samples after plugging in before the step is measured (10 s)
constexpr int kStepMv = 150, kStepMin = 30, kStepMax = 400;   // the plug-in step: default, limits
constexpr int kChargeMa = 300;       // TP4054 with R_PROG 3.3k: 1000 V / 3.3k
constexpr int kLoadMa = 200;         // the deck running (backlight, S3, codec, amp idle): an estimate
constexpr int kCvMv = 4180;          // the charger's constant-voltage phase
constexpr int kCreepSamples = 30;    // 1 % per minute in that phase
constexpr int kNoBattMv = 2500;      // below: nothing on JP1

// LiPo at rest, mV -> %. Under load (playing) it reads a few % low; charging, high.
constexpr int kCurve[][2] = {{3300, 0}, {3500, 5}, {3600, 10}, {3700, 22}, {3750, 35}, {3800, 48},
                             {3850, 60}, {3900, 70}, {4000, 82}, {4100, 92}, {4200, 100}};

portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
Reading s_now;
adc_oneshot_unit_handle_t s_adc;
adc_channel_t s_ch;
adc_cali_handle_t s_cali;

int pctFor(int mv)
{
    constexpr int n = sizeof kCurve / sizeof kCurve[0];
    if (mv <= kCurve[0][0]) return 0;
    for (int i = 1; i < n; i++)
        if (mv < kCurve[i][0])
            return kCurve[i - 1][1] + (mv - kCurve[i - 1][0]) * (kCurve[i][1] - kCurve[i - 1][1]) /
                                          (kCurve[i][0] - kCurve[i - 1][0]);
    return 100;
}

int sampleMv()
{
    int sum = 0, n = 0;
    for (int i = 0; i < kOver; i++) {
        int raw, mv;
        if (adc_oneshot_read(s_adc, s_ch, &raw) != ESP_OK) continue;
        if (s_cali && adc_cali_raw_to_voltage(s_cali, raw, &mv) == ESP_OK) sum += mv;
        else sum += raw * 3100 / 4095;
        n++;
    }
    return n ? 2 * sum / n : 0;   // 200k / 200k divider
}

// The plug-in step, kept in NVS: measured once, it holds across reboots and power-offs.
int loadStep()
{
    nvs_handle_t h;
    int32_t v = kStepMv;
    if (nvs_open("battery", NVS_READONLY, &h) == ESP_OK) { nvs_get_i32(h, "step", &v); nvs_close(h); }
    return std::clamp((int)v, kStepMin, kStepMax);
}

void saveStep(int mv)
{
    nvs_handle_t h;
    if (nvs_open("battery", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_i32(h, "step", mv);
    nvs_commit(h);
    nvs_close(h);
}

void task(void*)
{
    int h[3];                       // raw samples, newest first (the jump check)
    for (int& x : h) x = sampleMv();
    float ema = h[0];
    int trend[kTrendN], ti = 0, filled = 0;
    bool wired = false, jumped = false, wasPlugged = false;
    int stepMv = loadStep(), before = 0, settle = 0;   // settle: samples left until the step is measured
    int shown = -1, cvSamples = 0;
    for (;;) {
        const int mv = sampleMv();
        h[2] = h[1]; h[1] = h[0]; h[0] = mv;
        // The charger coming or going moves the battery's voltage by a step (the charge current
        // goes in, and the board's load moves off the battery onto USB): kJumpMv, held two samples.
        const int prev = (int)ema;
        if (std::min(h[0], h[1]) - h[2] > kJumpMv)      { jumped = true;  ema = (h[0] + h[1]) / 2; }
        else if (h[2] - std::max(h[0], h[1]) > kJumpMv) { jumped = false; ema = (h[0] + h[1]) / 2; }
        else ema += kAlpha * (mv - ema);
        const int now = (int)ema;
        const int old = filled == kTrendN ? trend[ti] : now;
        trend[ti] = now; ti = (ti + 1) % kTrendN;
        if (filled < kTrendN) filled++;

        const bool pinLow = gpio_get_level(board::BAT_CHRG) == 0;
        if (pinLow && !wired) { wired = true; ESP_LOGI(TAG, "CHRG wire seen on GPIO %d", board::BAT_CHRG); }
        const bool usb = usb_serial_jtag_is_connected();
        const bool plugged = wired ? pinLow : usb || jumped || now - old >= kRiseMv;
        // Plugged in: measure the step once it has settled; it's what the charge current and the
        // load add to the voltage, and comes off it while charging.
        if (shown < 0) wasPlugged = plugged;   // already plugged in at boot: no step to measure
        if (plugged && !wasPlugged) { before = std::min(prev, h[2]); settle = kSettle; cvSamples = 0; }
        if (settle && --settle == 0 && plugged) {
            stepMv = std::clamp(now - before, kStepMin, kStepMax);
            ESP_LOGI(TAG, "plugged in: %d -> %d mV, charge offset %d mV", before, now, stepMv);
            saveStep(stepMv);
        }
        if (!plugged && wasPlugged) ESP_LOGI(TAG, "unplugged: %d mV", now);
        wasPlugged = plugged;

        // Open-circuit estimate: on battery the load pulls the voltage down, charging the current
        // pushes it up; the step is both, split by the currents (load estimated).
        const int ocv = plugged ? now - stepMv * kChargeMa / (kChargeMa + kLoadMa)
                                : now + stepMv * kLoadMa / (kChargeMa + kLoadMa);
        int pct = pctFor(ocv);
        // Constant-voltage phase (4.2 V reached): the current tapers for most of an hour and the
        // voltage says nothing more: creep 1 % a minute to 100.
        if (plugged && now >= kCvMv) { cvSamples++; pct = std::max(pct, shown + cvSamples / kCreepSamples); }
        else cvSamples = 0;
        // Only down on battery, only up while charging: plugging in or out doesn't swing it.
        if (now < kNoBattMv) shown = -1;
        else if (shown < 0) shown = pct;
        else shown = std::clamp(plugged ? std::max(shown, pct) : std::min(shown, pct), 0, 100);
        if (cvSamples >= kCreepSamples) cvSamples = 0;   // one step per minute

        Reading r;
        r.mv = now;
        r.stepMv = stepMv;
        r.chrgWired = wired;
        r.pct = shown;
        r.charging = shown >= 0 && plugged && (wired || shown < 100);
        taskENTER_CRITICAL(&s_mux);
        s_now = r;
        taskEXIT_CRITICAL(&s_mux);
        vTaskDelay(pdMS_TO_TICKS(kPeriodMs));
    }
}
} // namespace

void begin()
{
    gpio_config_t c = {};
    c.pin_bit_mask = 1ULL << board::BAT_CHRG;
    c.mode = GPIO_MODE_INPUT;
    c.pull_up_en = GPIO_PULLUP_ENABLE;   // CHRG is open drain; unwired reads high (not charging)
    gpio_config(&c);

    adc_unit_t unit;
    if (adc_oneshot_io_to_channel(board::BAT_ADC, &unit, &s_ch) != ESP_OK || !(s_adc = panel_gpio::adcUnit(unit))) {
        ESP_LOGE(TAG, "no ADC on GPIO %d: no battery gauge", board::BAT_ADC);
        return;
    }
    adc_oneshot_chan_cfg_t cc = {};
    cc.atten = ADC_ATTEN_DB_12;
    cc.bitwidth = ADC_BITWIDTH_12;
    adc_oneshot_config_channel(s_adc, s_ch, &cc);
    adc_cali_curve_fitting_config_t cf = {};
    cf.unit_id = unit;
    cf.chan = s_ch;
    cf.atten = ADC_ATTEN_DB_12;
    cf.bitwidth = ADC_BITWIDTH_12;
    if (adc_cali_create_scheme_curve_fitting(&cf, &s_cali) != ESP_OK) s_cali = nullptr;
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
    xTaskCreatePinnedToCore(task, "battery", 3072, nullptr, 2, nullptr, 0);
    ESP_LOGI(TAG, "gauge on GPIO %d (ADC%d ch %d, %s), CHRG on GPIO %d", board::BAT_ADC, (int)unit + 1, (int)s_ch,
             s_cali ? "calibrated" : "uncalibrated", board::BAT_CHRG);
}

Reading read()
{
    taskENTER_CRITICAL(&s_mux);
    Reading r = s_now;
    taskEXIT_CRITICAL(&s_mux);
    return r;
}
} // namespace battery
