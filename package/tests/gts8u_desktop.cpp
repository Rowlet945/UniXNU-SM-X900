// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "../Gts8uDesktop.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
    unsigned ultra = 1, after = 0;
    bool haveAfter = true, app = false;
    auto parse = [&](const char *key, void *value, unsigned len) {
        if (!strcmp(key, "twrp-app")) return app;
        assert(len == sizeof(unsigned));
        if (!strcmp(key, "gts8u-dvfs")) *static_cast<unsigned *>(value) = ultra;
        else {
            assert(!strcmp(key, "twrp-after"));
            if (!haveAfter) return false;
            *static_cast<unsigned *>(value) = after;
        }
        return true;
    };
    using namespace gts8u;
    assert(desktopLog(parse));
    ultra = 0; assert(!desktopLog(parse));
    ultra = 1; after = 900; assert(!desktopLog(parse));
    after = 0; haveAfter = false; assert(!desktopLog(parse));
    haveAfter = true; app = true; assert(!desktopLog(parse));
    LogWatch w{468, 0};
    for (unsigned i = 0; i < 19; ++i) assert(w.observe(468) == LogWatch::none);
    assert(w.observe(469) == LogWatch::none);
    for (unsigned i = 0; i < 19; ++i) assert(w.observe(469) == LogWatch::none);
    assert(w.observe(469) == LogWatch::stalled);
    for (unsigned i = 0; i < 120; ++i) assert(w.observe(469) == LogWatch::none);
    assert(w.observe(470) == LogWatch::resumed);
    assert(w.observe(UINT32_MAX) == LogWatch::none && w.observe(0) == LogWatch::none);
    SwapSample a{};
    assert(!a.p95() && !a.mean());
    for (unsigned i = 20; i; --i) a.add(i*1000);
    assert(a.p95() == 19000 && a.mean() == 10500);
    for (unsigned i = 0; i < 50; ++i) a.add(UINT32_MAX);
    assert(a.count == 64 && a.p95() == UINT32_MAX && a.sum == 44ULL * UINT32_MAX + 210000);
    puts("PASS desktop selection, stall and recovery, bounded swap timing");
}
