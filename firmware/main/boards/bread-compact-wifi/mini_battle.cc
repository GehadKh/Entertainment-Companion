#include "mini_battle.h"

#include <algorithm>
#include <cmath>

namespace {
using Point = MiniBattle::Point;
using State = MiniBattle::Enemy::State;

float DistanceSquared(Point a, Point b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    return dx * dx + dy * dy;
}

// Keep subpixel positions so enemies approach at the same speed on diagonals.
Point Towards(Point from, Point to, float speed) {
    const float distance = std::sqrt(DistanceSquared(from, to));
    const float scale = speed / std::max(distance, speed);
    return {(to.x - from.x) * scale, (to.y - from.y) * scale};
}
}  // namespace

void MiniBattle::Reset() { *this = MiniBattle{}; }

void MiniBattle::Turn(Direction direction) {
    if (phase_ == Phase::Ready) {
        phase_ = Phase::Running;
    }
    if (phase_ != Phase::Running) {
        return;
    }
    // Keep the last pressed arrow in control. Releasing it restores a held arrow.
    Release(direction);
    held_[held_count_++] = direction;
    tap_ = direction;
    tapped_ = true;
}

void MiniBattle::Release(Direction direction) {
    const auto end = held_.begin() + held_count_;
    held_count_ = std::remove(held_.begin(), end, direction) - held_.begin();
}

void MiniBattle::Pause() {
    GameRules::Pause();
    held_count_ = 0;
    tapped_ = false;
}

void MiniBattle::Move() {
    walking_ = tapped_ || held_count_ > 0;
    if (!walking_) {
        return;
    }
    // Short taps between timer ticks still take one step.
    const auto direction = tapped_ ? tap_ : held_[held_count_ - 1];
    tapped_ = false;
    constexpr float step = 2.5f;
    switch (direction) {
        case Direction::Left:
            hero_.x = std::max<float>(kLeft, hero_.x - step);
            facing_left_ = true;
            break;
        case Direction::Right:
            hero_.x = std::min<float>(kRight, hero_.x + step);
            facing_left_ = false;
            break;
        case Direction::Up:
            hero_.y = std::max<float>(kTop, hero_.y - step);
            break;
        case Direction::Down:
            hero_.y = std::min<float>(kBottom, hero_.y + step);
            break;
    }
}

void MiniBattle::Spawn(int side, uint32_t random) {
    for (auto& e : enemies_) {
        if (e.state != State::Empty) {
            continue;
        }
        const bool vertical = side & 1;
        Point pos;
        if (vertical) {
            pos = {float(kLeft + random % (kRight - kLeft + 1)), float(side == 1 ? kTop : kBottom)};
        } else {
            pos = {float(side == 0 ? kLeft : kRight), float(kTop + random % (kBottom - kTop + 1))};
        }
        // Never materialize an enemy on the hero. Use the far end of this edge.
        if (DistanceSquared(pos, hero_) < 24 * 24) {
            if (vertical) {
                pos.x = hero_.x < 64 ? kRight : kLeft;
            } else {
                pos.y = hero_.y < 37 ? kBottom : kTop;
            }
        }
        e = {pos, State::Warning, 7, (random & 0x100) != 0};
        return;
    }
}

void MiniBattle::Throw() {
    if (cooldown_ > 0) {
        --cooldown_;
        return;
    }
    const Enemy* nearest = nullptr;
    for (const auto& e : enemies_) {
        if (e.state == State::Chasing &&
            (!nearest || DistanceSquared(hero_, e.pos) < DistanceSquared(hero_, nearest->pos))) {
            nearest = &e;
        }
    }
    if (!nearest) {
        return;
    }
    for (auto& knife : knives_) {
        if (!knife.active) {
            knife = {hero_, Towards(hero_, nearest->pos, kKnifeSpeed), true};
            cooldown_ = rapid_ticks_ ? 3 : 14;
            return;
        }
    }
}

void MiniBattle::AdvanceKnives() {
    for (auto& knife : knives_) {
        if (!knife.active) {
            continue;
        }
        knife.pos.x += knife.velocity.x;
        knife.pos.y += knife.velocity.y;
        for (auto& e : enemies_) {
            if (e.state != State::Chasing || DistanceSquared(knife.pos, e.pos) > 25) {
                continue;
            }
            knife.active = false;
            e.state = State::Burst;
            e.ticks = 4;
            if (++score_ == kGoal) {
                phase_ = Phase::Won;
                return;
            }
            if (score_ % 10 == 0) {
                star_ = e.pos;
                star_ticks_ = 100;
            }
            break;
        }
        // Discard missed blades as soon as they leave the arena.
        if (knife.pos.x < 2 || knife.pos.x > 125 || knife.pos.y < 12 || knife.pos.y > 61) {
            knife.active = false;
        }
    }
}

void MiniBattle::Step(uint32_t random) {
    if (phase_ != Phase::Running) {
        return;
    }
    Move();
    if (grace_) {
        --grace_;
    }
    if (rapid_ticks_) {
        --rapid_ticks_;
    }
    if (star_ticks_) {
        --star_ticks_;
        if (DistanceSquared(hero_, star_) <= 64) {
            star_ticks_ = 0;
            rapid_ticks_ = kRapidTicks;
            cooldown_ = 0;
        }
    }

    const int level = std::min(7, wave() - 1);
    if (--next_spawn_ == 0) {
        // Cycle edges with a random stride, sometimes bringing in an opposite pair.
        side_ = (side_ + 1 + random % 3) % 4;
        Spawn(side_, random >> 2);
        if (++group_ % 3 == 0) {
            Spawn((side_ + 2) % 4, random >> 15);
        }
        next_spawn_ = 17 - level + int((random >> 12) % 3);
    }

    for (auto& e : enemies_) {
        if (e.state == State::Burst && --e.ticks == 0) {
            e.state = State::Empty;
        } else if (e.state == State::Warning && --e.ticks == 0) {
            e.state = State::Chasing;
        } else if (e.state == State::Chasing) {
            const float speed = (e.bat ? 1.05f : 0.72f) + level * 0.06f;
            const auto v = Towards(e.pos, hero_, speed);
            e.pos.x += v.x;
            e.pos.y += v.y;
        }
    }
    Throw();
    AdvanceKnives();
    if (phase_ != Phase::Running || grace_ > 0) {
        return;
    }
    for (auto& e : enemies_) {
        if (e.state == State::Chasing && DistanceSquared(hero_, e.pos) <= 49) {
            e.state = State::Empty;
            grace_ = 22;
            if (--lives_ == 0) {
                phase_ = Phase::Lost;
            }
            break;
        }
    }
}
