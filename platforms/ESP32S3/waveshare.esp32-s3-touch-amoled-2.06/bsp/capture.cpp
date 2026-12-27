#include "bsp.hpp"
#include "imu_calibration.hpp"
#include "screen.hpp"
#include "driver/i2c_master.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include <atomic>
#include <cstdio>

namespace bsp {
namespace {
using namespace logger;
i2c_master_bus_handle_t bus;
i2c_master_dev_handle_t imu, pmu;
Status status;

bool attach(uint8_t address, i2c_master_dev_handle_t &device) {
    i2c_device_config_t config{};
    config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    config.device_address = address;
    config.scl_speed_hz = 400000;
    return i2c_master_probe(bus, address, 30) == ESP_OK &&
           i2c_master_bus_add_device(bus, &config, &device) == ESP_OK;
}

bool read_reg(i2c_master_dev_handle_t device, uint8_t reg, uint8_t *data, size_t size = 1) {
    return i2c_master_transmit_receive(device, &reg, 1, data, size, 20) == ESP_OK;
}

bool configure(uint8_t reg, uint8_t value) {
    uint8_t bytes[] = {reg, value};
    uint8_t actual = 0;
    return i2c_master_transmit(imu, bytes, 2, 30) == ESP_OK && read_reg(imu, reg, &actual) &&
           actual == value;
}

void battery() {
    uint8_t flags, charge, percent;
    status.battery = -1;
    status.charging = false;
    // AXP2101 status 1/2 and fuel gauge. Leave rail and charging settings untouched.
    if (pmu && read_reg(pmu, 0, &flags) && (flags & 8) && read_reg(pmu, 0xa4, &percent) &&
        percent <= 100) {
        status.battery = percent;
        status.charging = read_reg(pmu, 1, &charge) && (charge >> 5) == 1;
    }
}

int16_t axis(const uint8_t *raw) { return int16_t(raw[0] | (uint16_t(raw[1]) << 8)); }

class Capture final : public Source {
    QueueHandle_t queue = nullptr;
    SemaphoreHandle_t stopped = nullptr;
    std::atomic<bool> cancel{false};
    std::atomic<int> lost_ppg{0}, lost_imu{0};

    void send(const Sample &s) {
        if (xQueueSend(queue, &s, 0) != pdTRUE) {
            if (s.kind == Kind::imu) {
                ++lost_imu;
            } else {
                ++lost_ppg;
            }
        }
    }

    void run() {
        int ppg = 0, motion = 0, last = 0, first = -1;
        int refresh = 0, next_battery = 5000000;
        status.state = State::recording;
        // Discard any reading pending while the SD card was mounting.
        uint8_t raw[6], ready;
        bool healthy = read_reg(imu, 0x2e, &ready) && read_reg(imu, 0x35, raw, 6);
        const auto start = now_us();
        while (healthy && !cancel) {
            const int t = int(now_us() - start);
            while (ppg * ppg_period <= t && ppg * ppg_period < duration_us) {
                send({Kind::ppg, ppg, ppg * ppg_period});
                ++ppg;
            }
            if (t >= duration_us) {
                healthy = t - last <= 250000;
                break;
            }
            if (!read_reg(imu, 0x2e, &ready) || t - last > 250000) {
                healthy = false;
                break;
            }
            if (ready & 1) {
                if (!read_reg(imu, 0x35, raw, 6)) {
                    healthy = false;
                    break;
                }
                last = int(now_us() - start);
                if (last < duration_us) {
                    if (first < 0) {
                        first = last;
                    }
                    send({Kind::imu, motion++, last, axis(raw), axis(raw + 2), axis(raw + 4)});
                }
            }
            if (t >= next_battery) {
                battery();
                next_battery += 5000000;
            }
            if (t >= refresh) {
                status.seconds = t / 1000000;
                status.drops = lost_ppg + lost_imu;
                if (motion > 1 && last > first) {
                    status.imu_tenths = int((motion - 1) * 10000000LL / (last - first));
                }
                publish(status);
                refresh += 500000;
            }
            vTaskDelay(pdMS_TO_TICKS(2));
        }
        if (!cancel) {
            status.state = State::saving;
            status.seconds = healthy ? duration_seconds : int((now_us() - start) / 1000000);
            status.drops = lost_ppg + lost_imu;
            publish(status);
            Sample end{healthy ? Kind::end : Kind::fault, 0,
                       healthy ? duration_us : int(now_us() - start)};
            while (!cancel && xQueueSend(queue, &end, pdMS_TO_TICKS(20)) != pdTRUE) {
            }
        }
        configure(0x08, 0);
        xSemaphoreGive(stopped);
        vTaskDelete(nullptr);
    }

  public:
    const AccelerometerCalibration *calibration() const override { return &imu_calibration; }
    bool live() const override { return true; }
    int64_t now_us() const override { return esp_timer_get_time(); }
    bool start() override {
        queue = xQueueCreate(512, sizeof(Sample));
        stopped = xSemaphoreCreateBinary();
        if (queue && stopped &&
            xTaskCreate([](void *ctx) { static_cast<Capture *>(ctx)->run(); }, "acquire", 5120,
                        this, 6, nullptr) == pdPASS) {
            return true;
        }
        if (queue) {
            vQueueDelete(queue);
        }
        if (stopped) {
            vSemaphoreDelete(stopped);
        }
        return false;
    }
    Sample next() override {
        Sample sample{};
        xQueueReceive(queue, &sample, portMAX_DELAY);
        return sample;
    }
    void counters(Stats &stats) const override {
        stats.dropped_imu = lost_imu;
        stats.dropped_ppg = lost_ppg;
    }
    void stop() override {
        cancel = true;
        xSemaphoreTake(stopped, portMAX_DELAY);
        vQueueDelete(queue);
        vSemaphoreDelete(stopped);
    }
};
Capture source;
} // namespace

logger::Source &capture() { return source; }

bool init_sensors() {
    i2c_master_bus_config_t config{};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = GPIO_NUM_15;
    config.scl_io_num = GPIO_NUM_14;
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = 7;
    config.flags.enable_internal_pullup = true;
    if (i2c_new_master_bus(&config, &bus) != ESP_OK) {
        return false;
    }
    attach(0x34, pmu);
    battery();
    publish(status);
    uint8_t id = 0, revision = 0;
    for (uint8_t addr : {0x6b, 0x6a}) {
        if (!attach(addr, imu)) {
            continue;
        }
        if (read_reg(imu, 0, &id) && id == 0x05 && read_reg(imu, 1, &revision)) {
            printf("QMI8658 @ 0x%02x ID %02x rev %02x | battery %d%%\n", addr, id, revision,
                   status.battery);
            // Standby, address auto-increment, +/-4 g at 62.5 Hz, accelerometer only.
            return configure(0x08, 0) && configure(0x02, 0x40) && configure(0x03, 0x17) &&
                   configure(0x08, 1);
        }
        i2c_master_bus_rm_device(imu);
    }
    return false;
}

void finish(const char *error) {
    status.error = error;
    status.state = error ? State::error : State::done;
    publish(status);
    puts(error ? error : "Complete, unmounted");
}
} // namespace bsp
