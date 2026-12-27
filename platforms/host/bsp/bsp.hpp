#pragma once
#include <cstdint>
namespace bsp {
int64_t now_us();
void wait_until(int64_t deadline_us);
}
