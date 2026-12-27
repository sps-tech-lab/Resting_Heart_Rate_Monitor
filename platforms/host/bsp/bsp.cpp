#include "bsp.hpp"

// Accelerate the single-threaded desktop test with a virtual clock.
namespace bsp {
static int64_t clock_us;
int64_t now_us() { return clock_us; }
void wait_until(int64_t deadline_us) { clock_us = deadline_us; }
}
