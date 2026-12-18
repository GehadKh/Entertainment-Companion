#include "snake.h"

#include <algorithm>
#include <bitset>
#include <cstring>

namespace {
constexpr int kDx[] = {0, 0, -1, 1};
constexpr int kDy[] = {-1, 1, 0, 0};
}  // namespace

void Snake::Reset() {
    phase_ = Phase::Ready;
    length_ = kStartLength;
    pending_ = 0;
    LineUp(Direction::Right);
    food_ = (kRows / 2) * kCols + 18;
}

void Snake::LineUp(Direction direction) {
    heading_ = direction;
    const int d = static_cast<int>(direction);
    const int center = (kRows / 2) * kCols + kCols / 2;
    for (int i = 0; i < length_; ++i) {
        body_[i] = center - i * (kDx[d] + kCols * kDy[d]);
    }
}

void Snake::Turn(Direction direction) {
    if (phase_ == Phase::Ready) {
        // Start in any direction, including left, without turning into the tail.
        LineUp(direction);
        phase_ = Phase::Running;
        return;
    }
    if (phase_ != Phase::Running || pending_ == turns_.size()) {
        return;
    }
    const Direction previous = pending_ ? turns_[pending_ - 1] : heading_;
    // Only perpendicular turns are legal. Buffer two fast corners between ticks.
    if ((static_cast<int>(previous) / 2) != (static_cast<int>(direction) / 2)) {
        turns_[pending_++] = direction;
    }
}

int Snake::interval_ms() const { return std::max(95, 235 - (score() / 3) * 15); }

void Snake::PlaceFood(uint32_t random) {
    // Pick the Nth free cell. Even with only one gap left this is bounded.
    std::bitset<kCells> occupied;
    for (int i = 0; i < length_; ++i) {
        occupied[body_[i]] = true;
    }
    int rank = random % (kCells - length_);
    for (int i = 0; i < kCells; ++i) {
        if (!occupied[i] && rank-- == 0) {
            food_ = i;
            return;
        }
    }
}

void Snake::Step(uint32_t random) {
    if (phase_ != Phase::Running) {
        return;
    }
    if (pending_) {
        heading_ = turns_[0];
        turns_[0] = turns_[1];
        --pending_;
    }
    const int d = static_cast<int>(heading_);
    const int x = body_[0] % kCols + kDx[d];
    const int y = body_[0] / kCols + kDy[d];
    if (x < 0 || x >= kCols || y < 0 || y >= kRows) {
        phase_ = Phase::Lost;
        return;
    }
    const int next = y * kCols + x;
    const bool growing = next == food_;
    // The tail moves away on a normal step, so its old cell is safe to enter.
    const int retained = growing ? length_ : length_ - 1;
    for (int i = 0; i < retained; ++i) {
        if (body_[i] == next) {
            phase_ = Phase::Lost;
            return;
        }
    }
    std::memmove(body_.data() + 1, body_.data(), retained);
    body_[0] = next;
    if (growing) {
        if (++length_ == kCells) {
            phase_ = Phase::Won;
        } else {
            PlaceFood(random);
        }
    }
}
