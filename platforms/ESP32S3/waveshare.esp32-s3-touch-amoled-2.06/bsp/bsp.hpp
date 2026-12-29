//
// Created by :: SPS :: on 27.12.2026
//
#pragma once
#include "logger.hpp"

namespace bsp {

inline constexpr char mount_path[] = "/sd";
bool mount();
bool unmount();
bool init_screen();
bool init_sensors();
void wait_for_start();
logger::Source &capture();
void finish(const char *error);

} // namespace bsp
