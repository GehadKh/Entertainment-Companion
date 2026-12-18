#include "tower_climb.h"

#include "game_canvas.h"

namespace {
struct TowerCanvas : GameCanvas {
    using GameCanvas::GameCanvas;

    void Meters(int x, int n) {
        char digits[5];
        snprintf(digits, sizeof(digits), "%04d", std::clamp(n, 0, TowerClimb::kSummit));
        Text(x, 1, digits);
    }

    void Hud(const TowerClimb& game, int best, bool music) {
        Lives(game.lives(), TowerClimb::kLives, music);
        Sprite(41, 1, {0x10, 0x38, 0x7c, 0xd6, 0x10, 0x10, 0x10});
        Meters(51, game.score());
        Text(76, 1, "M");
        Sprite(93, 1, {0xfe, 0xba, 0xba, 0x7c, 0x10, 0x10, 0x7c});
        Meters(104, std::max(best, game.score()));
        Round(0, 10, 128, 54);
        Round(1, 11, 126, 52, false);
    }

    // A smiling cocoa mug with a loop handle, tiny boots and drifting steam.
    void Title(unsigned frame) {
        const int y = 21 + (frame % 6 < 3);
        for (int x : {22, 30, 38}) {
            const int sway = (frame + x / 8) % 2;
            Box(x + sway, y - 7, 2, 2);
            Box(x + 1 - sway, y - 5, 2, 2);
        }
        Round(41, y + 3, 11, 11);
        Round(42, y + 5, 8, 7, false);
        Round(16, y, 28, 4);
        Round(18, y + 3, 24, 12);
        Round(20, y + 12, 20, 5);
        Box(19, y + 1, 22, 1, false);
        for (int x : {22, 35}) {
            Round(x, y + 6, 3, frame % 14 == 12 ? 2 : 4, false);
        }
        Box(27, y + 10, 1, 2, false);
        Box(32, y + 10, 1, 2, false);
        Box(28, y + 12, 4, 1, false);
        Box(15, y + 8, 4, 2);
        Round(11, y + 5, 5, 5);
        for (int x : {24, 34}) {
            Box(x, y + 16, 2, 3);
            Round(x - 2, 40, 6, 3);
        }
        Text(59, 13, "TOWER", 2);
        Text(59, 29, "CLIMB", 2);
        Prompt("HOLD UP TO CLIMB");
    }

    void Tower(int scroll) {
        // Staggered masonry and the five sets of rungs scroll past the climber.
        for (int y = 11; y < 63; ++y) {
            const int row = y + 60 - scroll % 60;
            for (int x : {1, 117}) {
                if (row % 5 != 0) {
                    Box(x, y, 10, 1);
                    Box(x + (row % 10 < 5 ? 2 : 7), y, 1, 1, false);
                }
            }
            if (row % TowerClimb::kMeter == 0) {
                for (int i = 0; i < TowerClimb::kLanes; ++i) {
                    int x = TowerClimb::LaneX(i);
                    Box(x - 3, y, 7, 1);
                    Box(x - 4, y, 1, 2);
                    Box(x + 4, y, 1, 2);
                }
            }
        }
        if (scroll < 3) {
            Box(11, 59 + scroll, 106, 2);
        }
    }

    void FallingRock(const TowerClimb::Rock& rock, unsigned frame) {
        const int x = rock.x;
        if (!rock.y) {
            return;
        }
        if (rock.warning) {
            Box(x - 6, 11, 13, 12, false);
            Round(x - 4, 12, 9, 9);
            Box(x, 13, 1, 4, false);
            Box(x, 18, 1, 2, false);
            if (frame % 4 < 2) {
                Box(x - 2, 21, 5, 1);
                Box(x - 1, 22, 3, 1);
            }
        } else {
            const int y = rock.y;
            Box(x - 5, y - 4, 11, std::min(9, 67 - y), false);
            Sprite(x - 4, y - 3, {0x3c, 0x7e, 0xe7, 0xcf, 0xff, 0x7e, 0x38});
            if (y >= 20) {
                Box(x - 2, y - 7, 1, 3);
                Box(x + 2, y - 6, 1, 2);
            }
        }
    }

    void Climber(const TowerClimb& game, unsigned frame) {
        int x = game.x(), y = game.y();
        const int leg = game.stride();
        Box(x - 9, y - 7, 19, 14, false);
        if (game.grace() > 14) {
            for (int dx : {-10, 10}) {
                Box(x + dx, y - 5, 1, 3);
                Box(x + dx - 1, y - 4, 3, 1);
            }
        }
        const bool lit = !game.grace() || frame % 4 < 2;
        // Alternating grip and boots. The handle stays on the right.
        Box(x - 8, y - 3 + 3 * leg, 3, 3);
        Box(x + 6, y - 1 - 3 * leg, 3, 3);
        Box(x - 4, y + 4 + leg, 3, 2);
        Box(x + 1, y + 5 - leg, 3, 2);
        Round(x + 3, y - 2, 5, 5);
        Box(x + 5, y - 1, 2, 3, false);
        Round(x - 5, y - 4, 11, 8);
        Box(x - 6, y - 5, 13, 2);
        if (!lit) {
            Box(x - 4, y - 3, 9, 6, false);
        }
        for (int dx : {-3, 3}) {
            Box(x + dx, y - 2, 1, 2, !lit);
        }
        Box(x - 1, y + 1, 3, 1, !lit);
    }
};
}  // namespace

void DrawTower(uint16_t* pixels, const TowerClimb& tower, int best, bool music, unsigned frame) {
    TowerCanvas screen(pixels);
    screen.Box(0, 0, 128, 64, false);
    screen.Hud(tower, best, music);
    switch (tower.phase()) {
        case GameRules::Phase::Ready:
            screen.Title(frame);
            break;
        case GameRules::Phase::Running:
            screen.Tower(tower.scroll());
            for (const auto& rock : tower.rocks()) {
                screen.FallingRock(rock, frame);
            }
            screen.Climber(tower, frame);
            break;
        case GameRules::Phase::Paused:
            screen.PauseScreen();
            break;
        case GameRules::Phase::Lost:
        case GameRules::Phase::Won:
            screen.EndScreen(tower.phase() == GameRules::Phase::Won);
            break;
    }
}
