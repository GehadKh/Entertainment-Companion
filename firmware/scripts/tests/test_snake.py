"""Exercise game rules and the actual 128x64 raster without ESP-IDF hardware."""

import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest


BOARD = Path(__file__).resolve().parents[2] / "main/boards/bread-compact-wifi"


class SnakeTest(unittest.TestCase):
    def test_movement_scoring_and_complete_round(self):
        program = r"""
#include "snake.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <set>
#include <vector>

using D = Snake::Direction;
using P = Snake::Phase;

void Check(const Snake& s) {
    std::set<int> cells;
    for (int i = 0; i < s.length(); ++i) {
        assert(s.cell(i) < Snake::kCells && cells.insert(s.cell(i)).second);
        if (i) {
            const int a = s.cell(i), b = s.cell(i - 1);
            assert(abs(a % Snake::kCols - b % Snake::kCols) +
                   abs(a / Snake::kCols - b / Snake::kCols) == 1);
        }
    }
    if (s.phase() != P::Won) assert(!cells.count(s.food()));
    std::array<uint16_t, 128*64+2> frame;
    frame.fill(7);
    DrawSnake(frame.data()+1, s, 12, true, s.score());
    assert(frame.front()==7 && frame.back()==7);
    for (int i=1; i<=128*64; ++i) assert(frame[i]==0 || frame[i]==0xffff);
}

int main() {
    Snake s;
    for (auto d : {D::Up,D::Down,D::Left,D::Right}) {
        s.Reset();
        s.Step(0);
        assert(s.phase()==P::Ready && s.score()==0);
        Check(s);
        s.Turn(d);
        for (int i=0; i<Snake::kCols && s.phase()==P::Running; ++i) {
            s.Step(123);
            Check(s);
        }
        assert(s.phase()==P::Lost);
    }
    s.Reset();
    s.Turn(D::Right);
    s.Turn(D::Left);  // Never reverse directly.
    s.Turn(D::Up);
    s.Turn(D::Left);
    s.Turn(D::Down);  // Queue is full.
    s.Pause();
    const int head = s.cell(0);
    s.Step(0);
    assert(s.phase()==P::Paused && s.cell(0)==head);
    Check(s);
    s.Resume();
    s.Step(0);
    assert(s.heading()==D::Up);
    s.Step(0);
    assert(s.heading()==D::Left);
    s.Turn(D::Down);
    s.Step(0);
    assert(s.phase()==P::Running && s.cell(0)==head-1);  // Previous tail.

    s.Reset();
    s.Turn(D::Right);
    for (int i=0; i<6; ++i) s.Step(0);
    assert(s.score()==1);
    for (auto d : {D::Down,D::Left,D::Up}) { s.Turn(d); s.Step(0); }
    assert(s.phase()==P::Lost && s.score()==1);  // Body, not tail.
    s.Reset();
    assert(s.score()==0 && s.length()==Snake::kStartLength);

    // Traverse one cycle through every cell, placing each new apple one step
    // ahead. Exercises the last remaining gap and full-board win without cheats.
    std::vector<int> path;
    for (int y=Snake::kRows-1; y>=0; --y) {
        for (int i=1; i<Snake::kCols; ++i) {
            path.push_back(y*Snake::kCols + (y%2 ? i : Snake::kCols-i));
        }
    }
    for (int y=0; y<Snake::kRows; ++y) path.push_back(y*Snake::kCols);
    int pos=std::find(path.begin(),path.end(),s.cell(0))-path.begin();
    const int initial_speed=s.interval_ms();
    for (int i=0; i<Snake::kCells+5 && s.phase()!=P::Won; ++i) {
        pos=(pos+1)%Snake::kCells;
        const int next=path[pos], after=path[(pos+1)%Snake::kCells];
        int rank=after-(next<after);
        for (int j=0; j<s.length(); ++j) rank-=s.cell(j)<after;
        const int delta=next-s.cell(0);
        s.Turn(delta==1 ? D::Right : delta==-1 ? D::Left : delta>0 ? D::Down : D::Up);
        s.Step(rank);
        assert(s.cell(0)==next);
        Check(s);
    }
    assert(s.phase()==P::Won && s.score()==Snake::kCells-Snake::kStartLength);
    assert(s.interval_ms()<initial_speed && s.interval_ms()>=90);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "snake"
            subprocess.run(shlex.split(os.environ.get("CXX", "c++")) + [
                "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{BOARD}",
                str(BOARD / "snake.cc"), str(BOARD / "snake_screen.cc"),
                "-x", "c++", "-", "-o", str(exe),
            ], input=program, text=True, check=True)
            subprocess.run([exe], cwd=tmp, timeout=10, check=True)
