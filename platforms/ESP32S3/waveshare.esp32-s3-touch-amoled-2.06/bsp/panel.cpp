//
// Created by :: SPS :: on 27.12.2026
//
#include "bsp.hpp"
#include "screen.hpp"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace bsp {
namespace {

constexpr int rows = 16;
constexpr int column_offset = 22;
constexpr auto reset_pin = GPIO_NUM_8;
spi_device_handle_t panel;
uint16_t *frame, *stripe;
QueueHandle_t mailbox;

// CO5300 uses an 8-bit opcode followed by a 24-bit address (00, register, 00)
bool transmit(uint8_t reg, const void *data = nullptr, int size = 0) {
    spi_transaction_t tx{};
    const bool pixels = reg == 0x2c;
    tx.cmd = pixels ? 0x32 : 0x02;
    tx.addr = unsigned(reg) << 8;
    tx.flags = pixels ? SPI_TRANS_MODE_QIO : 0;
    tx.length = size * 8;
    tx.tx_buffer = data;
    return spi_device_transmit(panel, &tx) == ESP_OK;
}
bool set(uint8_t reg, uint8_t value) { return transmit(reg, &value, 1); }
bool window(uint8_t reg, int start, int last) {
    uint8_t data[] = {uint8_t(start >> 8), uint8_t(start), uint8_t(last >> 8), uint8_t(last)};
    return transmit(reg, data, 4);
}
bool display(const Status &state, bool blink) {
    draw(frame, state, blink);
    for (int y = 0; y < height; y += rows) {
        const int count = std::min(rows, height - y);
        const int bytes = width * count * 2;
        memcpy(stripe, frame + y * width, bytes);
        if (!window(0x2a, column_offset, column_offset + width - 1) ||
            !window(0x2b, y, y + count - 1) || !transmit(0x2c, stripe, bytes)) {
            return false;
        }
    }
    return true;
}
void refresh(void *) {
    Status status;
    bool blink = true;
    for (;;) {
        xQueueReceive(mailbox, &status, pdMS_TO_TICKS(500));
        if (!display(status, blink)) {
            puts("Display transfer failed");
        }
        if (status.state == State::done || status.state == State::error) {
            break;
        }
        blink = !blink;
        vTaskDelay(pdMS_TO_TICKS(430));
    }
    vTaskDelete(nullptr);
}

} // namespace

void publish(const Status &status) { xQueueOverwrite(mailbox, &status); }

bool init_screen() {
    mailbox = xQueueCreate(1, sizeof(Status));
    frame = static_cast<uint16_t *>(
        heap_caps_malloc(width * height * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    stripe = static_cast<uint16_t *>(
        heap_caps_malloc(width * rows * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    if (!mailbox || !frame || !stripe) {
        return false;
    }
    spi_bus_config_t bus{};
    bus.sclk_io_num = 11;
    bus.data0_io_num = 4;
    bus.data1_io_num = 5;
    bus.data2_io_num = 6;
    bus.data3_io_num = 7;
    bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
    bus.max_transfer_sz = width * rows * 2;
    bus.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
    spi_device_interface_config_t dev{};
    dev.clock_speed_hz = 40000000;
    dev.command_bits = 8;
    dev.address_bits = 24;
    dev.spics_io_num = 12;
    dev.flags = SPI_DEVICE_HALFDUPLEX;
    dev.queue_size = 1;
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK ||
        spi_bus_add_device(SPI2_HOST, &dev, &panel) != ESP_OK ||
        gpio_set_direction(reset_pin, GPIO_MODE_OUTPUT) != ESP_OK) {
        return false;
    }
    gpio_set_level(reset_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(reset_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(120));
    gpio_set_level(reset_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
    if (!transmit(0x11)) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(150));
    if (!set(0xfe, 0) || !set(0xc4, 0x80) || !set(0x3a, 0x55) || !set(0x53, 0x20) ||
        !set(0x63, 0xff) || !transmit(0x29) || !set(0x51, 0x70) || !set(0x58, 0) ||
        !transmit(0x20) || !display(Status{}, true)) {
        return false;
    }
    return xTaskCreate(refresh, "amoled", 5120, nullptr, 2, nullptr) == pdPASS;
}

} // namespace bsp
