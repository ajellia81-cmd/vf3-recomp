#pragma once

#include <algorithm>

namespace vf3_ios_pacing {

// Real pass intervals include drawing and present waits. The game's own cost
// excludes that wait, including when the frame ran on the emulation worker.
struct RenderPacer {
    static constexpr int normal_burst = 2;
    static constexpr int max_debt = 8;
    double pass_ms = 0;

    void reset() { pass_ms = 0; }

    int burst(double elapsed_s, double game_ms, double frame_hz)
    {
        // A suspension or a lone long hitch is not sustained render pressure.
        if (elapsed_s * frame_hz > max_debt) {
            reset();
            return normal_burst;
        }
        pass_ms += (elapsed_s * 1000.0 - pass_ms) * 0.05;
        if (game_ms > 850.0 / frame_hz) return normal_burst;
        if (pass_ms > 2500.0 / frame_hz) return 6;
        if (pass_ms > 1100.0 / frame_hz) return 4;
        return normal_burst;
    }

    static int limit(double &clock, double completed, int due, int audio_low, int burst, bool fast)
    {
        if (due > max_debt) {
            due = burst == 6 ? 6 : 1;
            clock = completed + due;
        }
        due = std::max(due, audio_low);
        if (due > 0) clock = std::max(clock, completed + due);
        due = std::max(due, 0);
        if (!fast && due > burst && due > audio_low) {
            const int capped = std::max(burst, audio_low);
            clock -= due - capped;
            due = capped;
        }
        return due;
    }

    static bool defer(int i, int due, int burst)
    {
        return i > 0 && (burst <= normal_burst || i + 1 == due);
    }

    static void deferred_clock(double &clock, double completed, int i, int due, int burst)
    {
        // Deferring the final frame leaves it and the fractional remainder
        // owed at the next pass, not just a single whole frame.
        if (burst <= normal_burst || i + 1 < due)
            clock = std::min(clock, completed + 1.0);
    }
};

} // namespace vf3_ios_pacing
