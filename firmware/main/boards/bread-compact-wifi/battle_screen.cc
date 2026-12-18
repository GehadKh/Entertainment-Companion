#include "mini_battle.h"

#include <cmath>
#include "game_canvas.h"

namespace {
using State = MiniBattle::Enemy::State;

int Pixel(float n) { return static_cast<int>(n + 0.5f); }

struct BattleCanvas : GameCanvas {
    using GameCanvas::GameCanvas;

    void Hud(const MiniBattle& game, int best, bool music) {
        Lives(game.lives(), MiniBattle::kLives, music);
        Sprite(41, 1, {0x06, 0x0e, 0x1c, 0xb8, 0x70, 0x68, 0x84});
        Number(51, game.score());
        char wave[5];
        snprintf(wave, sizeof(wave), "W%02d", std::clamp(game.wave(), 1, 100));
        Text(72, 1, wave);
        Sprite(99, 1, {0xfe, 0xba, 0xba, 0x7c, 0x10, 0x10, 0x7c});
        Number(109, std::max(best, game.score()));
        Round(0, 10, 128, 54);
        Round(1, 11, 126, 52, false);
        if (game.rapid_ticks()) {
            const int length = 124 * game.rapid_ticks() / MiniBattle::kRapidTicks;
            Box(2, 11, length, 1);
        }
    }

    void Spark(int x, int y, int size) {
        Box(x - size, y, size * 2 + 1, 1);
        Box(x, y - size, 1, size * 2 + 1);
    }

    void Title(unsigned frame) {
        // Cat with a fluttering scarf and a little blade held aloft.
        const int y = 15 + (frame % 6 < 3);
        for (int i = 0; i < 6; ++i) {
            Box(10, y + i, 2 + i, 1);
            Box(30 - i, y + i, 2 + i, 1);
        }
        Round(10, y + 5, 22, 3);
        Round(9, y + 6, 24, 11);
        Round(11, y + 10, 20, 9);
        for (int x : {15, 24}) {
            Round(x, y + 9, 3, frame % 15 == 13 ? 2 : 4, false);
        }
        Box(20, y + 12, 2, 2, false);
        Box(18, y + 14, 2, 1, false);
        Box(22, y + 14, 2, 1, false);
        Box(14, y + 20, 14, 2);
        Round(16, y + 22, 10, 3);
        Box(10, y + 19, 4, 2);
        Box(6, y + 18 + (frame % 2), 5, 2);
        Round(13, 40, 6, 3);
        Round(23, 40, 6, 3);
        Round(30, y + 18, 5, 5);
        for (int i = 0; i < 11; ++i) {
            Box(35 + i, y + 14 - i, 4, 2);
        }
        Box(46, y + 3, 3, 2);
        for (int i = 0; i < 7; ++i) {
            Box(31 + i, y + 12 + i, 2, 2);
        }
        Box(32, y + 17, 3, 2);
        if (frame % 5 < 3)
            Spark(39, 17, frame % 5 == 1 ? 2 : 1);
        Text(64, 13, "MINI", 2);
        Text(52, 29, "BATTLE", 2);
        Prompt("ARROW TO START");
    }

    void Hero(const MiniBattle& game, unsigned frame) {
        const int x = Pixel(game.hero().x), y = Pixel(game.hero().y);
        const bool flash = game.grace() && frame % 4 < 2;
        const int stride = game.walking() ? (frame / 2) % 2 : 0;
        Box(x - 7, y - 6, 15, 13, false);
        // Pointed ears, face and boots. Keep the silhouette during invulnerability.
        for (int dx : {-4, 3}) {
            Box(x + dx, y - 5, 2, 3);
        }
        Round(x - 5, y - 3, 11, 7);
        if (flash)
            Box(x - 4, y - 2, 9, 5, false);
        for (int dx : {-2, 2})
            Box(x + dx, y - 1, 1, 2, flash);
        Box(x, y + 1, 1, 1, flash);
        Box(x - 3, y + 4, 7, 1);
        Box(x - 4, y + 5 + stride, 3, 1);
        Box(x + 2, y + 6 - stride, 3, 1);
        Box(x + (game.facing_left() ? 4 : -7), y + 3 - stride, 4, 2);
        if (game.rapid_ticks()) {
            Spark(x - 6, y - 4, 1);
            Spark(x + 6, y - 4, 1);
        }
    }

