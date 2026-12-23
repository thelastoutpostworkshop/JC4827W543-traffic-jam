// Desktop strategy sweep. Build with -DTJ_TEST=1, the engine and assembly reference sources.
// These portable stand-ins exercise C++ game rules only. The device replay
// independently verifies the assembly kernels and runs the same driver.
#include "../src/testing/Driver.h"
#include "../src/asm/Turn.h"
#include "../src/asm/Orbit.h"
#include "../src/asm/Blend.h"
#include "../src/engine/Weather.h"
#include "../src/engine/Session.h"
#include <stdio.h>
#include <stdlib.h>

extern "C" void tj_step(Motion* a,uint32_t n) {
    for (uint32_t i=0;i<n;++i) {
        auto &m=a[i];
        int speed=m.speed+8;
        if (speed>m.cruise) speed=m.cruise;
        if (speed>m.limit-m.pos) speed=m.limit-m.pos;
        m.speed=speed<0 ? 0 : speed;
        m.pos+=m.speed;
    }
}
extern "C" uint32_t tj_reserve(uint32_t* used,uint32_t mask,int32_t space,uint32_t green) {
    if (!green || space<=0 || (*used&mask)) return 0;
    *used|=mask;
    return 1;
}
extern "C" void tj_turn(TurnPoint* out,const TurnPoint* a,uint32_t phase) {
    const int idx=phase>=1024?15:int(phase/64);
    const int f=int(phase)-64*idx;
    out->forward=(a[idx].forward*(64-f)+a[idx+1].forward*f+32)/64;
    out->lateral=(a[idx].lateral*(64-f)+a[idx+1].lateral*f+32)/64;
}
#if TJ_MOVIE
#include "desktop/movie.h"
#elif TJ_RENDER
#include "desktop/verify.h"
#else
int main(int argc,char**argv) {
    int seeds=argc>1?atoi(argv[1]):16;
    if (seeds<=0 || seeds>10000) return 2;
    if (!weatherTest() || !blendTest()) { fputs("Weather or RGB565 fade failed\n",stderr); return 3; }
    if (!orbitTest()) { fputs("Orbit interpolation failed\n",stderr); return 3; }
    if (!parisTest()) { fputs("Paris routing failed\n",stderr); return 3; }
    if (!trafficSelfTest() || !turnTrafficTest() || !rushTest() ||
        !responseTest() || !incidentRouteTest() || !gridlockTest() || !detourTest() || !routesSelfTest() || !waveTest()) return 3;
    puts("city,seed,policy,ticks,trips,score,waiting,taps,peak,peakMoving,calls,rescues,diversions,openingWaitTicks");
    for (int city=0;city<CityCount;city++)
    for (int s=0;s<seeds;s++) for (int p=0;p<4;++p) {
        uint32_t seed=4827543u+s;
        Session g;
        g.reset(seed,City(city));
        Frame f{};
        TouchFilter touch;
        Driver driver;
        int taps=0,peak=0,moving=0;
        uint32_t openingWaitTicks=0;
        for (int t=0;t<7200;++t) {
            g.snapshot(f);
            int j=driver.choose(Policy(p),f,City(city));
            if (j>=0 && touch.pressed(true)) {
                if (g.tap(junction(junctionCenter(j,City(city)),City(city)))) ++taps;
                touch.pressed(false);
            }
            if (f.over) break;
            // Sum every queue sample before stepping through the first minute.
            if (t<1200) openingWaitTicks+=f.waiting;
            g.step();
            if (!g.valid()) {
                fprintf(stderr,"Invalid state city=%d seed=%u policy=%d t=%d\n",city,seed,p,t);
                return 4;
            }
            if (peak<f.count) peak=f.count;
            if (moving<f.count-int(f.waiting-f.pending)) moving=f.count-int(f.waiting-f.pending);
        }
        g.snapshot(f);
        printf("%d,%u,%d,%u,%u,%d,%u,%d,%d,%d,%u,%u,%u,%u\n",
               city,seed,p,f.tick,f.trips,f.score,f.waiting,taps,peak,moving,
               f.response.calls,f.response.rescues,f.response.diversions,openingWaitTicks);
    }
    return 0;
}
#endif
