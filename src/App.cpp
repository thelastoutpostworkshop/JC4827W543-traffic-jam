#include "App.h"
#include "testing/Driver.h"
#include "asm/Turn.h"
#include "engine/Controls.h"
#include "graphics/Renderer.h"
#include "hardware/Board.h"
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
int highlight = -1;
uint32_t clearAt = 0;
uint8_t savedLevel = 1;

// This state is private to the simulation task after initialization.
Game game;
Screen state{};
void restart() {
    game.reset(Seed);
    state.mode = Mode::Ready;
    state.taps = 0;
    game.snapshot(state.frame);
}

void handle(Point p) {
    if (state.mode==Mode::Title) {
        if (p.y>=68 && p.y<264 && p.x>=12 && p.x<240) restart();
    } else if (state.mode==Mode::Finished) {
        if (p.y>=177 && p.y<246 && p.x>=72 && p.x<408) {
            if (p.x<240) state.mode=Mode::Title;
            else restart();
        }
    } else if (state.mode==Mode::Paused) {
        if (p.y>=94 && p.y<142 && p.x>=178 && p.x<370) {
            state.volume=(p.x-178)/48;
        } else if (p.y>=170 && p.y<231 && p.x>=72 && p.x<408) {
            if (p.x<180) state.mode=Mode::Title;
            else if (p.x<288) restart();
            else state.mode=state.frame.tick ? Mode::Running : Mode::Ready;
        }
    } else if (p.y < 43 && p.x >= 433) {
        state.mode = Mode::Paused;
    } else {
        const int j = junction(p);
        if (j >= 0 && game.tap(j)) {
            ++state.taps;
            state.mode = Mode::Running;
        }
    }
}

