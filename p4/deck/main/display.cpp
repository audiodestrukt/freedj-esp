// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#include "display.h"

#include <string.h>
#include <initializer_list>
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#if CONFIG_FREEDJ_SCREEN_28 && !CONFIG_FREEDJ_SCREEN_PREVIEW
#include "esp_lcd_ili9341.h"
#else
#include "esp_lcd_st7796.h"
#endif
#include "esp_lcd_touch_ft5x06.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "audio_out.h"
#include "board.h"

namespace display {

static const char* TAG = "display";
static esp_lcd_panel_handle_t s_panel;
static esp_lcd_touch_handle_t s_touch;
static lv_display_t* s_disp;
static constexpr int kStripRows = 40;  // LVGL draw buffer height (x2, internal DMA RAM)
#if CONFIG_IDF_TARGET_ESP32
static constexpr int kSpiHz = 4 * 1000 * 1000;    // A1S: clean at 4, not 8 (colour sweep, 2026-11-07)
#else
static constexpr int kSpiHz = 40 * 1000 * 1000;
#endif
#if CONFIG_IDF_TARGET_ESP32
static constexpr spi_host_device_t kHost = SPI3_HOST;   // VSPI
#else
static constexpr spi_host_device_t kHost = SPI2_HOST;
#endif  // fine on ~15 cm jumpers; drop to 20 if the image corrupts

// LVGL's default wait for a finished SPI transfer is `while (flushing);`,
// which kept core 0 at ~100 % while the waveform scrolled. Instead the
// LVGL task sleeps on this semaphore and the transfer-done ISR wakes it,
// leaving core 0 free for the loader, USB and (later) the network.
static SemaphoreHandle_t s_flushDone;

static bool IRAM_ATTR onFlushDone(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*)
{
    BaseType_t woke = pdFALSE;
    xSemaphoreGiveFromISR(s_flushDone, &woke);
    return woke == pdTRUE;
}

static void waitFlush(lv_display_t*)
{
    // Called once per flush while it's in flight; LVGL clears `flushing`.
    if (xSemaphoreTake(s_flushDone, pdMS_TO_TICKS(200)) != pdTRUE) ESP_LOGW(TAG, "flush timeout");
}

static void probeI2c()
{
    i2c_master_bus_handle_t bus = audio_out::i2cBus();
    if (!bus) return;
    char found[128] = ""; int n = 0;
    for (int a = 0x08; a < 0x78; a++)
        if (i2c_master_probe(bus, a, 20) == ESP_OK)
            n += snprintf(found + n, sizeof found - n, " 0x%02X", a);
    ESP_LOGI(TAG, "I2C devices:%s  (0x18 codec, 0x38 touch)", n ? found : " none");
}

static void beginTouch()
{
    i2c_master_bus_handle_t bus = audio_out::i2cBus();
    if (!bus) { ESP_LOGW(TAG, "no I2C bus, touch disabled"); return; }
    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_i2c_config_t ioc = {};    // ESP_LCD_TOUCH_IO_I2C_FT5x06_CONFIG is C-only
    ioc.dev_addr = ESP_LCD_TOUCH_IO_I2C_FT5x06_ADDRESS;
    ioc.scl_speed_hz = 400000;
    ioc.control_phase_bytes = 1;
    ioc.lcd_cmd_bits = 8;
    ioc.flags.disable_control_phase = 1;
    if (esp_lcd_new_panel_io_i2c(bus, &ioc, &io) != ESP_OK) { ESP_LOGW(TAG, "touch io failed"); return; }
    esp_lcd_touch_config_t tc = {};
    tc.x_max = PANEL_H;         // native portrait coordinates
    tc.y_max = PANEL_W;
    tc.rst_gpio_num = board::TP_RST;
    // INT is wired but not used: LVGL polls touch every refresh anyway, and on
    // jumper wires the SPI clock couples into INT. Each false edge woke LVGL
    // through an event group (handled by the FreeRTOS timer task), which cost
    // ~25 % of a core while the waveform scrolled.
    tc.int_gpio_num = GPIO_NUM_NC;
#if CONFIG_IDF_TARGET_ESP32S3
    // The Freenove board: the same rotation, done here, then its calibration (board header).
    tc.process_coordinates = [](esp_lcd_touch_handle_t, uint16_t* x, uint16_t* y, uint16_t*, uint8_t* n, uint8_t) {
        const float* k = board::TOUCH_CAL;
        for (int i = 0; i < *n; i++) {
            const float sx = (float)(PANEL_W - y[i]), sy = (float)x[i];   // mirror y, swap
            const float cx = k[0] * sx + k[1] * sy + k[2], cy = k[3] * sx + k[4] * sy + k[5];
            x[i] = (uint16_t)(cx < 0 ? 0 : cx > W - 1 ? W - 1 : cx);
            y[i] = (uint16_t)(cy < 0 ? 0 : cy > H - 1 ? H - 1 : cy);
        }
    };
#else
    tc.flags.swap_xy = 1;       // landscape; mirror runs before the swap, so
    tc.flags.mirror_y = 1;      // raw y (screen x) is flipped to match the panel
#endif
    if (esp_lcd_touch_new_i2c_ft5x06(io, &tc, &s_touch) != ESP_OK) {
        ESP_LOGW(TAG, "FT6336U not answering — check CTP_SDA/SCL/RST wires");
        s_touch = nullptr;
        return;
    }
    ESP_LOGI(TAG, "touch up");
}

lv_display_t* begin()
{
    if constexpr (board::LCD_BL != GPIO_NUM_NC) {     // the A1S ties the LED to 3V3
        gpio_config_t bl = {};
        bl.pin_bit_mask = 1ULL << (board::LCD_BL < 0 ? 0 : board::LCD_BL);
        bl.mode = GPIO_MODE_OUTPUT;
        gpio_config(&bl);
        gpio_set_level(board::LCD_BL, 0);
    }

    spi_bus_config_t bus = {};
    bus.sclk_io_num = board::LCD_SCK;
    bus.mosi_io_num = board::LCD_MOSI;
#if CONFIG_IDF_TARGET_ESP32
    bus.miso_io_num = board::LCD_MISO;
#else
    bus.miso_io_num = -1;
#endif
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.max_transfer_sz = PANEL_W * kStripRows * 2;
    if (spi_bus_initialize(kHost, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return nullptr;
#if CONFIG_IDF_TARGET_ESP32
    if (board::LCD_MISO != GPIO_NUM_NC) gpio_pullup_en(board::LCD_MISO);   // an undriven SDO reads FF, not 00
#endif
    esp_lcd_panel_io_handle_t io = nullptr;
    esp_lcd_panel_io_spi_config_t ioc = {};
    ioc.cs_gpio_num = board::LCD_CS;
    ioc.dc_gpio_num = board::LCD_DC;
    ioc.spi_mode = 0;
    ioc.pclk_hz = kSpiHz;
    ioc.trans_queue_depth = 4;
    ioc.lcd_cmd_bits = 8;
    ioc.lcd_param_bits = 8;
    if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)kHost, &ioc, &io) != ESP_OK) return nullptr;
#if CONFIG_IDF_TARGET_ESP32
    // The A1S header lines are load-limited: the clean clock scales with pad
    // drive (weakest: 0.5 MHz, strongest on SCK/MOSI only: 2, on all four: 4).
    for (gpio_num_t p : {board::LCD_SCK, board::LCD_MOSI, board::LCD_CS, board::LCD_DC})
        gpio_set_drive_capability(p, GPIO_DRIVE_CAP_3);
#endif

