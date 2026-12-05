// SPDX-FileCopyrightText: 2026 Dan Newcome
// SPDX-License-Identifier: GPL-3.0-or-later
#include "sd.h"
#include "board_pins.h"
#include "driver/sdmmc_host.h"
#include "esp_log.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"

namespace sd {

static const char* TAG = "sd";

bool begin()
{
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_HIGHSPEED;   // 40 MHz
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
#if SD_WIDTH == 4
    slot.width = 4;
    slot.clk = SD_CLK; slot.cmd = SD_CMD;
    slot.d0 = SD_D0; slot.d1 = SD_D1; slot.d2 = SD_D2; slot.d3 = SD_D3;
#else
    slot.width = 1;                              // ws146: D1/D2 aren't wired; D3 is on the expander
    slot.clk = SD_CLK; slot.cmd = SD_CMD; slot.d0 = SD_D0;
#endif
    slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    esp_vfs_fat_sdmmc_mount_config_t mc = {};
    mc.format_if_mount_failed = false;           // never wipe someone's music
    mc.max_files = 8;
    mc.allocation_unit_size = 16 * 1024;
    sdmmc_card_t* card = nullptr;
    const esp_err_t err = esp_vfs_fat_sdmmc_mount(kMount, &host, &slot, &mc, &card);
    if (err != ESP_OK) { ESP_LOGE(TAG, "mount failed: %s", esp_err_to_name(err)); return false; }
    sdmmc_card_print_info(stdout, card);
    return true;
}

} // namespace sd
