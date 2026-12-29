#include "protocol.hpp"
#include "screen.hpp"
#include "logger.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace bsp {
namespace {

#include "font.inc"
constexpr int white = 0xf4f8fa, mint = 0x51ebc0, red = 0xff5058, amber = 0xffc568, gray = 0xadbac5,
              blue = 0x60afff;
struct Canvas {
    uint16_t *pixels;
    void pixel(int x, int y, int color, int alpha = 15) {
        if (unsigned(x) >= width || unsigned(y) >= height) {
            return;
        }
        const int r = ((color >> 16) & 255) * alpha / 15;
        const int g = ((color >> 8) & 255) * alpha / 15;
        const int b = (color & 255) * alpha / 15;
        pixels[y * width + x] = __builtin_bswap16((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
    }
    void box(int x, int y, int w, int h, int radius, int color) {
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                int dx = std::max({0, radius - i, i + radius - w + 1});
                int dy = std::max({0, radius - j, j + radius - h + 1});
                if (dx * dx + dy * dy <= radius * radius) {
                    pixel(x + i, y + j, color);
                }
            }
        }
    }
    enum Align { left, center, right };
    void text(int x, int y, const char *str, int color, Align align = left, bool large = false,
              bool prompt = false) {
        const auto *font = glyphs + (large ? 95 : 0);
        int base = large ? 48 : 32;
        const auto scale = [large, prompt](int n) {
            return large ? n * 3 / 4 : prompt ? n * 3 / 2 : n;
        };
        int span = 0;
        for (auto p = str; *p; ++p) {
            span += scale(font[*p - base].advance);
        }
        if (align == center) {
            x -= span / 2;
        }
        if (align == right) {
            x -= span;
        }
        for (; *str; ++str) {
            const auto &g = font[*str - base];
            for (int j = 0; j < scale(g.height); ++j) {
                for (int i = 0; i < scale(g.width); ++i) {
                    int k = large    ? (j * 4 / 3) * g.width + i * 4 / 3
                            : prompt ? (j * 2 / 3) * g.width + i * 2 / 3
                                     : j * g.width + i;
                    int alpha = (coverage[g.offset + k / 2] >> (k % 2 ? 0 : 4)) & 15;
                    if (alpha) {
                        pixel(x + scale(g.left) + i, y + scale(g.top) + j, color, alpha);
                    }
                }
            }
            x += scale(g.advance);
        }
    }
};
} // namespace

void draw(uint16_t *pixels, const Status &s, bool blink) {
    memset(pixels, 0, width * height * sizeof(*pixels));
    Canvas c{pixels};
    const bool ready = s.state == State::ready;
    const bool recording = s.state == State::recording;
    const bool done = s.state == State::done;
    const bool failed = s.state == State::error;
    const char *title = recording                  ? "RECORDING"
                        : ready                    ? "READY"
                        : done                     ? "COMPLETED"
                        : failed                   ? "ERROR"
                        : s.state == State::saving ? "SAVING"
                                                   : "INITIALIZING";
    const int accent = done ? mint : failed || recording ? red : blue;
    c.box(39, 40, 18, 18, 8, recording && !blink ? 0x661b22 : accent);
    c.text(68, 57, title, failed || done ? accent : white);
    char buf[48];
    if (s.battery >= 0) {
        snprintf(buf, sizeof buf, "%s%d%%", s.charging ? "+" : "", s.battery);
    } else {
        strcpy(buf, "--%");
    }
    c.text(319, 57, buf, white, Canvas::right);
    c.box(329, 38, 38, 22, 5, gray);
    c.box(331, 40, 34, 18, 4, 0);
    c.box(369, 45, 3, 8, 1, gray);
    if (s.battery > 0) {
        c.box(333, 42, (30 * s.battery + 99) / 100, 14, 0, s.battery < 15 ? red : mint);
    }
    snprintf(buf, sizeof buf, "%02d:%02d:%02d", s.seconds / 3600, (s.seconds / 60) % 60,
             s.seconds % 60);
    c.text(205, 151, buf, white, Canvas::center, true);
    snprintf(buf, sizeof buf, "Tap BOOT to mark  /  %d", s.marks);
    const char *subtitle = failed                     ? s.error
                           : ready                    ? "7 stages  /  14 minutes"
                           : done                     ? "Safe to remove SD"
                           : recording                ? buf
                           : s.state == State::saving ? "Closing files"
                                                      : "Checking hardware";
    c.text(205, 198, subtitle, failed ? red : done ? mint : gray, Canvas::center);
    c.box(34, 218, 342, 2, 0, 0x233039);
    c.text(40, 252, "IMU", white);
    c.text(40, 293, recording ? s.prediction : "PPG", recording ? mint : white);
    c.text(135, 252, s.imu_tenths ? "LIVE" : "--", mint);
    if (!recording) {
        c.text(135, 293, "SIM", amber);
    }
    snprintf(buf, sizeof buf, "%d.%d Hz", s.imu_tenths / 10, s.imu_tenths % 10);
    c.text(370, 252, s.imu_tenths ? buf : "-- Hz", white, Canvas::right);
    snprintf(buf, sizeof buf, "%d Hz", 1000000 / logger::ppg_period);
    c.text(370, 293, recording ? "PPG SIM" : buf, white, Canvas::right);
    const int stage = stage_at(s.seconds);
    if (ready) {
        c.text(205, 363, "Tap BOOT to start", mint, Canvas::center, false, true);
    } else if (recording && stage < stages) {
        const int remaining = stage_seconds - s.seconds % stage_seconds;
        snprintf(buf, sizeof buf, "Stage %d/%d    %d:%02d", stage + 1, stages, remaining / 60,
                 remaining % 60);
        c.text(205, 333, buf, gray, Canvas::center);
        c.text(205, 379, activities[stage], amber, Canvas::center, false, true);
    } else if (recording) {
        c.text(205, 333, "Hold BOOT 2s to stop", gray, Canvas::center);
        c.text(205, 379, "Stages complete", mint, Canvas::center, false, true);
    } else {
        snprintf(buf, sizeof buf, "%d marks", s.marks);
        c.text(205, 363, buf, gray, Canvas::center);
    }
    if (recording && s.held_percent) {
        c.box(70, 392, 270 * s.held_percent / 100, 5, 2, red);
    }
    c.box(34, 406, 342, 2, 0, 0x233039);
    if (recording) {
        for (int i = 0; i <= 18; ++i) {
            c.box(47 + i, 441 + (i < 6 ? i : 12 - i), 4, 4, 1, mint);
        }
    }
    c.text(recording ? 80 : 48, 450,
           done                 ? "SD SAFE"
           : failed             ? "STOPPED"
           : recording || ready ? "SD OK"
                                : "SD ...",
           failed ? red : mint);
    snprintf(buf, sizeof buf, "%d dropped", s.drops);
    c.text(360, 450, buf, s.drops ? amber : white, Canvas::right);
}
} // namespace bsp
