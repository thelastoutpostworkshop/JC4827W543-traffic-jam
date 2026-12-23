#pragma once
#include "../engine/Controls.h"

#if TJ_TEST
// The driver only sees the game's public snapshot. No direct signal writes.
// At most one press per 1 s. Each experiment opens on the same first tap.
enum class Policy { Idle, Arterial, Rotation, Adaptive };
struct Driver {
    uint32_t changed[9]{};
    int choose(Policy policy, const Frame& f, City city=City::Midtown) {
        if (f.tick % 20) return -1;
        if (!f.tick) return 0;
        if (policy==Policy::Idle) return -1;
        const int lights=lightCount(city);
        if (policy==Policy::Arterial) {
            for (int j=0;j<lights;++j) if (f.signals[j]==1) return j;
            return -1;
        }
        if (policy==Policy::Rotation) return (f.tick/20)%lights;
        // Start the green wave for the next responder and hold each
        // requested axis until it has entered its intersection.
        unsigned reserved=0;
        const auto& r=f.response;
        for (int k=0;k<r.remaining;++k) {
            const int j=r.lights[k];
            if (city==City::Paris) {
                // Meter the exit as the responder approaches. Holding it
                // from dispatch would unnecessarily starve the cross street.
                const Point p=junctionCenter(j,city);
                int distance=0;
                for (int i=0;i<f.count;++i) if (f.cars[i].id==r.vehicle) {
                    const int dx=p.x-f.cars[i].x,dy=p.y-f.cars[i].y;
                    distance=dx*dx+dy*dy;
                }
                if (k || distance>132*132) continue;
            }
            reserved|=1u<<j;
            if (f.signals[j]<2 && f.signals[j]!=(r.directions[k]&1)) {
                changed[j]=f.tick;
                return j;
            }
        }
        if (city==City::Paris) {
            int pick=-1, best=0;
            for (int j=0;j<6;++j) {
                const int open=f.signals[j], age=f.tick-changed[j];
                if (open>1 || (reserved&(1u<<j)) || age<100) continue;
                const Point p=junctionCenter(j,city);
                int q[2]={f.hidden[j],0};
                if (j%3!=1) q[1]=f.hidden[6+2*(j/3)+(j%3==2)];
                for (int k=0;k<f.count;++k) {
                    const auto& c=f.cars[k];
                    const int x=c.x-p.x,y=c.y-p.y;
                    const bool vertical=c.heading==8 || c.heading==24;
                    if (vertical) {
                        const int ahead=c.heading==8 ? -y : y;
                        if (x>=-8 && x<=8 && ahead>10 && ahead<68) q[1]+=c.braking ? 5 : 1;
                    } else if (x*x+y*y<68*68 && (x<0)==(c.heading<8 || c.heading>24))
                        q[0]+=c.braking ? 5 : 1;
                }
                if (!q[1-open] && age<150) continue;
                const int urgency=3*q[1-open]-q[open]+age/6+(open ? 5 : 0);
                if (urgency>best) { best=urgency; pick=j; }
            }
            if (pick>=0) changed[pick]=f.tick;
            return pick;
        }
        // Estimate demand using nearby vehicles on each approach. Include the
        // edge badges, but do not let an offscreen queue starve the cross street.
        int best=-1, highest=0;
        for (int j=0;j<9;++j) {
            const int open=f.signals[j], row=j/3, col=j%3;
            const int age=f.tick-changed[j];
            if ((reserved&(1u<<j)) || open>1 || age<130) continue;
            int q[2]={};
            for (int i=0;i<f.count;++i) {
                const auto &c=f.cars[i];
                if (c.heading%8) continue;
                const int dx=c.x-(77+141*col), dy=c.y-(66+84*row);
                const int dir=c.heading/8, axis=dir%2;
                const int distance=(axis?dy:dx)*(dir>=2?1:-1);
                const int lateral=(axis?-dx:dy)*(dir>=2?-1:1);
                if (distance<27 || distance>(axis?63:113) || lateral!=6) continue;
                q[axis]+=c.braking ? 4 : 1;
                const int lane=dir*3+(axis ? col : row);
                if (distance<=31 && f.hidden[lane] &&
                    (dir==0 ? col==0 : dir==1 ? row==0 : dir==2 ? col==2 : row==2))
                    q[axis]+=f.hidden[lane]>4?4:f.hidden[lane];
            }
            if (!q[1-open]) continue;
            const int urgency=q[1-open]*4-q[open]*3+age/20-8;
            if (urgency>highest) { highest=urgency; best=j; }
        }
        if (best>=0) changed[best]=f.tick;
        return best;
    }
};
#endif
