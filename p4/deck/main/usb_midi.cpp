// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
// USB MIDI host (see usb_midi.h). Logs every device that enumerates, claims
// the first MIDI streaming interface, and forwards its event packets.

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "usb/usb_host.h"
#include "hal/usb_dwc_ll.h"
#include "usb_midi.h"

static const char *TAG = "usb";

typedef struct {
    usb_host_client_handle_t client;
    usb_device_handle_t      dev;   // the MIDI device, if any
    usb_transfer_t          *xfer;
    uint8_t                  iface;
    uint8_t                  ep_out;
    bool                     gone;
    uint16_t                 vid;    // USB vendor of the MIDI device
} probe_t;

static probe_t P;
static usb_midi::PacketFn s_onPacket;

static void xfer_cb(usb_transfer_t *t)
{
    if (t->status == USB_TRANSFER_STATUS_COMPLETED) {
        for (int i = 0; i + 3 < t->actual_num_bytes; i += 4)
            if (t->data_buffer[i] & 0x0F) s_onPacket(t->data_buffer + i);
        if (!P.gone && usb_host_transfer_submit(t) == ESP_OK) return;
    } else {
        ESP_LOGW(TAG, "transfer ended, status %d", t->status);
    }
    usb_host_transfer_free(t);
    P.xfer = NULL;
}

// Walk the config descriptor for an Audio(1)/MIDI-streaming(3) interface and
// its bulk IN endpoint.
//static bool find_midi_in(const usb_config_desc_t *cfg, uint8_t *iface, uint8_t *alt,
//                         uint8_t *ep, uint16_t *mps)
//{
//    const uint8_t *b = (const uint8_t *)cfg;
//    bool in_midi = false;
//    for (int off = 0; off < cfg->wTotalLength && b[off]; off += b[off]) {
//        const uint8_t *d = b + off;
//        if (d[1] == USB_B_DESCRIPTOR_TYPE_INTERFACE) {
//            in_midi = d[5] == 0x01 && d[6] == 0x03;
//            if (in_midi) { *iface = d[2]; *alt = d[3]; }
//        } else if (in_midi && d[1] == USB_B_DESCRIPTOR_TYPE_ENDPOINT &&
//                   (d[2] & 0x80) && (d[3] & 0x03) == USB_BM_ATTRIBUTES_XFER_BULK) {
//            *ep = d[2];
//            *mps = d[4] | (d[5] << 8);
//            return true;
//        }
//    }
//    return false;
//}

static bool find_midi_eps(const usb_config_desc_t *cfg, uint8_t *iface, uint8_t *alt,
                          uint8_t *ep_in, uint16_t *mps_in, uint8_t *ep_out)
{
    const uint8_t *b = (const uint8_t *)cfg;
    bool in_midi = false;
    *ep_in = 0; *ep_out = 0;
    for (int off = 0; off < cfg->wTotalLength && b[off]; off += b[off]) {
        const uint8_t *d = b + off;
        if (d[1] == USB_B_DESCRIPTOR_TYPE_INTERFACE) {
            if (in_midi && *ep_in) return true;
            in_midi = (d[5] == 0x01 && d[6] == 0x03);
            if (in_midi) { *iface = d[2]; *alt = d[3]; }
        } else if (in_midi && d[1] == USB_B_DESCRIPTOR_TYPE_ENDPOINT &&
                   (d[3] & 0x03) == USB_BM_ATTRIBUTES_XFER_BULK) {
            if (d[2] & 0x80) {
                *ep_in = d[2];
                *mps_in = d[4] | (d[5] << 8);
            } else {
                *ep_out = d[2];
            }
        }
    }
    return *ep_in != 0;
}


static void print_str(const char *what, const usb_str_desc_t *s)
{
    if (!s) return;
    char buf[64]; int n = 0;
    for (int i = 0; i < (s->bLength - 2) / 2 && n < (int)sizeof buf - 1; i++)
        buf[n++] = s->wData[i] < 128 ? (char)s->wData[i] : '?';
    buf[n] = 0;
    ESP_LOGI(TAG, "  %s: %s", what, buf);
}

