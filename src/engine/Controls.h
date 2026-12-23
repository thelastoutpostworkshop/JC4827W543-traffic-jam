#pragma once
#include "Game.h"

enum class Mode : uint8_t { Ready, Running, Paused, Finished, Title };
inline int rating(int score, City city=City::Midtown) {
    const auto& map=district(city);
    return score>=map.gold ? 2 : score>=map.silver ? 1 : 0;
}
struct Screen {
    Frame frame;
    City city;
    Mode mode;
    uint8_t volume;
    uint32_t stamp, taps, stepUs;
    bool healthy;
    int best;
};
struct Point { int16_t x, y; };

// A last tap on a bottom-row junction must not activate an overlapping
// results button before the result has reached the LCD.
struct Command {
    Point point;
    Mode visible;
    City city;
    bool applies(const Screen& current) const {
        return city==current.city && (visible==current.mode ||
            (visible==Mode::Ready && current.mode==Mode::Running));
    }
};

inline int junction(Point p) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c) {
            int x = p.x - (77 + c * 141), y = p.y - (66 + r * 84);
            if (x >= -24 && x < 24 && y >= -24 && y < 24) return 3 * r + c;
        }
    return -1;
}

// Only the first contact of a press counts, even if it slides to a new light.
struct TouchFilter {
    bool held = false;
    bool pressed(bool down) {
        const bool edge = down && !held;
        held = down;
        return edge;
    }
};
