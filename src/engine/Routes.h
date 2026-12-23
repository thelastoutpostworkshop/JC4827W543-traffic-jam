#pragma once

#include "../cities/District.h"

struct Route {
    uint8_t destination;  // Exit lane, numbered as in Game.
    uint8_t length;
    uint8_t lanes[6];     // Outgoing lane at each successive crossing.
};

// next is the upcoming junction's index in the incoming lane's travel order.
// Use scheduled arrival time so queues cannot change a car's destination.
Route planRoute(int lane, int next, uint32_t hash, uint32_t arrivalTick, City city=City::Midtown);

#if TJ_TEST
bool routesSelfTest();
bool detourTest();
#endif
