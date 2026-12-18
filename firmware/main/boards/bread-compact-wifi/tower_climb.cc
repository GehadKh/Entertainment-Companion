#include "tower_climb.h"

#include <algorithm>
#include <cstdlib>

void TowerClimb::Reset() { *this = TowerClimb{}; }

void TowerClimb::Shift(int sign) { lane_ = std::clamp(lane_ + sign, 0, kLanes - 1); }

void TowerClimb::Turn(Direction direction) {
    if (phase_ == Phase::Ready) {
        phase_ = Phase::Running;
    }
    if (phase_ != Phase::Running) {
        return;
    }
    if (direction == Direction::Left || direction == Direction::Right) {
        horizontal_ = direction == Direction::Left ? -1 : 1;
        Shift(horizontal_);
        repeat_ = 6;
    } else {
        vertical_ = direction == Direction::Up ? 1 : -1;
        // Even a short tap between frames moves one rung. Holding repeats it.
        target_ = std::clamp(height() + vertical_, 0, kSummit) * kMeter;
    }
}

void TowerClimb::Release(Direction direction) {
    if ((direction == Direction::Left && horizontal_ < 0) ||
        (direction == Direction::Right && horizontal_ > 0)) {
        horizontal_ = 0;
    }
    if ((direction == Direction::Up && vertical_ > 0) ||
        (direction == Direction::Down && vertical_ < 0)) {
        vertical_ = 0;
    }
}

void TowerClimb::Pause() {
    GameRules::Pause();
    // A release may occur during voice chat, while the game is hidden.
    horizontal_ = vertical_ = 0;
}

void TowerClimb::Spawn(int lane, int level) {
    for (auto& rock : rocks_) {
        if (rock.y == 0) {
            rock = {LaneX(lane), 15, 11 - level, 2 + level / 2};
            return;
        }
    }
}

void TowerClimb::Step(uint32_t random) {
    if (phase_ != Phase::Running) {
        return;
    }

    if (horizontal_ && --repeat_ == 0) {
        Shift(horizontal_);
        repeat_ = 4;
    }
    x_ += std::clamp(LaneX(lane_) - x_, -5, 5);
    if (altitude_ == target_ && vertical_) {
        target_ = std::clamp(target_ + vertical_ * kMeter, 0, kSummit * kMeter);
    }
    const int previous_scroll = scroll();
    altitude_ += std::clamp(target_ - altitude_, -2, 2);
    highest_ = std::max(highest_, height());
    if (highest_ == kSummit) {
        phase_ = Phase::Won;
        return;
    }

    if (grace_ > 0) {
        --grace_;
    }
    for (auto& rock : rocks_) {
        if (!rock.y) {
            continue;
        }
        if (rock.warning > 0) {
            --rock.warning;
            continue;
        }
        rock.y += std::max(1, rock.speed + scroll() - previous_scroll);
        if (rock.y > 60) {
            rock = {};
        } else if (std::abs(rock.x - x_) <= 8 && std::abs(rock.y - y()) <= 7) {
            rock = {};
            if (grace_ == 0) {
                grace_ = 18;
                if (--lives_ == 0) {
                    phase_ = Phase::Lost;
                    return;
                }
            }
        }
    }

    if (--next_wave_ == 0) {
        const int level = std::min(4, highest_ / 25);
        // Sometimes aim at the climber so camping in one lane is never safe.
        const int lane = random % 3 == 0 ? lane_ : (random / 3) % kLanes;
        Spawn(lane, level);
        if (level >= 2 && ((random >> 8) & 3) == 0) {
            // Leave at least one adjacent escape route.
            Spawn((lane + 2 + ((random >> 10) & 1)) % kLanes, level);
        }
        next_wave_ = 22 - 3 * level + static_cast<int>((random >> 16) % 4);
    }
}
