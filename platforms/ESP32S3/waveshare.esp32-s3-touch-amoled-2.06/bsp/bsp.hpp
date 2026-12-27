#pragma once
#include "logger.hpp"

namespace bsp {
inline constexpr char mount_path[] = "/sd";
bool mount();
bool unmount();
bool init_screen();
bool init_sensors();
logger::Source &capture();
void finish(const char *error);
} // namespace bsp
