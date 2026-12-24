// Standalone desktop test. Build with c++ -std=c++17 tools/resistive-test.cpp -o resistive-test
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "../src/hardware/ResistiveTouch.h"
#include "../src/engine/Controls.h"

using Resistive::Calibration;
using Resistive::Contact;
using Resistive::Pair;

static void nearPixel(Pair p, int x, int y, int tolerance=1) {
    assert(std::abs(p.x-x)<=tolerance && std::abs(p.y-y)<=tolerance);
}

static void calibration() {
    Calibration defaults;
    assert(defaults.valid());
    nearPixel(defaults.map({3880,3775}),0,0,0);
    nearPixel(defaults.map({255,300}),479,271,0);
    nearPixel(defaults.map({4095,0}),479,0,0);
    nearPixel(defaults.map({0,4095}),0,271,0);

    // Exercise both axis orders and every combination of electrode directions.
    for (int orientation=0;orientation<8;++orientation) {
        auto raw=[orientation](int x,int y) {
            int16_t a=int16_t(orientation&1 ? 4095-x : x);
            int16_t b=int16_t(orientation&2 ? 4095-y : y);
            return orientation&4 ? Pair{b,a} : Pair{a,b};
        };
        const Pair corners[]={raw(530,590),raw(3547,590),raw(3547,3489),raw(530,3489)};
        Calibration cal;
        assert(cal.fit(corners) && cal.valid());
        nearPixel(cal.map(corners[0]),24,24);
        nearPixel(cal.map(corners[1]),455,24);
        nearPixel(cal.map(corners[2]),455,247);
        nearPixel(cal.map(corners[3]),24,247);
        nearPixel(cal.map(raw(1230,2540)),124,174);
        const Pair collapsed[]={corners[0],corners[0],corners[0],corners[0]};
        assert(!cal.fit(collapsed));
        nearPixel(cal.map(raw(1230,2540)),124,174);
    }
}

static Pair landscape(int x,int y) {
    return {int16_t(3880-y*3625/271),int16_t(3775-x*3475/479)};
}

// Invert the nominal ADC map, then check every screen pixel and every
// light through a press with small jitter, one spike and a missed report.
static void coverage() {
    Calibration cal;
    for (int x=0;x<480;++x)
        for (int y=0;y<272;++y)
            nearPixel(cal.map(landscape(x,y)),x,y,0);
    for (int id=0;id<CityCount;++id) {
        const City city=City(id);
        Contact sensor{};
        TouchFilter finger{};
        int taps=0;
        for (int j=0;j<lightCount(city);++j) {
            const auto center=junctionCenter(j,city);
            for (int k=0;k<28;++k) {
                auto raw=landscape(center.x,center.y);
                raw.x+=((j+k*3)%37)-18;
                raw.y+=((j+k*5)%37)-18;
                if (k==8) raw={3825,945};
                const bool down=sensor.sample(raw,(k>=26 || k==14)?0:731);
                const auto p=cal.map(sensor.point);
                Command cmd{};
                if (finger.sample(down,{p.x,p.y},Mode::Running,city,cmd)) {
                    assert(k==1 && junction(cmd.point,city)==j);
                    ++taps;
                }
            }
            assert(!finger.held && taps==j+1);
        }
    }
}

static void gestures() {
    Contact pen{};
    TouchFilter finger{};
    Command cmd{};
    auto read=[&](Mode mode,Pair raw,int pressure=1000) {
        const bool down=pen.sample(raw,pressure);
        const auto p=down ? Calibration{}.map(pen.point) : Pair{};
        return finger.sample(down,{p.x,p.y},mode,City::Midtown,cmd);
    };
    const auto light=landscape(218,150);
    assert(!read(Mode::Ready,landscape(20,20))); // stray first reading
    assert(!read(Mode::Ready,light));
    assert(read(Mode::Ready,light) && junction(cmd.point)==4);
    assert(!read(Mode::Running,landscape(360,66)));
    nearPixel(Calibration{}.map(pen.point),218,150);
    assert(!read(Mode::Running,light));
    assert(!read(Mode::Running,{},0) && finger.held);
    assert(!read(Mode::Running,light));
    assert(!read(Mode::Running,{},0) && finger.held);
    assert(!read(Mode::Running,{},0) && !finger.held);

    int delta=0;
    auto drag=[&](int x) {
        if (read(Mode::Paused,landscape(x,116))) delta+=cmd.volumeDelta;
    };
    drag(235);
    drag(235);
    assert(finger.dragging && !delta);
    for (int x=235;x<=295;x+=5) drag(x);
    assert(delta>=3 && delta<=5);
    for (int x=295;x>=205;x-=5) drag(x);
    assert(delta<0);
    assert(!read(Mode::Paused,{},0));
    assert(!read(Mode::Paused,{},0) && !finger.dragging);
}

int main() {
    calibration();
    coverage();
    gestures();
    std::puts("Resistive calibration, pixel and junction coverage and volume gestures passed.");
}
