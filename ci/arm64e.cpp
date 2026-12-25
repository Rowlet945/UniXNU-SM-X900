// SPDX-License-Identifier: BSD-2-Clause-Patent
// Compile the header implementations with runtime inputs and no platform services.
#include "../package/Gts8uBig.h"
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

bool measure(BigRates &rates, unsigned row, unsigned mode, uint64_t ns, uint64_t ticks) {
    return rates.record(row, mode, ns, ticks);
}

bool advance(BigCycle &cycle, unsigned step, const BigRates &rates) {
    if (step == 0) return cycle.prime(2, rates);
    if (step > 6 || rates.warming) return false;
    const unsigned row = BigCycle::rowFor(step);
    return cycle.accept(step, row, rates.bandFor(row), rates.raw);
}

uint64_t permit(BigWindow &window, uint64_t now, uint64_t sample, uint64_t log,
                int ap, int little, int big, bool active) {
    return window.permit(now, sample, log, ap, little, big, active);
}
} // namespace board_check
