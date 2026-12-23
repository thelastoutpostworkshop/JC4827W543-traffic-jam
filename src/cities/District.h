#pragma once
#include <stdint.h>

// Midtown and Montréal share the bridge grid. Paris uses six radial
// lights, numbered top to bottom down the west and then the east side.
enum class City : uint8_t { Midtown, Montreal, Paris };
constexpr int CityCount=3;
inline int lightCount(City city) { return city==City::Paris ? 6 : 9; }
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
    static constexpr District paris{0,{1,0,1,0,1,0},175,37,15,12000,24000,"best-paris"};
    if (city==City::Paris) return paris;
    return city==City::Montreal ? port : downtown;
}
