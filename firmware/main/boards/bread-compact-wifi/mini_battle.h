#pragma once

#include <array>

#include "game_rules.h"

class MiniBattle : public GameRules {
public:
    static constexpr int kLives = 3;
    static constexpr int kGoal = 999;
    static constexpr int kRapidTicks = 75;
    static constexpr float kKnifeSpeed = 4.5f;
    static constexpr int kLeft = 8;
    static constexpr int kRight = 119;
    static constexpr int kTop = 18;
    static constexpr int kBottom = 56;

    struct Point {
        float x = 0;
        float y = 0;
    };
    struct Enemy {
        Point pos;
        enum class State { Empty, Warning, Chasing, Burst } state = State::Empty;
        int ticks = 0;
        bool bat = false;
    };
    struct Knife {
        Point pos;
        Point velocity;
        bool active = false;
    };

    void Reset() override;
    void Turn(Direction direction) override;
    void Release(Direction direction) override;
    void Pause() override;
    void Step(uint32_t random) override;
    int score() const override { return score_; }
    int interval_ms() const override { return 65; }

    int lives() const { return lives_; }
    int wave() const { return 1 + score_ / 10; }
    int grace() const { return grace_; }
    Point hero() const { return hero_; }
    bool facing_left() const { return facing_left_; }
    bool walking() const { return walking_; }
    const auto& enemies() const { return enemies_; }
    const auto& knives() const { return knives_; }
    int star_ticks() const { return star_ticks_; }
    Point star() const { return star_; }
    int rapid_ticks() const { return rapid_ticks_; }

private:
    Point hero_{64, 37};
    std::array<Enemy, 8> enemies_{};
    std::array<Knife, 5> knives_{};
    std::array<Direction, 4> held_{};
    int held_count_ = 0;
    Direction tap_ = Direction::Right;
    bool tapped_ = false;
    bool walking_ = false;
    bool facing_left_ = false;

    int lives_ = kLives;
    int score_ = 0;
    int grace_ = 0;
    int next_spawn_ = 3;
    int side_ = 0;
    int group_ = 0;
    int cooldown_ = 0;
    Point star_;
    int star_ticks_ = 0;
    int rapid_ticks_ = 0;

    void Move();
    void Spawn(int side, uint32_t random);
    void Throw();
    void AdvanceKnives();
};

void DrawBattle(uint16_t* pixels, const MiniBattle& game, int best, bool music, unsigned frame);
