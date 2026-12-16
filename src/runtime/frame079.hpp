#pragma once
// Build 079: render cadence by vblank count, vblank histogram, boot clock and
// an honest heap headroom probe. Physics timing (delta/accumulator) untouched.
#include "perf077.hpp"
#include <cstdint>
#include <cstdlib>
#ifdef __PSP__
#include <pspdisplay.h>
#include <psppower.h>
#endif

namespace Frame079 {
inline uint32_t loopVcount=0,lastRenderVcount=0;
inline bool haveRender=false;

// Call once per main-loop iteration, right after sceDisplayWaitVblankStart().
inline void loopStart() {
#ifdef __PSP__
    loopVcount=static_cast<uint32_t>(sceDisplayGetVcount());
#endif
}
// RC21 rule: render when >=32000 us passed since the last render. That leaves
// 1.37 ms of slack after two vblanks (33.37 ms), so a late `now` stamp
// slips a whole vblank. Fast mode renders when two vblanks have passed; the
// old time rule stays as a fallback and is the whole rule in legacy mode.
inline bool due(uint64_t now,uint64_t lastRender) {
    const bool timeDue=now-lastRender>=32000;
    if (Perf077::legacy || !haveRender) return timeDue;
    const bool vblankDue=loopVcount-lastRenderVcount>=2;
    if (vblankDue && !timeDue) ++Perf077::counters.gateRescues;
    return vblankDue || timeDue;
}
inline void rendered() {
    if (haveRender) {
        const uint32_t gap=loopVcount-lastRenderVcount;
        if (gap<=2) ++Perf077::counters.frames2v;
        else if (gap==3) ++Perf077::counters.frames3v;
        else ++Perf077::counters.frames4v;
    }
    lastRenderVcount=loopVcount;haveRender=true;
}

struct Clock { int result=-1,cpu=0,bus=0; };
inline Clock setBootClock() {
    Clock clock;
#ifdef __PSP__
    clock.result=scePowerSetClockFrequency(333,333,166);
    clock.cpu=scePowerGetCpuClockFrequencyInt();
    clock.bus=scePowerGetBusClockFrequencyInt();
#endif
    return clock;
}
inline Clock bootClock;

// Largest block malloc really hands out, found by halving from 32 MiB and then
// bisecting; every candidate is touched at both ends so the memory is backed.
// The search range is reported too: a result equal to its own upper bound
// would not be a measurement.
inline uint32_t probeLargest(uint32_t& ceiling) {
    const auto fits=[](uint32_t bytes) {
        void* volatile memory=std::malloc(bytes);
        if (!memory) return false;
        auto* bytesPtr=static_cast<volatile unsigned char*>(memory);
        bytesPtr[0]=1;bytesPtr[bytes-1]=1;
        std::free(memory);
        return true;
    };
    uint32_t high=32u<<20,low=0;
    while (high>=4096 && !fits(high)) { low=0;high/=2; }
    if (high<4096) { ceiling=4096;return 0; }
    low=high;high*=2;  // low fits, high (the previous step) did not
    ceiling=high;
    while (high-low>4096) {
        const uint32_t middle=low+(high-low)/2;
        if (fits(middle)) low=middle; else high=middle;
    }
    return low;
}
}
