// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>

namespace gts8u {
// Restrict the reduced diagnostics to the X900 desktop. Unattended bring-up
// should still stop on lost logs. Never change Data writes or their checks.
template<class Parse> bool desktopLog(Parse parse) {
    unsigned ultra = 0, after = 0;
    char app[32] = {};
    return parse("gts8u-dvfs", &ultra, sizeof ultra) && ultra == 1 &&
           parse("twrp-after", &after, sizeof after) && after == 0 &&
           !parse("twrp-app", app, sizeof app);
}

struct LogWatch {
    enum Event { none, stalled, resumed };
    uint32_t last;
    unsigned seconds;
    Event observe(uint32_t rounds) {
        if (rounds != last) {
            last = rounds;
            const bool warned = seconds >= 20;
            seconds = 0;
            return warned ? resumed : none;
        }
        if (seconds >= 20) return none;
        return ++seconds == 20 ? stalled : none;
    }
};

// Bounded, sorted sample. This measures the kernel's FIFO swap pairing,
// excluding time before submission and the panel scanout.
struct SwapSample {
    uint32_t us[64];
    unsigned count;
    uint64_t sum;
    void add(uint32_t duration) {
        if (count == 64) return;
        unsigned pos = count++;
        while (pos && us[pos-1] > duration) {
            us[pos] = us[pos-1];
            --pos;
        }
        us[pos] = duration;
        sum += duration;
    }
    unsigned mean() const { return count ? unsigned(sum / count) : 0; }
    unsigned p95() const { return count ? us[(count * 95 + 99) / 100 - 1] : 0; }
};
}
