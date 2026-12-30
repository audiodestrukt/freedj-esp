// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio_out.h"
#include "board.h"
#include "usb_audio.h"
#include "sdkconfig.h"
#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "esp_codec_dev.h"
#include "esp_codec_dev_defaults.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace audio_out {

static const char* TAG = "audio";
static esp_codec_dev_handle_t s_codec;
static i2c_master_bus_handle_t s_bus;
static i2s_chan_handle_t s_dacTx;

static volatile uint32_t s_xruns;

i2c_master_bus_handle_t i2cBus() { return s_bus; }
uint32_t xruns() { return s_xruns; }

// The DMA ran out of queued audio and played silence (auto_clear).
static bool IRAM_ATTR onSendOverflow(i2s_chan_handle_t, i2s_event_data_t*, void*)
{
    s_xruns = s_xruns + 1;
    return false;
}

// Speaker volume, kept in NVS ("audio"/"vol") so it holds across reboots and power-offs.
static int s_vol;

static int loadVolume(int dflt)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { nvs_flash_erase(); nvs_flash_init(); }
    nvs_handle_t h;
    int32_t v = dflt;
    if (nvs_open("audio", NVS_READONLY, &h) == ESP_OK) { nvs_get_i32(h, "vol", &v); nvs_close(h); }
    return v < 0 ? 0 : v > 100 ? 100 : (int)v;
}

int volume() { return s_vol; }

void setVolume(int v)
{
    v = v < 0 ? 0 : v > 100 ? 100 : v;
    if (v == s_vol) return;
    s_vol = v;
    if (s_codec) esp_codec_dev_set_out_vol(s_codec, v);
}

void setMuted(bool m)
{
    if (s_codec) esp_codec_dev_set_out_mute(s_codec, m);
    ESP_LOGI(TAG, "output %s", m ? "muted" : "on");
}

void saveVolume()
{
    nvs_handle_t h;
    if (nvs_open("audio", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_i32(h, "vol", s_vol);
    nvs_commit(h);
    nvs_close(h);
}

bool begin(uint32_t rate, int volume)
{
    volume = s_vol = loadVolume(volume);
    // I2S master, MCLK = 256 × fs, codec is the slave.
    i2s_chan_handle_t tx = nullptr;
    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    cc.auto_clear = true;  // underrun plays silence, not the stale buffer
    ESP_ERROR_CHECK(i2s_new_channel(&cc, &tx, nullptr));
    i2s_std_config_t sc = {};
    sc.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate);
    sc.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
    sc.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    sc.gpio_cfg.mclk = board::I2S_MCLK;
    sc.gpio_cfg.bclk = board::I2S_BCLK;
    sc.gpio_cfg.ws   = board::I2S_WS;
    sc.gpio_cfg.dout = board::I2S_DOUT;
    sc.gpio_cfg.din  = I2S_GPIO_UNUSED;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx, &sc));
    i2s_event_callbacks_t cbs = {};
    cbs.on_send_q_ovf = onSendOverflow;
    ESP_ERROR_CHECK(i2s_channel_register_event_callback(tx, &cbs, nullptr));
    ESP_ERROR_CHECK(i2s_channel_enable(tx));

    // Optional external PCM5102A DAC on I2S_NUM_1 (no MCLK needed)
    if constexpr (board::DAC_BCLK != GPIO_NUM_NC) {
        i2s_chan_config_t dac_cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
        dac_cc.auto_clear = true;
        if (i2s_new_channel(&dac_cc, &s_dacTx, nullptr) == ESP_OK) {
            i2s_std_config_t dac_sc = {};
            dac_sc.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(rate);
            dac_sc.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
            dac_sc.gpio_cfg.mclk = I2S_GPIO_UNUSED;
            dac_sc.gpio_cfg.bclk = board::DAC_BCLK;
            dac_sc.gpio_cfg.ws   = board::DAC_WS;
            dac_sc.gpio_cfg.dout = board::DAC_DOUT;
            dac_sc.gpio_cfg.din  = I2S_GPIO_UNUSED;
            if (i2s_channel_init_std_mode(s_dacTx, &dac_sc) == ESP_OK && i2s_channel_enable(s_dacTx) == ESP_OK) {
                ESP_LOGI(TAG, "PCM5102A I2S_NUM_1 up: %lu Hz (BCK=%d, DOUT=%d, LCK=%d)",
                         (unsigned long)rate, board::DAC_BCLK, board::DAC_DOUT, board::DAC_WS);
            } else {
                s_dacTx = nullptr;
            }
        }
    }

    i2c_master_bus_config_t bc = {};
    bc.i2c_port = I2C_NUM_0;
    bc.sda_io_num = board::I2C_SDA;
    bc.scl_io_num = board::I2C_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = true;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bc, &s_bus));

    audio_codec_i2c_cfg_t ic = {};
    ic.port = I2C_NUM_0;
