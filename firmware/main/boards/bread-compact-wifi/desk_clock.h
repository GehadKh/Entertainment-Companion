#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

// Main-task state. All timestamps are monotonic milliseconds since boot.
// A view can be hidden or replaced without stopping either clock.
class DeskClock {
public:
    enum class View { None, Timer, Stopwatch, Counter };
    static constexpr int kMaxSeconds = 86400;
    static constexpr int kMaxCount = 999999;
    using Reply = std::expected<std::string, std::string>;

    struct Readout {
        char text[24] = {};
        int progress = -1;  // Remaining percent, or no bar.
        bool alert = false;
        bool inverted = false;
        bool operator==(const Readout&) const = default;
    };

    Reply Command(View view, std::string_view action, int value, int64_t now);
    void Action(int64_t now);
    void Update(int64_t now);
    Readout Screen(int64_t now) const;
    int NextUpdateMs(int64_t now) const;
    bool ChimePending() const { return chime_pending_; }
    void Chimed() { chime_pending_ = false; }

private:
    enum class State { Off, Running, Paused, Finished };
    struct Clock {
        State state = State::Off;
        int64_t accumulated = 0;
        int64_t since = 0;

        int64_t Elapsed(int64_t now) const {
            return accumulated + (state == State::Running ? now - since : 0);
        }
        void Pause(int64_t now);
        void Resume(int64_t now);
    };
    Clock timer_;
    int64_t duration_ = 0;
    int64_t alert_until_ = 0;
    bool chime_pending_ = false;
    Clock watch_;
    int laps_ = 0;
    int64_t split_ = 0;
    int64_t last_lap_ = 0;
    int64_t lap_until_ = 0;
    int count_ = 0;
    View view_ = View::None;

    void ClearTimer();
    Reply Timer(std::string_view action, int seconds, int64_t now);
    Reply Stopwatch(std::string_view action, int64_t now);
    Reply Counter(std::string_view action, int value);
};