// Every interface and endpoint of the active config, so an unknown controller
// (e.g. a Pioneer player in its computer-control mode) shows what it is.
static void dump_config(const usb_config_desc_t *cfg)
{
    int off = 0;
    const usb_standard_desc_t *d = (const usb_standard_desc_t *)cfg;
    ESP_LOGI(TAG, "  config: %d interface(s), %d bytes", cfg->bNumInterfaces, cfg->wTotalLength);
    while ((d = usb_parse_next_descriptor(d, cfg->wTotalLength, &off)) != nullptr) {
        if (d->bDescriptorType == USB_B_DESCRIPTOR_TYPE_INTERFACE) {
            const usb_intf_desc_t *i = (const usb_intf_desc_t *)d;
            ESP_LOGI(TAG, "  iface %d alt %d: class %02X sub %02X proto %02X, %d endpoint(s)",
                     i->bInterfaceNumber, i->bAlternateSetting, i->bInterfaceClass,
                     i->bInterfaceSubClass, i->bInterfaceProtocol, i->bNumEndpoints);
        } else if (d->bDescriptorType == USB_B_DESCRIPTOR_TYPE_ENDPOINT) {
            const usb_ep_desc_t *e = (const usb_ep_desc_t *)d;
            static const char *kType[] = {"control", "iso", "bulk", "interrupt"};
            ESP_LOGI(TAG, "    ep 0x%02X %s %s, %d bytes, interval %d", e->bEndpointAddress,
                     (e->bEndpointAddress & 0x80) ? "IN" : "OUT", kType[e->bmAttributes & 3],
                     e->wMaxPacketSize, e->bInterval);
        } else if (d->bDescriptorType == 0x21) {   // HID class descriptor
            const uint8_t *h = (const uint8_t *)d;
            ESP_LOGI(TAG, "    HID: report descriptor %d bytes", h[7] | (h[8] << 8));
        }
    }
}

static void on_new_dev(uint8_t addr)
{
    usb_device_handle_t dev;
    if (usb_host_device_open(P.client, addr, &dev) != ESP_OK) {
        ESP_LOGW(TAG, "addr %d: open failed", addr);
        return;
    }
    const usb_device_desc_t *dd; usb_device_info_t info;
    usb_host_get_device_descriptor(dev, &dd);
    usb_host_device_info(dev, &info);
    ESP_LOGI(TAG, "device @%d  %04X:%04X  class %02X  %s-speed", addr,
             dd->idVendor, dd->idProduct, dd->bDeviceClass,
             info.speed == USB_SPEED_HIGH ? "high" : info.speed == USB_SPEED_FULL ? "full" : "low");
    print_str("maker", info.str_desc_manufacturer);
    print_str("product", info.str_desc_product);

    const usb_config_desc_t *cfg;
    uint8_t iface, alt, ep, ep_out = 0; uint16_t mps;
    if (usb_host_get_active_config_descriptor(dev, &cfg) == ESP_OK) dump_config(cfg);
    if (P.dev || usb_host_get_active_config_descriptor(dev, &cfg) != ESP_OK ||
        !find_midi_eps(cfg, &iface, &alt, &ep, &mps, &ep_out)) {
        usb_host_device_close(P.client, dev);
        return;
    }
    ESP_LOGI(TAG, "  MIDI streaming: interface %d, bulk IN 0x%02X, OUT 0x%02X, %d-byte packets",
             iface, ep, ep_out, mps);
    if (usb_host_interface_claim(P.client, dev, iface, alt) != ESP_OK) {
        ESP_LOGE(TAG, "  claim failed");
        usb_host_device_close(P.client, dev);
        return;
    }
    P.dev = dev; P.iface = iface; P.ep_out = ep_out; P.gone = false; P.vid = dd->idVendor;
    usb_host_transfer_alloc(mps, 0, &P.xfer);
    P.xfer->device_handle = dev;
    P.xfer->bEndpointAddress = ep;
    P.xfer->callback = xfer_cb;
    P.xfer->num_bytes = mps;
    ESP_ERROR_CHECK(usb_host_transfer_submit(P.xfer));
    ESP_LOGI(TAG, "  MIDI input active");
}

