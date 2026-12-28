#include "../../src/host/ios_render_pacing.h"

#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

using vf3_ios_pacing::RenderPacer;
constexpr double hz = 57.524160;

struct Loop {
    RenderPacer pacer;
    double clock = 0;
    int completed = 0;
    int max_burst = 0;

    void step(double dt, double game_ms, bool smooth, bool legacy = false, int low = 0, bool full = false)
    {
        const int burst = legacy ? 2 : pacer.burst(dt, game_ms, hz);
        max_burst = std::max(max_burst, burst);
        clock += dt * hz;
        int due = int(std::floor(clock)) - completed;
        if (legacy) {
            if (due > 8) due = 1, clock = completed + 1.0;
            due = std::max(due, low);
            if (due > 0) clock = std::max(clock, double(completed + due));
            due = std::max(due, 0);
            if (due > 2 && due > low) { clock -= due - std::max(2, low); due = std::max(2, low); }
        } else {
            due = RenderPacer::limit(clock, completed, due, low, burst, false);
        }
        if (full) { due = 0; clock = std::min(clock, completed + 1.0); }
        for (int i = 0; i < due; ++i) {
            if (smooth && (legacy ? i > 0 : RenderPacer::defer(i, due, burst))) {
                if (legacy) clock = std::min(clock, completed + 1.0);
                else RenderPacer::deferred_clock(clock, completed, i, due, burst);
                break;
            }
            ++completed;
        }
    }
};

int main()
{
    for (bool smooth : {false, true}) {
        for (double refresh : {60.0, 120.0}) {
            Loop old, fix;
            for (int i = 0; i < int(refresh * 120); ++i) {
                // Normal pacing with a periodic single missed refresh.
                const double dt = (i % 257 == 256 ? 2.0 : 1.0) / refresh;
                old.step(dt, 5, smooth, true);
                fix.step(dt, 5, smooth);
                assert(old.clock == fix.clock && old.completed == fix.completed);
            }
            assert(fix.max_burst == 2);
        }
        for (double refresh : {30.0, 20.0, 18.0}) {
            Loop old, fix;
            for (int i = 0; i < int(refresh * 120); ++i) {
                old.step(1 / refresh, 5, smooth, true);
                fix.step(1 / refresh, 5, smooth);
            }
            const double measured = fix.completed / 120.0;
            assert(std::abs(measured - hz) < 0.35);
            assert(measured > old.completed / 120.0 + 5 || (!smooth && refresh == 30));
            std::printf("display %.0f Hz smooth %d: old %.2f, new %.2f game frames/s\n",
                        refresh, smooth, old.completed / 120.0, measured);
        }
    }
    Loop slow_cpu, stall, audio;
    for (int i = 0; i < 180; ++i) {
        slow_cpu.step(1.0 / 18, 18, true);
        stall.step(1.0 / 18, 5, true);
    }
    assert(slow_cpu.max_burst == 2);
    const int before_stall = stall.completed;
    stall.step(4.0, 5, true);
    assert(stall.completed == before_stall + 1);
    assert(stall.pacer.pass_ms == 0);
    audio.step(0, 5, false, false, 2);
    assert(audio.completed == 2);
    audio.step(0.06, 5, false, false, 0, true);
    assert(audio.completed == 2 && audio.clock <= 3.0);
    std::puts("PASS: normal cadence, missed refresh, sustained draw/present pressure, CPU guard, suspension, audio queue");
}
