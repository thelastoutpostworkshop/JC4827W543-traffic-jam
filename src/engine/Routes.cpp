#include "Routes.h"

namespace {
// Directions increase clockwise from east. Lane numbers within each group
// are rows for east/west and columns for south/north.
constexpr int DX[] = {1, 0, -1, 0};
constexpr int DY[] = {0, 1, 0, -1};

int coordinate(int direction, int index) {
    return direction >= 2 ? 2 - index : index;
}

int laneAt(int direction, int x, int y) {
    return direction * 3 + ((direction & 1) ? x : y);
}
}  // namespace

Route planRoute(int lane, int next, uint32_t hash, uint32_t arrivalTick, City city) {
    Route result = {};
    if (lane < 0 || lane >= 12 || next < 0 || next > 2 || !district(city).inbound(lane)) return result;

    // Mix the car's identity independently of its color and speed.
    hash ^= hash >> 15;
    hash *= 0x846ca68bu;
    hash ^= hash >> 16;
    const int roll = hash % 100;
    const int bend = next + (hash >> 8) % (3 - next);
    const bool rush = arrivalTick >= 1200 && arrivalTick < 3600;
    const int heading = lane / 3;
    const int cross = (heading & 1) ^ 1;  // East or south.
    const int side = lane % 3;
    int turnAt = coordinate(heading, bend);

    // Choose an exit on the current street (30%), a crossing street (50%)
    // or a parallel street (20%). Favor river bridges for rush-hour arrivals.
    int exitDir = heading, exitSide = side;
    if (roll >= 30 && roll < 80) {
        const int riverBias = (rush && cross == 0) ? 80 : 50;
        exitDir = cross + (((hash >> 16) % 100 < unsigned(riverBias)) ? 0 : 2);
        exitSide = turnAt;
    } else if (roll >= 80) {
        exitSide = (side + 1 + ((hash >> 16) & 1u)) % 3;
    }
    // The two waterfront work sites are closed in both directions. Cars from
    // the west change rows at their chosen avenue. Cross traffic turns at the
    // central street unless a preplaced car is already beyond that turn.
    if (exitDir==0 && !district(city).outbound(exitSide)) {
        exitSide=1;
        if (heading&1) {
            if (next<=1) turnAt=1;
            else { exitDir=heading; exitSide=side; }
        }
    }
    result.destination = uint8_t(exitDir * 3 + exitSide);

    // Follow a monotone path. A parallel destination requires a short
    // transverse segment, then a second turn onto the exit street.
    const int start = coordinate(heading, next);
    int x = (heading & 1) ? side : start;
    int y = (heading & 1) ? start : side;
    int dir = heading;
    while (x >= 0 && x < 3 && y >= 0 && y < 3) {
        const int along = (heading & 1) ? y : x;
        const int across = (heading & 1) ? x : y;
        if (along == turnAt) {
            if (exitDir != heading || across == exitSide) dir = exitDir;
            else dir = cross + (exitSide < side ? 2 : 0);
        }
        result.lanes[result.length++] = uint8_t(laneAt(dir, x, y));
        x += DX[dir];
        y += DY[dir];
    }
    return result;
}

namespace {
// Search in increasing block count, preferring straight or right to left
// when tied. The first pass visits each junction once. A corner can force
// a loop around another block to approach the same junction from a legal
// direction. Only then allow one visit per incoming heading.
bool findExit(Route& route, int start, int blocked, bool allowLoop) {
    constexpr int states=9*4;
    uint8_t queue[states], parent[states];
    for (auto& p:parent) p=255;
    parent[start]=start;
    queue[0]=start;
    int read=0, count=1;
    unsigned visited=1u<<(start/4);
    constexpr int turns[]={0,1,3};
    while (read<count) {
        const int state=queue[read++], j=state/4, x=j%3, y=j/3;
        for (int turn:turns) {
            const int dir=(state+turn)%4;
            const int out=laneAt(dir,x,y);
            if (traverses(j,out,blocked)) continue;
            const int nx=x+DX[dir], ny=y+DY[dir];
            if (nx<0 || nx>2 || ny<0 || ny>2) {
                if (out!=route.destination) continue;
                uint8_t reverse[Route::Capacity];
                reverse[0]=out;
                int n=1;
                for (int s=state;s!=start;s=parent[s]) {
                    if (n>=Route::Capacity) return false;
                    const int previous=parent[s]/4;
                    reverse[n++]=laneAt(s%4,previous%3,previous/3);
                }
                route.length=n;
                for (int k=0;k<n;++k) route.lanes[k]=reverse[n-1-k];
                return true;
            }
            const int target=ny*3+nx, child=target*4+dir;
            if (parent[child]!=255 || (!allowLoop && (visited&(1u<<target)))) continue;
            visited|=1u<<target;
            parent[child]=state;
            queue[count++]=child;
        }
    }
    return false;
}
} // namespace

bool divert(Route& route, int lane, int next, int blocked) {
    if (lane<0 || lane>=12 || next<0 || next>=3 || route.destination>=12 ||
        blocked<-1 || blocked>=6) return false;
    const int dir=lane/3, along=coordinate(dir,next);
    const int x=(dir&1) ? lane%3 : along, y=(dir&1) ? along : lane%3;
    const int start=(y*3+x)*4+dir;
    return findExit(route,start,blocked,false) || findExit(route,start,blocked,true);
}

