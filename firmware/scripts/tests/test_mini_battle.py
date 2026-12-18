"""Run the production Mini Battle rules and 128x64 renderer on the host."""

import os
from pathlib import Path
import shlex
import subprocess
import tempfile
import unittest


BOARD = Path(__file__).resolve().parents[2] / "main/boards/bread-compact-wifi"


class MiniBattleTest(unittest.TestCase):
    def test_automatic_knives_movement_waves_lives_and_screen(self):
        program = r"""
#include "mini_battle.h"
#include <array>
#include <cassert>
#include <cmath>
#include <random>
using D = GameRules::Direction;
using P = GameRules::Phase;
using S = MiniBattle::Enemy::State;

void Check(const MiniBattle& g, unsigned frame) {
    assert(g.hero().x >= g.kLeft && g.hero().x <= g.kRight);
    assert(g.hero().y >= g.kTop && g.hero().y <= g.kBottom);
    assert(g.lives() >= 0 && g.lives() <= 3);
    assert(g.score() >= 0 && g.wave() == g.score()/10+1);
    std::array<uint16_t, 128*64+2> pixels;
    pixels.fill(7);
    DrawBattle(pixels.data()+1, g, 33, frame%2 == 0, frame);
    assert(pixels.front()==7 && pixels.back()==7);
    for (int i=1; i<=128*64; ++i) assert(pixels[i]==0 || pixels[i]==0xffff);
}

int main() {
    MiniBattle g;
    auto tap = [&](D d){g.Turn(d);g.Release(d);};
    auto steps = [&](int n){for(int i=0;i<n;++i)g.Step(0);};
    g.Reset();
    steps(100);
    assert(g.phase()==P::Ready && !g.score() && g.lives()==3);
    for(int i=0;i<20;++i) Check(g,i);
    const auto start=g.hero();
    tap(D::Left); steps(1);
    assert(g.hero().x < start.x && g.hero().y==start.y);
    g.Turn(D::Right); steps(1);
    assert(g.hero().x==start.x);
    g.Turn(D::Up); steps(1); g.Release(D::Up);
    assert(g.hero().x==start.x && g.hero().y<start.y);
    steps(1);
    assert(g.hero().x>start.x);
    const auto before=g.hero();
    g.Pause(); steps(250); Check(g,1);
    assert(g.phase()==P::Paused && !g.score() && g.lives()==3);
    g.Resume(); steps(2);
    assert(g.hero().x==before.x && g.hero().y==before.y);
    tap(D::Down); steps(1);
    assert(g.hero().y==start.y);

    // No action input. Warnings precede attacks and only a defeated enemy scores.
    g.Reset();tap(D::Up);steps(3);
    assert(g.enemies()[0].state==S::Warning);
    assert(g.score()==0 && !g.knives()[0].active);
    steps(6);
    assert(g.knives()[0].active);
    const auto k=g.knives()[0];
    const auto e=g.enemies()[0];
    assert((e.pos.x-k.pos.x)*k.velocity.x+(e.pos.y-k.pos.y)*k.velocity.y>0);
    steps(12);assert(g.score()==1 && g.lives()==3);
    g.Reset();tap(D::Down);
    std::mt19937 rng(1122);
    int damage=0, edges=0;
    bool bat=false,ghost=false,collected=false;
    for(unsigned f=0; f<3000 && g.lives(); ++f) {
        if (g.star_ticks() && !collected) {
            float dx=g.star().x-g.hero().x, dy=g.star().y-g.hero().y;
            tap(std::abs(dx)>std::abs(dy) ? (dx<0?D::Left:D::Right) : (dy<0?D::Up:D::Down));
        }
        const int oldScore=g.score(), oldLives=g.lives(), grace=g.grace();
        g.Step(rng());
        int hits=0;
        for (const auto& a:g.enemies()) {
            if(a.state==S::Burst && a.ticks==4) ++hits;
            if(a.state!=S::Warning) continue;
            bat |= a.bat; ghost |= !a.bat;
            if(a.pos.x==g.kLeft)edges|=1;
            if(a.pos.x==g.kRight)edges|=2;
            if(a.pos.y==g.kTop)edges|=4;
            if(a.pos.y==g.kBottom)edges|=8;
        }
        assert(g.score()-oldScore==hits);
        if(g.lives()!=oldLives) {
            assert(grace<=1 && g.grace()>0 && g.lives()==oldLives-1);
            ++damage;
        }
        if(g.rapid_ticks()) {
            assert(g.score()>=10 && g.wave()>=2);
            collected=true;
        }
        Check(g,f);
    }
    assert(bat && ghost && edges==15 && collected);
    assert(damage==3 && g.phase()==P::Lost);
    int result=g.score();
    g.Resume(); tap(D::Left); steps(60);
    assert(g.phase()==P::Lost && g.score()==result);
    g.Reset();assert(!g.rapid_ticks() && !g.star_ticks() && !g.score() && g.lives()==3);

    // Stress overlapping directions, repeated press events and edge clipping.
    for(unsigned f=0; f<4500; ++f) {
        if(!g.lives())g.Reset();
        auto d=static_cast<D>(rng()%4);
        if(rng()%5==0)g.Turn(d);
        if(rng()%7==0)g.Release(d);
        g.Step(rng()); Check(g,f);
    }
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "battle"
            subprocess.run(shlex.split(os.environ.get("CXX", "c++")) + [
                "-std=c++17", "-Wall", "-Wextra", "-Werror", f"-I{BOARD}",
                str(BOARD / "mini_battle.cc"), str(BOARD / "battle_screen.cc"),
                "-x", "c++", "-", "-o", str(exe),
            ], input=program, text=True, check=True)
            subprocess.run([exe], cwd=tmp, timeout=15, check=True)
