#pragma once
#include <stdint.h>

// All engines, display effects and audio use the same 20 Hz round clock.
// The scale of 32 matches tj_blend565. Rain changes only during periods
// of stable light, so the renderer only needs two endpoints at a time.
struct Weather {
    uint8_t sunset;   // Daylight to warm evening light
    uint8_t night;    // Evening to illuminated night
    uint8_t rain;

    static constexpr unsigned Period=120*20;
    static Weather at(uint32_t tick) {
        const int t=tick%Period;
        auto ramp=[](int delta,int step) {
            return uint8_t(delta<=0 ? 0 : delta>=step*32 ? 32 : delta/step);
        };
        const int light=t<50*20 ? t : 100*20-t;
        const int rain=t<76*20 ? t-40*20 : t-94*20;
        return {ramp(light-12*20,5),ramp(light-20*20,10),
                ramp(rain<204 ? rain : 408-rain,4)};
    }

    // Up to one eighth slower in a downpour. Always start with the dry
    // speed so a passing shower doesn't permanently slow a vehicle.
    int speed(int dry) const { return dry-((dry*rain+128)>>8); }
    int headlights() const { return night>rain ? night : rain; }
    // Monotonic on each transition. Wet day = -32, day = 0,
    // golden hour = 32, night = 64 and wet night = 96.
    int lightKey() const { return sunset+night+(night ? rain : -rain); }
};

#if TJ_TEST
inline bool weatherTest() {
    int last=0;
    for (unsigned t=0;t<=Weather::Period;++t) {
        const auto w=Weather::at(t);
        const int step=w.lightKey()-last;
        if (step>1 || step<-1 || w.sunset>32 || w.night>32 || w.rain>32 ||
            (w.rain && w.sunset!=w.night) || w.speed(48)<42 || w.speed(48)>48 ||
            w.lightKey()!=Weather::at(t+Weather::Period).lightKey()) return false;
        last=w.lightKey();
    }
    return Weather::at(0).lightKey()==0 && Weather::at(400).lightKey()==32 &&
           Weather::at(720).lightKey()==64 && Weather::at(1000).lightKey()==96 &&
           Weather::at(1000).speed(48)==42 && Weather::at(1760).lightKey()==0 &&
           Weather::at(2100).lightKey()==-32 && Weather::at(2399).speed(48)==48;
}
#endif
