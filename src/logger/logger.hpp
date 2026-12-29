//
// Created by :: SPS :: on 27.12.2026
//
#pragma once
#include "motion.hpp"
#include <cstdint>
#include <string>

namespace logger {

inline constexpr int ppg_period = 10000;
inline constexpr int imu_period = 16000;

enum class Kind { ppg, imu, mark, end, fault };
struct Sample {
    Kind kind;
    int seq;
    long long us;
    int16_t x = 0, y = 0, z = 0;
    motion::State prediction = motion::State::unknown;
};
struct Stats {
    int imu_retries = 0, failed_register = -1;
    int ppg = 0, imu = 0, dropped_ppg = 0, dropped_imu = 0, gaps = 0, max_write_us = 0;
};

struct AccelerometerCalibration {
    const char *source;
    double bias_counts[3];
    double counts_per_g[3];
};

class Source {
  public:
    virtual const AccelerometerCalibration *calibration() const { return nullptr; }
    virtual bool live() const = 0;
    virtual bool start() = 0;
    virtual Sample next() = 0;
    virtual void stop() = 0;
    virtual void counters(Stats &stats) const = 0;
    virtual int64_t now_us() const = 0;

  protected:
    ~Source() = default;
};
enum class Result { complete, storage, acquisition, start_failed };
Result record(const std::string &root, Source &source, Stats &stats);
} // namespace logger
