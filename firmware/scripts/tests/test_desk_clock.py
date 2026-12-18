"""Exercise the board's real clock logic without a network, wall clock or display."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest


BOARD = Path(__file__).resolve().parents[2] / "main/boards/bread-compact-wifi"


class DeskClockTest(unittest.TestCase):
    def test_voice_controls_and_action_shortcuts(self):
        driver = r"""
#include "desk_clock.h"
#include <cassert>
#include <string>

using View = DeskClock::View;

int main() {
    DeskClock clock;
    // Simulate a long-running device past the 32-bit millisecond boundary.
    int64_t now = 5000000000;
    auto command = [&](View view, std::string_view action, int value = 0) {
        return clock.Command(view, action, value, now);
    };
    auto screen = [&]() { return std::string(clock.Screen(now).text); };
    clock.Action(now);
    assert(screen().empty() && !clock.NextUpdateMs(now));
    assert(!command(View::Timer, "resume"));
    assert(!command(View::Timer, "start", -1));
    assert(!command(View::Timer, "start", 86401));
    assert(command(View::Timer, "start", 86400));
    assert(screen() == "Timer 24:00:00");
    assert(!command(View::Timer, "add", 1));
    assert(command(View::Timer, "start", 60));
    now += 30250;
    assert(screen() == "Timer 00:30");
    assert(clock.Screen(now).progress == 50);
    clock.Action(now);
    now += 200000;
    assert(command(View::Timer, "add", 10));
    assert(command(View::Timer, "status")->find("paused") != std::string::npos);
    assert(!clock.NextUpdateMs(now));
    clock.Action(now);
    now += 39749;
    assert(screen() == "Timer 00:01" && clock.NextUpdateMs(now) == 1);
    clock.Update(now);
    assert(!clock.ChimePending());
    ++now;
    clock.Update(now);
    assert(clock.ChimePending() && clock.Screen(now).alert);
    clock.Chimed();
    now += 4000;
    clock.Update(now);
    assert(!clock.ChimePending() && !clock.Screen(now).alert);
    assert(!command(View::Timer, "resume"));
    clock.Action(now);
    assert(screen().empty());

    assert(command(View::Stopwatch, "start"));
    now += 1234;
    assert(command(View::Stopwatch, "lap")->contains("1234 ms"));
    assert(screen() == "Lap 00:01.2");
    clock.Action(now);
    now += 10000;
    assert(!command(View::Stopwatch, "lap"));
    assert(command(View::Stopwatch, "status")->contains("1234 ms elapsed"));
    clock.Action(now);
    now += 2345;
    auto split = command(View::Stopwatch, "lap");
    assert(split->contains("3579 ms elapsed") && split->contains("2345 ms"));
    assert(command(View::Stopwatch, "hide"));
    clock.Action(now);
    assert(screen().empty() && !clock.NextUpdateMs(now));

    // A hidden stopwatch and a background countdown are independent of the tally.
    assert(command(View::Timer, "start", 3));
    assert(command(View::Timer, "pause"));
    now += 1000;
    assert(command(View::Timer, "resume"));
    assert(command(View::Timer, "hide"));
    assert(command(View::Counter, "start", 7));
    clock.Action(now);
    assert(screen() == "Count 8");
    assert(command(View::Counter, "subtract", 13));
    assert(screen() == "Count -5");
    assert(command(View::Counter, "add", 6));
    now += 5500;
    clock.Update(now);
    assert(clock.ChimePending() && clock.Screen(now).alert);
    clock.Action(now);
    assert(!clock.ChimePending() && screen() == "Count 1");
    assert(command(View::Stopwatch, "stop")->contains("10079 ms elapsed"));
    assert(command(View::Stopwatch, "reset"));
    assert(!command(View::Stopwatch, "resume"));
    assert(command(View::Counter, "set", DeskClock::kMaxCount));
    assert(!command(View::Counter, "add", 1));
    clock.Action(now);
    assert(screen() == "Count 999999");
    assert(command(View::Counter, "reset"));
    assert(command(View::Counter, "hide"));
    clock.Action(now);
    assert(command(View::Counter, "show") && screen() == "Count 0");
    assert(command(View::Counter, "increment") && screen() == "Count 1");
    assert(command(View::Counter, "decrement") && screen() == "Count 0");
    assert(!command(View::Counter, "subtract", -1));
    assert(command(View::Timer, "start", 7200));
    assert(command(View::Timer, "hide"));
    assert(clock.NextUpdateMs(now) == 7200000);
    assert(command(View::Timer, "start", 2));
    assert(!command(View::Timer, "dismiss"));
    now += 2000;
    clock.Action(now);
    assert(clock.ChimePending() && clock.Screen(now).alert);
    assert(command(View::Timer, "dismiss"));
    assert(!clock.ChimePending() && screen().empty());
    assert(command(View::Timer, "start", 1));
    assert(command(View::Timer, "cancel"));
    now += 4000;
    clock.Update(now);
    assert(!clock.ChimePending() && !clock.NextUpdateMs(now));
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            test = Path(tmp) / "test"
            compiler = shlex.split(os.environ.get("CXX", "c++"))
            subprocess.run(compiler + ["-std=c++23", "-fno-exceptions", "-I", BOARD,
                                      BOARD / "desk_clock.cc", "-x", "c++", "-", "-o", test],
                           input=driver, text=True, check=True)
            subprocess.run([test], check=True, cwd=tmp)
