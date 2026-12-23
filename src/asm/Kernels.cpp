#include "Kernels.h"

#if TJ_TEST
#include <string.h>

namespace {

// Use wider intermediates so the oracle is independent of the assembly's clamps.
void stepReference(Motion& car) {
    int64_t next = int64_t(car.speed) + 8;
    const int64_t gap = int64_t(car.limit) - car.pos;
    if (next > car.cruise) next = car.cruise;
    if (next > gap) next = gap;
    if (next < 0) next = 0;
    car.speed = int32_t(next);
    car.pos += car.speed;
}

bool checkMotion() {
    static const Motion initial[] = {
        {42, 42, 42, 42},  // Guard
        {0, 0, 300, 100}, {8, 14, 300, 20}, {50, 20, 53, 100},
        {80, 12, 80, 30}, {75, 9, 70, 20}, {-12, -10, 50, 20},
        {-9, 2, 20, -1}, {INT32_MIN, INT32_MAX, INT32_MAX, INT32_MAX},
        {INT32_MAX, 20, INT32_MIN, 50}, {INT32_MAX - 1, 0, INT32_MAX, 8},
        {-42, -42, -42, -42},  // Guard
    };
    constexpr uint32_t size = sizeof(initial) / sizeof(initial[0]);
    Motion expected[size], actual[size];
    memcpy(expected, initial, sizeof(initial));
    memcpy(actual, initial, sizeof(initial));
    tj_step(actual + 1, 0);
    if (memcmp(expected, actual, sizeof(actual))) return false;
    for (unsigned tick = 0; tick < 16; ++tick) {
        for (uint32_t i = 1; i < size - 1; ++i) stepReference(expected[i]);
        tj_step(actual + 1, size - 2);
        if (memcmp(expected, actual, sizeof(actual))) return false;
    }
    return true;
}

bool checkReservation() {
    const uint32_t masks[] = {0, 1, 2, 3, 0x80000000U, UINT32_MAX};
    const int32_t spaces[] = {INT32_MIN, -1, 0, 1, 42};
    const uint32_t signals[] = {0, 1, 0x80000000U};
    for (uint32_t old : masks) {
        for (uint32_t mask : masks) {
            for (int32_t space : spaces) {
                for (uint32_t signal : signals) {
                    const bool allowed = signal && space > 0 && !(old & mask);
                    const uint32_t expected = allowed ? (old | mask) : old;
                    uint32_t used[] = {0x12345678U, old, 0x87654321U};
                    if (tj_reserve(used + 1, mask, space, signal) != uint32_t(allowed) ||
                        used[1] != expected || used[0] != 0x12345678U ||
                        used[2] != 0x87654321U) return false;
                }
            }
        }
    }
    return true;
}

bool checkRows() {
    // Exercise all four word-alignment combinations and every bulk/tail split.
    constexpr uint32_t width = 40;
    alignas(4) uint16_t source[width], expected[width], actual[width];
    for (uint32_t i = 0; i < width; ++i)
        source[i] = i % 3 == 0 ? 0 : uint16_t(0xF800U + i);
    for (unsigned transparent = 0; transparent <= 1; ++transparent) {
        for (uint32_t s = 2; s <= 3; ++s) {
            for (uint32_t d = 2; d <= 3; ++d) {
                for (uint32_t n = 0; n <= 35; ++n) {
                    for (uint32_t i = 0; i < width; ++i)
                        actual[i] = expected[i] = uint16_t(0x07E0U + i);
                    for (uint32_t i = 0; i < n; ++i) {
                        const uint16_t pixel = source[s + i];
                        if (!transparent || pixel) expected[d + i] = pixel;
                    }
                    if (transparent) tj_sprite(actual + d, source + s, n);
                    else tj_copy(actual + d, source + s, n);
                    if (memcmp(expected, actual, sizeof(actual))) return false;
                }
            }
        }
    }
    return true;
}

}  // namespace

bool tj_selftest(void) {
    return checkMotion() && checkReservation() && checkRows();
}
#endif
