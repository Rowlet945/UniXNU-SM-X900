// SPDX-License-Identifier: BSD-2-Clause-Patent
// Compile the header implementations with runtime inputs and no platform services.
#include "../package/Gts8uDesktop.h"
#include "../package/Gts8uGoodix.h"

#if !defined(__arm64e__) || !defined(__MACH__) || __STDC_HOSTED__
#error Expected a freestanding arm64e Mach-O target
#endif

namespace board_check {
using namespace gts8u;

bool ready(unsigned (*read)(unsigned), void (*write)(unsigned, unsigned), void (*pause)()) {
    return waitForBus(read, write, pause);
}

bool completed(RailCompletion &rails, bool idle, bool irq, uint32_t voltage, uint32_t enable) {
    return rails.sample(idle, irq, voltage, enable);
}

bool eventRegister(const uint8_t *info, size_t bytes, uint8_t *wire) {
    const uint32_t reg = eventAddress(info, bytes);
    if (!reg) return false;
    encodeAddress(wire, reg);
    return true;
}

int report(Contacts &contacts, const uint8_t *packet, size_t bytes, unsigned turn,
           int *ids, int *xs, int *ys) {
    if (!contacts.apply(packet, bytes)) return -1;
    return static_cast<int>(contacts.hid(turn, ids, xs, ys));
}

bool desktop(bool (*parse)(const char *, void *, unsigned)) {
    return desktopLog(parse);
}

LogWatch::Event observe(LogWatch &watch, uint32_t rounds) {
    return watch.observe(rounds);
}

void timing(SwapSample &sample, uint32_t us, unsigned &mean, unsigned &p95) {
    sample.add(us);
    mean = sample.mean();
    p95 = sample.p95();
}
} // namespace board_check
