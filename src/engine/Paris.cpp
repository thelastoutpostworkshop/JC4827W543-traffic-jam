#include "Paris.h"
#include "Weather.h"
#include "../asm/Orbit.h"
#include <string.h>

namespace {
constexpr int Q=32, Hz=20, Gap=19*Q, Stop=27*Q, Clear=26*Q, Far=1024*Q;
constexpr int Light=108*Q, Hold=82*Q, Ramp=30*Q, RingSpeed=40;
constexpr int Lap=352*Q, Slot=24*Q;
// Counterclockwise distance from due east. The two ends of each ramp
// join twelve pixels either side of the boulevard's centerline.
constexpr int Gate[]={144,176,208,32,0,320};
int circle(int j) { return Gate[j]*Q; }
int radius(int j) { return (j%3==1 ? 132 : 156)*Q; }
int yieldLine(int j) { return Light+radius(j)-Hold; }
int orbitLength(int from,int to) { return (circle(to)-circle(from)+Lap-24*Q)%Lap; }
int track(int from,int pos) { return (circle(from)+12*Q-Ramp+pos+Lap)%Lap; }
int smaller(int a,int b) { return a<b ? a : b; }
bool conflict(int a,int b) {
    const int d=a>b ? a-b : b-a;
    return d<Slot || d>Lap-Slot;
}
uint32_t mix(uint32_t a) {
    a^=a>>16;
    a*=0x7feb352du;
    return a^(a>>15);
}
}

int ParisGame::Car::light() const {
    if (lane==Ring) return -1;
    if (lane<6) return next ? -1 : source;
    if (lane>=10) return next ? -1 : exit;
    if (next==3) return -1;
    return ((lane-6)/2)*3+((lane&1) ? 2-next : next);
}
int ParisGame::Car::center() const {
    if (lane<6) return Light;
    if (lane>=10) return radius(exit);
    return ((lane&1 ? 37 : 66)+84*next)*Q;
}
uint32_t ParisGame::Car::mask() const {
    return lane>=10 || (lane>=6 && (lane&1)) ? 2u : 1u;
}

uint32_t ParisGame::nextArrival(int lane,uint32_t time) const {
    const auto& map=district(City::Paris);
    const uint32_t n=mix(seed_^lane*0x9e3779b9u^time*0x85ebca6bu);
    // From 1:00 onward a wave moves between the northern diagonal
    // boulevards, central pair and southern diagonals every 30 seconds.
    // Relieve the other approaches while the busy pair feeds the ring.
    int interval=map.baseInterval(time);
    if (time>=60*Hz) {
        const int pair=((time-60*Hz)/(30*Hz))%3;
        interval+=lane<6 && lane%3==pair ? -map.rushAdvance : 15;
    }
    return time+interval+n%81;
}

void ParisGame::spawn(int lane,int dest,int pos,uint16_t id,uint32_t age) {
    const uint32_t n=mix(seed_+id*104729u);
    const bool unit=(id&15)==15;
    const int speed=unit ? 62 : 41+n%17;
    cars_[count_]={uint8_t(lane),uint8_t(lane),uint8_t(dest),0,uint8_t(speed),
                   uint8_t(unit ? 7+call_.kind : (n>>8)%8),id,age,false,false};
    motion_[count_++]={pos,speed,Far,speed};
}

void ParisGame::reset(uint32_t seed) {
    memset(this,0,sizeof(*this));
    seed_=seed;
    nextCall_=10*Hz;
    call_.block=-1;
    for (int j=0;j<6;++j) lights_[j].phase=district(City::Paris).signals[j];
    for (int lane=0;lane<10;++lane) {
        auto& a=arrivals_[lane];
        const uint32_t hash=mix(seed+lane*7919u);
        a.due=Hz+hash%(7*Hz);
        const int start=lane<6 ? 68 : lane&1 ? 8 : 32;
        const int dest=lane<6 ? (lane+2+int(hash%3))%6 : lane;
        spawn(lane,dest,(start-int(hash%13))*Q,uint16_t(lane));
        a.serial=1;
    }
    // Two vehicles already on the ring, both clear of the six approaches.
    for (int lane=0;lane<=5;lane+=5) {
        const int dest=lane==0 ? 4 : 1;
        spawn(lane,dest,Ramp+54*Q,uint16_t(16+lane));
        cars_[count_-1].lane=Ring;
        motion_[count_-1].speed=RingSpeed;
        ++arrivals_[lane].serial;
        ++entries_;
    }
}

