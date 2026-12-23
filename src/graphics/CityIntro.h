#pragma once
#include <stdint.h>

namespace CityIntro {
// Draw on a copy of the title. The immutable title provides the background
// to restore each animated strip, even if presentation skipped a frame.
void paint(uint16_t* image,const uint16_t* base,unsigned ms,uint32_t* rows);
}
