#pragma once
#include "../engine/Weather.h"
#include "../cities/District.h"

namespace Atmosphere {
// Cache the current city's endpoint colors in PSRAM. One update returns
// the bit mask of 16-pixel-high strips changed on the background.
bool begin();
void load(City city,const uint16_t* day,uint16_t* map);
uint32_t update(int key,bool finish,uint16_t* map);

// Packed single-pixel version of tj_blend565 for sparse lights and rain.
inline uint16_t mix(uint16_t a,uint16_t b,int weight) {
    constexpr uint32_t mask=0x07e0f81fu;
    const uint32_t x=(a*0x10001u)&mask, y=(b*0x10001u)&mask;
    const uint32_t z=((x*(32-weight)+y*weight+0x02008010u)>>5)&mask;
    return uint16_t(z|(z>>16));
}

struct Bounds { int8_t x,y,w,h; };
Bounds footprint(int heading);
void beams(uint16_t* image,int x,int y,int heading,bool brake,Weather weather);
void lamps(uint16_t* image,int x,int y,int heading,int intensity);
void badge(uint16_t* image,Weather weather);
}
