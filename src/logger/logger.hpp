#pragma once
#include <string>

namespace logger {
inline constexpr int duration_minutes = 5;
inline constexpr int duration_seconds = duration_minutes * 60;

using Progress = void (*)(int seconds, int ppg, int imu, long long lag_us);

// Single writer. Creates a new test directory for each run.
bool record(const std::string &root, Progress progress = nullptr);
} // namespace logger