bool ParisGame::tap(int j) {
    if (over_ || j<0 || j>=6 || lights_[j].phase>1) return false;
    auto& s=lights_[j];
    s.target=s.phase^1;
    s.phase+=2;
    s.timer=12;
    return true;
}

// The inbound half of the boulevard closes before the light. Traffic can
// still leave the ring to reach the scene, including the responding unit.
void ParisGame::dispatch(int* tail) {
    nextCall_=tick_+Hz;
    if (count_>=128) return;
    for (int k=0;k<6;++k) {
        const int site=(seed_+5*call_.calls+k)%6;
        const int from=(site+3)%6;
        if (tail[site]<Light-Stop || tail[from]<Gap-9*Q) continue;
        call_.block=site;
        call_.vehicle=uint16_t(call_.calls*16+15);
        call_.kind=1+call_.calls%3;
        ++call_.calls;
        spawn(from,site,-9*Q,call_.vehicle);
        tail[from]=-9*Q;
        deadline_=tick_+30*Hz;
        nextCall_=tick_+48*Hz;
        return;
    }
}
void ParisGame::resolve(bool success) {
    call_.kind=0;
    resultUntil_=tick_+3*Hz;
    if (success) {
        ++call_.rescues;
        call_.block=-1;
    } else reopen_=tick_+8*Hz;
}

