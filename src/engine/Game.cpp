#include "Game.h"
#include "Weather.h"
#include "../asm/Turn.h"
#include <string.h>

namespace {
constexpr int Q = 32;  // Lane distances in 1/32 px, speeds in those units per tick.
constexpr int Hz = 20, Gap = 19*Q, Stop = 29*Q, Clear = 26*Q;
constexpr int Amber = 12, AllRed = 6, Grace = 5*Hz, Warning = 15*Hz;
constexpr int X[] = {77, 218, 359}, Y[] = {66, 150, 234};
constexpr int DX[] = {1, 0, -1, 0}, DY[] = {0, 1, 0, -1};
constexpr int Far = 1024*Q;
int smaller(int a, int b) { return a < b ? a : b; }
int lengthOf(int lane) { return (lane / 3) & 1 ? 272 : 480; }
int junction(int lane, int next) {
    const int road = lane % 3, index = lane >= 6 ? 2-next : next;
    return (lane/3)&1 ? index*3+road : road*3+index;
}
int indexAt(int lane, int j) {
    const int index = (lane/3)&1 ? j/3 : j%3;
    return lane >= 6 ? 2-index : index;
}
int center(int lane, int next) {
    const int* axis = (lane/3)&1 ? Y : X;
    return (lane >= 6 ? lengthOf(lane)-1-axis[2-next] : axis[next])*Q;
}

// A left turn crosses opposing traffic. Right turns only need one corner.
// Opposing straight movements use disjoint pairs of quadrants.
uint32_t pathMask(int dir, int bend) {
    constexpr uint32_t Straight[] = {12, 5, 3, 10};
    constexpr uint32_t Right[] = {4, 1, 2, 8};
    return bend < 0 ? 15 : bend > 0 ? Right[dir] : Straight[dir];
}

// The circle begins and ends 16 px from the junction center. Offsetting
// each lane by 6 px makes the inside radius 10 and the outside radius 22.
constexpr int Tangent = 16*Q, Offset = 6*Q;
constexpr int arcLength(int bend) { return bend>0 ? 503 : 1106; } // pi*r/2, in Q units

// During a turn, pos keeps measuring distance along the original path.
// Convert to distance along the receiving road once past the second tangent.
int exitDistance(int local, int bend) {
    return bend ? local + 2*Tangent - arcLength(bend) : local;
}

int roundPixel(int p) { return (p + (p >= 0 ? Q/2 : -Q/2))/Q; }
} // namespace

