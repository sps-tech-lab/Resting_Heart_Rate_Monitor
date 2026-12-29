//
// Created by :: SPS :: on 28.12.2026
//
#pragma once

namespace bsp {

inline constexpr const char *activities[] = {"Sit relaxed",  "Wrist raises", "Type + mouse", "Walk",
                                             "Walk + raise", "Repeat moves", "Rest in bed"};
inline constexpr int stages = sizeof(activities) / sizeof(*activities);
inline constexpr int stage_seconds = 120;
constexpr int stage_at(int seconds) {
    return seconds >= stages * stage_seconds ? stages : seconds / stage_seconds;
}

} // namespace bsp