void ParisGame::step() {
    if (over_) return;
    ++tick_;
    if (!call_.kind && call_.block>=0 && tick_>=reopen_) call_.block=-1;
    for (auto& s:lights_) {
        if (s.phase<2 || (s.timer && --s.timer)) continue;
        if (s.phase!=4) { s.phase=4; s.timer=6; }
        else if (!s.used) s.phase=s.target;
    }
    const auto weather=Weather::at(tick_);
    bool progress=false;
    // Fourteen 24-pixel slots fit on a 352-pixel lap.
    int rear[16],leader[128],slots[Lap/Slot],occupied=0,priority=-1;
    int reserved[6]={};
    for (int& i:rear) i=-1;
    for (int i=0;i<count_;++i) {
        const auto& c=cars_[i];
        if (call_.kind && c.id==call_.vehicle) priority=i;
        if (c.lane==Ring) {
            ++reserved[c.exit];
            slots[occupied++]=track(c.source,motion_[i].pos);
            continue;
        }
        int* ptr=&rear[c.lane];
        while (*ptr>=0 && motion_[*ptr].pos<motion_[i].pos) ptr=&leader[*ptr];
        leader[i]=*ptr;
        *ptr=i;
    }

    for (int rank=0;rank<count_;++rank) {
        const int i=rank>priority ? rank : rank==0 ? priority : rank-1;
        auto& c=cars_[i];
        auto& m=motion_[i];
        // Apply one weather speed to every slot on both ramps and the ring.
        // No joining car can force a circulating vehicle to brake. Reject
        // the merge if its exit cannot store the entire car behind a red.
        if (c.lane<6 && m.pos==yieldLine(c.source)) {
            const int rearExit=rear[10+c.exit];
            // Store two cars on the short exits, three on the diagonals.
            // Include braking space and the largest possible tick overshoot.
            const int last=rearExit<0 ? Far : motion_[rearExit].pos;
            const int room=smaller(last-Gap-2*Q,radius(c.exit)-Stop);
            const int space=room-Hold-reserved[c.exit]*(Gap+2*Q);
            const int candidate=track(c.source,0);
            bool clear=true;
            for (int k=0;k<occupied;++k) if (conflict(candidate,slots[k])) clear=false;
            if (clear && space>0) {
                ++reserved[c.exit];
                slots[occupied++]=candidate;
                c.lane=Ring;
                m.pos=0;
                ++entries_;
                progress=true;
            }
        }
        if (c.lane==Ring) {
            m.limit=Far;
            m.speed=m.cruise=weather.speed(RingSpeed);
            c.braking=false;
            continue;
        }
        const int front=leader[i];
        // The leader may just have moved onto the ramp this same tick.
        const int last=front<0 || cars_[front].lane==Ring ? Far : motion_[front].pos;
        m.limit=last-Gap;
        if (c.lane<6) m.limit=smaller(m.limit,yieldLine(c.source));
        const int j=c.light();
        const int desired=weather.speed(c.cruise);
        if (j>=0 && !c.crossing) {
            auto& s=lights_[j];
            const int center=c.center(), stop=center-Stop;
            const int space=last-center-Clear-Gap-2*Q;
            const bool green=s.phase==int(c.lane>=6 && c.lane<10);
            if (m.pos+desired>=stop && tj_reserve(&s.used,c.mask(),space,green)) {
                c.crossing=true;
                progress=true;
            }
            if (!c.crossing && (!green || space<=0 || (s.used&c.mask())))
                m.limit=smaller(m.limit,stop);
        }
        m.cruise=smaller(desired,8+(m.limit-m.pos)/4);
        c.braking=m.cruise<m.speed || m.limit<=m.pos;
    }
    tj_step(motion_,count_);

    int kept=0,tail[10];
    for (int& p:tail) p=Far;
    waiting_=0;
    for (int i=0;i<count_;++i) {
        auto& c=cars_[i];
        auto& m=motion_[i];
        if (c.lane==Ring) {
            const int length=2*Ramp+orbitLength(c.source,c.exit);
            if (m.pos>=length) {
                c.lane=10+c.exit;
                c.next=0;
                m.pos=Hold+m.pos-length;
                ++exits_;
            }
        } else if (c.crossing && m.pos>=c.center()+Clear) {
            lights_[c.light()].used&=~c.mask();
            ++c.next;
            c.crossing=false;
            if (call_.kind && c.id==call_.vehicle && c.lane>=10) resolve(true);
        }
        if (c.lane!=Ring && c.lane>=6 && c.light()<0 &&
            m.pos>=(c.lane<10 ? 281*Q : radius(c.exit)+Light+9*Q)) {
            ++trips_;
            progress=true;
            continue;
        }
        if (c.lane<10) tail[c.lane]=smaller(tail[c.lane],m.pos);
        if (!m.speed) {
            ++waiting_;
            if (++c.stopped>worst_) worst_=c.stopped;
        } else c.stopped=0;
        cars_[kept]=c;
        motion_[kept++]=m;
    }
    count_=kept;
    if (call_.kind && tick_>=deadline_) resolve(false);
    if (tick_>=nextCall_) dispatch(tail);

    uint32_t pending=0;
    for (int lane=0;lane<10;++lane) {
        auto& a=arrivals_[lane];
        if (tick_>=a.due) {
            if (!a.pending) a.oldest=a.due;
            ++a.pending;
            a.due=nextArrival(lane,a.due);
        }
        if (!a.pending) continue;
        const uint32_t hash=mix(seed_^lane*7919u^a.oldest*104729u);
        const int dest=lane<6 ? (lane+1+int(hash%5))%6 : lane;
        int via=lane;
        if (lane==call_.block) {
            // Divert before entering the map. Keep the original exit and
            // avoid sending a car back down the street it just came from.
            via=lane/3*3+(lane+1)%3;
            if (via==dest) via=lane/3*3+(lane+2)%3;
        }
        if (count_<128 && tail[via]>=Gap-9*Q) {
            if (via!=lane) ++call_.diversions;
            spawn(via,dest,-9*Q,uint16_t((a.serial++<<4)|lane),tick_-a.oldest);
            tail[via]=-9*Q;
            --a.pending;
            a.oldest=nextArrival(lane,a.oldest);
        }
        if (a.pending && tick_-a.oldest+1>worst_) worst_=tick_-a.oldest+1;
        pending+=a.pending;
    }
    waiting_+=pending;
    delay_+=waiting_;
    vehicleTicks_+=count_+pending;
    auto& old=history_[tick_%200];
    total_-=old.total;
    moving_-=old.moving;
    old.total=count_+pending;
    old.moving=old.total-waiting_;
    total_+=old.total;
    moving_+=old.moving;
    blockedTicks_=((!progress && waiting_>=10) || waiting_>=64) ? blockedTicks_+1 : 0;
    over_=blockedTicks_>=20*Hz;
}

