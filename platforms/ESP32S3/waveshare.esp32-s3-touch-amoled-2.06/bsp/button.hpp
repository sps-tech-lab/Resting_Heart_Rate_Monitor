//
// Created by :: SPS :: on 27.12.2026
//
#pragma once

namespace bsp {

class Button {
    static constexpr long long hold_us = 2000000;
    long long down = -1;
    bool armed = false;

  public:
    enum Action { none, mark, stop };
    Action poll(bool pressed, long long now) {
        if (!pressed) {
            // Ignore a held key during startup and debounce short taps
            armed = true;
            const bool tapped = down >= 0 && now - down >= 50000 && now - down < 800000;
            down = -1;
            return tapped ? mark : none;
        }
        if (!armed) {
            return none;
        }
        if (down < 0) {
            down = now;
        }
        if (now - down >= hold_us) {
            armed = false;
            down = -1;
            return stop;
        }
        return none;
    }
    int progress(long long now) const { return down < 0 ? 0 : int((now - down) * 100 / hold_us); }
};

} // namespace bsp