    esp_lcd_panel_dev_config_t pc = {};
    pc.reset_gpio_num = board::LCD_RST;
    pc.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
    pc.bits_per_pixel = 16;
#if CONFIG_FREEDJ_SCREEN_28 && !CONFIG_FREEDJ_SCREEN_PREVIEW
    // The IPS ILI9341V wants inverted colours (LCDwiki's init sends INVON, 0x21).
    if (esp_lcd_new_panel_ili9341(io, &pc, &s_panel) != ESP_OK) return nullptr;
    constexpr bool kInvert = true;
    constexpr const char* kChip = "ILI9341V";
#else
    if (esp_lcd_new_panel_st7796(io, &pc, &s_panel) != ESP_OK) return nullptr;
    constexpr bool kInvert = false;
    constexpr const char* kChip = "ST7796S";
#endif
    esp_lcd_panel_reset(s_panel);
#if CONFIG_IDF_TARGET_ESP32
    vTaskDelay(pdMS_TO_TICKS(150));   // A1S: setup straight after reset left the panel white
#endif
    esp_lcd_panel_init(s_panel);
    esp_lcd_panel_invert_color(s_panel, kInvert);
    esp_lcd_panel_disp_on_off(s_panel, true);
    ESP_LOGI(TAG, "%s up: %dx%d, SPI %d MHz", kChip, PANEL_W, PANEL_H, kSpiHz / 1000000);

