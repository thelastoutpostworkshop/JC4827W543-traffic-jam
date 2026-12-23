#pragma once

#include "../cities/District.h"

struct Route {
    static constexpr int Capacity=7; // Longest shortest path past one closed block.
    uint8_t destination;  // Exit lane, numbered as in Game.
    uint8_t length;
    uint8_t lanes[Capacity]; // Outgoing lane at each successive crossing.
};

// next is the upcoming junction's index in the incoming lane's travel order.
// Use scheduled arrival time so queues cannot change a car's destination.
Route planRoute(int lane, int next, uint32_t hash, uint32_t arrivalTick, City city=City::Midtown);

// Interior horizontal blocks are numbered west to east, then north to south.
// A closure prevents entry from either end. Cars already on the block drain.
inline bool traverses(int junction, int outgoing, int blocked) {
    if (blocked<0 || blocked>=6) return false;
    const int row=blocked/2, left=3*row+blocked%2;
    return (junction==left && outgoing==row) || (junction==left+1 && outgoing==6+row);
}

// Replan from the next junction to the existing exit. Reset the leg to zero
// on success. On failure the original route is unchanged and must wait.
bool divert(Route& route, int lane, int next, int blocked);

#if TJ_TEST
bool routesSelfTest();
bool detourTest();
bool incidentRouteTest();
#endif
