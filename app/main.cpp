#include "bsp.hpp"
#include "logger.hpp"
#include <cstdio>

static void report_progress(int seconds, int ppg, int imu, long long lag_us) {
    printf("%ds/%ds | PPG %d | IMU %d | max lag %lld us\n", seconds, logger::duration_seconds, ppg,
           imu, lag_us);
}

extern "C" void app_main() {
    if (!bsp::mount()) {
        return;
    }

    printf("Hello RHRM (O_o)\n");

    printf("Starting %d-minute synthetic session\n", logger::duration_minutes);
    bool ok = logger::record(bsp::mount_path, report_progress);
    if (!bsp::unmount()) {
        puts("Unmount failed");
    } else {
        puts(ok ? "Complete, unmounted" : "Recording failed, unmounted");
    }
}
