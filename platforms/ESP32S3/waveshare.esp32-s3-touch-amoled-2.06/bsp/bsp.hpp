#pragma once
#include <cstdint>
namespace bsp {
inline constexpr char mount_path[] = "/sd";
bool mount();
bool unmount();
int64_t now_us();
void wait_until(int64_t deadline_us);
}
