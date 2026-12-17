// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
// RTP L24 out (see aes67.h).
#include "aes67.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_netif_ip_addr.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "audio_out.h"
#include "net.h"
#include "prolink.h"

namespace aes67 {
namespace {
const char* TAG = "aes67";

constexpr int kFrames = 192;                     // 4.35 ms a packet at 44.1 kHz, as the XDJ sends
constexpr uint32_t kFifo = 8192;                 // frames tapped, not yet sent (186 ms; a power of two)
int16_t* s_fifo;                                 // 2 x kFifo, PSRAM
std::atomic<uint32_t> s_w{0}, s_r{0};            // frame counts, free-running (audio task writes, sender reads)
std::atomic<bool> s_on{false};
std::atomic<uint32_t> s_dst{0};                  // network byte order
std::atomic<uint16_t> s_port{0};                 // 0: by player number
TaskHandle_t s_task;
uint32_t s_rate = 44100;
// Counters (sender task, read by summary()).
std::atomic<uint32_t> s_packets{0}, s_dropped{0}, s_failed{0};

// Each player its own port, as freedj-overdeck's net_input = "auto" listens
// (its config.rs player_port): player 1 on 5004, 2 on 5006, ...
uint16_t portNow()
{
    const uint16_t p = s_port.load();
    if (p) return p;
    const uint8_t n = prolink::player();
    return (uint16_t)(5002 + 2 * (n ? n : 1));
}

void save(uint32_t ip, uint16_t port)
{
    nvs_handle_t h;
    if (nvs_open("aes67", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_u32(h, "ip", ip);
    nvs_set_u16(h, "port", port);
    nvs_commit(h);
    nvs_close(h);
}

void task(void*)
{
    const int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) { ESP_LOGE(TAG, "no socket"); vTaskDelete(nullptr); }
    static uint8_t* p = (uint8_t*)heap_caps_malloc(12 + kFrames * 6, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) { ESP_LOGE(TAG, "no memory"); vTaskDelete(nullptr); }
    uint16_t seq = (uint16_t)esp_random();
    uint32_t ts = esp_random();
    for (;;) {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));
        const bool on = s_on.load();
        const uint32_t ip = net::ip();
        while (s_w.load() - s_r.load() >= (uint32_t)kFrames) {
            const uint32_t r = s_r.load();
            if (on && ip && (s_port.load() || prolink::player())) {   // by player number: wait for one
                p[0] = 0x80; p[1] = 96;
                p[2] = seq >> 8; p[3] = seq;
                p[4] = ts >> 24; p[5] = ts >> 16; p[6] = ts >> 8; p[7] = ts;
                p[8] = 'F'; p[9] = 'D'; p[10] = 'J'; p[11] = 0x02;   // SSRC "FDJ\2" (the XDJ's is "FDJ\1")
                uint8_t* o = p + 12;
                for (int i = 0; i < kFrames; i++) {
                    const uint32_t k = ((r + i) & (kFifo - 1)) * 2;
                    for (int c = 0; c < 2; c++) {                  // 16 bits to 24, big-endian
                        const uint16_t v = (uint16_t)s_fifo[k + c];
                        *o++ = v >> 8; *o++ = (uint8_t)v; *o++ = 0;
                    }
                }
                sockaddr_in a = {};
                a.sin_family = AF_INET;
                a.sin_port = htons(portNow());
                a.sin_addr.s_addr = s_dst.load();
                if (sendto(s, p, 12 + kFrames * 6, 0, (sockaddr*)&a, sizeof a) < 0) s_failed++;
                s_packets++;
            }
            seq++;
            ts += kFrames;                                         // the clock runs on, sent or not
            s_r.store(r + kFrames);
        }
    }
}
} // namespace

void begin(uint32_t rate)
{
    s_rate = rate;
    s_fifo = (int16_t*)heap_caps_malloc(kFifo * 2 * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!s_fifo) s_fifo = (int16_t*)malloc(kFifo * 2 * sizeof(int16_t));
    if (!s_fifo) { ESP_LOGE(TAG, "no memory: no network audio"); return; }
    xTaskCreatePinnedToCore(task, "aes67", 3072, nullptr, 8, &s_task, 0);
    nvs_flash_init();
    nvs_handle_t h;
    uint32_t ip = 0;
    uint16_t port = 0;
    if (nvs_open("aes67", NVS_READONLY, &h) == ESP_OK) { nvs_get_u32(h, "ip", &ip); nvs_get_u16(h, "port", &port); nvs_close(h); }
    if (ip) start(ip, port);
    else ESP_LOGI(TAG, "off (serial: N<mixer's IP> + Enter to send the deck's audio there)");
}

void start(uint32_t ip, uint16_t port)
{
    save(ip, port);
    if (!ip) {
        if (s_on.exchange(false)) ESP_LOGI(TAG, "stopped after %u packets", (unsigned)s_packets.load());
        audio_out::setMuted(false);   // the deck's own output back
        return;
    }
    s_dst = ip;
    s_port = port;
    s_on = true;
    audio_out::setMuted(true);        // for now the mixer is the output: the deck's own DAC is muted
    ESP_LOGI(TAG, "L24/%u/2 to " IPSTR ":%u%s, %d frames a packet", (unsigned)s_rate, IP2STR((esp_ip4_addr_t*)&ip),
             portNow(), port ? "" : " (5002 + 2 x player)", kFrames);
}

bool startFrom(const char* text)
{
    while (*text == ' ') text++;
    if (!strcmp(text, "0") || !strcmp(text, "off")) { start(0, 0); return true; }
    unsigned a, b, c, d, port = 0;
    const int n = sscanf(text, "%u.%u.%u.%u:%u", &a, &b, &c, &d, &port);
    if (n < 4 || a > 255 || b > 255 || c > 255 || d > 255 || port > 65535) return false;
    start(a | b << 8 | c << 16 | d << 24, (uint16_t)port);
    return true;
}

void tap(const int16_t* lr, size_t frames)
{
    if (!s_fifo || !s_on.load(std::memory_order_relaxed)) return;
    const uint32_t w = s_w.load(std::memory_order_relaxed);
    if (w - s_r.load() + frames > kFifo) { s_dropped += frames; return; }   // sender fell behind: drop rather than wrap
    for (size_t i = 0; i < frames; i++) {
        const uint32_t k = ((w + i) & (kFifo - 1)) * 2;
        s_fifo[k] = lr[2 * i];
        s_fifo[k + 1] = lr[2 * i + 1];
    }
    s_w.store(w + frames);
    if (s_w.load() - s_r.load() >= (uint32_t)kFrames) xTaskNotifyGive(s_task);
}

bool running() { return s_on.load(); }

void summary(char* out, int n)
{
    if (!s_on.load()) { snprintf(out, n, "aes67 off"); return; }
    const uint32_t ip = s_dst.load();
    snprintf(out, n, "aes67 " IPSTR ":%u  %u packets, %u frames dropped, %u not sent", IP2STR((esp_ip4_addr_t*)&ip),
             portNow(), (unsigned)s_packets.load(), (unsigned)s_dropped.load(), (unsigned)s_failed.load());
}
} // namespace aes67
