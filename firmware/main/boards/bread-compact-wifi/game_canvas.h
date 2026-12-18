#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <string_view>

// Five columns per glyph, low bit at the top. Draw at integer scale for the OLED.
inline constexpr uint8_t kGameDigits[][5] = {
    {62, 65, 65, 65, 62},  {0, 66, 127, 64, 0},  {98, 81, 73, 73, 70}, {34, 65, 73, 73, 54},
    {24, 20, 18, 127, 16}, {39, 69, 69, 69, 57}, {62, 73, 73, 73, 50}, {1, 1, 113, 9, 7},
    {54, 73, 73, 73, 54},  {38, 73, 73, 73, 62},
};
inline constexpr uint8_t kGameLetters[][5] = {
    {126, 9, 9, 9, 126},   {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34},  {127, 65, 65, 65, 62},
    {127, 73, 73, 73, 65}, {127, 9, 9, 9, 1},     {62, 65, 73, 73, 122}, {127, 8, 8, 8, 127},
    {0, 65, 127, 65, 0},   {32, 64, 64, 64, 63},  {127, 8, 20, 34, 65},  {127, 64, 64, 64, 64},
    {127, 2, 12, 2, 127},  {127, 4, 8, 16, 127},  {62, 65, 65, 65, 62},  {127, 9, 9, 9, 6},
    {62, 65, 81, 33, 94},  {127, 9, 25, 41, 70},  {38, 73, 73, 73, 50},  {1, 1, 127, 1, 1},
    {63, 64, 64, 64, 63},  {31, 32, 64, 32, 31},  {63, 64, 56, 64, 63},  {99, 20, 8, 20, 99},
    {3, 4, 120, 4, 3},     {97, 81, 73, 69, 67},
};

struct GameCanvas {
    explicit GameCanvas(uint16_t* buffer) : pixels(buffer) {}
    uint16_t* pixels;

    void Box(int x, int y, int w, int h, bool lit = true) {
        // The ESP-IDF monochrome port lights black RGB565 pixels.
        for (int row = y; row < y + h; ++row) {
            std::fill_n(pixels + row * 128 + x, w, lit ? 0 : 0xffff);
        }
    }

    void Round(int x, int y, int w, int h, bool lit = true) {
        Box(x + 1, y, w - 2, h, lit);
        Box(x, y + 1, w, h - 2, lit);
    }

    void Text(int x, int y, std::string_view text, int scale = 1, bool lit = true) {
        for (char c : text) {
            if (c != ' ') {
                const auto* glyph = c >= 'A' ? kGameLetters[c - 'A'] : kGameDigits[c - '0'];
                for (int col = 0; col < 5; ++col) {
                    for (int row = 0; row < 7; ++row) {
                        if (glyph[col] & (1 << row)) {
                            Box(x + col * scale, y + row * scale, scale, scale, lit);
                        }
                    }
                }
            }
            x += 6 * scale;
        }
    }

    // Tiny sprites use the most significant bit on the left.
    void Sprite(int x, int y, std::initializer_list<uint8_t> rows, bool lit = true) {
        for (uint8_t row : rows) {
            for (int i = 0; i < 8; ++i) {
                if (row & (128 >> i)) {
                    Box(x + i, y, 1, 1, lit);
                }
            }
            ++y;
        }
    }

    void Lives(int lives, int total, bool music) {
        for (int i = 0; i < total; ++i) {
            const int x = 1 + i * 9;
            Sprite(x, 1, {0x6c, 0xfe, 0xfe, 0xfe, 0x7c, 0x38, 0x10});
            if (i >= lives) {
                Sprite(x, 2, {0x6c, 0x7c, 0x7c, 0x38, 0x10}, false);
            }
        }
        if (music) {
            Sprite(31, 1, {0x38, 0x38, 0x20, 0x20, 0xe0, 0xe0, 0x40});
        }
    }

    void Number(int x, int value) {
        char digits[4];
        snprintf(digits, sizeof(digits), "%03d", std::clamp(value, 0, 999));
        Text(x, 1, digits);
    }

    void Prompt(std::string_view label) {
        const int width = static_cast<int>(label.size()) * 6 - 1;
        Round(64 - width / 2 - 5, 44, width + 10, 13);
        Text(64 - width / 2, 47, label, 1, false);
    }

    void PauseScreen() {
        Box(19, 21, 4, 14);
        Box(26, 21, 4, 14);
        Text(39, 21, "PAUSED", 2);
        Prompt("ACTION RESUME");
    }

    void EndScreen(bool won) {
        if (won) {
            Text(23, 21, "YOU WIN", 2);
        } else {
            Text(11, 21, "GAME OVER", 2);
        }
        Prompt("ACTION RETRY");
    }
};