// All positions use Q5 pixels. The radial basis points out from the Arc,
// with the lateral coordinate positive on an exiting driver's right.
namespace {
int pixel(int x) { return (x+16)>>5; }
int heading(int j) {
    constexpr int angles[]={19,16,13,29,0,3};
    return angles[j];
}
void radial(int j,int u,int v,int& x,int& y) {
    const int scale=radius(j)/Q;
    const int dx=j<3 ? -132 : 132,dy=(j%3-1)*84;
    x=240*Q+(dx*u-dy*v)/scale;
    y=150*Q+(dy*u+dx*v)/scale;
}
void boulevard(int j,int u,bool leaving,int& x,int& y,int& angle) {
    const int sign=leaving ? 1 : -1;
    angle=heading(j)+(leaving ? 0 : 16);
    if (u<=radius(j) || j%3==1) {
        radial(j,u,sign*6*Q,x,y);
        return;
    }
    // Cubic from tools/paris.js sampled at eight-pixel intervals in x.
    // Height and unit normal scaled to the lane offset, then heading.
    struct Offset { int y,nx,ny,heading; };
    constexpr Offset edge[]={
        {0,103,162,3},
        {152,92,168,3},
        {281,80,175,2},
        {385,66,180,2},
        {468,52,185,1},
        {531,40,188,1},
        {577,29,190,1},
        {610,21,191,1},
        {633,14,191,0},
        {649,10,192,0},
        {659,6,192,0},
        {665,4,192,0},
        {669,2,192,0},
        {671,1,192,0},
        {672,0,192,0},
        {672,0,192,0}
    };
    const int d=u-radius(j), k=d/(8*Q), f=d%(8*Q);
    auto lerp=[f](int a,int b){ return a+((b-a)*f+128)/256; };
    const auto &a=edge[k],&b=edge[k+1];
    const int sx=j<3 ? -1 : 1, sy=j%3-1;
    x=(240+132*sx)*Q+sx*d-sign*sy*lerp(a.nx,b.nx);
    y=(150+84*sy)*Q+sy*lerp(a.y,b.y)+sign*sx*lerp(a.ny,b.ny);
    angle=(j<3 ? 16 : 0)+sx*sy*lerp(a.heading,b.heading)+(leaving ? 0 : 16);
}
void ramp(int j,int distance,bool leaving,int& x,int& y,int& angle) {
    const int sign=leaving ? 1 : -1;
    int u=Hold-distance,v=6*Q;
    angle=heading(j)+(leaving ? 0 : 16);
    // Cubic tangent to the spoke and to the 56-pixel circle at 12 px.
    if (distance>14*Q) {
        const int t=(distance-14*Q)/2;
        const int back=256-t;
        auto cubic=[=](int a,int b,int c,int d){
            return ((a*back+3*b*t)*back*back+(3*c*back+d*t)*t*t+262144)/524288;
        };
        u=cubic(68,61,56,55);
        v=cubic(6,6,6,12);
        angle+=leaving ? -(7*t*t+32768)/65536 : (7*t*t+32768)/65536;
    }
    radial(j,u,v*sign,x,y);
}
}

