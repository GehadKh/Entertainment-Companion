#pragma once

#include <array>
#include "game_rules.h"

class TowerClimb : public GameRules {
public:
    static constexpr int kLives = 3;
    static constexpr int kLanes = 5;
    static constexpr int kSummit = 9999;
    static constexpr int kMeter = 6;
    static constexpr int LaneX(int lane) { return 24 + 20 * lane; }

    struct Rock {
        int x = 0;
        int y = 0;  // Zero marks an unused slot.
        int warning = 0;
        int speed = 0;
    };

    void Reset() override;
    void Turn(Direction direction) override;
    void Release(Direction direction) override;
    void Pause() override;
    void Step(uint32_t random) override;
    int score() const override { return highest_; }
    int interval_ms() const override { return 70; }
    int lives() const { return lives_; }
    int height() const { return altitude_ / kMeter; }
    int x() const { return x_; }
    int y() const { return 52 - altitude_ + scroll(); }
    int scroll() const { return altitude_ > 8 ? altitude_ - 8 : 0; }
    int grace() const { return grace_; }
    int stride() const { return (altitude_ / 4 + x_ / 10) % 2; }
    const auto& rocks() const { return rocks_; }

private:
    int lane_ = kLanes / 2;
    int x_ = LaneX(kLanes / 2);
    int altitude_ = 0;
    int highest_ = 0;
    int lives_ = kLives;
    int grace_ = 0;
    int horizontal_ = 0;
    int vertical_ = 0;
    int repeat_ = 0;
    int target_ = 0;
    int next_wave_ = 10;
    std::array<Rock, 6> rocks_{};

    void Shift(int sign);
    void Spawn(int lane, int level);
};

void DrawTower(uint16_t* pixels, const TowerClimb& tower, int best, bool music, unsigned frame);
