"""Check the actual game rules and the full 128x64 display buffer on a host."""

import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest


BOARD = Path(__file__).resolve().parents[2] / "main/boards/bread-compact-wifi"


class TowerClimbTest(unittest.TestCase):
    def test_height_dodging_lives_and_display(self):
        program = r"""
#include "tower_climb.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <random>

using D = GameRules::Direction;
using P = GameRules::Phase;

void Check(const TowerClimb& t, unsigned frame) {
    assert(t.x() >= t.LaneX(0) && t.x() <= t.LaneX(4));
    assert(t.y() >= 44 && t.y() <= 52);
    assert(t.height() >= 0 && t.height() <= t.score());
    assert(t.lives() >= 0 && t.lives() <= 3);
    std::array<uint16_t, 128*64+2> pixels;
    pixels.fill(7);
    DrawTower(pixels.data()+1, t, 23, frame%2 == 0, frame);
    assert(pixels.front()==7 && pixels.back()==7);
    for (int i=1; i<=128*64; ++i) assert(pixels[i]==0 || pixels[i]==0xffff);
}

int main() {
    TowerClimb t;
    auto tap = [&](D d){t.Turn(d);t.Release(d);};
    auto steps = [&](int n, unsigned random=4){
        for (int i=0;i<n;i++) t.Step(random);
    };
    t.Reset();
    steps(50);
    assert(t.phase()==P::Ready && t.lives()==3 && !t.score());
    for(int f=0;f<20;f++) Check(t,f);
    tap(D::Up); steps(4);
    assert(t.score()==1 && t.height()==1);
    tap(D::Down); steps(4);
    assert(t.score()==1 && !t.height());
    t.Turn(D::Up); steps(6);
    assert(t.height()==2 && t.score()==2);
    t.Pause(); steps(30); Check(t,1);
    assert(t.phase()==P::Paused && t.height()==2);
    t.Resume(); steps(6);
    assert(t.height()==2);  // No stuck Up after chat.
    t.Turn(D::Left); steps(12);
    assert(t.x()==t.LaneX(0));
    t.Release(D::Left); tap(D::Right); steps(4);
    assert(t.x()==t.LaneX(1));

    // Watch the first warning, then change lanes while still climbing.
    t.Reset(); t.Turn(D::Up);
    steps(10,0);
    assert(t.rocks()[0].warning>0 && t.rocks()[0].x==t.x());
    tap(D::Right); steps(20,0);
    assert(t.x()==t.LaneX(3) && t.lives()==3 && t.height()==10);

    t.Reset(); t.Turn(D::Up);
    int hits=0;
    for (unsigned f=0;f<150 && t.phase()==P::Running;++f) {
        int before=t.lives(), grace=t.grace();
        t.Step(0); Check(t,f);
        if (before!=t.lives()) {
            assert(grace<=1 && t.lives()==before-1 && t.grace()>0);
            ++hits;
        }
    }
    assert(hits==3 && !t.lives() && t.phase()==P::Lost);
    int score=t.score();
    t.Resume(); tap(D::Right); steps(100);
    assert(t.phase()==P::Lost && t.score()==score);

    // A known pattern always leaves the centre clear, including paired drops.
    t.Reset(); t.Turn(D::Up);
    bool paired=false;
    for (int f=0; f<3*TowerClimb::kSummit; ++f) {
        t.Step(4);
        if (f<500) {
            Check(t,f);
            paired |= std::count_if(t.rocks().begin(), t.rocks().end(),
                        [](auto& r){return r.warning>0;})==2;
        }
    }
    assert(paired && t.lives()==3 && t.phase()==P::Won && t.score()==9999);
    Check(t,0);

    // Exercise held and overlapping buttons and every edge of the OLED.
    std::mt19937 rng(1183);
    t.Reset();
    for (unsigned i=0;i<4000;++i) {
        if (t.phase()==P::Lost) t.Reset();
        auto d=static_cast<D>(rng()%4);
        if (rng()%6==0) t.Turn(d);
        if (rng()%3==0) t.Release(d);
        int previous=t.score();
        t.Step(rng());
        assert(t.score()>=previous);
        Check(t,i);
    }
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "climb"
            subprocess.run(shlex.split(os.environ.get("CXX", "c++")) + [
                "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{BOARD}",
                str(BOARD / "tower_climb.cc"), str(BOARD / "tower_screen.cc"),
                "-x", "c++", "-", "-o", str(exe),
            ], input=program, text=True, check=True)
            subprocess.run([exe], cwd=tmp, timeout=15, check=True)
