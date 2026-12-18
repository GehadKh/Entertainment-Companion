#pragma once

#include <array>
#include <cstdint>

#include "game_rules.h"

// One byte per cell. The head is body_[0]. Coordinates are row-major.
class Snake : public GameRules {
public:
    static constexpr int kCols = 25;
    static constexpr int kRows = 10;
    static constexpr int kCells = kCols * kRows;
    static constexpr int kStartLength = 4;
    static_assert(kCells <= 255);

    void Reset() override;
    void Turn(Direction direction) override;
    void Step(uint32_t random) override;

    Direction heading() const { return heading_; }
    int length() const { return length_; }
    int cell(int index) const { return body_[index]; }
    int food() const { return food_; }
    int score() const override { return length_ - kStartLength; }
    int interval_ms() const override;

private:
    Direction heading_ = Direction::Right;
    std::array<uint8_t, kCells> body_{};
    int length_ = kStartLength;
    int food_ = 0;
    std::array<Direction, 2> turns_{};
    unsigned pending_ = 0;
    void LineUp(Direction direction);
    void PlaceFood(uint32_t random);
};

// Render directly into the SSD1306 port's 128x64 RGB565 draw buffer.
void DrawSnake(uint16_t* pixels, const Snake& snake, int best, bool music, unsigned frame);
