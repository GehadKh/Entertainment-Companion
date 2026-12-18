#include "desk_clock.h"

#include <algorithm>
#include <cstdio>

namespace {
// The countdown rounds up so it never displays zero before the alarm.
// Stopwatch tenths are truncated, including when paused or recording a lap.
std::string TimeText(int64_t ms, bool stopwatch) {
    const auto seconds = (ms + (stopwatch ? 0 : 999)) / 1000;
    const int minutes = seconds / 60 % 60;
    const int secs = seconds % 60;
    char text[24];
    if (seconds >= 3600) {
        snprintf(text, sizeof(text), "%02lld:%02d:%02d", static_cast<long long>(seconds / 3600),
                 minutes, secs);
    } else if (stopwatch) {
        snprintf(text, sizeof(text), "%02d:%02d.%d", minutes, secs,
                 static_cast<int>(ms / 100 % 10));
    } else {
        snprintf(text, sizeof(text), "%02d:%02d", minutes, secs);
    }
    return text;
}
}  // namespace

void DeskClock::Clock::Pause(int64_t now) {
    accumulated = Elapsed(now);
    state = State::Paused;
}

void DeskClock::Clock::Resume(int64_t now) {
    since = now;
    state = State::Running;
}

void DeskClock::ClearTimer() {
    timer_ = {};
    chime_pending_ = false;
    alert_until_ = 0;
    if (view_ == View::Timer) {
        view_ = View::None;
    }
}

void DeskClock::Update(int64_t now) {
    if (timer_.state == State::Running && timer_.Elapsed(now) >= duration_) {
        timer_.state = State::Finished;
        chime_pending_ = true;
        alert_until_ = now + 3000;
    }
}

DeskClock::Reply DeskClock::Command(View view, std::string_view action, int value, int64_t now) {
    Update(now);
    if (action == "hide") {
        if (view_ == view) {
            view_ = View::None;
        }
        return "Display hidden. Running clocks continue.";
    }
    if (action == "show") {
        action = "status";
    }
    switch (view) {
        case View::Timer:
            return Timer(action, value, now);
        case View::Stopwatch:
            return Stopwatch(action, now);
        case View::Counter:
            return Counter(action, value);
        default:
            return std::unexpected("Unknown view.");
    }
}

DeskClock::Reply DeskClock::Timer(std::string_view action, int seconds, int64_t now) {
    if (action == "dismiss" && timer_.state != State::Finished) {
        return std::unexpected("No finished timer to dismiss.");
    }
    if (action == "cancel" || action == "dismiss") {
        ClearTimer();
        return "Timer cleared.";
    }
    if (action == "start" || action == "add") {
        if (seconds < 1 || seconds > kMaxSeconds) {
            return std::unexpected("Specify 1 to 86400 seconds.");
        }
        if (action == "start") {
            ClearTimer();
            duration_ = 1000LL * seconds;
            timer_.Resume(now);
        } else {
            if (timer_.state != State::Running && timer_.state != State::Paused) {
                return std::unexpected("No timer to extend.");
            }
            if (duration_ - timer_.Elapsed(now) + 1000LL * seconds > 1000LL * kMaxSeconds) {
                return std::unexpected("Maximum remaining time is 24 hours.");
            }
            duration_ += 1000LL * seconds;
        }
    } else if (action == "pause" && timer_.state == State::Running) {
        timer_.Pause(now);
    } else if (action == "resume" && timer_.state == State::Paused) {
        timer_.Resume(now);
    } else if (action != "status") {
        return std::unexpected("Invalid timer action or state.");
    }
    if (timer_.state == State::Off) {
        return "No timer set.";
    }
    view_ = View::Timer;
    if (timer_.state == State::Finished) {
        return "Timer finished.";
    }
    const auto remaining = (duration_ - timer_.Elapsed(now) + 999) / 1000;
    return std::string(timer_.state == State::Paused ? "Timer paused. " : "Timer running. ") +
           std::to_string(remaining) +
           (remaining == 1 ? " second remaining." : " seconds remaining.");
}

