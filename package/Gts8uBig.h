// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <stdint.h>
namespace gts8u {
constexpr unsigned bigMask(unsigned n) { return n == 5 ? 0x10 : n == 7 ? 0x70 : 0; }
inline bool bigRow(unsigned i, uint32_t raw) {
    constexpr unsigned khz[] = {633600, 768000, 883200, 998400, 1113600};
    return i < 5 && (raw >> 30) && ((raw >> 16) & 7) != 1 && (raw & 255) * 19200 == khz[i];
}
// These are bounds on measured dependent operations per microsecond,
// not a clock counter. Never rescale a slow observation to match a vote.
inline unsigned bigBand(unsigned row, unsigned rate) {
    constexpr unsigned limits[][4] = {
        {852, 889, 430, 448}, {965, 1005, 486, 505}
    };
    if (row < 2 || row > 3) return 0;
    const unsigned *b = limits[row - 2];
    return rate >= b[0] && rate <= b[1] ? 1 : rate >= b[2] && rate <= b[3] ? 2 : 0;
}
struct BigRates {
    unsigned best[3], raw, good[3][2], count[3];
    // Only the initial transition can use the wider cold-start interval.
    // At row 2, 463 is floor(883.2 / 2 * 1.05). This is a measurement
    // sanity check, never an input to either of the two admission trips.
    bool warming;
    unsigned classify(unsigned row, unsigned rate) const {
        if (warming && row == 2 && rate >= 430 && rate <= 463) return 2;
        return bigBand(row, rate);
    }
    bool record(unsigned row, unsigned mode, uint64_t ns, uint64_t ticks) {
        if ((warming && row != 2) || row < 2 || row > 3 || mode > 2 || count[mode] >= 4 || !ns || ns > 100000000 ||
            !ticks || ticks > 1920000) return false;
        // Both intervals use the generic timer. Check the kernel conversion,
        // including a small allowance for the two extra reads around the loop.
        const uint64_t rawNs = ticks * 1000000000ull / 19200000;
        const unsigned converted = unsigned(2000000000ull / ns);
        const unsigned direct = unsigned(2000000000ull / rawNs);
        if (direct > raw) raw = direct;
        if (converted > best[mode]) best[mode] = converted;
        const uint64_t skew = ns > rawNs ? ns - rawNs : rawNs - ns;
        if (skew > rawNs / 50 + 2000 || !converted || !direct ||
            converted > 1005 || direct > 1005) return false;
        ++count[mode];
        const unsigned band = classify(row, converted);
        if (band && classify(row, direct) == band) ++good[mode][band-1];
        return true;
    }
    unsigned bandFor(unsigned row) const {
        const unsigned band = classify(row, raw);
        if (!band) return 0;
        unsigned lo = raw, hi = raw;
        for (unsigned i = 0; i < 3; ++i) {
            if (count[i] != 4 || good[i][band-1] < 2 || good[i][2-band] ||
                classify(row, best[i]) != band) return 0;
            if (best[i] < lo) lo = best[i];
            if (best[i] > hi) hi = best[i];
        }
        return hi - lo <= (band == 1 ? 25u : 15u) ? band : 0;
    }
};
// The first transition from the bootloader's high request is a separate
// bounded warm-up. Require two complete 3 -> 2 -> 3 round trips with
// nominal speeds before admission, then recheck row 3 without re-voting.
struct BigCycle {
    unsigned next, previous, reference[2];
    static constexpr unsigned rowFor(unsigned step) {
        return step < 6 ? 2 + (step & 1) : 3;
    }
    bool prime(unsigned row, const BigRates &sample) {
        if (next || row != 2 || !sample.warming || !sample.bandFor(row)) return false;
        next = 1;
        return true;
    }
    bool accept(unsigned step, unsigned row, unsigned band, unsigned rate) {
        if (!step || step != next || step > 6 || row != rowFor(step) ||
            band != 1 || bigBand(row, rate) != 1) return false;
        if (step >= 2 && step < 6) {
            const unsigned jump = row == 3 ? rate - previous : previous - rate;
            if (jump < 90 || jump > 140) return false;
        }
        unsigned &ref = reference[row - 2];
        if (!ref) ref = rate;
        if ((rate > ref ? rate - ref : ref - rate) > 25) return false;
        previous = rate;
        if (step < 6) ++next;
        return true;
    }
};
inline bool bigCore(unsigned n, unsigned id, uint64_t phys, uint32_t requested, uint32_t seen,
                    unsigned step, unsigned fail) {
    return bigMask(n) && id < n && phys == (id << 8) && !fail && (seen & 0xffffff) == phys &&
           (!id || (step == 7 && requested == phys));
}
struct BigWindow {
    uint64_t previous, since;
    uint64_t permit(uint64_t now, uint64_t sample, uint64_t log, int ap, int lit, int big, bool on) {
        if (now < previous || now - previous > 1000) since = 0;
        previous = now;
        if (!sample || sample > now || now - sample >= 2000 || !log || log > now || now-log >= 5000 ||
            ap <= 0 || lit <= 0 || big <= 0 || ap >= (on ? 450 : 421) ||
            lit >= (on ? 700 : 650) || big >= (on ? 700 : 650)) {
            since = 0;
            return 0;
        }
        if (!since) since = now;
        if (now - since < 30000) return 0;
        uint64_t end = now + 1000;
        if (end > sample + 2000) end = sample + 2000;
        if (end > log + 5000) end = log + 5000;
        return end;
    }
};
}
