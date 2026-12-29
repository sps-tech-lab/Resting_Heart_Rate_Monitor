//
// Created by :: SPS :: on 27.12.2026
//
#pragma once

#include "logger.hpp"

namespace bsp {
class Fixture : public logger::Source {
  public:
    bool live() const override { return false; }
    bool start() override { return true; }
    logger::Sample next() override;
    void stop() override {}
    void counters(logger::Stats &) const override {}
    int64_t now_us() const override { return 0; }

  private:
    int ppg = 0, imu = 0;
};

} // namespace bsp