DeskClock::Reply DeskClock::Stopwatch(std::string_view action, int64_t now) {
    if (action == "reset") {
        watch_ = {};
        laps_ = 0;
        split_ = last_lap_ = lap_until_ = 0;
        if (view_ == View::Stopwatch) {
            view_ = View::None;
        }
        return "Stopwatch and laps reset to zero.";
    }
    if (action == "start" || (action == "resume" && watch_.state == State::Paused)) {
        if (watch_.state != State::Running) {
            watch_.Resume(now);
        }
    } else if ((action == "pause" || action == "stop") && watch_.state == State::Running) {
        watch_.Pause(now);
        lap_until_ = 0;
    } else if (action == "lap" && watch_.state == State::Running) {
        const auto elapsed = watch_.Elapsed(now);
        last_lap_ = elapsed - split_;
        split_ = elapsed;
        ++laps_;
        lap_until_ = now + 3000;
    } else if (action != "status") {
        return std::unexpected("Invalid stopwatch action or state.");
    }
    if (watch_.state == State::Off) {
        return "Stopwatch is at zero. Say start to run it.";
    }
    view_ = View::Stopwatch;
    std::string result =
        watch_.state == State::Paused ? "Stopwatch paused. " : "Stopwatch running. ";
    result += std::to_string(watch_.Elapsed(now)) + " ms elapsed.";
    if (laps_) {
        result +=
            " Last lap " + std::to_string(laps_) + " took " + std::to_string(last_lap_) + " ms.";
    }
    return result;
}

DeskClock::Reply DeskClock::Counter(std::string_view action, int value) {
    int64_t next = count_;
    if (action == "start" || action == "set") {
        next = value;
    } else if (action == "reset") {
        next = 0;
    } else if (action == "increment" || action == "decrement") {
        next += action == "increment" ? 1 : -1;
    } else if (action == "add" || action == "subtract") {
        if (value < 1) {
            return std::unexpected("Use a positive amount to add or subtract.");
        }
        next += action == "add" ? value : -value;
    } else if (action != "status") {
        return std::unexpected("Unknown counter action.");
    }
    if (next < -kMaxCount || next > kMaxCount) {
        return std::unexpected("Counter range is -999999 to 999999.");
    }
    count_ = next;
    view_ = View::Counter;
    return "Counter is " + std::to_string(count_) + ".";
}

void DeskClock::Action(int64_t now) {
    // A press racing the deadline must not silently dismiss an unseen alarm.
    const auto previous = timer_.state;
    Update(now);
    if (previous != timer_.state) {
        return;
    }
    if (timer_.state == State::Finished && (now < alert_until_ || view_ == View::Timer)) {
        ClearTimer();
    } else if (view_ == View::Counter) {
        if (count_ < kMaxCount) {
            ++count_;
        }
    } else if (view_ == View::Timer || view_ == View::Stopwatch) {
        auto& clock = view_ == View::Timer ? timer_ : watch_;
        if (clock.state == State::Running) {
            clock.Pause(now);
        } else if (clock.state == State::Paused) {
            clock.Resume(now);
        }
        lap_until_ = 0;
    }
}

DeskClock::Readout DeskClock::Screen(int64_t now) const {
    Readout out;
    if (now < alert_until_ || (view_ == View::Timer && timer_.state == State::Finished)) {
        out.alert = now < alert_until_;
        out.inverted = out.alert && (alert_until_ - now) / 500 % 2 == 0;
        snprintf(out.text, sizeof(out.text), "* Time's up! *");
    } else if (view_ == View::Timer) {
        const auto left = std::max<int64_t>(0, duration_ - timer_.Elapsed(now));
        snprintf(out.text, sizeof(out.text), "%s %s",
                 timer_.state == State::Paused ? "Pause" : "Timer", TimeText(left, false).c_str());
        out.progress = (left * 100 + duration_ - 1) / duration_;
    } else if (view_ == View::Stopwatch) {
        if (now < lap_until_) {
            snprintf(out.text, sizeof(out.text), "Lap %s", TimeText(last_lap_, true).c_str());
        } else {
            snprintf(out.text, sizeof(out.text), "%s %s",
                     watch_.state == State::Paused ? "Pause" : "Watch",
                     TimeText(watch_.Elapsed(now), true).c_str());
        }
    } else if (view_ == View::Counter) {
        snprintf(out.text, sizeof(out.text), "Count %d", count_);
    }
    return out;
}

int DeskClock::NextUpdateMs(int64_t now) const {
    int delay = 0;
    if (timer_.state == State::Running) {
        const int64_t left = duration_ - timer_.Elapsed(now);
        // Align updates with the next displayed second, even after a late tick.
        delay = view_ == View::Timer ? (std::max<int64_t>(1, left) - 1) % 1000 + 1
                                     : std::max<int64_t>(1, left);
    }
    if (view_ == View::Stopwatch && watch_.state == State::Running) {
        const int tick = 100 - watch_.Elapsed(now) % 100;
        delay = delay ? std::min(delay, tick) : tick;
    }
    if (now < alert_until_ || chime_pending_) {
        delay = delay ? std::min(delay, 250) : 250;
    }
    return delay;
}
