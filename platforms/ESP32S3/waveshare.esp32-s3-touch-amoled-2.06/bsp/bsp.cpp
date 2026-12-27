#include "bsp.hpp"
#include "esp_timer.h"
#include <cstdio>
#include "driver/sdmmc_host.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "esp_psram.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace bsp {
static sdmmc_card_t *card;
bool mount() {
    // Allow USB Serial/JTAG to reconnect after the flash reset.
    vTaskDelay(pdMS_TO_TICKS(3000));
    printf("Rest logger | USB Serial/JTAG | PSRAM %u MiB\n",
           static_cast<unsigned>(esp_psram_get_size() >> 20));
    // J4 VDD is on VCC3V3 (AXP2101 DCDC1), shared with U2.
    // R3-R6 provide external pull-ups. Leave D3/GPIO17 high for SD mode.
    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_DEFAULT;
    sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
    slot.width = 1;
    slot.clk = GPIO_NUM_2;
    slot.cmd = GPIO_NUM_1;
    slot.d0 = GPIO_NUM_3;
    slot.d1 = slot.d2 = slot.d3 = GPIO_NUM_NC;
    esp_vfs_fat_sdmmc_mount_config_t cfg{};
    cfg.format_if_mount_failed = false;
    cfg.max_files = 5;
    auto err = esp_vfs_fat_sdmmc_mount(mount_path, &host, &slot, &cfg, &card);
    if (err != ESP_OK) {
        printf("Mount failed %s\n", esp_err_to_name(err));
        return false;
    }
    sdmmc_card_print_info(stdout, card);
    uint64_t total = 0, free_bytes = 0;
    err = esp_vfs_fat_info(mount_path, &total, &free_bytes);
    if (err == ESP_OK) {
        printf("Card capacity %llu bytes, free %llu bytes\n", (unsigned long long)total,
               (unsigned long long)free_bytes);
    }
    return true;
}
bool unmount() { return esp_vfs_fat_sdcard_unmount(mount_path, card) == ESP_OK; }
int64_t now_us() { return esp_timer_get_time(); }
void wait_until(int64_t deadline_us) {
    while (now_us() < deadline_us)
        vTaskDelay(1);
}
} // namespace bsp