uint32_t Game::randomWord() {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

// Each entrance has a reproducible stream. The same pure function advances
// its demand clock and the scheduled timestamp of its oldest pending car.
uint32_t Game::nextArrival(int lane, uint32_t scheduled) const {
    uint32_t n = seed_ ^ (lane*0x9e3779b9u) ^ (scheduled*0x85ebca6bu);
    n ^= n >> 16;
    n *= 0x7feb352du;
    n ^= n >> 15;
    const auto& map=district(city_);
    const int interval = map.interval - smaller(6*Hz,scheduled/map.ramp);
    const int rush = scheduled>=1200 && scheduled<3600 && lane<3 ? map.rushAdvance : 0;
    return scheduled + interval - rush + n%(4*Hz+1);
}

void Game::spawn(int lane, int distance, int next, uint32_t scheduled) {
    const uint32_t serial = lanes_[lane].serial++;
    uint32_t id = seed_ + lane*7919u + serial*104729u;
    id ^= id >> 16;
    id *= 0x7feb352du;
    const uint8_t cruise = 41 + (id>>8)%17;
    // Mix the paint independently of routing. The last two sprites are
    // compact buses and delivery trucks, each with the same lane footprint.
    const unsigned paint = (id ^ (id>>12)) % 16;
    cars_[count_] = {uint8_t(lane), uint8_t(next), uint8_t(paint<14?id%6:paint-8), cruise, false,
                     uint16_t((serial<<4) | uint32_t(lane)),
                     planRoute(lane,next,id,scheduled,city_), 0, false, tick_-scheduled};
    reroute(cars_[count_]);
    motion_[count_++] = {distance, cruise, Far, cruise};
}

void Game::reset(uint32_t seed, City city) {
    memset(this, 0, sizeof(*this));
    city_=city;
    blocked_=-1;
    nextCall_=10*Hz;
    const auto& map=district(city_);
    seed_ = rng_ = seed ? seed : 1;
    for (int j = 0; j < 9; ++j) signals_[j].phase = map.signals[j];
    for (int lane = 0; lane < 12; ++lane) {
        if (!map.inbound(lane)) continue;
        const int next = (lane + lane / 3) % 3;
        const int offset = int(randomWord() % 21) * Q;
        const int stop = center(lane, next) - Stop;
        spawn(lane, stop - smaller(offset, stop - 8 * Q), next);
        if (next == 2) spawn(lane, center(lane, 0) - Stop, 0);
        lanes_[lane].due = Hz + randomWord() % (7 * Hz);
    }
}


// New arrivals and cars already en route keep their assigned exit. A car
// already crossing must finish its reservation before it can change route.
void Game::reroute(Car& c) {
    if (blocked_<0 || c.crossing || c.next==3) return;
    int road=c.lane, next=c.next;
    for (int leg=c.leg;leg<c.route.length;++leg) {
        const int j=junction(road,next);
        road=c.route.lanes[leg];
        if (traverses(j,road,blocked_)) {
            if (divert(c.route,c.lane,c.next,blocked_)) {
                c.leg=0;
                ++diversions_;
            }
            // An approach trapped at a corner waits behind its stop bar.
            return;
        }
        next=indexAt(road,j)+1;
    }
}

void Game::dispatch(const int* tail) {
    // The third junction is the crash access point. After service the unit
    // leaves along a legal exit, without disappearing into the intersection.
    struct Run { uint8_t entry; Route route; };
    static constexpr Run runs[6]={
        {1,{10,3,{1,10,10}}}, {11,{11,3,{11,11,11}}},
        {2,{10,4,{2,10,10,10}}}, {0,{4,4,{0,4,4,4}}},
        {7,{4,3,{7,4,4}}}, {1,{4,3,{1,4,4}}}
    };
    nextCall_=tick_+Hz;
    if (count_>=128) return;
    // Never put a crash under an existing car or across a committed path.
    bool busy[6]={};
    for (int i=0;i<count_;++i) {
        const auto& c=cars_[i];
        if (!(c.lane/3%2) && c.next>=1 && c.next<=2)
            busy[(c.lane%3)*2 + (c.lane>=6 ? 2-c.next : c.next-1)]=true;
        if (c.crossing) {
            const int j=junction(c.lane,c.next);
            for (int b=0;b<6;++b) if (traverses(j,c.outgoing(),b)) busy[b]=true;
        }
    }
    for (int k=0;k<6;++k) {
        const int b=(seed_+5*calls_+int(city_)*3+k)%6;
        const Run& run=runs[b];
        if (busy[b] || tail[run.entry]<Gap-9*Q) continue;
        blocked_=b;
        for (int i=0;i<count_;++i) reroute(cars_[i]);
        unit_=1+calls_%3;
        // Low nibble 15 is outside the normal twelve traffic streams.
        responder_=uint16_t(calls_*16+15);
        ++calls_;
        deadline_=tick_+30*Hz;
        nextCall_=tick_+48*Hz;
        resultUntil_=0;
        constexpr int Speed=62;
        cars_[count_]={run.entry,0,uint8_t(7+unit_),Speed,false,
                       responder_,run.route,0,false,0};
        motion_[count_++]={-9*Q,Speed,Far,Speed};
        return;
    }
}

void Game::resolve(bool arrived) {
    unit_=0;
    resultUntil_=tick_+3*Hz;
    if (arrived) {
        ++rescues_;
        blocked_=-1;
    } else {
        // A relief crew clears the site even if the player misses the call.
        reopen_=tick_+8*Hz;
    }
}

bool Game::tap(int j) {
    if (over_ || j < 0 || j >= 9 || signals_[j].phase > 1) return false;
    Signal& s = signals_[j];
    s.target = s.phase ^ 1;
    s.phase += 2;
    s.timer = Amber;
    return true;
}

void Game::updateSignals() {
    for (Signal& s : signals_) {
        if (s.phase < 2) continue;
        if (s.timer && --s.timer) continue;
        if (s.phase != 4) {
            s.phase = 4;
            s.timer = AllRed;
        } else if (!s.used) {
            s.phase = s.target;
        }
    }
}

void Game::step() {
    if (over_) return;
    ++tick_;
    if (!unit_ && blocked_>=0 && tick_>=reopen_) blocked_=-1;
    updateSignals();
    const auto weather=Weather::at(tick_);
    bool progressed = false;

    // Merging cars can be older or younger than cars already on that block.
    // Each list runs from the back of one block toward its next stop line.
    int rear[12][4], leader[128], priority=-1;
    for (auto& road : rear) for (int& index : road) index = -1;
    for (int i=0; i<count_; ++i) {
        const Car& c = cars_[i];
        if (unit_ && c.id==responder_) priority=i;
        int* slot = &rear[c.lane][c.next];
        while (*slot >= 0 && motion_[*slot].pos < motion_[i].pos)
            slot = &leader[*slot];
        leader[i] = *slot;
        *slot = i;
    }

    // The responder gets first refusal on a free path on green. It cannot
    // bypass a queue, a red light, another reservation or the exit-space test.
    for (int rank=0;rank<count_;++rank) {
        const int i=rank>priority ? rank : rank==0 ? priority : rank-1;
        Car& c = cars_[i];
        Motion& m = motion_[i];
        m.limit = leader[i]<0 ? Far : motion_[leader[i]].pos-Gap;
        int desired = weather.speed(c.cruise);
        if (c.next<3) {
            const int j = junction(c.lane,c.next);
            const int at = center(c.lane,c.next);
            const int stop = at-Stop;
            const int bend = c.bend();
            Signal& s = signals_[j];
            if (!c.crossing) {
                const int out = c.outgoing(), k = indexAt(out,j);
                const int back = rear[out][k+1];
                const int last = back<0 ? Far : motion_[back].pos;
                // Leave room for a full car and up to two pixels of tick overshoot.
                const int space = last - center(out,k) - Clear - Gap - 2*Q;
                const int dir = c.lane/3;
                const bool green = s.phase==(dir&1) && !traverses(j,out,blocked_);
                const uint32_t mask = pathMask(dir,bend);
                if (leader[i]<0 && m.pos+desired>=stop) {
                    c.crossing = tj_reserve(&s.used,mask,space,green)!=0;
                    if (c.crossing) progressed = true;
                }
                if (!c.crossing && (!green || space<=0 || (s.used&mask) || leader[i]>=0))
                    m.limit = smaller(m.limit,stop);
            }
            if (bend) {
                const int toBend = at-Tangent-m.pos;
                if (toBend > -arcLength(bend)) {
                    const int curveSpeed = bend>0 ? 26 : 34;
                    desired = smaller(desired,curveSpeed+(toBend>0 ? toBend/16 : 0));
                }
            }
        }
        m.cruise = smaller(desired,8+(m.limit-m.pos)/4);
        c.braking = m.cruise<m.speed || m.limit<=m.pos;
    }
    tj_step(motion_,count_);

    int tail[12];
    for (int& p : tail) p = Far;
    int kept = 0;
    waiting_ = 0;
    for (int i=0; i<count_; ++i) {
        Car& c = cars_[i];
        Motion& m = motion_[i];
        if (c.crossing) {
            const int bend = c.bend();
            const int local = m.pos-center(c.lane,c.next);
            const int away = exitDistance(local,bend);
            if (away>=Clear) {
                const int j = junction(c.lane,c.next);
                signals_[j].used &= ~pathMask(c.lane/3,bend);
                const int out = c.outgoing(), k = indexAt(out,j);
                if (bend>0) ++rightTurns_;
                if (bend<0) ++leftTurns_;
                c.lane = out;
                c.next = k+1;
                ++c.leg;
                if (unit_ && c.id==responder_ && c.leg==3) resolve(true);
                c.crossing = false;
                m.pos = center(out,k)+away;
                reroute(c);
            }
        }
        if (m.pos >= (lengthOf(c.lane)+9)*Q && !c.crossing) {
            if (c.lane==c.route.destination && c.leg==c.route.length) ++trips_;
            else wrongExit_ = true;
            progressed = true;
            continue;
        }
        if (!m.speed) {
            ++waiting_;
            if (++c.stopped>worstStop_) worstStop_=c.stopped;
        } else c.stopped=0;
        tail[c.lane] = smaller(tail[c.lane],m.pos);
        cars_[kept] = c;
        motion_[kept++] = m;
    }
    count_ = kept;
    if (unit_ && tick_>=deadline_) resolve(false);
    if (tick_>=nextCall_) {
        dispatch(tail);
        if (unit_) tail[cars_[count_-1].lane]=-9*Q;
    }

    uint32_t pending = 0;
    for (int lane=0; lane<12; ++lane) {
        if (!district(city_).inbound(lane)) continue;
        Lane& road = lanes_[lane];
        if (tick_>=road.due) {
            if (!road.pending) road.oldest = road.due;
            ++road.pending;
            road.due = nextArrival(lane,road.due);
        }
        if (road.pending && count_<128 && tail[lane]>=Gap-9*Q) {
            spawn(lane,-9*Q,0,road.oldest);
            road.oldest = nextArrival(lane,road.oldest);
            --road.pending;
        }
        if (road.pending && tick_-road.oldest+1>worstStop_)
            worstStop_=tick_-road.oldest+1;
        pending += road.pending;
    }
    waiting_ += pending;
    delayTicks_ += waiting_;
    vehicleTicks_ += count_+pending;
    Sample& old = history_[tick_ % 200];
    movingSum_ -= old.moving;
    totalSum_ -= old.total;
    old.total = uint16_t(count_ + pending);
    old.moving = uint16_t(old.total - waiting_);
    movingSum_ += old.moving;
    totalSum_ += old.total;

    // A queue creeping forward to a red light is not a junction release.
    // The hard backlog cap also catches prolonged starvation of side roads.
    const bool blocked = (!progressed && waiting_ >= 10) || waiting_ >= 64;
    blockedTicks_ = blocked ? blockedTicks_ + 1 : 0;
    over_ = blockedTicks_ >= Grace + Warning;
}

// Resolve the distance along a turn to screen coordinates. Forward and
// lateral are measured in the incoming driver's local coordinate system.
void Game::place(int i, CarView& view) const {
    const Car& c = cars_[i];
    const int d = c.lane/3, n = c.lane%3;
    const int pos = motion_[i].pos;
    int x = (d&1) ? X[n]*Q - DY[d]*Offset : d==0 ? pos : 479*Q-pos;
    int y = (d&1) ? (d==1 ? pos : 271*Q-pos) : Y[n]*Q + DX[d]*Offset;
    int heading = d*8;
    int lamp = 0;
    const int bend = c.bend();
    if (bend) {
        const int j = junction(c.lane,c.next);
        const int local = pos-center(c.lane,c.next);
        const int travel = local+Tangent;
        const int arc = arcLength(bend);
        if (local >= -72*Q && travel<arc) lamp = bend;
        if (travel>=0) {
            int forward, lateral;
            if (travel<arc) {
                TurnPoint point;
                const uint32_t phase = (travel*1024+arc/2)/arc;
                tj_turn(&point,turnArc,phase);
                const int radius = Tangent-bend*Offset;
                forward = -Tangent+(point.forward*radius+512)/1024;
                lateral = Offset+bend*((point.lateral*radius+512)/1024);
                heading += bend*int((phase+64)/128);
            } else {
                forward = -bend*Offset;
                lateral = bend*exitDistance(local,bend);
                heading += bend*8;
            }
            x = X[j%3]*Q + DX[d]*forward - DY[d]*lateral;
            y = Y[j/3]*Q + DY[d]*forward + DX[d]*lateral;
        }
    }
    view = {int16_t(roundPixel(x)),int16_t(roundPixel(y)),uint8_t((heading+32)%32),
            c.color,c.id,int8_t(lamp),c.braking};
}

void Game::snapshot(Frame& out) const {
    Response& call=out.response;
    call={};
    call.block=blocked_;
    call.kind=unit_;
    call.vehicle=responder_;
    call.calls=calls_;
    call.rescues=rescues_;
    call.diversions=diversions_;
    if (unit_) call.seconds=(deadline_-tick_+Hz-1)/Hz;
    if (tick_<resultUntil_) call.result=blocked_>=0 ? 2 : 1;
    out.tick = tick_;
    out.trips = trips_;
    out.leftTurns = leftTurns_;
    out.rightTurns = rightTurns_;
    out.waiting = waiting_;
    out.flow = totalSum_ ? int((movingSum_*100+totalSum_/2)/totalSum_) : 100;
    const int points = int(100*trips_ + Response::Bonus*rescues_) - int(delayTicks_/Hz);
    out.score = points>0 ? points : 0;
    out.longestWait = (worstStop_+Hz-1)/Hz;
    out.roundFlow = vehicleTicks_ ? uint32_t(((vehicleTicks_-delayTicks_)*100+vehicleTicks_/2)/vehicleTicks_) : 100;
    out.over = over_;
    out.countdown = blockedTicks_>=Grace ? (Grace+Warning-blockedTicks_+Hz-1)/Hz : 0;
    for (int i=0; i<9; ++i) out.signals[i] = signals_[i].phase;
    out.count = count_;
    out.overloaded = waiting_ >= 64;
    out.pending=0;
    for (int lane=0; lane<12; ++lane) {
        out.pending+=lanes_[lane].pending;
        out.hidden[lane] = lanes_[lane].pending>99 ? 99 : lanes_[lane].pending;
    }
    for (int i=0; i<count_; ++i) {
        place(i,out.cars[i]);
        const Car& c=cars_[i];
        if (unit_ && c.id==responder_) {
            const CarView& v=out.cars[i];
            const int dx=v.x-240,dy=v.y-136;
            call.proximity=255-smaller(255,(dx*dx+dy*dy)/250);
            int road=c.lane, next=c.next;
            for (int leg=c.leg;leg<3;++leg) {
                const int j=junction(road,next);
                if (leg!=c.leg || !c.crossing) {
                    call.lights[call.remaining]=j;
                    call.directions[call.remaining++]=road/3;
                }
                road=c.route.lanes[leg];
                next=indexAt(road,j)+1;
            }
        }
        const int lane = cars_[i].lane;
        const int edge = lane/3==1 ? 38*Q : 0;
        if (!cars_[i].next && !motion_[i].speed && motion_[i].pos<=edge && out.hidden[lane]<99)
            ++out.hidden[lane];
    }
}

bool Game::valid() const {
    if (wrongExit_ || delayTicks_>vehicleTicks_ || count_<0 || count_>128 || movingSum_>totalSum_) return false;
    if (blocked_ < -1 || blocked_>5 || rescues_>calls_ || unit_>3 ||
        (unit_ && (blocked_<0 || deadline_<=tick_))) return false;
    int responders=0;
    uint32_t used[9] = {};
    for (int i=0; i<count_; ++i) {
        const Car& c = cars_[i];
        const int lane = c.lane, pos = motion_[i].pos;
        if (c.color>=11 || lane>=12 || c.next>3 || c.leg>c.route.length || c.route.length>Route::Capacity ||
            (c.next==3)!=(c.leg==c.route.length)) return false;
        if (unit_ && c.id==responder_) {
            if (c.color!=7+unit_ || c.leg>=3 || c.route.length<3) return false;
            ++responders;
        }
        if (blocked_>=0 && (lane/3)%2==0 && c.next>=1 && c.next<=2 &&
            (lane%3)*2+(lane>=6 ? 2-c.next : c.next-1)==blocked_) return false;
        for (int k=0; k<i; ++k) {
            if (lane!=cars_[k].lane || c.next!=cars_[k].next) continue;
            int dx = pos-motion_[k].pos;
            if (dx>-Gap && dx<Gap) return false;
        }
        if (!district(city_).outbound(c.route.destination) ||
            (!c.next && !district(city_).inbound(lane))) return false;
        if (c.next==3) {
            if (c.crossing || lane!=c.route.destination) return false;
            continue;
        }
        const int j = junction(lane,c.next);
        if (c.outgoing()>=12 || c.bend()==2 ||
            junction(c.outgoing(),indexAt(c.outgoing(),j))!=j) return false;
        if (!c.crossing) {
            if (pos>center(lane,c.next)-Stop) return false;
            continue;
        }
        if (traverses(j,c.outgoing(),blocked_)) return false;
        const uint32_t mask = pathMask(lane/3,c.bend());
        if ((used[j]&mask) || (signals_[j].phase<2 && signals_[j].phase!=((lane/3)&1)))
            return false;
        used[j] |= mask;
    }
    if (responders!=int(unit_!=0)) return false;
    for (int i=0; i<9; ++i)
        if (signals_[i].phase>4 || signals_[i].used!=used[i]) return false;
    return true;
}

#if TJ_TEST
bool trafficSelfTest() {
    static Game game;
    static Frame frame;
    game.reset(123);
    if (game.tap(-1) || game.tap(9) || !game.tap(0) || game.tap(0)) return false;
    for (int t = 0; t < 80; ++t) {
        game.snapshot(frame);
        if (t < Amber && frame.signals[0] != 3) return false;
        if (t >= Amber && t < Amber + AllRed && frame.signals[0] != 4) return false;
        if (!game.valid()) return false;
        game.step();
    }
    if (frame.signals[0] != 0) return false;

    // One lane, two cars. The front car must clear enough space before
    // the second can use the green light.
    game.reset(123);
    game.count_ = 0;
    game.spawn(1, 110 * Q, 1);
    game.spawn(1, 48 * Q, 0);
    game.cars_[0].route = {1,2,{1,1}};
    game.cars_[1].route = {1,3,{1,1,1}};
    game.step();
    if (game.cars_[1].crossing || game.motion_[1].pos != 48 * Q) return false;
    for (int i = 0; i < 18; ++i) game.step();
    if (!game.cars_[1].crossing || !game.valid()) return false;

    uint32_t expected = 0;
    for (int replay = 0; replay < 2; ++replay) {
        game.reset(2026);
        uint32_t hash = 2166136261u;
        for (int t = 0; t < 900; ++t) {
            if (t % 16 == 0) game.tap((t / 16) % 9);
            game.step();
            if (!game.valid() || game.over_) return false;
            hash = (hash ^ game.trips_ ^ game.waiting_) * 16777619u;
            for (int i = 0; i < game.count_; ++i)
                hash = (hash ^ uint32_t(game.motion_[i].pos)) * 16777619u;
        }
        if (game.trips_ == 0 || (replay && hash != expected)) return false;
        expected = hash;
    }
    return true;
}

// Isolate the center junction. Check the lamp, all eight quarter circles,
// slowing through the apex, and the final road, including motion after merge.
bool turnTrafficTest() {
    static Game test;
    auto setup = [&]() {
        test.reset(842);
        test.nextCall_=UINT32_MAX;
        test.count_ = 0;
        for (auto& lane : test.lanes_) lane.due = 10000;
    };
    for (int dir=0; dir<4; ++dir) {
        for (int bend=-1; bend<=1; bend+=2) {
            setup();
            int lane = dir*3+1;
            int out = ((dir+bend+4)%4)*3+1;
            test.signals_[4].phase = dir&1;
            test.spawn(lane,center(lane,1)-Stop,1);
            test.cars_[0].route = {uint8_t(out),2,{uint8_t(out),uint8_t(out)}};
            test.signals_[junction(out,2)].phase = (out/3)&1;
            CarView before;
            test.place(0,before);
            if (before.indicator != bend) return false;
            bool curved = false;
            for (int t=0; t<410 && test.count_; ++t) {
                test.step();
                if (!test.valid()) return false;
                if (!test.count_) break;
                CarView curr;
                test.place(0,curr);
                int vx = curr.x-before.x, vy = curr.y-before.y;
                if (vx*vx+vy*vy>9) return false;
                if ((curr.heading&7)!=0) {
                    if (test.motion_[0].speed>34) return false;
                    curved = true;
                }
                before = curr;
            }
            if (!curved || test.trips_!=1 || test.leftTurns_+test.rightTurns_!=1)
                return false;
        }
    }

    setup();
    test.spawn(1,center(1,1)-Stop,1);
    test.cars_[0].route = {10,2,{10,10}}; // East to north, across the westbound car.
    test.spawn(7,center(7,1)-Stop,1);
    test.cars_[1].route = {7,2,{7,7}};
    test.step();
    if (!test.cars_[0].crossing || test.cars_[1].crossing) return false;
    test.tap(4);
    for (int i=0; i<80; ++i) {
        test.step();
        if (!test.valid() || (test.cars_[0].crossing && test.signals_[4].phase==1))
            return false;
    }
    if (test.leftTurns_!=1 || test.signals_[4].phase!=1) return false;

    setup();
    test.spawn(1,center(1,1)-Stop,1);
    test.cars_[0].route = {4,2,{4,4}};
    test.spawn(4,center(4,1)+35*Q,2); // Insufficient space on the receiving street.
    test.cars_[1].route = {4,1,{4}};
    test.step();
    if (test.cars_[0].crossing || test.motion_[0].speed!=0) return false;
    for (int i=0; i<85; ++i) {
        test.step();
        if (!test.valid()) return false;
    }
    return test.rightTurns_==1;
}

bool responseTest() {
    static Game g;
    static Frame f;
    // Every scene must be accessible from a legal entrance in either city.
    // Isolate each itinerary from normal arrivals and open its three lights.
    for (int city=0;city<2;++city) for (int b=0;b<6;++b) {
        g.reset(6+b-3*city,City(city));
        g.count_=0;
        for (auto& lane:g.lanes_) lane.due=10000;
        g.nextCall_=1;
        g.step();
        g.snapshot(f);
        const auto& r=f.response;
        if (r.block!=b || r.kind!=1 || r.seconds!=30 || r.remaining!=3 ||
            !district(City(city)).inbound(g.cars_[0].lane)) return false;
        if (r.lights[2]/3!=b/2 || (r.lights[2]%3!=b%2 && r.lights[2]%3!=b%2+1)) return false;
        for (int k=0;k<3;++k) {
            const int j=r.lights[k];
            if (f.signals[j]!=(r.directions[k]&1) && !g.tap(j)) return false;
        }
        for (int i=0;i<600 && g.unit_;++i) {
            g.step();
            if (!g.valid()) return false;
        }
        g.snapshot(f);
        if (r.kind || r.result!=1 || r.block!=-1 || r.rescues!=1 ||
            f.score!=Response::Bonus || f.trips) return false;
        for (int i=0;i<200;++i) g.step();
        if (g.rescues_!=1 || !g.valid()) return false;
    }
    // Hold the first approach on red. Verify expiry and the relief crew.
    g.reset(6);
    g.count_=0;
    g.signals_[3].phase=1;
    for (auto& lane:g.lanes_) lane.due=10000;
    g.nextCall_=1;
    for (int i=0;i<=600;++i) g.step();
    g.snapshot(f);
    if (f.response.result!=2 || f.response.rescues || f.response.block!=0 ||
        g.motion_[0].pos!=center(1,0)-Stop) return false;
    for (int t=0;t<8*Hz;++t) g.step();
    if (g.blocked_!=-1 || g.unit_ || g.rescues_) return false;

    // Reroute an existing car and a new arrival around the same incident.
    g.reset(6);
    g.count_=0;
    g.blocked_=0;
    g.spawn(0,0,0);
    g.cars_[0].route={0,3,{0,0,0}};
    g.diversions_=0;
    g.reroute(g.cars_[0]);
    if (g.diversions_!=1 || g.cars_[0].route.destination!=0 ||
        g.cars_[0].outgoing()==0) return false;
    for (int k=0;k<32;++k) {
        g.count_=0;
        g.spawn(0,0,0);
        if (g.cars_[0].outgoing()==0) return false;
    }
    return g.diversions_>1;
}

bool rushTest() {
    static Game game;
    game.reset(4827543);
    for (int t=0; t<2400; ++t) {
        if (t%13==0) game.tap((t/13)%9);
        game.step();
        if (!game.valid()) return false;
        if (game.over_) break;
    }
    return game.tick_>=1200 && game.trips_>=10 && game.leftTurns_>=3 && game.rightTurns_>=3;
}

// A demanding, legal queue pattern. No driver begins inside a junction.
// Six horizontal lanes have 13 cars each, six vertical lanes four each.
void Game::peakFixture() {
    reset(4827543);
    count_ = 0;
    for (int lane=0; lane<12; ++lane) {
        lanes_[lane].due = 20000;
        for (int k=0; k<3; ++k) {
            const int n = (lane/3)&1 ? (k ? 2 : 0) : (k ? 5 : 3);
            for (int i=0; i<n; ++i)
                spawn(lane,center(lane,k)-Stop-Gap*i,k);
        }
    }
}

bool waveTest() {
    static Game test;
    test.reset(24);
    test.nextCall_=UINT32_MAX;
    test.count_ = 0;
    for (auto& lane : test.lanes_) lane.due = 20000;
    test.spawn(1,8*Q,0);
    test.cars_[0].route = {1,3,{1,1,1}};
    test.signals_[3].phase = 0;
    test.signals_[4].phase = 1;
    test.signals_[5].phase = 1;
    for (int t=0; t<410 && test.count_; ++t) {
        if (t==38) test.tap(4);
        if (t==110) test.tap(5);
        test.step();
        if (!test.valid() || test.waiting_) return false;
    }
    return test.trips_==1 && test.delayTicks_==0;
}

bool gridlockTest() {
    static Game test;
    static Frame report;
    uint32_t ending=0;
    int score=0;
    for (int pass=0; pass<2; ++pass) {
        test.reset(4827543);
        bool warned=false;
        for (int t=0; t<6000 && !test.over_; ++t) {
            test.step();
            if (!test.valid()) return false;
            if (test.blockedTicks_==Grace) warned=true;
        }
        test.snapshot(report);
        uint32_t queued=0;
        for (uint8_t n : report.hidden) queued+=n;
        if (!report.over || !report.longestWait || report.roundFlow>=100 || !warned || !queued || queued>report.waiting || test.tap(0))
            return false;
        if (pass && (report.tick!=ending || report.score!=score)) return false;
        ending=report.tick;
        score=report.score;
    }
    return true;
}
#endif
