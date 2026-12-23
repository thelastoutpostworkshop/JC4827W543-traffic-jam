#pragma once
#include <stdint.h>

// level=0 selects a, level=32 selects b. Round each RGB565 component
// independently. Rows only need 16-bit alignment. dst may equal a.
extern "C" void tj_blend565(uint16_t* dst, const uint16_t* a, const uint16_t* b,
                           uint32_t count, uint32_t level);

#if TJ_TEST
bool blendTest();
#endif
