#include "Game.h"
#include <string.h>

namespace {
constexpr int Q = 32;  // Distance unit = 1/32 pixel. Speeds use this unit per tick.
constexpr int Hz = 20, Gap = 19 * Q, Stop = 29 * Q, Clear = 26 * Q;
constexpr int Amber = 12, AllRed = 6, Grace = 5 * Hz, Warning = 15 * Hz;
constexpr int X[] = {77, 218, 359}, Y[] = {66, 150, 234};
constexpr uint8_t Initial[] = {1, 0, 0, 0, 0, 1, 0, 1, 0};
// Four quadrants, in row-major order. Opposite lanes have disjoint masks.
constexpr uint32_t Mask[] = {12, 5, 3, 10};
constexpr int Far = 1024 * Q;
int smaller(int a, int b) { return a < b ? a : b; }
int lengthOf(int lane) { return (lane / 3) & 1 ? 272 : 480; }
int junction(int lane, int next) {
    int row = lane % 3, index = lane >= 6 ? 2 - next : next;
    return (lane / 3) & 1 ? index * 3 + row : row * 3 + index;
}
int center(int lane, int next) {
    const int* axis = (lane / 3) & 1 ? Y : X;
    return (lane >= 6 ? lengthOf(lane) - 1 - axis[2 - next] : axis[next]) * Q;
}
}  // namespace

