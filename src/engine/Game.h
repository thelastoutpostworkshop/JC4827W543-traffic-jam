#pragma once

#include "../asm/Kernels.h"

// Direction increases clockwise from east. Positions are sprite centers.
struct CarView {
    int16_t x, y;
    uint8_t dir, color;
    uint16_t id;
};

struct Frame {
    CarView cars[128];
    int count;
    // Row-major. 0/1 horizontal/vertical green, 2/3 amber, 4 all red.
    uint8_t signals[9];
    uint32_t tick, trips, waiting;
    int flow, score, countdown;
    bool over;
};

// One owner advances the world at 20 Hz. Readers only receive snapshots.
class Game {
public:
    void reset(uint32_t seed);
    bool tap(int junctionIndex);
    void step();
    void snapshot(Frame& out) const;
    bool valid() const;

private:
    struct Car {
        uint8_t lane, next, color, cruise;
        bool crossing;
        uint16_t id;
    };
    struct Signal {
        uint32_t used;
        uint8_t phase, target, timer;
    };
    struct Lane {
        uint32_t due, pending, serial;
    };
    struct Sample {
        uint16_t moving, total;
    };
    // Within each lane, older cars always precede younger ones.
    alignas(16) Motion motion_[128];
    Car cars_[128];
    Signal signals_[9];
    Lane lanes_[12];
    Sample history_[200];
    int count_, blockedTicks_;
    uint32_t tick_, trips_, waiting_, seed_, rng_, movingSum_, totalSum_;
    uint64_t delayTicks_;
    bool over_;
    uint32_t randomWord();
    void spawn(int lane, int distance, int next);
    void updateSignals();
#if TJ_TEST
    friend bool trafficSelfTest();
#endif
};

#if TJ_TEST
bool trafficSelfTest();
#endif
