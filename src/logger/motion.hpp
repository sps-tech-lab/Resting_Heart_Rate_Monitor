//
// Created by :: SPS :: on 28.12.2026
//
#pragma once
#include <cmath>
#include <cstdint>

namespace motion {

enum class State : uint8_t { unknown, active, rest, wrist_up };
inline const char *name(State state) {
    switch (state) {
    case State::active:
        return "ACTIVE";
    case State::rest:
        return "REST";
    case State::wrist_up:
        return "WRIST UP";
    default:
        return "--";
    }
}

// Inputs are calibrated accelerations in g and monotonic microseconds
class Detector {
    struct Point {
        long long t;
        float x, y, z;
    };
    Point history[160];
    int head = 0, count = 0;
    long long previous = -1, next = 0, away = -1, quiet = -1, moving = -1, pose = -1, miss = -1;
    bool resting = false, raised = false;
    State state = State::unknown;
    struct Window {
        float x = 0, y = 0, z = 0, power = 0;
        int n = 0;
        void add(const Point &p) {
            x += p.x;
            y += p.y;
            z += p.z;
            power += p.x * p.x + p.y * p.y + p.z * p.z;
            ++n;
        }
        float magnitude2() const { return (x * x + y * y + z * z) / (n * n); }
        float variance() const { return power / n - magnitude2(); }
    };

  public:
    State update(long long t, float x, float y, float z) {
        if (previous < 0 || t <= previous || t - previous > 100000) {
            count = head = 0;
            next = t + 400000;
            quiet = moving = away = pose = miss = -1;
            resting = raised = false;
            state = State::unknown;
        }
        previous = t;
        history[head] = {t, x, y, z};
        head = (head + 1) % 160;
        if (count < 160) {
            ++count;
        }
        if (t < next) {
            return state;
        }
        next += 50000;
        Window short_window, long_window;
        for (int i = 0; i < count; ++i) {
            const auto &p = history[(head + 159 - i) % 160];
            if (t - p.t >= 2000000) {
                break;
            }
            long_window.add(p);
            if (t - p.t < 400000) {
                short_window.add(p);
            }
        }
        if (long_window.variance() < .085f * .085f) {
            moving = -1;
            if (quiet < 0) {
                quiet = t;
            }
            if (t - quiet >= 4000000) {
                resting = true;
            }
        } else {
            quiet = -1;
            if (moving < 0) {
                moving = t;
            }
            if (t - moving >= 1500000) {
                resting = false;
            }
        }
        // Unit viewing direction from the left-wrist markers in session 7
        const auto &w = short_window;
        const float length = std::sqrt(w.magnitude2());
        const float dot = (.590664f * w.x + .129542f * w.y - .796452f * w.z) / w.n;
        if (length > .1f && dot < .707107f * length) {
            away = t;
        }
        const bool viewing = dot >= .848048f * length && length > .72f && length < 1.28f &&
                             w.variance() < .43f * .43f;
        if (viewing) {
            miss = -1;
            if (pose < 0 && away >= 0 && t - away <= 2000000) {
                pose = t;
            }
            if (pose >= 0 && t - pose >= 250000 && t - pose <= 12000000) {
                raised = true;
            }
        } else {
            if (miss < 0) {
                miss = t;
            }
            if (!raised || t - miss >= 250000) {
                pose = -1;
                raised = false;
            }
        }
        if (pose >= 0 && t - pose > 12000000) {
            raised = false;
        }
        state = raised ? State::wrist_up : resting ? State::rest : State::active;
        return state;
    }
};

} // namespace motion
