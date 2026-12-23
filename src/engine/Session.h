#pragma once
#include "Paris.h"
#include <new>

// Only one map is active. Both engines have trivial destructors and the
// same snapshot interface. Switching maps reuses a fixed block of SRAM.
class Session {
    union { Game grid_; ParisGame paris_; };
    bool radial_;
public:
    void reset(uint32_t seed,City city) {
        radial_=city==City::Paris;
        if (radial_) {
            new (&paris_) ParisGame;
            paris_.reset(seed);
        } else {
            new (&grid_) Game;
            grid_.reset(seed,city);
        }
    }
    bool tap(int j) { return radial_ ? paris_.tap(j) : grid_.tap(j); }
    void step() { if (radial_) paris_.step(); else grid_.step(); }
    void snapshot(Frame& f) const { if (radial_) paris_.snapshot(f); else grid_.snapshot(f); }
#if TJ_TEST
    bool valid() const { return radial_ ? paris_.valid() : grid_.valid(); }
    void peakFixture() { grid_.peakFixture(); }
#endif
};