uint32_t Game::randomWord() {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

void Game::spawn(int lane, int distance, int next) {
    // Color and speed follow arrival order within the lane, even on a retry
    // where a different player action admits this vehicle at a later tick.
    const uint32_t serial = lanes_[lane].serial++;
    uint32_t id = seed_ + lane * 7919u + serial * 104729u;
    id ^= id >> 16;
    id *= 0x7feb352du;
    const uint8_t cruise = 41 + (id >> 8) % 17;
    cars_[count_] = {uint8_t(lane), uint8_t(next), uint8_t(id % 6), cruise, false,
                     uint16_t((serial << 4) | uint32_t(lane))};
    motion_[count_++] = {distance, cruise, Far, cruise};
}

void Game::reset(uint32_t seed) {
    memset(this, 0, sizeof(*this));
    seed_ = rng_ = seed ? seed : 1;
    for (int j = 0; j < 9; ++j) signals_[j].phase = Initial[j];
    for (int lane = 0; lane < 12; ++lane) {
        const int next = (lane + lane / 3) % 3;
        const int offset = int(randomWord() % 21) * Q;
        const int stop = center(lane, next) - Stop;
        spawn(lane, stop - smaller(offset, stop - 8 * Q), next);
        if (next == 2) spawn(lane, center(lane, 0) - Stop, 0);
        lanes_[lane].due = Hz + randomWord() % (7 * Hz);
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
    updateSignals();
    int tail[12];
    for (int& p : tail) p = Far;
    bool progressed = false;

    // Use last tick's positions consistently. Nobody can follow their leader
    // into a junction unless there is room beyond it for the entire vehicle.
    for (int i = 0; i < count_; ++i) {
        Car& car = cars_[i];
        Motion& m = motion_[i];
        const int lane = car.lane, dir = lane / 3;
        m.limit = tail[lane] - Gap;
        tail[lane] = m.pos;
        if (car.next < 3 && !car.crossing) {
            const int at = center(lane, car.next);
            const int stop = at - Stop;
            Signal& s = signals_[junction(lane, car.next)];
            const bool open = s.phase == (dir & 1);
            const int space = m.limit - at - Clear;
            if (m.pos + car.cruise >= stop) {
                car.crossing = tj_reserve(&s.used, Mask[dir], space, open) != 0;
                if (car.crossing) progressed = true;
            }
            if (!car.crossing && (!open || space <= 0 || (s.used & Mask[dir])))
                m.limit = smaller(m.limit, stop);
        }
        m.cruise = smaller(car.cruise, 8 + (m.limit - m.pos) / 4);
    }
    tj_step(motion_, count_);

    // Compact in order. A new arrival always joins the back of its lane.
    int kept = 0;
    for (int& p : tail) p = Far;
    waiting_ = 0;
    for (int i = 0; i < count_; ++i) {
        Car& car = cars_[i];
        const Motion& m = motion_[i];
        const int lane = car.lane;
        if (car.crossing && m.pos >= center(lane, car.next) + Clear) {
            signals_[junction(lane, car.next)].used &= ~Mask[lane / 3];
            ++car.next;
            car.crossing = false;
        }
        if (m.pos >= (lengthOf(lane) + 9) * Q) {
            ++trips_;
            progressed = true;
            continue;
        }
        if (m.speed == 0) ++waiting_;
        tail[lane] = m.pos;
        cars_[kept] = car;
        motion_[kept++] = m;
    }
    count_ = kept;

    // Intervals shrink from an average of 10 to 4 seconds over three minutes.
    const int interval = 8 * Hz - smaller(6 * Hz, tick_ / 30);
    uint32_t pending = 0;
    for (int lane = 0; lane < 12; ++lane) {
        Lane& road = lanes_[lane];
        if (tick_ >= road.due) {
            ++road.pending;
            road.due += interval + randomWord() % (4 * Hz + 1);
        }
        if (road.pending && count_ < 128 && tail[lane] >= Gap - 9 * Q) {
            spawn(lane, -9 * Q, 0);
            --road.pending;
        }
        pending += road.pending;
    }
    waiting_ += pending;
    delayTicks_ += waiting_;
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

void Game::snapshot(Frame& out) const {
    out.tick = tick_;
    out.trips = trips_;
    out.waiting = waiting_;
    out.flow = totalSum_ ? int((movingSum_ * 100 + totalSum_ / 2) / totalSum_) : 100;
    const int points = int(100 * trips_) - int(delayTicks_ / Hz);
    out.score = points > 0 ? points : 0;
    out.over = over_;
    out.countdown = blockedTicks_ >= Grace ? (Grace + Warning - blockedTicks_ + Hz - 1) / Hz : 0;
    for (int i = 0; i < 9; ++i) out.signals[i] = signals_[i].phase;
    out.count = count_;
    for (int i = 0; i < count_; ++i) {
        const Car& c = cars_[i];
        const int d = c.lane / 3, n = c.lane % 3;
        const int p = motion_[i].pos / Q;
        const int at = d >= 2 ? lengthOf(c.lane) - 1 - p : p;
        const int x = (d & 1) ? X[n] + (d == 1 ? -6 : 6) : at;
        const int y = (d & 1) ? at : Y[n] + (d == 0 ? 6 : -6);
        out.cars[i] = {int16_t(x), int16_t(y), uint8_t(d), c.color, c.id};
    }
}

bool Game::valid() const {
    if (count_ < 0 || count_ > 128 || movingSum_ > totalSum_) return false;
    uint32_t used[9] = {};
    int tail[12];
    for (int& p : tail) p = Far;
    for (int i = 0; i < count_; ++i) {
        const Car& c = cars_[i];
        const int lane = c.lane, pos = motion_[i].pos;
        if (lane >= 12 || c.next > 3 || tail[lane] - pos < Gap) return false;
        tail[lane] = pos;
        if (!c.crossing) {
            if (c.next < 3 && pos > center(lane, c.next) - Stop) return false;
            continue;
        }
        if (c.next == 3) return false;
        const int j = junction(lane, c.next);
        const uint32_t mask = Mask[lane / 3];
        if ((used[j] & mask) || (signals_[j].phase < 2 && signals_[j].phase != ((lane / 3) & 1)))
            return false;
        used[j] |= mask;
    }
    for (int i = 0; i < 9; ++i)
        if (signals_[i].phase > 4 || signals_[i].used != used[i]) return false;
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
#endif