static void client_cb(const usb_host_client_event_msg_t *msg, void *arg)
{
    if (msg->event == USB_HOST_CLIENT_EVENT_NEW_DEV) {
        on_new_dev(msg->new_dev.address);
    } else if (msg->event == USB_HOST_CLIENT_EVENT_DEV_GONE) {
        ESP_LOGI(TAG, "device removed");
        if (msg->dev_gone.dev_hdl == P.dev) {
            P.gone = true;
            usb_host_interface_release(P.client, P.dev, P.iface);
            usb_host_device_close(P.client, P.dev);
            P.dev = NULL;
        }
    }
}

static void client_task(void *arg)
{
    for (;;) usb_host_client_handle_events(P.client, portMAX_DELAY);
}

// Full-speed-only root port. The board's four USB-A ports sit behind a
// high-speed hub (CH334F), and ESP-IDF's host has no transaction translator,
// so a full-speed device like the DJ2Go can't work behind it at high speed
// ("TT is not supported"). Limiting the root port to full speed makes the hub
// itself run at full speed, so every device behind it is reached directly.
// The cost: the USB stick runs at 12 Mbit/s too. Trick from espp's usb_host
// component (Config::full_speed_only).
static void forceFullSpeed()
{
    usb_dwc_ll_hcfg_set_fsls_supp_only(USB_DWC_LL_GET_HW(0));
}

static void host_task(void *arg)
{
    for (;;) {
        uint32_t flags;
        // Wake regularly: a root port recovery (after an error or unplug)
        // soft-resets the controller and clears the full-speed bit.
        usb_host_lib_handle_events(pdMS_TO_TICKS(100), &flags);
        forceFullSpeed();
    }
}

namespace usb_midi {

void begin(PacketFn onPacket)
{
    s_onPacket = onPacket;
    usb_host_config_t hc = {};
    hc.intr_flags = ESP_INTR_FLAG_LEVEL1;
    // Port stays off until every class driver has registered (powerOn()):
    // clients only hear about devices that enumerate after they register.
    hc.root_port_unpowered = true;
    ESP_ERROR_CHECK(usb_host_install(&hc));
    forceFullSpeed();
    usb_host_client_config_t cc = {};
    cc.is_synchronous = false;
    cc.max_num_event_msg = 8;
    cc.async.client_event_callback = client_cb;
    ESP_ERROR_CHECK(usb_host_client_register(&cc, &P.client));
    xTaskCreate(host_task, "usb_host", 4096, NULL, 6, NULL);
    xTaskCreate(client_task, "usb_midi", 4096, NULL, 5, NULL);
}

uint16_t vendor() { return P.dev ? P.vid : 0; }

void powerOn()
{
    forceFullSpeed();
    ESP_ERROR_CHECK(usb_host_lib_set_root_port_power(true));
    ESP_LOGI(TAG, "USB host up (full-speed root port, for the hub)");
}

static void out_xfer_cb(usb_transfer_t *t)
{
    usb_host_transfer_free(t);
}

bool sendPacket(const uint8_t p[4])
{
    if (!P.dev || P.gone || !P.ep_out) return false;
    usb_transfer_t *t = nullptr;
    if (usb_host_transfer_alloc(4, 0, &t) != ESP_OK) return false;
    memcpy(t->data_buffer, p, 4);
    t->device_handle = P.dev;
    t->bEndpointAddress = P.ep_out;
    t->callback = out_xfer_cb;
    t->num_bytes = 4;
    if (usb_host_transfer_submit(t) != ESP_OK) {
        usb_host_transfer_free(t);
        return false;
    }
    return true;
}

} // namespace usb_midi
