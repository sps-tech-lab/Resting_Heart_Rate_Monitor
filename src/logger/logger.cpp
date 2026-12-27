#include <algorithm>
#include <cstdio>
#include <string>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#include "logger.hpp"
#include "bsp.hpp"

namespace logger {
namespace {
constexpr int second_us = 1'000'000;
constexpr int duration_us = duration_seconds * second_us;
constexpr int ppg_period_us = 10'000;
constexpr int imu_period_us = 16'000;
constexpr int sync_interval_us = 5 * second_us;
constexpr int progress_interval_us = 10 * second_us;
constexpr int buffer_size = 8192;

struct File {
    FILE *stream;
    File(const File &) = delete;
    File &operator=(const File &) = delete;
    explicit File(const std::string &path) : stream(fopen(path.c_str(), "w")) {}
    bool sync() { return fflush(stream) == 0 && !ferror(stream) && fsync(fileno(stream)) == 0; }
    bool finish() {
        bool ok = sync();
        int result = fclose(stream);
        stream = nullptr;
        return ok && result == 0;
    }
    ~File() {
        if (stream) {
            fclose(stream);
        }
    }
};

} // namespace

bool record(const std::string &root, Progress progress) {
    std::string dir;
    for (int i = 1;; ++i) {
        dir = root + "/session_test_" + std::to_string(i);
        if (mkdir(dir.c_str(), 0755) == 0) {
            break;
        }
        if (errno != EEXIST) {
            return false;
        }
    }
    puts(dir.c_str());
    File meta(dir + "/metadata.json");
    if (!meta.stream) {
        return false;
    }
    if (fprintf(
            meta.stream,
            R"({"schema":1,"synthetic":true,"utc":null,"clock":"scheduled_us","ppg_hz":%g,"imu_hz":%g})",
            double(second_us) / ppg_period_us, double(second_us) / imu_period_us) < 0 ||
        !meta.finish()) {
        return false;
    }
    File ppg(dir + "/ppg.csv"), imu(dir + "/imu.csv"), events(dir + "/events.csv");
    if (!ppg.stream || !imu.stream || !events.stream) {
        return false;
    }
    static char ppg_buffer[buffer_size], imu_buffer[buffer_size];
    setvbuf(ppg.stream, ppg_buffer, _IOFBF, sizeof ppg_buffer);
    setvbuf(imu.stream, imu_buffer, _IOFBF, sizeof imu_buffer);
    fputs("seq,t_us,red_counts,ir_counts,flags\n", ppg.stream);
    fputs("seq,t_us,ax_raw,ay_raw,az_raw,gx_raw,gy_raw,gz_raw,flags\n", imu.stream);
    fputs("t_us,event,value\n0,start,synthetic\n", events.stream);
    if (!events.sync()) {
        return false;
    }
    int ppg_count = 0, imu_count = 0;
    long long max_lag_us = 0;
    auto start = bsp::now_us();
    while (true) {
        const int elapsed_us =
            std::min({ppg_count * ppg_period_us, imu_count * imu_period_us, duration_us});
        bsp::wait_until(start + elapsed_us);
        auto lag = bsp::now_us() - start - elapsed_us;
        if (lag > max_lag_us) {
            max_lag_us = lag;
        }
        if (elapsed_us && elapsed_us % sync_interval_us == 0 && (!ppg.sync() || !imu.sync())) {
            return false;
        }
        if (progress && elapsed_us && elapsed_us % progress_interval_us == 0) {
            progress(elapsed_us / second_us, ppg_count, imu_count, max_lag_us);
        }
        if (elapsed_us == duration_us) {
            break;
        }
        if (elapsed_us == ppg_count * ppg_period_us) {
            if (fprintf(ppg.stream, "%d,%d,%d,%d,0\n", ppg_count, elapsed_us, 50000 + ppg_count,
                        90000 + ppg_count) < 0) {
                return false;
            }
            ++ppg_count;
        }
        if (elapsed_us == imu_count * imu_period_us) {
            if (fprintf(imu.stream, "%d,%d,%d,%d,16384,0,0,0,0\n", imu_count, elapsed_us, imu_count,
                        -imu_count) < 0) {
                return false;
            }
            ++imu_count;
        }
    }
    if (!ppg.finish() || !imu.finish()) {
        return false;
    }
    fprintf(events.stream, "%d,stop,synthetic\n", duration_us);
    if (!events.finish()) {
        return false;
    }
    File summary(dir + "/summary.json");
    return summary.stream &&
           fprintf(summary.stream, R"({"ppg":%d,"imu":%d,"max_lateness_us":%lld,"complete":true})",
                   ppg_count, imu_count, max_lag_us) > 0 &&
           summary.finish();
}
} // namespace logger
