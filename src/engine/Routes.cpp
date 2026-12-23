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

#if TJ_TEST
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
