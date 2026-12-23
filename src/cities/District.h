#pragma once
#include <stdint.h>

// Both districts use the same nine touch locations. The eastern edge is a
// different road network. A bridge bit controls both directions of its row.
enum class City : uint8_t { Midtown, Montreal };
struct District {
    uint8_t bridges;
    uint8_t signals[9];
    uint8_t interval, ramp, rushAdvance;  // Base ticks, ticks per reduction, rush incentive.
    int silver, gold;
    const char* bestKey;
    bool inbound(int lane) const {
        return lane<6 || lane>=9 || (bridges & (1u<<(lane-6)));
    }
    bool outbound(int lane) const { return lane>=3 || (bridges & (1u<<lane)); }
};
inline const District& district(City city) {
    static constexpr District downtown{7,{1,0,0,0,0,1,0,1,0},180,40,15,8000,18000,"best"};
    static constexpr District port{2,{0,1,1,0,0,0,1,0,1},180,40,15,5000,10000,"best-mtl"};
    return city==City::Montreal ? port : downtown;
}
