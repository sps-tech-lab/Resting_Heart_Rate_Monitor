//
// Created by :: SPS :: on 27.12.2026
//
#include <algorithm>
#include <cstdio>
#include <string>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>
#include "logger.hpp"

namespace logger {
namespace {

constexpr int second_us = 1'000'000;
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

bool write_calibration(FILE *stream, const AccelerometerCalibration *cal) {
    if (!cal) {
        return fputs("null", stream) >= 0;
    }
    const auto &bias = cal->bias_counts;
    const auto &scale = cal->counts_per_g;
    return fprintf(stream,
                   R"({"source":"%s","axes":["x","y","z"],"bias_counts":[%.17g,%.17g,%.17g],)"
                   R"("counts_per_g":[%.17g,%.17g,%.17g],"applied":false,)"
                   R"("formula":"corrected_g = (raw_counts - bias_counts) / counts_per_g"})",
                   cal->source, bias[0], bias[1], bias[2], scale[0], scale[1], scale[2]) >= 0;
}

} // namespace

Result record(const std::string &root, Source &source, Stats &stats) {
    stats = {};
    std::string dir;
    for (int i = 1;; ++i) {
        dir = root + "/session_" + (source.live() ? "imu_" : "test_") + std::to_string(i);
        if (mkdir(dir.c_str(), 0755) == 0) {
            break;
        }
        if (errno != EEXIST) {
            return Result::storage;
        }
    }
    puts(dir.c_str());
    File meta(dir + "/metadata.json");
    if (!meta.stream ||
        fprintf(
            meta.stream,
            R"({"schema":2,"firmware":"%s","utc":null,"duration_us":null,"ppg":{"source":"synthetic","hz":%d,"clock":"scheduled_us"},"imu":{"source":"%s","clock":"%s","nominal_hz":%.1f,"counts_per_g":8192,"range_g":4,"gyro":false,"calibration":)",
            LOGGER_VERSION, second_us / ppg_period, source.live() ? "QMI8658" : "fixture",
            source.live() ? "read_complete_us" : "scheduled_us",
            double(second_us) / imu_period) < 0 ||
        !write_calibration(meta.stream, source.calibration()) || fputs("}}", meta.stream) < 0 ||
        !meta.finish()) {
        return Result::storage;
    }
    File ppg(dir + "/ppg.csv"), imu(dir + "/imu.csv"), events(dir + "/events.csv");
    if (!ppg.stream || !imu.stream || !events.stream) {
        return Result::storage;
    }
    static char ppg_buffer[buffer_size], imu_buffer[buffer_size];
    if (setvbuf(ppg.stream, ppg_buffer, _IOFBF, sizeof ppg_buffer) ||
        setvbuf(imu.stream, imu_buffer, _IOFBF, sizeof imu_buffer) ||
        fputs("seq,t_us,red_counts,ir_counts,flags\n", ppg.stream) < 0 ||
        fputs("seq,t_us,ax_raw,ay_raw,az_raw,flags\n", imu.stream) < 0 ||
        fputs("t_us,event,value\n0,start,2\n", events.stream) < 0 || !events.sync()) {
        return Result::storage;
    }
    if (!source.start()) {
        return Result::start_failed;
    }
    long long next_sync = sync_interval_us, next_report = progress_interval_us;
    long long last_imu = -1;
    motion::State previous = motion::State::unknown;
    bool ok = true;
    Sample sample{};
    while (ok) {
        sample = source.next();
        if (sample.kind == Kind::end || sample.kind == Kind::fault) {
            break;
        }
        const auto before = source.now_us();
        if (sample.kind == Kind::mark) {
            ok = fprintf(events.stream, "%lld,wrist_check,%d\n", sample.us, sample.seq) >= 0;
        } else if (sample.kind == Kind::ppg) {
            ok = fprintf(ppg.stream, "%d,%lld,%d,%d,0\n", sample.seq, sample.us, 50000 + sample.seq,
                         90000 + sample.seq) >= 0;
            ++stats.ppg;
        } else {
            const bool gap = last_imu >= 0 && sample.us - last_imu > imu_period * 3 / 2;
            stats.gaps += gap;
            last_imu = sample.us;
            ok = fprintf(imu.stream, "%d,%lld,%d,%d,%d,%d\n", sample.seq, sample.us, sample.x,
                         sample.y, sample.z, int(gap)) >= 0;
            ++stats.imu;
            if (sample.prediction != previous) {
                previous = sample.prediction;
                ok = ok && fprintf(events.stream, "%lld,state,%s\n", sample.us,
                                   motion::name(previous)) >= 0;
            }
        }
        if (sample.us >= next_sync) {
            ok = ok && ppg.sync() && imu.sync() && events.sync();
            next_sync += sync_interval_us;
        }
        stats.max_write_us = std::max(stats.max_write_us, int(source.now_us() - before));
        if (sample.us >= next_report) {
            source.counters(stats);
            printf("%llds | PPG %d | IMU %d | dropped %d | gaps %d | max write %d us\n",
                   next_report / second_us, stats.ppg, stats.imu,
                   stats.dropped_ppg + stats.dropped_imu, stats.gaps, stats.max_write_us);
            next_report += progress_interval_us;
        }
    }
    source.stop();
    source.counters(stats);
    if (!ok || !ppg.finish() || !imu.finish()) {
        return Result::storage;
    }
    const bool complete = sample.kind == Kind::end && stats.imu > 0;
    if (fprintf(events.stream, "%lld,dropped_ppg,%d\n%lld,dropped_imu,%d\n%lld,%s,0\n", sample.us,
                stats.dropped_ppg, sample.us, stats.dropped_imu, sample.us,
                complete ? "stop" : "imu_error") < 0 ||
        !events.finish()) {
        return Result::storage;
    }
    File summary(dir + "/summary.json");
    if (!summary.stream ||
        fprintf(
            summary.stream,
            R"({"duration_us":%lld,"ppg":%d,"imu":%d,"dropped_ppg":%d,"dropped_imu":%d,"imu_retries":%d,"imu_failed_register":%d,"imu_gaps":%d,"max_write_us":%d,"complete":%s})",
            sample.us, stats.ppg, stats.imu, stats.dropped_ppg, stats.dropped_imu,
            stats.imu_retries, stats.failed_register, stats.gaps, stats.max_write_us,
            complete ? "true" : "false") < 0 ||
        !summary.finish()) {
        return Result::storage;
    }
    return complete ? Result::complete : Result::acquisition;
}

} // namespace logger
