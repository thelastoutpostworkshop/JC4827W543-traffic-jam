#pragma once
#include "Game.h"
#include "Intro.h"

enum class Mode : uint8_t { Ready, Running, Paused, Finished, Title, About, Guide };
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
    int records[CityCount]{};
    int best() const { return records[int(city)]; }
    Intro intro;
    uint8_t guidePage=0;
    bool guideFlipped=false, guideSeen=false, newBest=false;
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
    uint8_t guidePage=0;
    bool applies(const Screen& current) const {
        if (visible==Mode::Guide && guidePage!=current.guidePage) return false;
        return city==current.city && (visible==current.mode ||
            (visible==Mode::Ready && current.mode==Mode::Running));
    }
};

inline Point junctionCenter(int j,City city=City::Midtown) {
    if (city==City::Paris) return {int16_t(108+264*(j/3)),int16_t(66+84*(j%3))};
    return {int16_t(77+141*(j%3)),int16_t(66+84*(j/3))};
}
inline int junction(Point p,City city=City::Midtown) {
    for (int j=0;j<lightCount(city);++j) {
        const Point at=junctionCenter(j,city);
        const int x=p.x-at.x, y=p.y-at.y;
        if (x>=-24 && x<24 && y>=-24 && y<24) return j;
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
