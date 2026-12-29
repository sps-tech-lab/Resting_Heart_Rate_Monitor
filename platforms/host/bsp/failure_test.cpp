//
// Created by :: SPS :: on 27.12.2026
//
#include "bsp.hpp"
#include <string>

class Faults : public bsp::Fixture {
  public:
    const logger::AccelerometerCalibration *calibration() const override {
        static constexpr logger::AccelerometerCalibration test{
            "fixture", {-1.5, 2, 3}, {8100, 8200, 8300}};
        return &test;
    }
    bool stopped = false;
    logger::Sample next() override {
        auto s = bsp::Fixture::next();
        if (s.kind == logger::Kind::imu && s.seq == 2) {
            return bsp::Fixture::next();
        }
        if (s.us >= 100000) {
            return {logger::Kind::fault, 0, s.us};
        }
        if (s.kind == logger::Kind::imu) {
            s.prediction = s.seq < 4 ? motion::State::active : motion::State::wrist_up;
        }
        return s;
    }
    void counters(logger::Stats &stats) const override {
        stats.dropped_imu = 1;
        stats.imu_retries = 2;
        stats.failed_register = 0x35;
    }
    void stop() override { stopped = true; }
};

int main(int argc, char **argv) {
    if (argc != 2) {
        return 1;
    }
    Faults faults;
    logger::Stats stats;
    auto result = logger::record(argv[1], faults, stats);
    return result == logger::Result::acquisition && faults.stopped && stats.dropped_imu == 1 &&
                   stats.gaps == 1 && stats.imu == 6 && stats.ppg == 10
               ? 0
               : 1;
}
