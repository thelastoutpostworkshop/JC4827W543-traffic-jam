#pragma once

#include <stddef.h>
#include <stdint.h>

struct TurnPoint {
    int32_t forward, lateral;
};

static_assert(sizeof(TurnPoint) == 8 && offsetof(TurnPoint, forward) == 0 &&
              offsetof(TurnPoint, lateral) == 4, "TurnPoint layout must match Turn.S");

// Quarter circle in local coordinates. Multiply by the radius and divide by 1024
// to convert the result to the caller's 1/32-pixel scale.
extern const TurnPoint turnArc[17];

// Six fraction bits per segment. Halfway results round toward positive infinity.
// Phase 1024 and higher give the final point. Output units match sample units.
extern "C" void tj_turn(TurnPoint* out, const TurnPoint* samples, uint32_t phase);

#if TJ_TEST
bool turnSelfTest();
#endif
