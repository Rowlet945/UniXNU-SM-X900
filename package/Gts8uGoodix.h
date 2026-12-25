// SPDX-License-Identifier: BSD-2-Clause-Patent
// SM-X900 Goodix Berlin GT6936 wire format. References in README.md.
// The Samsung event stream carries slot deltas, not ten complete contacts.
#pragma once
#include <stdint.h>
#include <stddef.h>

namespace gts8u {
constexpr unsigned slots = 10, rawWidth = 1848, rawHeight = 2960;
constexpr uint8_t address = 0x5d;
constexpr uint32_t icInfo = 0x10070;
constexpr unsigned maxInfo = 1024, head = 8, record = 16;
constexpr unsigned prefix = head + 2 * record + 2, maxPacket = head + 15 * record + 2;

// QUP SE0 only. Never stack another M_CMD0 on an active command. The vendor
// driver defers cancel on a low SDA/SCL and tries cancel before abort.
template<class Read, class Write, class Pause>
bool waitForBus(Read read, Write write, Pause pause) {
    constexpr unsigned status=0x40, ios=0x908, control=0x604;
    constexpr unsigned irq=0x610, clear=0x618;
    auto high = [&] {return (read(ios)&3u)==3u;};
    if (!high()) return false;
    if (!(read(status)&1u)) return true;
    for (unsigned phase=0; phase<2; ++phase) {
        if (!high()) return false;
        if (!(read(status)&1u)) return true;
        const unsigned done=1u<<(4+phase);
        write(clear,done);
        write(control,phase ? 2u : 4u);
        for (unsigned i=0; i<50; ++i) {
            pause();
            if (read(irq)&done) write(clear,done);
            if (!(read(status)&1u)) return high();
        }
    }
    return false;
}

// For a masked TCS interrupt, both commands must transition to issued and
// complete. Do not accept completion bits left over from an earlier vote.
struct RailCompletion {
    static constexpr uint32_t ack=(1u<<8)|(1u<<16);
    bool voltage, enable;
    RailCompletion(uint32_t v,uint32_t e) : voltage((v&ack)!=ack), enable((e&ack)!=ack) {}
    bool sample(bool idle,bool irq,uint32_t v,uint32_t e) {
        if ((v&ack)!=ack) voltage=true;
        if ((e&ack)!=ack) enable=true;
        return idle && (irq || (voltage && enable && (v&ack)==ack && (e&ack)==ack));
    }
};

inline void encodeAddress(uint8_t *out, uint32_t reg) {
    for (unsigned i = 0; i < 4; ++i) out[i] = uint8_t(reg >> (24 - i * 8));
}
inline uint16_t le16(const uint8_t *p) { return uint16_t(p[0] | (p[1] << 8)); }
inline uint32_t le32(const uint8_t *p) { return le16(p) | (uint32_t(le16(p+2)) << 16); }
inline bool checksum(const uint8_t *p, size_t bytes) {
    if (bytes < 2) return false;
    uint16_t sum = 0;
    for (size_t i = 0; i < bytes-2; ++i) sum += p[i];
    return sum == le16(p+bytes-2);
}

// The address used for both event reads and ACKs must come from a valid
// self-description. There is no fixed event address across firmware builds.
inline uint32_t eventAddress(const uint8_t *p, size_t bytes) {
    if (bytes < 32 || bytes >= maxInfo || le16(p) != bytes || !checksum(p, bytes)) return 0;
    size_t offset = 2 + 16 + 10 + 4;  // length, version, features, sensor geometry
    for (unsigned i = 0; i < 5; ++i) {
        if (offset >= bytes-2) return 0;
        unsigned count = p[offset++];
        if (count > (i == 4 ? 8u : 10u)) return 0;
        offset += count * 2;
    }
    // Packed goodix_ic_info_misc, through point_struct_len.
    if (offset + 52 > bytes-2) return 0;
    const uint8_t *misc = p + offset;
    if (!le32(misc) || !le32(misc + 18) || le16(misc+48) != head)
        return 0;
    // Samsung's GT6936 reports point_struct_len=8 in the IC descriptor.
    // The SEC event queue still uses BYTES_PER_POINT=16 (brl_event_handler).
    // Accept this exception only for the measured SEC vendor/IC/project,
    // geometry and packed misc + SEC extension. Do not change the wire stride.
    const unsigned point = le16(misc+50);
    const bool ultra = offset + 124 + 16 + 2 == bytes &&
        p[28] == 46 && p[29] == 72 && le16(misc+124) == 0x5447 &&
        misc[126] == 1 && misc[127] == 1;
    if (point != record && !(point == 8 && ultra)) return 0;
    uint32_t reg = le32(misc+44);
    if (reg < icInfo + bytes || reg > UINT32_MAX - maxPacket) return 0;
    return reg;
}

struct Slot { uint16_t x, y; bool active; };
struct Contacts {
    Slot slot[slots];
    // Return false without modifying live contacts on malformed input.
    bool apply(const uint8_t *p, size_t n) {
        if (n < head || !(p[0] & 0x80) || !checksum(p, head)) return false;
        unsigned events = p[2] & 15;
        if (!events) { *this = Contacts{}; return true; }
        size_t len = events * record + 2;
        if (n < head + len || !checksum(p+head, len)) return false;
        Contacts next = *this;
        for (unsigned i = 0; i < events; ++i) {
            const uint8_t *e = p + head + i * record;
            if (e[0] & 3) continue;  // status and gesture records
            unsigned id = (e[0] >> 2) & 15, action = e[0] >> 6;
            if (id >= slots || !action) return false;
            unsigned type = (e[7] >> 6) | ((e[6] & 0xc0) >> 4);
            if (action == 3 || type == 5) { next.slot[id].active = false; continue; }
            unsigned x = (unsigned(e[1]) << 4) | (e[3] >> 4);
            unsigned y = (unsigned(e[2]) << 4) | (e[3] & 15);
            if (x >= rawWidth || y >= rawHeight) return false;
            next.slot[id] = Slot{uint16_t(x), uint16_t(y), true};
        }
        *this = next;
        return true;
    }

    unsigned hid(unsigned turn, int *ids, int *xs, int *ys) const {
        unsigned count = 0;
        for (unsigned id = 0; id < slots; ++id) {
            const Slot &s = slot[id];
            if (!s.active) continue;
            unsigned x = s.x, y = s.y, w = rawWidth, h = rawHeight;
            if (turn == 1 || turn == 3) {
                w = rawHeight; h = rawWidth;
                x = turn == 1 ? s.y : w-1-s.y;
                y = turn == 1 ? h-1-s.x : s.x;
            } else if (turn == 2) {
                x = w-1-x; y = h-1-y;
            }
            ids[count] = int(id);
            xs[count] = int(x * 30480u / (w-1));
            ys[count] = int(y * 20320u / (h-1));
            ++count;
        }
        return count;
    }
};
} // namespace gts8u
