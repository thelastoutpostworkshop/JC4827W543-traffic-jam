#pragma once
#include <stdint.h>

// Decode count mono 16 kHz samples to count*3 identical stereo pairs at
// 48 kHz. Supply a 256-entry signed PCM table, Q15 gain (0..26300) and
// one extra input byte for interpolation into the following block.
extern "C" void tj_street(int16_t* stereo, const uint8_t* src, const int16_t* table,
                          uint32_t count, int32_t gain);

#if TJ_TEST
bool streetTest();
#endif
