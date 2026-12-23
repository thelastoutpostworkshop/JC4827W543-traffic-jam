#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct Motion {
    int32_t pos;
    int32_t speed;
    int32_t limit;
    int32_t cruise;
} Motion;

#ifdef __cplusplus
static_assert(sizeof(Motion) == 16 && offsetof(Motion, pos) == 0 &&
              offsetof(Motion, speed) == 4 && offsetof(Motion, limit) == 8 &&
              offsetof(Motion, cruise) == 12, "Motion layout must match TrafficKernels.S");
extern "C" {
#endif

// All four fields share one fixed-point scale. The limit is an absolute position.
void tj_step(Motion* cars, uint32_t count);

// Single simulation owner. The conflict mask is updated only on success.
uint32_t tj_reserve(uint32_t* used, uint32_t mask, int32_t available, uint32_t green);

// Non-overlapping RGB565 rows. Addresses only need 16-bit alignment.
void tj_copy(uint16_t* dst, const uint16_t* src, uint32_t n);
void tj_sprite(uint16_t* dst, const uint16_t* src, uint32_t count);  // Zero is transparent.

// Add a mono wavetable voice to identical left/right PCM slots. Phase
// wraps once per revolution, gain[0] and per-sample gain[1] are Q16.16.
uint32_t tj_siren(int16_t* stereo, uint32_t frames, const int16_t* table256,
                  uint32_t phase, uint32_t increment, const int32_t* gain);

#if TJ_TEST
bool tj_selftest(void);
bool tj_bench(void);
#endif

#ifdef __cplusplus
}
#endif
