#pragma once
// Build 077 frame-cost counters. Cumulative, wrap-around uint32 arithmetic;
// readers subtract snapshots. Plain increments: the PSP is single-core and a
// rare lost increment under preemption only blurs a diagnostic, never state.
#include <cstdint>
#ifdef __PSP__
#include <pspthreadman.h>
#endif

namespace Perf077 {
struct Counters {
    // LiveResultArt::prepare calls that decoded (slot miss) and their time.
    uint32_t artDecodes=0,artUs=0;
    // ucg_storage::Reader block loads, their time, and index records read
    // from the descriptor FILE (zero when the in-memory index is used).
    uint32_t blockLoads=0,blockUs=0,recordReads=0;
    // Real kernel I/O through the sceIo wraps.
    uint32_t ioOpens=0,ioOpenUs=0,ioCloses=0,ioReads=0,ioReadUs=0,ioReadBytes=0,ioSeeks=0;
    // Virtual (storage) opens and raw channel evictions (physical reopen).
    uint32_t virtualOpens=0,rawReopens=0;
    // Build 078 UCK1 chain: forward delta steps and keyframe restarts.
    uint32_t chainSteps=0,chainKeys=0;
    // Build 079: render cadence (vblanks between rendered frames; renders the
    // 32000-us rule would have postponed), physics ticks and swarm step time,
    // kernel reads by requested size (<=4K, <=16K, <=64K, larger).
    uint32_t gateRescues=0,frames2v=0,frames3v=0,frames4v=0,ticks=0,chuckleUs=0;
    uint32_t ioR4k=0,ioR4kUs=0,ioR16k=0,ioR16kUs=0,ioR64k=0,ioR64kUs=0,ioRbig=0,ioRbigUs=0;
    // Build 080: level-scoped RAM residency of animation banks.
    uint32_t pins=0,pinKb=0,pinUs=0,pinRefusals=0;
};
#define PERF077_FIELDS(X) X(artDecodes) X(artUs) X(blockLoads) X(blockUs) X(recordReads)     X(ioOpens) X(ioOpenUs) X(ioCloses) X(ioReads) X(ioReadUs) X(ioReadBytes) X(ioSeeks)     X(virtualOpens) X(rawReopens) X(chainSteps) X(chainKeys) X(gateRescues) X(frames2v) X(frames3v) X(frames4v) X(ticks) X(chuckleUs) X(ioR4k) X(ioR4kUs) X(ioR16k) X(ioR16kUs) X(ioR64k) X(ioR64kUs) X(ioRbig) X(ioRbigUs) X(pins) X(pinKb) X(pinUs) X(pinRefusals)
inline Counters delta(const Counters& now,const Counters& before) {
    Counters d;
#define PERF077_SUB(f) d.f=now.f-before.f;
    PERF077_FIELDS(PERF077_SUB)
#undef PERF077_SUB
    return d;
}
// Window sums use 64 bits; per-frame maxima only for the time fields.
struct Sums {
#define PERF077_DECL(f) uint64_t f=0;
    PERF077_FIELDS(PERF077_DECL)
#undef PERF077_DECL
    uint32_t artUsMax=0,blockUsMax=0,ioReadUsMax=0,ioOpenUsMax=0;
    void add(const Counters& d) {
#define PERF077_ADD(f) f+=d.f;
        PERF077_FIELDS(PERF077_ADD)
#undef PERF077_ADD
        if(d.artUs>artUsMax)artUsMax=d.artUs;
        if(d.blockUs>blockUsMax)blockUsMax=d.blockUs;
        if(d.ioReadUs>ioReadUsMax)ioReadUsMax=d.ioReadUs;
        if(d.ioOpenUs>ioOpenUsMax)ioOpenUsMax=d.ioOpenUs;
    }
};
inline Counters counters;
// Index-cache accounting, owned by storage_hooks under its registry lock.
struct IndexStats { uint32_t bytes=0,peak=0,hits=0,fills=0,refusals=0; };
inline IndexStats index;
inline bool legacy=false;

inline uint32_t now() {
#ifdef __PSP__
    return sceKernelGetSystemTimeLow();
#else
    return 0;
#endif
}
struct Timer {
    uint32_t& sink; uint32_t start;
    explicit Timer(uint32_t& target):sink(target),start(now()) {}
    ~Timer() { sink+=now()-start; }
};
}
