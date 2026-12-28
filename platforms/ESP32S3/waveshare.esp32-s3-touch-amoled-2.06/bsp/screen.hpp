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
    bool touch = false;
    int held_percent = 0, marks = 0;
};
inline constexpr int stop_left = 70, stop_top = 320, stop_width = 270, stop_height = 72;
void publish(const Status &status);
constexpr int width = 410, height = 502;
void draw(uint16_t *pixels, const Status &status, bool blink);
} // namespace bsp