#if TJ_TEST
// The capture connection is read-only. Repeat a whole suite every ten
// seconds so attaching mid-run never requires a command or a board reset.
uint32_t run = 0, savedTick = 0;
int cases = 0, failed = 0;
TouchFilter synthetic;
void check(const char* name, bool pass) {
    ++cases;
    if (!pass) ++failed;
    Serial.printf("CASE run=%u %s %s tick=%u\n",run,name,pass?"PASS":"FAIL",state.frame.tick);
}
void inject(bool down,int x,int y) {
    if(synthetic.pressed(down)) handle({int16_t(x),int16_t(y)});
}
void click(int x,int y) { inject(true,x,y); inject(false,x,y); }
// Accelerated rounds use the live press filter and handler. Keep their frames
// and sounds off the LCD, and yield regularly so the idle task can run.
struct Result { uint32_t ticks, trips; int score; };
Result drive(Policy policy) {
    restart();
    Driver driver;
    uint32_t peak=0, maxStep=0;
    for (int t=0;t<7200 && !state.frame.over;++t) {
        const int j=driver.choose(policy,state.frame);
        if (j>=0) {
            const Point p=junctionCenter(j);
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
        if (!(t%128)) vTaskDelay(1);
    }
    const auto& f=state.frame;
    Serial.printf("DRIVE policy=%d ticks=%u trips=%u score=%d taps=%u peak=%u max_us=%u\n",
                  int(policy),f.tick,f.trips,f.score,state.taps,peak,maxStep);
    return {f.tick,f.trips,f.score};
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
    const size_t after=ESP.getFreeHeap();
    Serial.printf("STRESS before=%u after=%u min=%u stack=%u\n",unsigned(before),
                  unsigned(after),ESP.getMinFreeHeap(),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    check("memory",after+256>=before && uxTaskGetStackHighWaterMark(nullptr)>512);
    restart();
}
void replay(int i) {
    if(i==0) {
        ++run;
        cases=failed=0;
        Serial.printf("BEGIN build=midtown-6 suite=5 run=%u seed=%u\n",run,Seed);
        restart();
        state.volume=0;
        state.healthy=true;
        check("assembly",tj_selftest());
        check("cycles",tj_bench());
        check("turn-kernel",turnSelfTest());
        check("routes",routesSelfTest());
        check("traffic",trafficSelfTest());
        check("turn-clearance",turnTrafficTest());
        check("rush",rushTest());
        check("green-wave",waveTest());
        check("gridlock",gridlockTest());
        strategies();
        state.mode=Mode::Title;
        click(10,30);
        check("title",state.mode==Mode::Title);
        click(100,116);
        check("choose",state.mode==Mode::Ready && !state.frame.tick);
        check("medals",rating(0)==0 && rating(7999)==0 && rating(8000)==1 && rating(18000)==2);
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
    if(i==90) {check("paused",state.mode==Mode::Paused && state.frame.tick==savedTick);click(256,128);}
    if(i==93) {check("sound-level",state.volume==1);click(201,128);click(342,194);}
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
        Serial.printf("END build=midtown-6 run=%u expected=30 cases=%d passed=%d failed=%d\n",
                      run,cases,cases-failed,failed);
    }
}
#endif

void simulate(void*) {
    TickType_t wake=xTaskGetTickCount();
    uint32_t phase=0;
    for (;;) {
#if TJ_TEST
        replay(phase++%200);
        if (phase%200==1) wake=xTaskGetTickCount(); // exclude fast-forward self-tests
#else
        Point p;
        while(xQueueReceive(commands,&p,0)==pdTRUE) handle(p);
#endif
        const uint32_t start=micros();
        if(state.mode==Mode::Running) game.step();
        game.snapshot(state.frame);
        if(state.mode==Mode::Running && state.frame.over) {
            state.mode=Mode::Finished;
            if(state.frame.score>state.best) state.best=state.frame.score;
        }
        state.stepUs=micros()-start;
#if TJ_TEST
        state.healthy &= game.valid();
#endif
        state.stamp=micros();
        xQueueOverwrite(snapshots, &state);
        vTaskDelayUntil(&wake,pdMS_TO_TICKS(TickMs));
    }
}

void pollTouch() {
#if !TJ_TEST
    Point p{};
    const bool down=Board::touch(p.x,p.y);
    if (!finger.pressed(down)) return;
    if (xQueueSend(commands,&p,0)!=pdTRUE) return;
    if(view.mode==Mode::Running || view.mode==Mode::Ready) {
        highlight=junction(p);
        clearAt=millis()+115;
    }
    Serial.printf("TAP x=%d y=%d junction=%d tick=%u\n",p.x,p.y,junction(p),view.frame.tick);
#endif
}

void sendChanges(const uint16_t *image) {
    const auto &changed=Renderer::damage();
    if(changed.full) {
        Board::present(image);
        return;
    }
    for (int row=0; row<17; ++row) {
        uint32_t bits=changed.rows[row];
        while (bits) {
            const int left=__builtin_ctz(bits);
            const int n=__builtin_ctz(~(bits>>left));
            Board::presentStrip(16*left,16*row,16*n,image);
            bits &= ~(((1u<<n)-1)<<left);
        }
    }
}

void updateView() {
    const uint32_t taps=view.taps;
    const int countdown=view.frame.countdown;
    const Mode old=view.mode;
    if(xQueueReceive(snapshots,&view,0)!=pdTRUE) return;
    if(view.volume!=savedLevel) {
        Board::volume(view.volume);
        savedLevel=view.volume;
#if !TJ_TEST
        settings.putUChar("volume",savedLevel);
        Board::cue(1);
#endif
    }
    if(old!=Mode::Finished && view.mode==Mode::Finished) {
        Board::cue(3);
#if !TJ_TEST
        if(view.best>settings.getInt("best",0)) settings.putInt("best",view.best);
#endif
    }
    else if(old==Mode::Title && view.mode==Mode::Ready) Board::cue(1);
    else if(!countdown && view.frame.countdown>0) Board::cue(2);
    else if(view.taps>taps) Board::cue(1);
}
} // namespace

void startTrafficJam() {
    Serial.begin(115200);
    // USB Serial/JTAG can be powered while no host reads its ring buffer.
    // Drop diagnostics under backpressure instead of stalling either core.
    Serial.setTxTimeoutMs(0);
    delay(250);
    Serial.printf("Traffic Jam | Midtown 6 | test=%d\n",TJ_TEST);
    if (!Board::begin() || !Renderer::begin()) return;
    snapshots=xQueueCreate(1,sizeof(Screen));
    commands=xQueueCreate(16,sizeof(Point));
    if(!snapshots || !commands) return;
#if TJ_TEST
    savedLevel=0;
#else
    if(settings.begin("traffic-jam",false)) {
        savedLevel=settings.getUChar("volume",1);
        state.best=settings.getInt("best",0);
    }
    if(savedLevel>3) savedLevel=1;
#endif
    Board::volume(savedLevel);
    state.volume=savedLevel;
    state.healthy=true;
    restart();
    state.mode=Mode::Title;
    view=state;
    started=xTaskCreatePinnedToCore(simulate,"traffic",8192,nullptr,2,nullptr,0)==pdPASS;
}

void updateTrafficJam() {
    if(!started) {
        Serial.println("ERROR initialization failed. Check LCD, GT911, and OPI PSRAM.");
        delay(1000);
        return;
    }
    static uint32_t deadline=0, report=millis(), frames=0, draw=0, send=0;
    pollTouch();
    updateView();
    uint32_t t=micros();
    if (int32_t(t-deadline)<0) {delay(1);return;}
    deadline=t+33333;
    if(highlight>=0 && int32_t(millis()-clearAt)>=0) highlight=-1;
    const auto *image=Renderer::paint(view,highlight,t);
    uint32_t drawn=micros();
    sendChanges(image);
    draw+=drawn-t;
    send+=micros()-drawn;
    ++frames;
    const uint32_t now=millis();
    if(now-report>=1000) {
        char reportLine[288];
        int len=snprintf(reportLine,sizeof(reportLine),"MIDTOWN test=%d tick=%u cars=%d waiting=%u flow=%d trips=%u taps=%u left=%u right=%u "
                      "fps=%.1f sim_us=%u draw_us=%u lcd_us=%u heap=%u psram=%u\n",
            TJ_TEST,view.frame.tick,view.frame.count,view.frame.waiting,view.frame.flow,
            view.frame.trips,view.taps,view.frame.leftTurns,view.frame.rightTurns,frames*1000.f/(now-report),view.stepUs,
            draw/frames,send/frames,ESP.getFreeHeap(),ESP.getPsramSize());
        if (len>0 && len<int(sizeof(reportLine)) && Serial.availableForWrite()>=len)
            Serial.write(reinterpret_cast<const uint8_t*>(reportLine),len);
        report=now;
        frames=draw=send=0;
    }
    delay(1);
}
