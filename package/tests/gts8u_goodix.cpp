// SPDX-License-Identifier: BSD-2-Clause-Patent
// Host or Android test, synthetic Samsung Berlin wire data. No device nodes.
#include "../Gts8uGoodix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
using namespace gts8u;

static void seal(uint8_t *buf, size_t n) {
    unsigned sum = 0;
    for (size_t i=0; i+2<n; ++i) sum += buf[i];
    buf[n-2] = uint8_t(sum);
    buf[n-1] = uint8_t(sum>>8);
}
static void entry(uint8_t *p, unsigned id, unsigned action, unsigned x, unsigned y) {
    memset(p, 0, record);
    p[0] = uint8_t((action<<6) | (id<<2));
    p[1] = uint8_t(x>>4); p[2] = uint8_t(y>>4);
    p[3] = uint8_t((x<<4) | (y&15));
}
static unsigned finish(uint8_t *p, unsigned count) {
    p[0]=0x80; p[2]=uint8_t(count);
    seal(p,head);
    if (count) seal(p+head, record*count+2);
    return head+record*count+2;
}

static void checkBus() {
    unsigned ios=3, active=0, irq=0, writes=0, pending=0, waits=0, release=4;
    auto readReg=[&](unsigned off) {
        assert(off==0x40 || off==0x908 || off==0x610);
        return off==0x40 ? active : (off==0x908 ? ios : irq);
    };
    auto writeReg=[&](unsigned off, unsigned v) {
        assert(off==0x618 || off==0x604);
        if (off==0x618) {irq &= ~v; return;}
        assert(v==(writes ? 2u : 4u));
        ++writes;
        pending=v;
    };
    auto tick=[&] {
        ++waits;
        if (pending==release) {active=0; irq=release==4 ? 16u : 32u;}
    };
    assert(waitForBus(readReg,writeReg,tick) && !writes);
    active=1; ios=1;
    assert(!waitForBus(readReg,writeReg,tick) && !writes);
    ios=3;
    assert(waitForBus(readReg,writeReg,tick) && writes==1 && !irq && waits==1);
    writes=waits=0; active=1; release=2;
    assert(waitForBus(readReg,writeReg,tick) && writes==2 && !irq && waits==51);
    writes=waits=0; active=1; release=0;
    assert(!waitForBus(readReg,writeReg,tick) && writes==2 && waits==100);
    const uint32_t ack=RailCompletion::ack;
    RailCompletion fresh(0,0), stale(ack,ack);
    assert(!fresh.sample(false,false,ack,ack));
    assert(!fresh.sample(true,false,ack,1u<<8));
    assert(fresh.sample(true,false,ack,ack));
    assert(!stale.sample(true,false,ack,ack));
    assert(!stale.sample(false,true,ack,ack));
    assert(stale.sample(true,true,ack,ack));
    assert(!stale.sample(false,false,0,0));
    assert(stale.sample(true,false,ack,ack));
    puts("PASS QUP idle, low line, cancel, abort, timeout and TCS completion");
}
int main() {
    checkBus();
    uint8_t wire[4];
    encodeAddress(wire,icInfo);
    assert(wire[0]==0 && wire[1]==1 && wire[2]==0 && wire[3]==0x70);
    uint8_t info[180]={};
    info[0]=sizeof info;
    info[32]=2; info[37]=1; info[40]=0; info[41]=1; info[44]=1;
    uint8_t *misc = info+47;
    misc[2]=1; misc[20]=1;
    misc[44]=0x34; misc[45]=0x12; misc[46]=1;
    misc[48]=8; misc[50]=16;
    seal(info,sizeof info);
    assert(eventAddress(info,sizeof info)==0x11234);
    for (unsigned i=0; i<sizeof info; ++i) assert(!eventAddress(info,i));
    info[9]^=1; assert(!eventAddress(info,sizeof info));
    info[9]^=1; info[32]=11; seal(info,sizeof info); assert(!eventAddress(info,sizeof info));
    info[32]=2; misc[50]=8; seal(info,sizeof info); assert(!eventAddress(info,sizeof info));
    misc[50]=16; memset(misc+44,0,4); seal(info,sizeof info); assert(!eventAddress(info,sizeof info));

    // Synthetic SM-X900 SEC extension. Keep the actual descriptor off Git.
    uint8_t sec[181]={};
    sec[0]=sizeof sec; sec[28]=46; sec[29]=72; sec[33]=1;
    misc=sec+39;
    misc[2]=1; misc[20]=1; misc[44]=0x74; misc[45]=2; misc[46]=1;
    misc[48]=8; misc[50]=8; misc[124]='G'; misc[125]='T'; misc[126]=1; misc[127]=1;
    seal(sec,sizeof sec);
    assert(eventAddress(sec,sizeof sec)==0x10274 && record==16 && prefix==42);
    for (unsigned i=0; i<sizeof sec; ++i) assert(!eventAddress(sec,i));
    const unsigned fields[]={28,29,39+48,39+50,39+124,39+125,39+126,39+127};
    for (unsigned pos : fields) {
        sec[pos]^=1; seal(sec,sizeof sec); assert(!eventAddress(sec,sizeof sec)); sec[pos]^=1;
    }
    Contacts c{};
    int ids[slots], xs[slots], ys[slots];
    uint8_t p[maxPacket]={};
    entry(p+head,0,1,1847,0);
    entry(p+head+record,9,1,0,2959);
    unsigned n=finish(p,2);
    for (unsigned len=0; len<n; ++len) assert(!c.apply(p,len));
    assert(c.apply(p,n));
    assert(c.hid(1,ids,xs,ys)==2 && ids[0]==0 && ids[1]==9);
    assert(xs[0]==0 && ys[0]==0 && xs[1]==30480 && ys[1]==20320);
    assert(c.hid(3,ids,xs,ys)==2 && xs[0]==30480 && ys[0]==20320);
    assert(c.hid(0,ids,xs,ys)==2 && xs[0]==30480 && ys[0]==0);
    assert(c.hid(2,ids,xs,ys)==2 && xs[0]==0 && ys[0]==20320);
    entry(p+head,9,2,924,1480);
    n=finish(p,1);
    assert(c.apply(p,n));
    assert(c.hid(1,ids,xs,ys)==2 && xs[1]>15239 && xs[1]<15247 && ys[1]>10150 && ys[1]<10161);
    p[4]^=1; assert(!c.apply(p,n)); p[4]^=1;
    p[head+2]^=1; assert(!c.apply(p,n)); p[head+2]^=1;
    entry(p+head,9,3,0,0); entry(p+head+record,10,1,100,10);
    n=finish(p,2); assert(!c.apply(p,n)); assert(c.slot[9].active);
    n=finish(p,1); assert(c.apply(p,n)); assert(c.hid(1,ids,xs,ys)==1);
    entry(p+head,2,1,1848,110); n=finish(p,1); assert(!c.apply(p,n));
    entry(p+head,2,1,110,2960); n=finish(p,1); assert(!c.apply(p,n));
    for (unsigned i=0;i<10;++i) entry(p+head+i*record,i,1,i*100,i*300);
    n=finish(p,10); assert(n>prefix && c.apply(p,n)); assert(c.hid(1,ids,xs,ys)==10);
    entry(p+head,0,2,7,7); p[head+6]=0x40; p[head+7]=0x40;
    n=finish(p,1); assert(c.apply(p,n)); assert(c.hid(1,ids,xs,ys)==9);
    n=finish(p,0); assert(c.apply(p,n)); assert(!c.hid(1,ids,xs,ys));
    puts("PASS GT6936: descriptor, framing, checksums, slots, rotation, palm, release");
    return 0;
}
