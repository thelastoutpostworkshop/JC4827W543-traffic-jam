#include "App.h"
#include "Version.h"
#include "testing/Driver.h"
#include "asm/Turn.h"
#include "asm/Orbit.h"
#include "asm/Blend.h"
#include "engine/Weather.h"
#include "engine/Session.h"
#include "engine/Controls.h"
#include "graphics/Renderer.h"
#include "hardware/Board.h"
#if TJ_TEST
#include "hardware/StreetVoice.h"
#endif
#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

namespace {
constexpr uint32_t Seed = 4827543;
constexpr uint32_t TickMs = 50;
QueueHandle_t snapshots, commands;
Preferences settings;
bool started = false;
Screen view{};
TouchFilter finger;
Mode painted=Mode::Title;
City paintedCity=City::Midtown;
uint8_t paintedPage=0;
int highlight = -1;
uint32_t clearAt = 0;
uint8_t activeLevel = 1;
#if !TJ_TEST
uint8_t savedLevel = 1;
uint32_t volumeChanged = 0, lastPreview = 0;
#endif

// This state is private to the simulation task after initialization.
Session game;
Screen state{};
void finishRound() {
    if (state.mode!=Mode::Running || !state.frame.over) return;
    state.mode=Mode::Finished;
    state.newBest=state.frame.score>state.best();
    if (state.newBest)
        state.records[int(state.city)]=state.frame.score;
}

void restart() {
    game.reset(Seed,state.city);
    state.mode = Mode::Ready;
    state.intro.enabled=false;
    state.taps = 0;
    state.newBest=false;
    game.snapshot(state.frame);
}

// Only the simulation task owns navigation. The first city selection has
// already prepared the map, but traffic waits for the first real light tap.
Mode guideReturn;
void openGuide(Mode destination) {
    state.intro.enabled=false;
    state.guidePage=0;
    state.guideFlipped=false;
    guideReturn=destination;
    state.mode=Mode::Guide;
}

void guideTap(Point p) {
    if (p.x<0 || p.y<0 || p.x>=480 || p.y>=272) return;
    const bool skip=p.x>=380 && p.y<58;
    const bool next=p.x>=344 && p.y>=210;
    if (skip || (next && state.guidePage==2)) {
        state.guideSeen=true;
        state.mode=guideReturn;
    } else if (next) {
        ++state.guidePage;
    } else if (p.y>=210 && p.x<132 && state.guidePage) {
        --state.guidePage;
    } else if (!state.guidePage && p.x>=12 && p.y>=58 && p.y<208 &&
               (p.x<198 || (p.x<380 && p.y<94))) {
        state.guideFlipped=!state.guideFlipped;
    }
}

void handle(const Command& input) {
    if (!input.applies(state)) return;
    const Point p=input.point;
    if (state.mode==Mode::Guide) {
        guideTap(p);
    } else if (state.mode==Mode::Title) {
        if (p.y>=5 && p.y<63 && p.x>=370 && p.x<480) {
            state.intro.enabled=false;
            state.mode=Mode::About;
        } else if (p.y>=5 && p.y<63 && p.x>=275 && p.x<370) {
            state.intro.toggle(micros());
        } else if (p.y>=5 && p.y<63 && p.x>=199 && p.x<275) {
            openGuide(Mode::Title);
        } else if (p.y>=68 && p.y<264 && p.x>=12 && p.x<468) {
            state.city=City((p.x-12)/152);
            restart();
            if (!state.guideSeen) openGuide(Mode::Ready);
        }
    } else if (state.mode==Mode::About) {
        if (p.x>=0 && p.x<110 && p.y>=0 && p.y<58) state.mode=Mode::Title;
    } else if (state.mode==Mode::Finished) {
        if (p.y>=177 && p.y<246 && p.x>=72 && p.x<408) {
            if (p.x<240) state.mode=Mode::Title;
            else restart();
        }
    } else if (state.mode==Mode::Paused) {
        if (!input.volumeDelta && p.x>=298 && p.x<408 && p.y>=37 && p.y<88) {
            openGuide(Mode::Paused);
        } else if (input.volumeDelta) {
            const int next=int(state.volume)+input.volumeDelta;
            state.volume=next<0 ? 0 : next>Board::MaxVolume ? Board::MaxVolume : next;
        } else if (VolumeBar::inRow(p) && p.x>=74 && p.x<406) {
            if (p.x<140) state.volume=0;
            else if (p.x<VolumeBar::DragLeft && state.volume) --state.volume;
            else if (p.x>=VolumeBar::DragRight && state.volume<Board::MaxVolume) ++state.volume;
        } else if (p.y>=170 && p.y<231 && p.x>=72 && p.x<408) {
            if (p.x<180) state.mode=Mode::Title;
            else if (p.x<288) restart();
            else state.mode=state.frame.tick ? Mode::Running : Mode::Ready;
        }
    } else if (p.y < 43 && p.x >= 433) {
        state.mode = Mode::Paused;
    } else {
        const int j = junction(p,state.city);
        if (j >= 0 && game.tap(j)) {
            ++state.taps;
            state.mode = Mode::Running;
        }
    }
}

#if TJ_TEST
// Repeat the suite so attaching mid-run never requires a serial command.
uint32_t run = 0, savedTick = 0;
uint8_t savedSeconds=0;
int cases = 0, failed = 0;
TouchFilter synthetic;
void check(const char* name, bool pass) {
    ++cases;
    if (!pass) ++failed;
    Serial.printf("CASE run=%u %s %s tick=%u\n",run,name,pass?"PASS":"FAIL",state.frame.tick);
}
void inject(bool down,int x,int y) {
    Command input;
    if (synthetic.sample(down,{int16_t(x),int16_t(y)},state.mode,state.city,input)) {
        input.guidePage=state.guidePage;
        handle(input);
    }
}
void click(int x,int y) { inject(true,x,y); inject(false,x,y); }
// Accelerated rounds use the live press filter and handler. Keep their frames
// and sounds off the LCD, and yield regularly so the idle task can run.
struct Result { uint32_t ticks, trips; int score; uint32_t calls, rescues, diversions; };
Result drive(Policy policy) {
    restart();
    Driver driver;
    uint32_t peak=0, maxStep=0;
    for (int t=0;t<7200 && !state.frame.over;++t) {
        const int j=driver.choose(policy,state.frame,state.city);
        if (j>=0) {
            const Point p=junctionCenter(j,state.city);
            click(p.x,p.y);
        }
        if (state.mode!=Mode::Running) { state.healthy=false; break; }
        const uint32_t start=micros();
        game.step();
        game.snapshot(state.frame);
        const uint32_t dt=micros()-start;
        if (dt>maxStep) maxStep=dt;
        if (!game.valid()) {
            Serial.printf("ERROR invalid traffic policy=%d tick=%u\n",int(policy),state.frame.tick);
            state.healthy=false;
            break;
        }
        if (state.frame.count>int(peak)) peak=state.frame.count;
        if (!(t%64)) vTaskDelay(2);
    }
    const auto& f=state.frame;
    const int previous=state.best();
    finishRound();
    state.healthy &= state.newBest==(f.score>previous);
    Serial.printf("DRIVE city=%d policy=%d ticks=%u trips=%u score=%d taps=%u peak=%u max_us=%u calls=%u rescues=%u detours=%u\n",
                  int(state.city),int(policy),f.tick,f.trips,f.score,state.taps,peak,maxStep,
                  f.response.calls,f.response.rescues,f.response.diversions);
    return {f.tick,f.trips,f.score,f.response.calls,f.response.rescues,f.response.diversions};
}
void strategies() {
    const size_t before=ESP.getFreeHeap();
    const auto idle=drive(Policy::Idle);
    const auto mainRoad=drive(Policy::Arterial);
    const auto rotation=drive(Policy::Rotation);
    const auto smart=drive(Policy::Adaptive);
    const auto replay=drive(Policy::Adaptive);
    check("driver",state.healthy && idle.ticks && smart.trips>idle.trips);
    check("balance",rotation.score>mainRoad.score && smart.score>mainRoad.score);
    check("deterministic",smart.ticks==replay.ticks && smart.trips==replay.trips &&
          smart.score==replay.score);
    check("midtown-calls",smart.calls>=3 && smart.rescues && smart.diversions &&
          smart.calls==replay.calls && smart.rescues==replay.rescues &&
          smart.diversions==replay.diversions);
    const int midtownBest=state.best();
    click(125,211);
    click(240,120);
    check("mtl-selected",state.city==City::Montreal && state.mode==Mode::Ready &&
          state.frame.count==13 && state.frame.signals[5]==0);
    const auto mtlIdle=drive(Policy::Idle);
    const auto mtlMain=drive(Policy::Arterial);
    const auto mtlRotate=drive(Policy::Rotation);
    const auto mtl=drive(Policy::Adaptive);
    check("mtl-drive",state.healthy && state.mode==Mode::Finished &&
          mtl.trips>mtlIdle.trips && mtl.score>mtlMain.score && mtlRotate.score>0 &&
          state.frame.longestWait && state.frame.roundFlow<100);
    const Command stale{{359,234},Mode::Running,City::Montreal};
    const Command retry{{337,201},Mode::Finished,City::Montreal};
    check("stale-tap",!stale.applies(state) && retry.applies(state));
    const int record=state.best();
    click(337,201);
    check("mtl-retry",state.mode==Mode::Ready && state.city==City::Montreal &&
          state.best()==record && !state.frame.tick && !state.taps);
    const auto again=drive(Policy::Adaptive);
    check("mtl-repeat",mtl.score==again.score && mtl.trips==again.trips && mtl.ticks==again.ticks);
    check("port-calls",mtl.calls>=3 && mtl.rescues && mtl.diversions &&
          mtl.calls==again.calls && mtl.rescues==again.rescues &&
          mtl.diversions==again.diversions);
    click(120,210);
    check("city-return",state.mode==Mode::Title);
    click(126,100);
    check("mtl-best",record>=mtl.score && state.city==City::Midtown &&
          state.best()==midtownBest && state.mode==Mode::Ready);
    click(455,20);
    click(120,194);
    click(396,120);
    check("paris-selected",state.city==City::Paris && state.mode==Mode::Ready &&
          state.frame.count==12 && !state.frame.tick && state.frame.signals[6]==4);
    const auto idleParis=drive(Policy::Idle);
    const auto mainParis=drive(Policy::Arterial);
    const auto rotateParis=drive(Policy::Rotation);
    const auto paris=drive(Policy::Adaptive);
    check("paris-drive",state.healthy && state.mode==Mode::Finished &&
          paris.trips>idleParis.trips && rotateParis.score>mainParis.score &&
          paris.score>mainParis.score && state.frame.rightTurns>60);
    const int parisBest=state.best();
    const auto repeatParis=drive(Policy::Adaptive);
    check("paris-calls",paris.calls>=3 && paris.rescues && paris.diversions &&
          paris.rescues==repeatParis.rescues && paris.calls==repeatParis.calls &&
          paris.diversions==repeatParis.diversions);
    check("paris-repeat",paris.ticks==repeatParis.ticks && paris.score==repeatParis.score &&
          paris.trips==repeatParis.trips);
    click(337,201);
    check("paris-best",state.mode==Mode::Ready && state.city==City::Paris &&
          state.best()==parisBest && parisBest>=paris.score &&
          state.records[0]==midtownBest && state.records[1]==record);
    state.city=City::Midtown;
    const size_t after=ESP.getFreeHeap();
    Serial.printf("STRESS before=%u after=%u min=%u stack=%u\n",unsigned(before),
                  unsigned(after),ESP.getMinFreeHeap(),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    check("memory",after+256>=before && uxTaskGetStackHighWaterMark(nullptr)>512);
    restart();
}
// Reach each weather boundary through the same controls as a normal round.
// This advances the fixed clock only during setup. Let the board present
// the transition at normal speed before the next case.
void playTo(City city,uint32_t target) {
    click(457,21);
    click(122,194);
    click(88+152*int(city),120);
    state.healthy &= state.mode==Mode::Ready && state.city==city;
    Driver driver;
    while (state.frame.tick<target && !state.frame.over) {
        const int j=driver.choose(Policy::Adaptive,state.frame,city);
        if (j>=0) {
            const auto p=junctionCenter(j,city);
            click(p.x,p.y);
        }
        if (state.mode!=Mode::Running) { state.healthy=false; break; }
        game.step();
        game.snapshot(state.frame);
        state.healthy &= game.valid();
        if (!(state.frame.tick%64)) vTaskDelay(2);
    }
    state.healthy &= state.frame.tick==target;
}

constexpr int MenuSteps=72;
int savedCards[CityCount];
void replay(int i) {
    if (i==-MenuSteps) {
        // Allow the first full display transfer and the CPU 0 idle task to
        // finish before the high-priority, accelerated test workload.
        vTaskDelay(pdMS_TO_TICKS(120));
        ++run;
        cases=failed=0;
        state.city=City::Midtown;
        // Synthetic rounds do not read or write preferences.
        state.guideSeen=true;
        Serial.printf("BEGIN build=" TJ_VERSION " suite=14 run=%u seed=%u\n",run,Seed);
        restart();
        state.volume=0;
        state.healthy=true;
        check("audio-range",Board::audioRangeTest());
        check("street-kernel",streetTest());
        check("intro-audio",introAudioTest());
        Intro clock;
        constexpr uint32_t at=0xfff00000u;
        clock.toggle(at);
        check("intro-clock",clock.elapsed(at)==0 && clock.playing(at+7999999u) &&
              !clock.playing(at+8000000u));
        check("siren-kernel",Board::sirenKernelTest());
        check("effects",Board::effectsTest());
        check("assembly",tj_selftest());
        check("blend",blendTest());
        check("weather",weatherTest());
        check("rain-audio",Board::rainTest());
        check("incident-routes",incidentRouteTest());
        check("response",responseTest());
        check("cycles",tj_bench());
        check("turn-kernel",turnSelfTest());
        check("orbit",orbitTest());
        check("paris-routes",parisTest());
        check("routes",routesSelfTest());
        check("detour",detourTest());
        check("traffic",trafficSelfTest());
        check("turn-clearance",turnTrafficTest());
        check("rush",rushTest());
        check("green-wave",waveTest());
        check("gridlock",gridlockTest());
        vTaskDelay(2);
        strategies();
        state.mode=Mode::Title;
        click(10,30);
        check("title",state.mode==Mode::Title);
        // Tap each score row and return through Pause. The whole card
        // should open the matching city with that same best score.
        bool consistent=true;
        for (int c=0;c<CityCount;++c) {
            savedCards[c]=state.records[c];
            click(115+152*c,246);
            consistent &= state.mode==Mode::Ready && state.city==City(c) &&
                          savedCards[c]>0 && state.best()==savedCards[c] && !state.frame.tick;
            click(457,20);
            click(122,194);
            consistent &= state.mode==Mode::Title && state.records[c]==savedCards[c];
        }
        check("card-records",consistent);
        Serial.printf("RECORDS midtown=%d montreal=%d paris=%d\n",
                      state.records[0],state.records[1],state.records[2]);
        state.guideSeen=false;
        click(395,140);
        check("guide-first",state.mode==Mode::Guide && !state.guidePage &&
              !state.guideSeen && !state.frame.tick && state.city==City::Paris);
    }
    if (i==-65) {
        inject(true,106,130);
        inject(true,400,234);
        inject(false,400,234);
        check("guide-practice",!state.guidePage && state.guideFlipped &&
              !state.frame.tick && state.taps==0);
    }
    if (i==-59) {
        click(400,234);
        Command late{{400,234},Mode::Guide,state.city};
        handle(late); // A queued press from page zero cannot skip page one.
        check("guide-next",state.guidePage==1 && !state.guideSeen);
    }
    if (i==-52) {
        click(55,235);
        check("guide-back",state.guidePage==0 && state.guideFlipped);
        click(400,234);
        click(400,234);
    }
    if (i==-44) {
        click(405,230);
        check("guide-done",state.mode==Mode::Ready && state.city==City::Paris &&
              state.guideSeen && !state.frame.tick && !state.taps);
        click(457,19);
        click(122,194);
        click(249,140);
        check("guide-once",state.mode==Mode::Ready && state.city==City::Montreal);
        click(457,19);
        click(122,194);
        click(240,32);
        check("guide-help",state.mode==Mode::Guide && !state.guidePage && !state.guideFlipped);
    }
    if (i==-36) {
        click(426,28);
        bool back=state.mode==Mode::Title;
        state.guideSeen=false;
        click(240,140);
        click(426,28);
        check("guide-skip",back && state.guideSeen && state.mode==Mode::Ready &&
              state.city==City::Montreal && !state.frame.tick);
        click(457,19);
        click(122,194);
        click(321,32);
    }
    if (i==-28) {
        check("intro-replay",state.mode==Mode::Title && state.intro.playing(micros()) &&
              !state.frame.tick);
        inject(true,416,33);
        inject(true,55,31); // A held contact cannot also press Back.
        inject(false,55,31);
        click(376,144); // Scanning the QR needs no touch action.
        check("about",state.mode==Mode::About && !state.intro.enabled && !state.frame.tick);
    }
    if (i==-6) {
        click(48,26);
        bool kept=true;
        for (int c=0;c<CityCount;++c) kept &= savedCards[c]==state.records[c];
        check("records-back",kept && state.mode==Mode::Title);
        check("about-back",state.mode==Mode::Title && !state.intro.enabled && !state.frame.tick);
        click(320,35);
        click(320,35);
        check("intro-stop",!state.intro.enabled && state.mode==Mode::Title);
        click(320,35);
    }
    if (i==0) {
        const bool playing=state.intro.playing(micros());
        click(100,116);
        check("intro-skip",playing && !state.intro.enabled && state.mode==Mode::Ready);
        check("choose",state.mode==Mode::Ready && !state.frame.tick);
        check("medals",rating(0)==0 && rating(7999)==0 && rating(8000)==1 && rating(18000)==2 &&
              rating(5000,City::Montreal)==1 && rating(10000,City::Montreal)==2 &&
              rating(11999,City::Paris)==0 && rating(12000,City::Paris)==1 && rating(24000,City::Paris)==2);
        check("mapping",junction({53,42})==0 && junction({52,42})==-1 &&
              junction({101,66})==-1 && junction({455,110})==-1);
    }
    if(i==2) {click(455,110);check("outside",state.mode==Mode::Ready && !state.taps);}
    if(i==4) inject(true,218,150);
    if(i==5) {inject(true,77,66);inject(false,77,66);click(218,150);}
    if(i==6) check("hold-and-retap",state.taps==1 && state.frame.signals[4]==2);
    if(i==17) check("clearance",state.frame.signals[4]==4);
    if(i==66) check("opposing-green",state.frame.signals[4]==1);
    if(i>=67 && i<=75) {
        int j=i-67;
        if(j!=4) click(77+141*(j%3),66+84*(j/3));
    }
    if(i==78) check("all-nine",state.taps==9);
    if(i==85) {savedTick=state.frame.tick;click(457,21);}
    if (i==90) {
        check("paused",state.mode==Mode::Paused && state.frame.tick==savedTick);
        click(365,61);
        const bool opened=state.mode==Mode::Guide;
        click(420,32);
        check("guide-paused",opened && state.mode==Mode::Paused && state.frame.tick==savedTick);
        click(250,119); // A tap must not jump to the middle.
        click(164,119); // Lower limit.
        bool ok=state.volume==0;
        for (int n=1;n<=10;++n) { click(375,119); ok &= state.volume==n; }
        click(375,119);
        ok &= state.volume==10;
        click(164,119);
        ok &= state.volume==9;
        click(105,119);
        check("sound-level",ok && !state.volume);
        inject(true,195,119);
        inject(true,205,119); // Below the drag threshold.
    }
    if (i==91) {
        bool ok=state.volume==0;
        inject(true,231,119);
        ok &= state.volume==3;
        inject(true,315,119);
        ok &= state.volume==10;
        inject(true,375,191); // Dragging over Resume must never trigger it.
        ok &= state.mode==Mode::Paused && state.volume==10;
        state.healthy &= ok;
    }
    if (i==92) {
        inject(true,363,119);
        state.healthy &= state.volume==9;
    }
    if (i==93) {
        inject(true,210,119);
        inject(false,210,119);
        check("volume-drag",state.healthy && !state.volume && state.mode==Mode::Paused &&
              state.frame.tick==savedTick && !synthetic.dragging);
        click(342,194);
    }
    if(i==100) check("resume",state.mode==Mode::Running && state.frame.tick>savedTick && !state.volume);
    if(i==139) {
        check("visible-turns",state.frame.leftTurns+state.frame.rightTurns>0);
        check("invariants",state.healthy && game.valid());
        click(456,20);
        click(228,194);
    }
    if(i==142) {
        check("restart",state.frame.tick==0 && !state.taps && state.mode==Mode::Ready);
        game.peakFixture();
        game.snapshot(state.frame);
        state.mode=Mode::Running;
        check("peak-start",state.frame.count==102 && game.valid());
    }
    if(i==195) {
        check("peak-run",state.frame.tick==53 && state.healthy && game.valid());
        click(456,20);
        click(126,201);
    }
    if (i==208) {
        click(240,120);
        check("live-city",state.city==City::Montreal && state.mode==Mode::Ready);
    }
    if (i==218) click(359,150);
    if (i==236) click(218,66);
    if (i==250) click(218,234);
    if (i==270) click(218,150);
    if (i==295) {
        check("mtl-played",state.taps==4 && state.mode==Mode::Running &&
              state.healthy && game.valid() && state.frame.tick==77);
        // A call can be deferred while an approach or accident site is
        // occupied. Advance the real simulation to the first safe dispatch
        // (bounded at 20 s), then exercise its timer at normal speed.
        while (state.frame.tick<400 && !state.frame.over && !state.frame.response.kind) {
            game.step();
            game.snapshot(state.frame);
            state.healthy &= game.valid();
        }
        Serial.printf("DISPATCH run=%u tick=%u block=%d unit=%u seconds=%u\n",run,
                      state.frame.tick,int(state.frame.response.block),
                      unsigned(state.frame.response.kind),unsigned(state.frame.response.seconds));
    }
    if (i==328) {
        const auto& r=state.frame.response;
        check("dispatch-live",r.kind==1 && r.block>=0 && r.seconds && r.remaining &&
              state.healthy && game.valid());
        savedTick=state.frame.tick;
        savedSeconds=r.seconds;
        click(457,21);
    }
    if (i==338) {
        check("dispatch-pause",state.mode==Mode::Paused && state.frame.tick==savedTick &&
              state.frame.response.kind==1 && state.frame.response.seconds==savedSeconds);
        click(340,190);
    }
    if (i==378) {
        check("dispatch-resume",state.mode==Mode::Running && state.frame.tick==savedTick+40 && state.frame.response.seconds+2==savedSeconds &&
              state.frame.response.kind==1 && state.healthy && game.valid());
        click(457,21);
        click(224,190);
        check("dispatch-reset",state.mode==Mode::Ready && !state.frame.response.calls &&
              !state.frame.response.kind && state.frame.response.block<0 && !state.frame.tick);
        click(457,21);
        click(122,194);
    }
    if (i==385) click(393,121);
    if (i==393) {
        click(240,150);
        check("paris-island",state.mode==Mode::Ready && state.city==City::Paris && !state.taps);
    }
    if (i>=396 && i<=431 && (i-396)%7==0) {
        const auto p=junctionCenter((i-396)/7,City::Paris);
        click(p.x,p.y);
    }
    if (i==442) {
        check("paris-lights",state.taps==6 && state.healthy && state.frame.tick==46 &&
              state.mode==Mode::Running && game.valid());
        while (state.frame.tick<400 && !state.frame.over && !state.frame.response.kind) {
            game.step();
            game.snapshot(state.frame);
            state.healthy &= game.valid();
        }
        const auto& r=state.frame.response;
        check("paris-dispatch",r.kind==1 && r.remaining==2 && r.block>=0 &&
              r.seconds==30 && state.healthy && state.frame.rightTurns>=2);
    }
    if (i==487) {
        check("paris-live",state.healthy && game.valid() && state.frame.response.kind==1 &&
              state.frame.response.seconds==28 && state.frame.leftTurns>2);
    }
    if (i==490) playTo(City::Midtown,540);
    if (i==542) {
        const auto w=Weather::at(state.frame.tick);
        check("twilight",state.healthy && state.city==City::Midtown && w.night==19 && !w.rain);
        playTo(City::Montreal,940);
    }
    if (i==602) {
        const auto w=Weather::at(state.frame.tick);
        check("night-rain",state.healthy && state.city==City::Montreal && w.rain==32 && w.night==32);
        click(457,21);
    }
    if (i==615) {
        check("weather-pause",state.mode==Mode::Paused && state.frame.tick==1000);
        click(340,194);
    }
    if (i==625) {
        check("weather-resume",state.mode==Mode::Running && state.frame.tick==1010);
        playTo(City::Paris,1960);
    }
    if (i==700) {
        const auto w=Weather::at(state.frame.tick);
        check("day-rain",state.healthy && state.city==City::Paris && w.rain==32 && w.night==0);
        click(457,21);
        click(224,190);
        check("weather-retry",state.mode==Mode::Ready && !state.frame.tick &&
              !Weather::at(state.frame.tick).lightKey() && game.valid());
        Serial.printf("END build=" TJ_VERSION " run=%u expected=91 cases=%d passed=%d failed=%d\n",
                      run,cases,cases-failed,failed);
    }
}
#endif

void simulate(void*) {
    TickType_t wake=xTaskGetTickCount();
    uint32_t phase=0;
    for (;;) {
#if TJ_TEST
        const int i=int(phase++%(706+MenuSteps))-MenuSteps;
        replay(i);
        if (i==-MenuSteps || i==295 || i==442 || i==490 || i==542 || i==625)
            wake=xTaskGetTickCount(); // exclude fast-forward self-tests
#else
        Command input;
        while (xQueueReceive(commands,&input,0)==pdTRUE)
            handle(input);
#endif
        const uint32_t start=micros();
        if(state.mode==Mode::Running) game.step();
        game.snapshot(state.frame);
        finishRound();
        state.stepUs=micros()-start;
#if TJ_TEST
        state.healthy &= game.valid();
#endif
        state.stamp=micros();
        // Retire the one-shot before the 32-bit microsecond clock wraps.
        if (state.mode!=Mode::Title || !state.intro.playing(state.stamp))
            state.intro.enabled=false;
        xQueueOverwrite(snapshots, &state);
        vTaskDelayUntil(&wake,pdMS_TO_TICKS(TickMs));
    }
}

void pollTouch() {
#if !TJ_TEST
    Point p{};
    const bool down=Board::touch(p.x,p.y);
    Command input;
    if (!finger.sample(down,p,painted,paintedCity,input)) return;
    input.guidePage=paintedPage;
    if (xQueueSend(commands,&input,0)!=pdTRUE) return;
    if (input.volumeDelta) return;
    if(painted==Mode::Running || painted==Mode::Ready) {
        highlight=junction(p,paintedCity);
        clearAt=millis()+115;
    }
    Serial.printf("TAP x=%d y=%d junction=%d tick=%u\n",p.x,p.y,junction(p,paintedCity),view.frame.tick);
#endif
}

void updateView() {
    const uint32_t taps=view.taps;
    const int countdown=view.frame.countdown;
    const Mode old=view.mode;
    const uint8_t page=view.guidePage;
    const bool flipped=view.guideFlipped;
#if !TJ_TEST
    const bool hadGuide=view.guideSeen;
#endif
    const auto previous=view.frame.response;
    if(xQueueReceive(snapshots,&view,0)!=pdTRUE) return;
#if !TJ_TEST
    if (view.guideSeen && !hadGuide && !settings.putBool("guide",true))
        Serial.println("[guide] unable to save preference");
    // Preview the drag at a comfortable cadence. Keep intermediate levels
    // in RAM and save the last value once the finger has lifted.
    const uint32_t now=millis();
    if (view.volume!=activeLevel) {
        activeLevel=view.volume;
        Board::volume(activeLevel);
        volumeChanged=now;
        if (activeLevel && (!finger.dragging || now-lastPreview>=100)) {
            Board::cue(1);
            lastPreview=now;
        }
    }
    if (!finger.dragging && activeLevel!=savedLevel && now-volumeChanged>=150) {
        settings.putUChar("volume",activeLevel);
        savedLevel=activeLevel;
    }
#endif
    Board::intro(view.mode==Mode::Title && view.intro.enabled);
    const auto& call=view.frame.response;
    const bool running=view.mode==Mode::Running;
    Board::siren(running ? call.kind : 0,call.proximity,running ? Weather::at(view.frame.tick).rain : 0);
    // Compare counters rather than exact ticks. The one-slot queue may
    // coalesce two snapshots during a display transfer.
    if (running && call.calls>previous.calls) {
        Board::cue(7);
        Board::cue(4);
    }
    if (running && call.result && call.result!=previous.result)
        Board::cue(call.result==1 ? 5 : 6);
    if (running && previous.block>=0 && call.block<0) Board::cue(8);
    if(old!=Mode::Finished && view.mode==Mode::Finished) {
        Board::cue(3);
#if !TJ_TEST
        const char* key=district(view.city).bestKey;
        if(view.best()>settings.getInt(key,0)) settings.putInt(key,view.best());
#endif
    }
    else if ((view.mode==Mode::Guide && (old!=Mode::Guide || page!=view.guidePage ||
              flipped!=view.guideFlipped)) || (old==Mode::Guide && view.mode!=Mode::Guide) ||
             (old==Mode::Title && view.mode!=Mode::Title) ||
             (old==Mode::About && view.mode==Mode::Title)) Board::cue(1);
    else if(!countdown && view.frame.countdown>0) Board::cue(2);
    else if(view.taps>taps) Board::cue(1);
}
} // namespace

void startTrafficJam() {
    Serial.begin(115200);
    // Keep play nonblocking with no host attached. During replay, allow
    // brief waits for USB to drain bursts of adjacent CASE records.
    Serial.setTxTimeoutMs(TJ_TEST ? 2 : 0);
    delay(250);
    Serial.printf("Traffic Jam | v" TJ_VERSION " | test=%d\n",TJ_TEST);
    if (!Board::begin() || !Renderer::begin()) return;
    snapshots=xQueueCreate(1,sizeof(Screen));
    commands=xQueueCreate(16,sizeof(Command));
    if(!snapshots || !commands) return;
#if TJ_TEST
    delay(1200); // Let the USB monitor attach before the first suite header.
    activeLevel=0; // Synthetic touches never play the high-volume preview.
#else
    if(settings.begin("traffic-jam",false)) {
        savedLevel=settings.getUChar("volume",1);
        state.guideSeen=settings.getBool("guide",false);
        for (int i=0;i<CityCount;++i) state.records[i]=settings.getInt(district(City(i)).bestKey,0);
    }
    if(savedLevel>Board::MaxVolume) savedLevel=1;
    activeLevel=savedLevel;
#endif
    Board::volume(activeLevel);
    state.volume=activeLevel;
    Serial.printf("[guide] first city=%s\n",state.guideSeen ? "ready" : "tutorial");
    Serial.printf("[audio] volume=%u/%u\n",unsigned(activeLevel),unsigned(Board::MaxVolume));
    state.healthy=true;
    restart();
    state.mode=Mode::Title;
    // The replay starts its timed intro after its accelerated simulation
    // batch, when the display task has the same CPU budget as in play.
    if (!TJ_TEST) state.intro.toggle(micros());
    view=state;
    Board::intro(state.intro.enabled);
    started=xTaskCreatePinnedToCore(simulate,"traffic",8192,nullptr,2,nullptr,0)==pdPASS;
}

void updateTrafficJam() {
    if(!started) {
        Serial.println("ERROR initialization failed. Check LCD, touch profile, and OPI PSRAM.");
        delay(1000);
        return;
    }
    static uint32_t deadline=0, report=millis(), frames=0, draw=0, send=0, submit=0;
    pollTouch();
    updateView();
    uint32_t t=micros();
    if (int32_t(t-deadline)<0) {delay(1);return;}
    // Keep the 30 Hz cadence across sub-millisecond scheduler jitter. A full
    // screen transfer can miss a frame, so never accumulate catch-up work.
    if (int32_t(t-deadline)>=33333) deadline=t;
    deadline+=33333;
    if(highlight>=0 && int32_t(millis()-clearAt)>=0) highlight=-1;
    const auto *image=Renderer::paint(view,highlight,t);
    uint32_t drawn=micros();
    const auto& dirty=Renderer::damage();
    send+=Board::present(image,dirty.full ? nullptr : dirty.rows);
    painted=view.mode;
    paintedCity=view.city;
    paintedPage=view.guidePage;
    draw+=drawn-t;
    submit+=micros()-drawn;
    ++frames;
    const uint32_t now=millis();
    if(now-report>=1000) {
        const auto sky=Weather::at(view.frame.tick);
        // Avoid lazy allocations in the printf floating-point formatter.
        const unsigned fps10=(frames*10000u+(now-report)/2)/(now-report);
        char reportLine[352];
        int len=snprintf(reportLine,sizeof(reportLine),"%s test=%d mode=%d tick=%u cars=%d waiting=%u pending=%u flow=%d trips=%u taps=%u %s=%u %s=%u "
                      "unit=%u block=%d calls=%u rescues=%u sky=%d rain=%u fps=%u.%u sim_us=%u draw_us=%u submit_us=%u lcd_us=%u heap=%u psram=%u\n",
            view.mode==Mode::Guide ? "GUIDE" : view.mode==Mode::Title ? "TITLE" : view.mode==Mode::About ? "ABOUT" :
            view.city==City::Midtown ? "MIDTOWN" :
            view.city==City::Paris ? "PARIS" : "MONTREAL",
            TJ_TEST,int(view.mode),view.frame.tick,view.frame.count,view.frame.waiting,view.frame.pending,view.frame.flow,
            view.frame.trips,view.taps,view.city==City::Paris ? "entries" : "left",view.frame.leftTurns,
            view.city==City::Paris ? "exits" : "right",view.frame.rightTurns,
            unsigned(view.frame.response.kind),int(view.frame.response.block),view.frame.response.calls,
            view.frame.response.rescues,sky.lightKey(),unsigned(sky.rain),fps10/10,fps10%10,view.stepUs,
            draw/frames,submit/frames,send/frames,ESP.getFreeHeap(),ESP.getPsramSize());
        if (len>0 && len<int(sizeof(reportLine)) && Serial.availableForWrite()>=len)
            Serial.write(reinterpret_cast<const uint8_t*>(reportLine),len);
        report=now;
        frames=draw=submit=send=0;
    }
    delay(1);
}