void ParisGame::place(int i,CarView& out) const {
    const auto& c=cars_[i];
    const int pos=motion_[i].pos;
    int x,y,angle,indicator=0;
    if (c.lane==Ring) {
        const int exitAt=Ramp+orbitLength(c.source,c.exit);
        if (pos<Ramp) ramp(c.source,pos,false,x,y,angle);
        else if (pos>=exitAt) ramp(c.exit,exitAt+Ramp-pos,true,x,y,angle);
        else {
            const uint32_t phase=65536u-(uint32_t(track(c.source,pos))*65536u+Lap/2)/Lap;
            OrbitPoint p;
            tj_orbit(&p,orbitTable,phase);
            x=240*Q+p.x;
            y=150*Q+p.y;
            angle=int((phase+1024)/2048)-8;
        }
        if (pos>=exitAt-25*Q) indicator=1;
    } else if (c.lane<6) {
        boulevard(c.source,Light+radius(c.source)-pos,false,x,y,angle);
    } else if (c.lane<10) {
        const bool north=c.lane&1;
        x=((c.lane<8 ? 108 : 372)+(north ? 6 : -6))*Q;
        y=north ? 271*Q-pos : pos;
        angle=north ? 24 : 8;
    } else boulevard(c.exit,pos,true,x,y,angle);
    out={int16_t(pixel(x)),int16_t(pixel(y)),uint8_t((angle+32)%32),c.color,c.id,
         int8_t(indicator),c.braking};
}

void ParisGame::snapshot(Frame& f) const {
    f.tick=tick_;
    f.trips=trips_;
    f.count=count_;
    f.waiting=waiting_;
    f.leftTurns=entries_;
    f.rightTurns=exits_;
    f.flow=total_ ? (100*moving_+total_/2)/total_ : 100;
    f.roundFlow=vehicleTicks_ ? ((vehicleTicks_-delay_)*100+vehicleTicks_/2)/vehicleTicks_ : 100;
    f.longestWait=(worst_+Hz-1)/Hz;
    const int score=int(100*trips_+Response::Bonus*call_.rescues)-int(delay_/Hz);
    f.score=score>0 ? score : 0;
    f.over=over_;
    f.overloaded=waiting_>=64;
    f.countdown=blockedTicks_>=5*Hz ? (20*Hz-blockedTicks_+Hz-1)/Hz : 0;
    f.pending=0;
    memset(f.hidden,0,sizeof(f.hidden));
    for (int j=0;j<9;++j) f.signals[j]=j<6 ? lights_[j].phase : 4;
    for (int lane=0;lane<10;++lane) {
        f.pending+=arrivals_[lane].pending;
        f.hidden[lane]=smaller(99,arrivals_[lane].pending);
    }
    auto& r=f.response;
    r=call_;
    if (tick_<resultUntil_) r.result=r.block>=0 ? 2 : 1;
    if (r.kind) r.seconds=(deadline_-tick_+Hz-1)/Hz;
    for (int i=0;i<count_;++i) {
        const auto& c=cars_[i];
        auto& v=f.cars[i];
        place(i,v);
        if (c.lane<10 && !motion_[i].speed &&
            (v.y<=38 || v.y>=272 || v.x<=0 || v.x>=480) && f.hidden[c.lane]<99)
            ++f.hidden[c.lane];
        if (!r.kind || c.id!=r.vehicle) continue;
        const int dx=v.x-240,dy=v.y-136;
        r.proximity=255-smaller(255,(dx*dx+dy*dy)/250);
        auto guide=[&r](int j,bool leaving) {
            const bool east=leaving ? j>=3 : j<3;
            r.lights[r.remaining]=j;
            r.directions[r.remaining++]=east ? 0 : 2;
        };
        if (c.lane<6 && !c.next && !c.crossing) guide(c.source,false);
        if (c.lane<10 || c.lane==Ring || !c.crossing) guide(c.exit,true);
    }
}

