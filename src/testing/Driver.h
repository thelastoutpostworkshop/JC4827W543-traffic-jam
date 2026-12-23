#pragma once
#include "../engine/Controls.h"

#if TJ_TEST
// The driver only sees the game's public snapshot. No direct signal writes.
// At most one press per 1 s. Each experiment opens on the same first tap.
enum class Policy { Idle, Arterial, Rotation, Adaptive };
struct Driver {
    uint32_t changed[9]{};
    int choose(Policy policy, const Frame& f) {
        if (f.tick % 20) return -1;
        if (!f.tick) return 0;
        if (policy==Policy::Idle) return -1;
        if (policy==Policy::Arterial) {
            for (int j=0;j<9;++j) if (f.signals[j]==1) return j;
            return -1;
        }
        if (policy==Policy::Rotation) return (f.tick/20)%9;
        // Start the green wave for the next responder and hold each
        // requested axis until it has entered its intersection.
        unsigned reserved=0;
        const auto& r=f.response;
        for (int k=0;k<r.remaining;++k) {
            const int j=r.lights[k];
            reserved|=1u<<j;
            if (f.signals[j]<2 && f.signals[j]!=(r.directions[k]&1)) {
                changed[j]=f.tick;
                return j;
            }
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
inline Point junctionCenter(int j) {
    return {int16_t(77+141*(j%3)),int16_t(66+84*(j/3))};
}
#endif
