#pragma once

#include <cstdint>

// Only the active game receives button events and timer ticks.
class GameRules {
public:
    enum class Direction { Up, Down, Left, Right };
    enum class Phase { Ready, Running, Paused, Lost, Won };

    virtual ~GameRules() = default;
    virtual void Reset() = 0;
    virtual void Turn(Direction direction) = 0;
    virtual void Release(Direction) {}
    virtual void Step(uint32_t random) = 0;
    virtual int score() const = 0;
    virtual int interval_ms() const = 0;
    Phase phase() const { return phase_; }

    virtual void Pause() {
        if (phase_ == Phase::Running) {
            phase_ = Phase::Paused;
        }
    }

    void Resume() {
        if (phase_ == Phase::Paused) {
            phase_ = Phase::Running;
        }
    }

protected:
    Phase phase_ = Phase::Ready;
};
