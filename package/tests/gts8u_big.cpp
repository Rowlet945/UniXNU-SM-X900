// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "../Gts8uBig.h"
#include <assert.h>

int main() {
    using namespace gts8u;
    for (unsigned n = 0; n <= 8; ++n) {
        assert(bigMask(n) == (n == 5 ? 16u : n == 7 ? 112u : 0u));
        for (unsigned c = 0; c < 8; ++c) {
            unsigned p = c << 8;
            assert(bigCore(n, c, p, p, p | 0x80000000, 7, 0) == (bigMask(n) && c < n));
            assert(!bigCore(n, c, p, p, p+1, 7, 0));
            assert(!bigCore(n, c, p+1, p, p, 7, 0));
            assert(!bigCore(n, c, p, p, p, 7, 1));
            if (c) assert(!bigCore(n, c, p, p, p, 6, 0));
        }
    }
    constexpr unsigned l[] = {33, 40, 46, 52, 58};
    for (unsigned i = 0; i < 5; ++i) {
        assert(bigRow(i, 0x40030000 | l[i]));
        assert(!bigRow(i, 0x40010000 | l[i]));
        assert(!bigRow(i, l[i]));
        assert(!bigRow(i, 0x40030000 | (l[i]+1)));
    }
    assert(!bigRow(5, 0x4003003a));
    constexpr unsigned startRates[] = {430, 441, 448, 455, 463, 883};
    for (unsigned warm : startRates) {
        BigCycle cycle{};
        assert(!cycle.accept(1, 3, 1, 998));
        for (unsigned step = 0; step <= 7; ++step) {
            const unsigned phase = step > 6 ? 6 : step;
            const unsigned row = BigCycle::rowFor(phase);
            const unsigned speed = !step ? warm : row == 2 ? 882 : 998;
            const unsigned group = speed < 500 ? 2 : 1;
            assert(!cycle.accept(phase, 4, 1, 1111));
            assert(!cycle.accept(phase, row, 0, speed));
            if (phase) assert(!cycle.accept(phase, row, 2, row == 2 ? 441 : 499));
            BigRates sample{};
            sample.warming = phase == 0;
            for (unsigned mode = 0; mode < 3; ++mode) {
                for (unsigned i = 0; i < 4; ++i) {
                    assert(!sample.bandFor(row));
                    assert(sample.record(row, mode, 2000000000ull/speed, 38400000ull/speed));
                }
                assert(!sample.record(row, mode, 1, 1));
            }
            assert(sample.bandFor(row) == group);
            if (!phase) {
                assert(!cycle.accept(0, row, group, sample.raw));
                assert(cycle.prime(2, sample) && !cycle.prime(2, sample));
                assert(cycle.next == 1 && !cycle.previous && !cycle.reference[0] && !cycle.reference[1]);
            } else {
                assert(cycle.accept(phase, row, group, sample.raw));
            }
            if (phase<6) assert(!cycle.accept(phase, row, group, sample.raw));
            sample.good[1][group-1] = 1;
            assert(!sample.bandFor(row));
            sample.good[1][group-1] = 4;
            sample.best[2] = 1006;
            assert(!sample.bandFor(row));
        }
        assert(!cycle.accept(6, 3, 1, 965));
        assert(!cycle.accept(6, 2, 1, 882));
    }
    BigRates mixed{};
    constexpr unsigned mixedRates[] = {441, 882, 441, 882};
    for (unsigned mode = 0; mode < 3; ++mode) {
        for (unsigned speed : mixedRates)
            assert(mixed.record(2, mode, 2000000000ull/speed, 38400000ull/speed));
    }
    assert(!mixed.bandFor(2));
    BigCycle bad{};
    assert(!bad.accept(0, 2, 2, 556) && !bad.accept(0, 2, 1, 2227));
    BigRates first{};
    first.warming = true;
    assert(!first.record(3, 0, 2000000, 38400));
    for (unsigned mode = 0; mode < 3; ++mode) {
        const unsigned speed = mode == 0 ? 449 : mode == 1 ? 455 : 461;
        for (unsigned i = 0; i < 4; ++i)
            assert(first.record(2, mode, 2000000000ull/speed, 38400000ull/speed));
    }
    assert(!bigBand(2,455) && first.bandFor(2) == 2);
    assert(!bad.prime(3, first) && !bad.prime(2, mixed));
    constexpr unsigned outside[] = {429, 464, 556, 851, 890};
    for (unsigned s : outside) {
        BigRates out{};
        out.warming = true;
        for (unsigned m = 0; m < 3; ++m)
            for (unsigned j = 0; j < 4; ++j)
                assert(out.record(2,m,2000000000ull/s,38400000ull/s));
        assert(!bad.prime(2,out));
    }
    assert(bad.prime(2,first) && bad.accept(1, 3, 1, 998));
    assert(!bad.accept(2, 2, 1, 455) && !bad.accept(2, 2, 2, 455));
    assert(!bad.accept(2, 2, 1, 852) && !bad.accept(2, 2, 2, 441));
    assert(!bad.accept(3, 3, 1, 998) && !bad.accept(2, 3, 1, 998));
    BigRates invalid{};
    assert(!invalid.record(2, 3, 100, 200) && !invalid.record(2, 1, 0, 1));
    assert(!invalid.record(2, 0, 100000000, 1920001));
    assert(!invalid.record(2, 0, 4000000, 38400));
    assert(!invalid.record(3, 0, 2000000000ull/1006, 38400000ull/1005));
    assert(!invalid.record(3, 0, 2000000000ull/1005, 38400000ull/1006));
    assert(bigBand(3, 1005)==1 && !bigBand(3, 1006) && !bigBand(3, 506));
    assert(!bigBand(0, 556) && !bigBand(4, 556));
    BigWindow w{};
    for (unsigned t = 500; t <= 30000; t += 500) assert(!w.permit(t, t, t, 420, 649, 649, false));
    assert(w.permit(30500, 30500, 30500, 420, 649, 649, false) == 31500);
    assert(w.permit(31000, 29001, 31000, 449, 699, 699, true) == 31001);
    assert(w.permit(31500, 31500, 26501, 441, 690, 699, true) == 31501);
    BigWindow test = w;
    assert(!test.permit(32000, 32000, 32000, 450, 699, 699, true));
    assert(!test.permit(32500, 32500, 32500, 399, 500, 500, false));
    test = w; assert(!test.permit(32000, 32000, 32000, 421, 649, 649, false));
    test = w; assert(!test.permit(32000, 32000, 32000, 420, 650, 600, false));
    test = w; assert(!test.permit(32000, 32000, 32000, 420, 600, 700, true));
    test = w; assert(!test.permit(32000, 32000, 32000, 420, 600, -10000, true));
    test = w; assert(!test.permit(32000, 30000, 32000, 420, 600, 600, true));
    test = w; assert(!test.permit(32000, 32000, 27000, 420, 600, 600, true));
    test = w; assert(!test.permit(32000, 32001, 32000, 420, 600, 600, true));
    test = w; assert(!test.permit(33000, 33000, 33000, 420, 600, 600, true));
}