    lvgl_port_cfg_t lc = {};
    lc.task_priority = 3;           // below the loader (4) on core 0
    lc.task_stack = 8192;
    lc.task_affinity = 0;           // keep LVGL off the audio core
    lc.task_max_sleep_ms = 500;
    lc.task_stack_caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT;
    lc.timer_period_ms = 5;
    if (lvgl_port_init(&lc) != ESP_OK) return nullptr;

    lvgl_port_display_cfg_t dc = {};
    dc.io_handle = io;
    dc.panel_handle = s_panel;
    dc.buffer_size = W * kStripRows;
    dc.double_buffer = true;
    dc.hres = W;
    dc.vres = H;
    // Landscape with the module's pin header on the left, as it sits in the
    // case. Verified with the test bars on the 4"; the 2.8" (same LCDwiki
    // layout, header at the panel's bottom) starts from the same flags.
    dc.rotation.swap_xy = true;
    dc.rotation.mirror_x = true;
    dc.rotation.mirror_y = true;
    dc.color_format = LV_COLOR_FORMAT_RGB565;
    dc.flags.buff_dma = 1;
    dc.flags.swap_bytes = 1;        // panel takes big-endian RGB565
    lv_display_t* disp = lvgl_port_add_disp(&dc);
    if (!disp) return nullptr;
#if CONFIG_FREEDJ_SCREEN_PREVIEW
    // LVGL only draws the top-left W x H: blank the rest of the panel once.
    // Under the LVGL lock so its first flush can't interleave with these writes.
    if (uint16_t* black = (uint16_t*)heap_caps_calloc(PANEL_W * kStripRows, 2, MALLOC_CAP_DMA); black && lvgl_port_lock(0)) {
        for (int y = 0; y < PANEL_H; y += kStripRows) {
            if (y >= H) esp_lcd_panel_draw_bitmap(s_panel, 0, y, PANEL_W, y + kStripRows, black);
            else esp_lcd_panel_draw_bitmap(s_panel, W, y, PANEL_W, y + kStripRows, black);
            vTaskDelay(pdMS_TO_TICKS(5));
        }
        vTaskDelay(pdMS_TO_TICKS(20));
        lvgl_port_unlock();
        heap_caps_free(black);
    }
    ESP_LOGI(TAG, "2.8\" preview: UI in the top-left %dx%d", W, H);
#endif
    // Replace the port's busy-wait flush handshake with a sleeping one.
    s_flushDone = xSemaphoreCreateBinary();
    lvgl_port_lock(0);
    esp_lcd_panel_io_callbacks_t cbs = {};
    cbs.on_color_trans_done = onFlushDone;
    esp_lcd_panel_io_register_event_callbacks(io, &cbs, nullptr);
    lv_display_set_flush_wait_cb(disp, waitFlush);
    lvgl_port_unlock();

    s_disp = disp;
    return disp;            // backlight stays off until something is drawn (backlight())
}

void addTouch()
{
    probeI2c();
    beginTouch();
    if (s_touch && s_disp) {
        lvgl_port_touch_cfg_t tc = {};
        tc.disp = s_disp;
        tc.handle = s_touch;
        lv_indev_t* in = lvgl_port_add_touch(&tc);
        // Every press and release in the log: the screen point and what it hit (a label's text,
        // or its parent's first label for a button), to check the touch lines up with the panel.
        if (in) lv_indev_add_event_cb(in, [](lv_event_t* e) {
            lv_indev_t* in = (lv_indev_t*)lv_event_get_target(e);
            lv_point_t p;
            lv_indev_get_point(in, &p);
            lv_obj_t* o = lv_indev_get_active_obj();
            const char* what = "-";
            if (o && lv_obj_check_type(o, &lv_label_class)) what = lv_label_get_text(o);
            else if (o && lv_obj_get_child_count(o) && lv_obj_check_type(lv_obj_get_child(o, 0), &lv_label_class))
                what = lv_label_get_text(lv_obj_get_child(o, 0));
            else if (o) what = o == lv_screen_active() ? "(screen)" : "(object)";
            ESP_LOGI(TAG, "touch %s %3d,%3d  %s", lv_event_get_code(e) == LV_EVENT_PRESSED ? "down" : "up  ",
                     (int)p.x, (int)p.y, what);
        }, LV_EVENT_PRESSED, nullptr);
    }
}

void backlight(bool on) { if constexpr (board::LCD_BL != GPIO_NUM_NC) gpio_set_level(board::LCD_BL, on); }

void sleep()
{
    backlight(false);
    if (!s_panel) return;
    lvgl_port_lock(0);                       // no flush while the panel goes to sleep
    esp_lcd_panel_disp_on_off(s_panel, false);
    esp_lcd_panel_disp_sleep(s_panel, true);
}

} // namespace display
