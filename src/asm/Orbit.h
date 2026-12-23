#pragma once

#include <stddef.h>
#include <stdint.h>

struct OrbitPoint {
    int32_t x, y;
};
static_assert(sizeof(OrbitPoint)==8 && offsetof(OrbitPoint,x)==0 &&
              offsetof(OrbitPoint,y)==4, "OrbitPoint layout must match Orbit.S");

// Screen offsets in 1/32 px. East is zero and a clockwise turn is 65536.
// The duplicate final sample lets the last segment interpolate across zero.
extern const OrbitPoint orbitTable[257];

// Use a 257-point table of Q5 offsets in [-1792,1792]. The high 16 angle
// bits wrap and the low 8 select a fraction. Halfway ties round up.
extern "C" void tj_orbit(OrbitPoint* out, const OrbitPoint* table, uint32_t angle);

#if TJ_TEST
bool orbitTest();
#endif
