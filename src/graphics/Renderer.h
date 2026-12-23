#pragma once
#include "../engine/Controls.h"
namespace Renderer {
// One bit per 16x16 tile, 30 columns by 17 rows.
struct DirtyMap { uint32_t rows[17]; bool full; };
bool begin();
const DirtyMap& damage();
const uint16_t* paint(const Screen& state, int highlight, uint32_t now);
}
