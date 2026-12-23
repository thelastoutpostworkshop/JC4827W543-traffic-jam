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

// Absolute positions of the meter in the pause artwork (tools/menus.js).
namespace VolumeBar {
constexpr int Left=192, Step=12, Top=111, Number=332;
constexpr int DragLeft=188, DragRight=350;
inline bool inRow(Point p) { return p.y>=94 && p.y<142; }
}

// A last tap on a bottom-row junction must not activate an overlapping
// results button before the result has reached the LCD.
struct Command {
    Point point;
    Mode visible;
    City city;
    int8_t volumeDelta=0;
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
    bool held = false, dragging = false;
    int anchor=0;
    bool pressed(bool down) {
        const bool edge = down && !held;
        held = down;
        return edge;
    }

    // Only a press that began on the paused meter can adjust volume.
    // Keep the offset within a step, so small movements add up without
    // jitter changing the level. Passing over another button never taps it.
    bool sample(bool down,Point p,Mode mode,City city,Command& out) {
        const bool first=pressed(down);
        if (!down) { dragging=false; return false; }
        if (first) {
            dragging=mode==Mode::Paused && VolumeBar::inRow(p) &&
                     p.x>=VolumeBar::DragLeft && p.x<VolumeBar::DragRight;
            anchor=p.x;
            if (!dragging) { out={p,mode,city}; return true; }
        }
        if (!dragging || mode!=Mode::Paused) return false;
        const int steps=(p.x-anchor)/VolumeBar::Step;
        if (!steps) return false;
        anchor+=steps*VolumeBar::Step;
        out={p,mode,city,int8_t(steps)};
        return true;
    }
};
