//
// Created by :: SPS :: on 27.12.2026
//
#include "motion.hpp"
#include <string_view>
#include <cstdio>

int main(int argc, char **argv) {
    motion::Detector detector;
    using motion::State;
    State state = State::unknown;
    if (argc == 1) {
        long long t = 3000000000LL;
        auto hold = [&](int n, float x, float y, float z) {
            while (n--) {
                state = detector.update(t, x, y, z);
                t += 16000;
            }
            return state;
        };
        if (hold(320, 0, 0, 1) != State::rest) {
            return 1;
        }
        if (hold(10, .59f, .13f, -.796f) == State::wrist_up) {
            return 2;
        }
        if (hold(50, .59f, .13f, -.796f) != State::wrist_up) {
            return 3;
        }
        if (hold(65, 0, 0, 1) == State::wrist_up) {
            return 4;
        }
        t += 200000;
        if (hold(1, 0, 0, 1) != State::unknown) {
            return 5;
        }
        if (hold(90, .59f, .13f, -.796f) != State::active) {
            return 6;
        }
        return 0;
    }
    // Replay calibrated samples from stdin for comparison with manual markers
    if (argc != 2 || std::string_view(argv[1]) != "--replay") {
        return 1;
    }
    long long t;
    float x, y, z;
    while (std::scanf("%lld %f %f %f", &t, &x, &y, &z) == 4) {
        const auto prediction = detector.update(t, x, y, z);
        if (prediction != state) {
            state = prediction;
            std::printf("%lld,state,%s\n", t, motion::name(state));
        }
    }
    return std::feof(stdin) ? 0 : 1;
}
