#pragma once
#include <cstdint>
namespace bsp {
enum class State { init, recording, saving, done, error };
struct Status {
    State state = State::init;
    int seconds = 0, battery = -1, drops = 0;
    bool charging = false;
    int imu_tenths = 0;
    const char *error = nullptr;
};
void publish(const Status &status);
constexpr int width = 410, height = 502;
void draw(uint16_t *pixels, const Status &status, bool blink);
} // namespace bsp