#if CONFIG_IDF_TARGET_ESP32
    ic.addr = ES8388_CODEC_DEFAULT_ADDR;
#else
    ic.addr = ES8311_CODEC_DEFAULT_ADDR;
#endif
    ic.bus_handle = s_bus;
    const audio_codec_ctrl_if_t* ctrl = audio_codec_new_i2c_ctrl(&ic);

    audio_codec_i2s_cfg_t dc = {};
    dc.port = I2S_NUM_0;
    dc.tx_handle = tx;
    const audio_codec_data_if_t* data = audio_codec_new_i2s_data(&dc);

#if CONFIG_IDF_TARGET_ESP32
    // A1S Audio Kit: ES8388, headphone out on LOUT1/ROUT1, speaker amps on LOUT2/ROUT2.
    es8388_codec_cfg_t ec = {};
    ec.ctrl_if = ctrl;
    ec.gpio_if = audio_codec_new_gpio();
    ec.codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC;
    ec.master_mode = false;
    ec.pa_pin = board::PA_EN;
    ec.pa_reverted = board::PA_ACTIVE_LOW;
    ec.hw_gain.pa_voltage = 5.0;
    ec.hw_gain.codec_dac_voltage = 3.3;
    const audio_codec_if_t* codec = es8388_codec_new(&ec);
    constexpr const char* kCodec = "ES8388";
#else
    es8311_codec_cfg_t ec = {};
    ec.ctrl_if = ctrl;
    ec.gpio_if = audio_codec_new_gpio();
    ec.codec_mode = ESP_CODEC_DEV_WORK_MODE_DAC;
    ec.master_mode = false;
    ec.use_mclk = true;
    ec.pa_pin = board::PA_EN;
    ec.pa_reverted = board::PA_ACTIVE_LOW;
    ec.hw_gain.pa_voltage = 5.0;
    ec.hw_gain.codec_dac_voltage = 3.3;
    ec.mclk_div = I2S_MCLK_MULTIPLE_256;
    const audio_codec_if_t* codec = es8311_codec_new(&ec);
    constexpr const char* kCodec = "ES8311";
#endif
    if (!ctrl || !data || !codec) { ESP_LOGE(TAG, "codec interface setup failed"); return false; }

    esp_codec_dev_cfg_t dv = {};
    dv.dev_type = ESP_CODEC_DEV_TYPE_OUT;
    dv.codec_if = codec;
    dv.data_if = data;
    s_codec = esp_codec_dev_new(&dv);

    esp_codec_dev_sample_info_t si = {};
    si.bits_per_sample = 16;
    si.channel = 2;
    si.channel_mask = 0x03;
    si.sample_rate = rate;
    if (esp_codec_dev_open(s_codec, &si) != ESP_CODEC_DEV_OK) { ESP_LOGE(TAG, "codec open failed"); return false; }
    esp_codec_dev_set_out_vol(s_codec, volume);
#if CONFIG_IDF_TARGET_ESP32
    // The driver leaves LOUT2/ROUT2 at its lowest level (DACCONTROL26/27 = 0) and only
    // LOUT1/ROUT1 at 0 dB. The Audio Kit's jacks and amps use both pairs: set all four to 0 dB.
    {
        i2c_master_dev_handle_t dev = nullptr;
        i2c_device_config_t dc8 = {};
        dc8.dev_addr_length = I2C_ADDR_BIT_LEN_7;
        dc8.device_address = ES8388_CODEC_DEFAULT_ADDR >> 1;
        dc8.scl_speed_hz = 100000;
        if (i2c_master_bus_add_device(s_bus, &dc8, &dev) == ESP_OK) {
            for (uint8_t reg = 0x2E; reg <= 0x31; reg++) {     // DACCONTROL24..27
                const uint8_t w[2] = {reg, 0x1E};
                i2c_master_transmit(dev, w, 2, 50);
            }
            i2c_master_bus_rm_device(dev);
        }
    }
#endif
    ESP_LOGI(TAG, "%s up: %lu Hz, codec volume %d", kCodec, (unsigned long)rate, volume);
    return true;
}

void powerDown()
{
    if (s_codec) esp_codec_dev_close(s_codec);   // DAC off, PA pin to "off"
}

void write(const int16_t* lr, size_t frames)
{
    // The speaker/line out always plays. A USB sound card, when plugged in
    // (e.g. an XDJ in control mode), gets a copy. I2S DMA paces the audio loop.
    if (usb_audio::active()) usb_audio::write(lr, frames);
    if (s_dacTx) {
        size_t written = 0;
        i2s_channel_write(s_dacTx, lr, frames * 2 * sizeof(int16_t), &written, 0);
    }
    esp_codec_dev_write(s_codec, (void*)lr, frames * 2 * sizeof(int16_t));
}

} // namespace audio_out