#if TJ_TEST
bool incidentRouteTest() {
    // Reference totals from exhaustive path enumeration. Across all 3,024
    // inputs, 40 corner approaches must wait, and 92 require revisiting a
    // junction. Matching the total length also catches unnecessary detours.
    unsigned waits=0, loops=0, steps=0;
    for (int block=-1;block<6;++block) for (int lane=0;lane<12;++lane)
    for (int next=0;next<3;++next) for (int dest=0;dest<12;++dest) {
        Route r={uint8_t(dest),1,{uint8_t(dest)}};
        if (!divert(r,lane,next,block)) {
            if (r.destination!=dest || r.length!=1 || r.lanes[0]!=dest) return false;
            ++waits;
            continue;
        }
        if (r.destination!=dest || !r.length || r.length>Route::Capacity ||
            r.lanes[r.length-1]!=dest) return false;
        steps+=r.length;
        int dir=lane/3, along=lane>=6 ? 2-next : next;
        int x=(dir&1) ? lane%3 : along, y=(dir&1) ? along : lane%3;
        unsigned visited=0;
        bool loop=false;
        for (int k=0;k<r.length;++k) {
            if (x<0 || x>=3 || y<0 || y>=3) return false;
            const unsigned bit=1u<<(y*3+x);
            if (visited&bit) loop=true;
            visited|=bit;
            const int out=r.lanes[k]/3;
            if (out>=4 || (out^dir)==2 || r.lanes[k]%3!=((out&1)?x:y)) return false;
            const int nx=x+DX[out];
            if (block>=0 && nx!=x && y==block/2 && (nx<x ? nx : x)==block%2)
                return false;
            x=nx;
            y+=DY[out];
            dir=out;
        }
        if (x>=0 && x<3 && y>=0 && y<3) return false;
        if (loop) ++loops;
    }
    return waits==40 && loops==92 && steps==10040;
}

bool detourTest() {
    uint32_t exits=0, diversions=0;
    for (int lane=0;lane<12;++lane) for (int n=0;n<3;++n) {
        for (uint32_t k=0;k<128;++k) {
            const auto r=planRoute(lane,n,k*70139u,1800,City::Montreal);
            if (lane==6 || lane==8) { if (r.length) return false; continue; }
            if (!r.length || r.length>5 || r.destination>=12 || r.destination==0 || r.destination==2)
                return false;
            exits|=1u<<r.destination;
            if ((lane==0 || lane==2) && r.destination==1) ++diversions;
            int dir=lane/3;
            int x=(dir&1)?lane%3:coordinate(dir,n), y=(dir&1)?coordinate(dir,n):lane%3;
            for (int i=0;i<r.length;++i) {
                const int out=r.lanes[i]/3;
                if (x<0 || x>2 || y<0 || y>2 || out>=4 || (out^dir)==2 ||
                    r.lanes[i]!=laneAt(out,x,y)) return false;
                dir=out;
                x+=DX[out];
                y+=DY[out];
            }
            if ((x>=0 && x<3 && y>=0 && y<3) || r.lanes[r.length-1]!=r.destination)
                return false;
        }
    }
    return exits==0xffa && diversions>100;
}

bool routesSelfTest() {
    uint32_t distribution[3] = {};
    uint32_t east[2] = {};
    uint32_t exits = 0;
    uint32_t hash = 4827543u;
    for (int lane = 0; lane < 12; ++lane) {
        for (int next = 0; next < 3; ++next) {
            for (int sample = 0; sample < 64; ++sample) {
                hash = hash * 1664525u + 1013904223u;
                for (int rush = 0; rush < 2; ++rush) {
                    const Route r = planRoute(lane, next, hash, rush ? 1200 : 3600);
                    if (!r.length || r.length > 5 || r.destination >= 12 ||
                        r.lanes[r.length - 1] != r.destination) return false;
                    exits |= 1u << r.destination;
                    if (r.destination < 3) ++east[rush];
                    int dir = lane / 3, turns = 0;
                    const int start = lane < 6 ? next : 2 - next;
                    const int sx = (dir & 1) ? lane % 3 : start;
                    const int sy = (dir & 1) ? start : lane % 3;
                    int x = sx, y = sy;
                    for (int i = 0; i < r.length; ++i) {
                        const int out = r.lanes[i] / 3;
                        if (x < 0 || x > 2 || y < 0 || y > 2 || out >= 4 ||
                            (dir ^ out) == 2 || r.lanes[i] % 3 != ((out & 1) ? x : y))
                            return false;
                        if (out != dir) ++turns;
                        dir = out;
                        x += DX[dir];
                        y += DY[dir];
                    }
                    if (turns > 2 || (x >= 0 && x < 3 && y >= 0 && y < 3)) return false;
                    const int dx = x > sx ? x - sx : sx - x;
                    const int dy = y > sy ? y - sy : sy - y;
                    if (dx + dy != r.length) return false;
                    ++distribution[turns];
                }
            }
        }
    }
    const uint32_t total = 12 * 3 * 64 * 2;
    return exits == 0xfffu && east[1] > east[0] &&
           distribution[0] * 100 / total >= 25 && distribution[0] * 100 / total <= 35 &&
           distribution[1] * 100 / total >= 45 && distribution[1] * 100 / total <= 55 &&
           distribution[2] * 100 / total >= 15 && distribution[2] * 100 / total <= 25;
}
#endif
