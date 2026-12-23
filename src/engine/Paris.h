#pragma once
#include "Game.h"

// Six radial approaches + four north/south lanes. Each car on the circle
// owns a place in its exit lane until it has completed the exit curve.
class ParisGame {
public:
    void reset(uint32_t seed);
    bool tap(int j);
    void step();
    void snapshot(Frame& f) const;
    bool valid() const;
private:
    enum : int { Ring=16 };
    struct Car {
        // 0..5 inbound, 6..9 vertical, 10..15 outbound, 16 circulating.
        uint8_t lane, source, exit, next, cruise, color;
        uint16_t id;
        uint32_t stopped;
        bool crossing, braking;
        int light() const;
        int center() const;
        uint32_t mask() const;
    };
    struct Signal { uint32_t used; uint8_t phase, target, timer; };
    struct Stream { uint32_t due, oldest, pending, serial; };
    struct Sample { uint16_t moving,total; };
    alignas(16) Motion motion_[128];
    Car cars_[128];
    Signal lights_[6];
    Stream arrivals_[10];
    Sample history_[200];
    int count_, blockedTicks_;
    uint32_t seed_, tick_, trips_, waiting_, worst_, moving_, total_;
    uint64_t delay_, vehicleTicks_;
    uint32_t nextCall_, deadline_, reopen_, resultUntil_;
    Response call_;
    uint32_t entries_, exits_;
    bool over_;
    uint32_t nextArrival(int lane,uint32_t time) const;
    void spawn(int lane,int dest,int pos,uint16_t id,uint32_t age=0);
    void dispatch(int* tail);
    void resolve(bool success);
    void place(int i,CarView& out) const;
#if TJ_TEST
    friend bool parisTest();
#endif
};

#if TJ_TEST
bool parisTest();
#endif
