#include "snake.h"

#include "game_canvas.h"

namespace {
struct Canvas : GameCanvas {
    using GameCanvas::GameCanvas;

    void Hud(int score, int best, bool music) {
        // Apple, soundtrack, trophy.
        Round(1, 3, 7, 5);
        Box(5, 1, 2, 1);
        Box(4, 2, 1, 1);
        Box(2, 4, 1, 1, false);
        Number(11, score);
        if (music) {
            Box(45, 1, 6, 2);
            Box(45, 1, 1, 6);
            Box(50, 1, 1, 5);
            Box(43, 6, 3, 2);
            Box(48, 5, 3, 2);
            Text(55, 1, "SWORD");
        } else {
            Text(49, 1, "SNAKE");
        }
        Box(100, 1, 9, 1);
        Box(100, 2, 1, 2);
        Box(108, 2, 1, 2);
        Round(101, 1, 7, 4);
        Box(104, 5, 1, 2);
        Box(102, 7, 5, 1);
        Number(111, best);
        Round(0, 10, 128, 54);
        Round(1, 11, 126, 52, false);
    }

    void Mascot(unsigned frame) {
        // A coiled little snake, with a blinking eye and a flicking tongue.
        Round(10, 33, 25, 6);
        Round(13, 30, 17, 5);
        Box(16, 33, 11, 1, false);
        Box(21, 26, 7, 7);
        Round(20, 16, 17, 13);
        Round(30, 21, 11, 8);
        Box(21, 16, 1, 1, false);
        if (frame % 12 == 10) {
            Box(26, 22, 6, 1, false);
        } else {
            Round(26, 18, 5, 7, false);
            Box(27, 19, 2, 2);
        }
        Box(37, 23, 1, 1, false);
        Box(35, 26, 6, 1, false);
        Box(34, 25, 1, 1, false);
        if (frame % 6 < 2) {
            Box(41, 26, 4, 1);
            Box(45, 25, 1, 1);
            Box(45, 27, 1, 1);
        }
        Box(8, 31, 3, 5);
        Box(7, 29, 2, 4);
        Box(6, 28, 1, 2);
    }

    void Field(const Snake& snake, unsigned frame) {
        const int fx = 2 + (snake.food() % Snake::kCols) * 5;
        const int fy = 12 + (snake.food() / Snake::kCols) * 5;
        Round(fx, fy + 1, 5, 4);
        Box(fx + 3, fy, 1, 1);
        if (frame % 4 < 2) {
            Box(fx + 1, fy + 2, 1, 1, false);
        }
        int prev_x = 0, prev_y = 0;
        for (int i = 0; i < snake.length(); ++i) {
            const int x = 2 + (snake.cell(i) % Snake::kCols) * 5;
            const int y = 12 + (snake.cell(i) / Snake::kCols) * 5;
            if (i == 0) {
                Round(x, y, 5, 5);
                const auto d = snake.heading();
                if (d == Snake::Direction::Up || d == Snake::Direction::Down) {
                    int row = y + (d == Snake::Direction::Up ? 1 : 3);
                    Box(x + 1, row, 1, 1, false);
                    Box(x + 3, row, 1, 1, false);
                } else {
                    int col = x + (d == Snake::Direction::Left ? 1 : 3);
                    Box(col, y + 1, 1, 1, false);
                    Box(col, y + 3, 1, 1, false);
                }
            } else {
                Round(x, y, 4, 4);
                if (x == prev_x) {
                    Box(x + 1, std::min(y, prev_y) + 4, 2, 1);
                } else {
                    Box(std::min(x, prev_x) + 4, y + 1, 1, 2);
                }
            }
            prev_x = x;
            prev_y = y;
        }
    }
};
}  // namespace

void DrawSnake(uint16_t* pixels, const Snake& snake, int best, bool music, unsigned frame) {
    Canvas screen{pixels};
    screen.Box(0, 0, 128, 64, false);
    screen.Hud(snake.score(), std::max(best, snake.score()), music);
    switch (snake.phase()) {
        case Snake::Phase::Ready:
            screen.Mascot(frame);
            screen.Text(55, 21, "SNAKE", 2);
            screen.Prompt("ARROW TO START");
            break;
        case Snake::Phase::Running:
            screen.Field(snake, frame);
            break;
        case Snake::Phase::Paused:
            screen.PauseScreen();
            break;
        case Snake::Phase::Lost:
        case Snake::Phase::Won:
            screen.EndScreen(snake.phase() == Snake::Phase::Won);
            break;
    }
}
