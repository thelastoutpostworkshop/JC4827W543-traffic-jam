#include "Turn.h"

// Round 1024 * (sin(theta), 1 - cos(theta)) at theta = i * pi / 32.
const TurnPoint turnArc[17] = {
    {0, 0},     {100, 5},    {200, 20},   {297, 44},
    {392, 78},  {483, 121},  {569, 173},  {650, 232},
    {724, 300}, {792, 374},  {851, 455},  {903, 541},
    {946, 632}, {980, 727},  {1004, 824}, {1019, 924},
    {1024, 1024}
};

#if TJ_TEST
namespace {

int32_t weighted(int32_t a, int32_t b, int32_t f) {
    // Direct 64-bit weighted sum, with half-way ties rounded up for either sign.
    const int64_t sum = int64_t(a) * (64 - f) + int64_t(b) * f;
    return int32_t(sum >= 0 ? (sum + 32) / 64 : (sum - 31) / 64);
}

bool checkArc(const TurnPoint* samples) {
    for (uint32_t phase = 0; phase <= 1024; ++phase) {
        const uint32_t i = phase == 1024 ? 15 : phase / 64;
        const int32_t f = int32_t(phase - 64 * i);
        const TurnPoint& a = samples[i];
        const TurnPoint& b = samples[i + 1];
        TurnPoint out[3] = {{23, -47}, {1111, 2222}, {-37, 71}};
        tj_turn(out + 1, samples, phase);
        if (out[0].forward != 23 || out[0].lateral != -47 ||
            out[2].forward != -37 || out[2].lateral != 71 ||
            out[1].forward != weighted(a.forward, b.forward, f) ||
            out[1].lateral != weighted(a.lateral, b.lateral, f)) return false;
    }
    return true;
}

}  // namespace

bool turnSelfTest() {
    if (!checkArc(turnArc)) return false;
    TurnPoint signedArc[17];
    for (unsigned i = 0; i <= 16; ++i)
        signedArc[i] = {512 - turnArc[i].forward, turnArc[i].lateral - 512};
    if (!checkArc(signedArc)) return false;
    for (unsigned i = 0; i <= 16; ++i)
        signedArc[i] = (i & 1) ? TurnPoint{INT32_MIN, INT32_MAX}
                               : TurnPoint{INT32_MAX, INT32_MIN};
    return checkArc(signedArc);
}
#endif