    void Monster(const MiniBattle::Enemy& enemy, unsigned frame) {
        const int x = Pixel(enemy.pos.x), y = Pixel(enemy.pos.y);
        if (enemy.state == State::Warning) {
            // Blink a marker at the edge before the enemy moves.
            Box(x, y - 3, 1, 4);
            Box(x, y + 2, 1, 1);
            if (enemy.ticks % 4 < 2) {
                Box(x - 3, y - 1, 2, 1);
                Box(x + 2, y - 1, 2, 1);
            }
        } else if (enemy.state == State::Burst) {
            const int r = 6 - enemy.ticks;
            for (int dx : {-r, r}) {
                Box(x + dx, y, 1, 1);
                Box(x, y + dx, 1, 1);
                Box(x + dx + 1, y - r + 1, 1, 1);
                Box(x + dx - 1, y + r - 1, 1, 1);
            }
            if (enemy.ticks > 2)
                Spark(x, y, 1);
        } else if (enemy.state == State::Chasing) {
            if (enemy.bat) {
                const int lift = frame % 6 < 3 ? -3 : 0;
                for (int sign : {-1, 1}) {
                    Box(x + sign * 5, y + lift, 1, 3);
                    Box(x + sign * 4, y + lift + 1, 1, 3);
                    Box(x + sign * 3, y, 1, 3);
                }
                Sprite(x - 3, y - 3, {0x44, 0x7c, 0x54, 0x7c, 0x38, 0x10});
            } else {
                // Hollow, scalloped ghosts read differently from the solid hero.
                Sprite(x - 3, y - 3, {0x38, 0x7c, 0x82, 0xaa, 0x82, 0x82, 0xfe});
                for (int dx : {-2, 0, 2})
                    Box(x + dx, y + 4, 1, 1);
            }
        }
    }

    void Blade(const MiniBattle::Knife& k) {
        // Orient each knife along its actual trajectory and clip at the arena.
        const float vx = k.velocity.x / MiniBattle::kKnifeSpeed,
                    vy = k.velocity.y / MiniBattle::kKnifeSpeed;
        auto dot = [&](int along, int across) {
            const int x = Pixel(k.pos.x + along * vx - across * vy);
            const int y = Pixel(k.pos.y + along * vy + across * vx);
            if (x >= 1 && x <= 126 && y >= 12 && y <= 62)
                Box(x, y, 1, 1);
        };
        for (int i = -4; i <= 2; ++i)
            dot(i, 0);
        dot(-2, 1);
        dot(-2, -1);
        dot(0, 1);
    }

    void Arena(const MiniBattle& game, unsigned frame) {
        for (int x : {2, 122}) {
            Box(x, 13, 4, 1);
            Box(x, 60, 4, 1);
            Box(x == 2 ? 2 : 125, 14, 1, 3);
            Box(x == 2 ? 2 : 125, 57, 1, 3);
        }
        for (const auto& e : game.enemies())
            Monster(e, frame);
        for (const auto& k : game.knives()) {
            if (k.active)
                Blade(k);
        }
        if (game.star_ticks() && (game.star_ticks() > 20 || frame % 4 < 2)) {
            const int x = Pixel(game.star().x), y = Pixel(game.star().y);
            Sprite(x - 3, y - 3, {0x10, 0x38, 0xfe, 0x7c, 0x38, 0x6c, 0x44});
            if (frame % 6 < 3)
                Spark(x + 5, y - 4, 1);
        }
        Hero(game, frame);
    }
};
}  // namespace

void DrawBattle(uint16_t* pixels, const MiniBattle& game, int best, bool music, unsigned frame) {
    BattleCanvas screen(pixels);
    screen.Box(0, 0, 128, 64, false);
    screen.Hud(game, best, music);
    switch (game.phase()) {
        case GameRules::Phase::Ready:
            screen.Title(frame);
            break;
        case GameRules::Phase::Running:
            screen.Arena(game, frame);
            break;
        case GameRules::Phase::Paused:
            screen.PauseScreen();
            break;
        case GameRules::Phase::Lost:
        case GameRules::Phase::Won:
            screen.EndScreen(game.phase() == GameRules::Phase::Won);
            break;
    }
}
