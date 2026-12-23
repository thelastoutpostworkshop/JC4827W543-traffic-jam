#pragma once
#include <stdint.h>

// Presentation time is independent of the paused or stopped traffic clock.
struct Intro {
    static constexpr unsigned DurationMs=8000;
    uint32_t start=0;
    bool enabled=false;
    unsigned elapsed(uint32_t now) const {
        if (!enabled) return DurationMs;
        const uint32_t ms=(now-start)/1000u;
        return ms<DurationMs ? ms : DurationMs;
    }
    bool playing(uint32_t now) const { return elapsed(now)<DurationMs; }
    void toggle(uint32_t now) { enabled=!playing(now); start=now; }
};
