//
// Created by :: SPS :: on 27.12.2026
//
#pragma once
#include "logger.hpp"

namespace bsp {

// Device-specific IMU calibration
//  X, Y, Z
inline constexpr logger::AccelerometerCalibration imu_calibration{
    "session_imu_3",
    {-338.44899098343427, 298.50054580571026, -407.20815210374667},
    {8227.116013185252, 8182.820956873814, 8251.894100634445},
};
} // namespace bsp