#if TJ_TEST
bool ParisGame::valid() const {
    if (count_<0 || count_>128 || delay_>vehicleTicks_ || moving_>total_ ||
        call_.rescues>call_.calls || call_.block>5 || call_.block<-1) return false;
    int units=0,ring=0;
    uint32_t used[6]={};
    int reserved[6]={};
    for (int i=0;i<count_;++i) {
        const auto& c=cars_[i];
        const auto& m=motion_[i];
        if (c.lane>Ring || c.color>=11 || c.source>=10 || c.exit>=10) return false;
        if (call_.kind && c.id==call_.vehicle) {
            if (c.color!=call_.kind+7 || c.exit!=call_.block || deadline_<=tick_) return false;
            ++units;
        }
        if (c.lane>=6 && c.lane<10) {
            if (c.source!=c.lane || c.exit!=c.lane || c.next>3) return false;
        } else if (c.exit>=6 || c.source>=6 || c.exit==c.source || c.next>1) return false;
        if (c.lane<6 && (c.lane!=c.source || m.pos>yieldLine(c.source) ||
            (c.lane==call_.block && m.pos<Light-Stop))) return false;
        if (c.lane==Ring) {
            if (m.speed!=Weather::at(tick_).speed(RingSpeed) || ++reserved[c.exit]>(c.exit%3==1 ? 2 : 3) ||
                m.pos>=2*Ramp+orbitLength(c.source,c.exit)) return false;
            ++ring;
        } else if (c.lane>=10 && c.lane!=10+c.exit) return false;
        const int j=c.light();
        if (c.crossing) {
            if (j<0 || (used[j]&c.mask()) || (lights_[j].phase<2 &&
                lights_[j].phase!=int(c.lane>=6 && c.lane<10))) return false;
            used[j]|=c.mask();
        } else if (j>=0 && m.pos>c.center()-Stop) return false;
        for (int k=0;k<i;++k) {
            const auto& other=cars_[k];
            if (c.id==other.id) return false;
            if (c.lane!=other.lane) continue;
            if (c.lane==Ring) {
                if (conflict(track(c.source,m.pos),track(other.source,motion_[k].pos))) return false;
            } else {
                const int gap=m.pos-motion_[k].pos;
                if (gap>-Gap && gap<Gap) return false;
            }
        }
    }
    for (int j=0;j<6;++j) if (lights_[j].used!=used[j]) return false;
    return units==int(call_.kind!=0) && entries_-exits_==unsigned(ring);
}

bool parisTest() {
    static ParisGame g;
    auto clear=[]() {
        g.reset(4827543);
        g.entries_=g.count_=0;
        for (auto& a:g.arrivals_) a.due=10000;
        for (auto& s:g.lights_) s.phase=0;
        g.nextCall_=10000;
    };
    // Every origin and every other exit, including wrap past due east.
    for (int from=0;from<6;++from) for (int to=0;to<6;++to) {
        if (from==to) continue;
        clear();
        g.spawn(from,to,-9*Q,from);
        CarView before{},after{};
        g.place(0,before);
        for (int k=0;k<720 && g.count_;++k) {
            g.step();
            if (!g.valid()) return false;
            if (!g.count_) break;
            g.place(0,after);
            const int dx=after.x-before.x,dy=after.y-before.y;
            if (dx*dx+dy*dy>16) return false;
            before=after;
        }
        if (g.trips_!=1 || g.exits_!=1 || g.entries_!=1) return false;
    }
    // Approach 1 must yield to a circulating car from approach 0.
    clear();
    g.spawn(0,3,32*Q,0);
    g.cars_[0].lane=ParisGame::Ring;
    g.entries_=1;
    g.spawn(1,5,yieldLine(1),1);
    g.cars_[1].next=1;
    g.step();
    if (g.entries_!=1 || g.motion_[0].speed!=RingSpeed || g.motion_[1].speed) return false;
    for (int k=0;k<32;++k) g.step();
    if (!g.valid() || g.entries_!=2) return false;
    // A blocked exit must keep a new car outside even on an empty ring.
    clear();
    g.spawn(1,4,yieldLine(1),1);
    g.cars_[0].next=1;
    g.spawn(3,4,Hold,3);
    g.cars_[1].lane=14;
    g.step();
    return g.entries_==0 && g.valid();
}
#endif
