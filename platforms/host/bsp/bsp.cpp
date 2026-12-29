//
// Created by :: SPS :: on 27.12.2026
//
#include "bsp.hpp"

logger::Sample bsp::Fixture::next() {
    using namespace logger;
    constexpr int duration_us = 300000000;
    const int optical = ppg * ppg_period, motion = imu * imu_period;
    if (optical >= duration_us && motion >= duration_us) {
        return {Kind::end, 0, duration_us};
    }
    if (optical <= motion) {
        return {Kind::ppg, ppg++, optical};
    }
    const int n = imu++;
    return {Kind::imu, n, motion, int16_t(n), int16_t(-n), 8192};
}
