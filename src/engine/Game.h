#pragma once

#include "../asm/Kernels.h"
#include "Routes.h"

// Headings are clockwise from east in 1/32 revolutions.
struct CarView {
    int16_t x, y;
    uint8_t heading, color;
    uint16_t id;
    int8_t indicator; // -1 left, +1 right
    bool braking;
};

// A live dispatch replaces the district label. Each waypoint is a light
// the player can control. Its incoming lane tells which axis needs green.
struct Response {
    int8_t block;               // -1 when open, grid block or Paris inbound boulevard.
    uint8_t kind, seconds, proximity; // 0 inactive, 1 ambulance, 2 fire, 3 police.
    uint8_t result;             // 1 on time, 2 expired (brief HUD feedback).
    uint8_t remaining, lights[3], directions[3];
    uint16_t vehicle;
    uint32_t calls, rescues, diversions;
    static constexpr int Bonus=500;
};

struct Frame {
    Response response;
    CarView cars[128];
    int count;
    // Grid row-major or Paris west then east. 0/1 horizontal/vertical green, 2/3 amber, 4 all red.
    uint8_t signals[9];
    uint8_t hidden[12]; // Waiting beyond a map edge or behind the status bar.
    uint32_t tick, trips, waiting;
    uint32_t leftTurns, rightTurns; // Paris reports ring entries and exits here.
    int flow, score, countdown;
    uint32_t pending, longestWait, roundFlow;  // Seconds stopped, whole-round moving percentage.
    bool over, overloaded;
};

class Game {
public:
    void reset(uint32_t seed, City city=City::Midtown);
    bool tap(int junctionIndex);
    void step();
    void snapshot(Frame& out) const;
    bool valid() const;
#if TJ_TEST
    void peakFixture();
#endif

private:
    struct Car {
        uint8_t lane, next, color, cruise;
        bool crossing;
        uint16_t id;
        Route route;
        uint8_t leg;
        bool braking;
        uint32_t stopped;
        uint8_t outgoing() const { return route.lanes[leg]; }
        int bend() const {
            if (leg >= route.length) return 0;
            const int delta = (outgoing()/3 + 4 - lane/3) % 4;
            return delta == 3 ? -1 : delta;
        }
    };
    struct Signal {
        uint32_t used;
        uint8_t phase, target, timer;
    };
    struct Lane {
        uint32_t due, pending, serial, oldest;
    };
    struct Sample {
        uint16_t moving, total;
    };
    alignas(16) Motion motion_[128];
    Car cars_[128];
    Signal signals_[9];
    Lane lanes_[12];
    Sample history_[200];
    int count_, blockedTicks_;
    uint32_t tick_, trips_, waiting_, seed_, rng_, movingSum_, totalSum_;
    uint32_t leftTurns_, rightTurns_;
    uint64_t delayTicks_, vehicleTicks_;
    uint32_t worstStop_;
    City city_;
    bool over_, wrongExit_;
    int8_t blocked_;
    uint8_t unit_;
    uint16_t responder_;
    uint32_t nextCall_, deadline_, reopen_, resultUntil_;
    uint32_t calls_, rescues_, diversions_;
    void dispatch(const int* tail);
    void reroute(Car& c);
    void resolve(bool arrived);
    uint32_t randomWord();
    uint32_t nextArrival(int lane, uint32_t scheduled) const;
    void spawn(int lane, int distance, int next, uint32_t scheduled = 0);
    void updateSignals();
    void place(int i, CarView& view) const;
#if TJ_TEST
    friend bool responseTest();
    friend bool trafficSelfTest();
    friend bool turnTrafficTest();
    friend bool rushTest();
    friend bool waveTest();
    friend bool gridlockTest();
#endif
};

#if TJ_TEST
bool responseTest();
bool trafficSelfTest();
bool turnTrafficTest();
bool rushTest();
bool waveTest();
bool gridlockTest();
#endif
