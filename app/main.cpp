//
// Created by :: SPS :: on 27.12.2026
//
#include "bsp.hpp"
#include <cstdio>

extern "C" void app_main() {

    puts("Hello RHRM (O_o)");

    if (!bsp::init_screen()) {
        puts("Display init failed");
        return;
    }
    if (!bsp::init_sensors()) {
        bsp::finish("IMU init failed");
        return;
    }
    if (!bsp::mount()) {
        bsp::finish("SD mount failed");
        return;
    }
    logger::Stats stats;
    printf("Starting %d-second session | IMU live | PPG simulated\n", logger::duration_seconds);
    auto result = logger::record(bsp::mount_path, bsp::capture(), stats);
    printf("PPG %d | IMU %d | dropped %d | gaps %d | max write %d us\n", stats.ppg, stats.imu,
           stats.dropped_imu + stats.dropped_ppg, stats.gaps, stats.max_write_us);
    const char *error = nullptr;
    if (!bsp::unmount()) {
        error = "Unmount failed";
    } else if (result == logger::Result::storage) {
        error = "SD write failed";
    } else if (result == logger::Result::acquisition) {
        error = "IMU read failed";
    } else if (result == logger::Result::start_failed) {
        error = "Task start failed";
    }
    bsp::finish(error);
}
