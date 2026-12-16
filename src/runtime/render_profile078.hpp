#pragma once
// Build 078r render counters (research P1, performance-078/research/render-ge.md).
// One Sample covers the CPU build window FrameProfile066::State::begin()..built()
// (sceGuStart .. just before sceGuFinish). Diagnostics only: nothing here changes
// what is drawn. Plain stores: the PSP is single-core and these are read on the
// main thread only; a rare lost increment blurs a counter, never game state.
#include <cstdint>
#include "perf077.hpp"
#ifdef __PSP__
#include <pspgu.h>
#include <pspthreadman.h>
#endif

namespace RenderProfile078 {
// Zones are consecutive checkpoints in render(); time is charged to the zone
// that was open. Frame = sceGuStart, clear, backdrop/menu, result HUD.
enum Zone : unsigned { Frame, Field, Hud, World, Actors, Overlay, HudTv, Tail, ZoneCount };
static_assert(ZoneCount==8,"frame_profile066 prints eight zone fields");
inline constexpr const char* ZoneNames[ZoneCount]={"frame","field","hud","world","actors","overlay","hud_tv","tail"};

struct Sample {
    uint32_t zoneUs[ZoneCount]{};
    uint32_t wallUs=0,runUs=0;bool runValid=false;
    // GU calls seen through the linker wraps while the window is open.
    uint32_t drawCalls=0,texImages=0,clutLoads=0,dlBytes=0,bindsElided=0;
    // ActorLabelDraw054::flush: time, labels drawn, CLUT/texture switches.
    uint32_t labelUs=0,labels=0,labelSwitches=0;
    // ThoughtBank (HUD TV) group decodes/raw frame reads and directory page reads.
    uint32_t tvDecodes=0,tvUs=0,tvDirReads=0,tvPrefetchHits=0;
    // Perf077 storage/IO counters that moved inside the build window.
    uint32_t ioReads=0,ioReadUs=0,ioOpens=0,ioOpenUs=0,artUs=0,blockUs=0;
};

inline Sample current{},last{};
inline bool active=false,lastReady=false;
inline unsigned zone=Frame;
inline uint32_t zoneStamp=0,wallStamp=0;
inline uint64_t runStart=0;
inline bool runStartValid=false;
inline Perf077::Counters ioStart{};

inline bool runClock(uint64_t& out) {
#ifdef __PSP__
    SceKernelThreadInfo info{};
    info.size=sizeof info;
    if (sceKernelReferThreadStatus(sceKernelGetThreadId(),&info)<0) return false;
    out=(static_cast<uint64_t>(info.runClocks.hi)<<32)|info.runClocks.low;
    return true;
#else
    out=0;
    return false;
#endif
}

inline void begin(uint32_t now) {
    current={};
    zone=Frame;
    zoneStamp=wallStamp=now;
    ioStart=Perf077::counters;
    runStartValid=runClock(runStart);
    active=true;
}

inline void mark(Zone next) {
    if (!active) return;
    const uint32_t now=Perf077::now();
    current.zoneUs[zone]+=now-zoneStamp;
    zone=next;
    zoneStamp=now;
}

inline void built(uint32_t now) {
    if (!active) return;
    current.zoneUs[zone]+=now-zoneStamp;
    current.wallUs=now-wallStamp;
    uint64_t runEnd=0;
    if (runStartValid && runClock(runEnd)) {
        current.runUs=static_cast<uint32_t>(runEnd-runStart);
        current.runValid=true;
    }
    const auto io=Perf077::delta(Perf077::counters,ioStart);
    current.ioReads=io.ioReads;current.ioReadUs=io.ioReadUs;
    current.ioOpens=io.ioOpens;current.ioOpenUs=io.ioOpenUs;
    current.artUs=io.artUs;current.blockUs=io.blockUs;
#ifdef __PSP__
    const int used=sceGuCheckList();
    current.dlBytes=used>0?static_cast<uint32_t>(used):0;
#endif
    active=false;
    if (!lastReady) {
        last=current;
        lastReady=true;
        return;
    }
    // A second begin/built in the same rendered frame: add, keep the larger list.
    for (unsigned i=0;i<ZoneCount;++i) last.zoneUs[i]+=current.zoneUs[i];
    last.wallUs+=current.wallUs;last.runUs+=current.runUs;last.runValid=last.runValid&&current.runValid;
    last.drawCalls+=current.drawCalls;last.texImages+=current.texImages;last.clutLoads+=current.clutLoads;last.bindsElided+=current.bindsElided;
    if (current.dlBytes>last.dlBytes) last.dlBytes=current.dlBytes;
    last.labelUs+=current.labelUs;last.labels+=current.labels;last.labelSwitches+=current.labelSwitches;
    last.tvDecodes+=current.tvDecodes;last.tvUs+=current.tvUs;last.tvDirReads+=current.tvDirReads;last.tvPrefetchHits+=current.tvPrefetchHits;
    last.ioReads+=current.ioReads;last.ioReadUs+=current.ioReadUs;last.ioOpens+=current.ioOpens;
    last.ioOpenUs+=current.ioOpenUs;last.artUs+=current.artUs;last.blockUs+=current.blockUs;
}

inline void discard() { active=lastReady=false; }

inline void countDraw() { if (active) ++current.drawCalls; }
inline void countTexImage() { if (active) ++current.texImages; }
inline void countClut() { if (active) ++current.clutLoads; }
inline void countBindElided() { if (active) ++current.bindsElided; }
inline void labelSwitch() { if (active) ++current.labelSwitches; }
inline void tvDirectoryRead() { if (active) ++current.tvDirReads; }
inline void tvPrefetchHit() { if (active) ++current.tvPrefetchHits; }
// P6 deferred GE waits (outside the build window): cumulative, drained like P2.
inline uint32_t geDeferredFrames=0,geWaitCount=0,geWaitUs=0,geWaitUsMax=0;
inline void geDeferred() { ++geDeferredFrames; }
// P7: exact colours of the last loaded Earthbound background (-1 none, 257 = >256).
inline int earthboundColors=-1;
inline void geWaited(uint32_t us) { ++geWaitCount;geWaitUs+=us;if (us>geWaitUsMax) geWaitUsMax=us; }
// P2 read-ahead outside the build window: cumulative, drained by FrameProfile066.
inline uint32_t prefetchReads=0,prefetchUs=0,prefetchUsMax=0;
struct PrefetchScope {
    uint32_t start;bool read=false;
    PrefetchScope():start(Perf077::now()) {}
    ~PrefetchScope() {
        if (!read) return;
        const uint32_t us=Perf077::now()-start;
        ++prefetchReads;prefetchUs+=us;if (us>prefetchUsMax) prefetchUsMax=us;
    }
};

struct LabelScope {
    uint32_t start;
    explicit LabelScope(unsigned labels):start(Perf077::now()) { if (active) current.labels+=labels; }
    ~LabelScope() { if (active) current.labelUs+=Perf077::now()-start; }
};
struct TvScope {
    uint32_t start;
    TvScope():start(Perf077::now()) {}
    ~TvScope() { if (active) { ++current.tvDecodes; current.tvUs+=Perf077::now()-start; } }
};

// Window aggregate, 32-bit to keep the 33 FrameProfile066 windows small
// (120 frames x even 30 s stays below 2^32 us).
struct Window {
    uint32_t samples=0,zoneSum[ZoneCount]{};
    uint32_t worstBuildUs=0,worstZone=0,worstZoneUs=0;
    uint32_t drawSum=0,drawMax=0,texSum=0,clutSum=0,dlMax=0,bindsElided=0;
    uint32_t labelUsSum=0,labelUsMax=0,labelsMax=0,labelSwitchMax=0;
    uint32_t tvDecodes=0,tvUsSum=0,tvUsMax=0,tvDirReads=0,tvPrefetchHits=0,tvPrefetches=0,tvPrefetchUs=0,tvPrefetchUsMax=0;
    uint32_t geDeferred=0,geWaits=0,geWaitUsSum=0,geWaitUsMax=0;
    uint32_t ioReads=0,ioReadUs=0,ioReadUsMax=0,ioOpens=0,ioOpenUs=0,artUs=0,blockUs=0;
    uint32_t runFrames=0,offCpuSum=0,offCpuMax=0;
    // Missed-vblank counts live in build=079 (v2/v3/v4plus); this one is render time.
    uint32_t renderGe30=0;

    void addFrame(uint32_t renderUs) {
        renderGe30+=renderUs>=30000;
        tvPrefetches+=prefetchReads;tvPrefetchUs+=prefetchUs;
        if (prefetchUsMax>tvPrefetchUsMax) tvPrefetchUsMax=prefetchUsMax;
        prefetchReads=prefetchUs=prefetchUsMax=0;
        geDeferred+=RenderProfile078::geDeferredFrames;geWaits+=RenderProfile078::geWaitCount;geWaitUsSum+=RenderProfile078::geWaitUs;
        if (RenderProfile078::geWaitUsMax>geWaitUsMax) geWaitUsMax=RenderProfile078::geWaitUsMax;
        RenderProfile078::geDeferredFrames=RenderProfile078::geWaitCount=RenderProfile078::geWaitUs=RenderProfile078::geWaitUsMax=0;
    }
    void add(const Sample& s) {
        ++samples;
        unsigned top=0;
        for (unsigned i=0;i<ZoneCount;++i) {
            zoneSum[i]+=s.zoneUs[i];
            if (s.zoneUs[i]>s.zoneUs[top]) top=i;
        }
        if (s.wallUs>=worstBuildUs) {
            worstBuildUs=s.wallUs;
            worstZone=top;
            worstZoneUs=s.zoneUs[top];
        }
        drawSum+=s.drawCalls;if (s.drawCalls>drawMax) drawMax=s.drawCalls;
        texSum+=s.texImages;clutSum+=s.clutLoads;bindsElided+=s.bindsElided;if (s.dlBytes>dlMax) dlMax=s.dlBytes;
        labelUsSum+=s.labelUs;if (s.labelUs>labelUsMax) labelUsMax=s.labelUs;
        if (s.labels>labelsMax) labelsMax=s.labels;
        if (s.labelSwitches>labelSwitchMax) labelSwitchMax=s.labelSwitches;
        tvDecodes+=s.tvDecodes;tvUsSum+=s.tvUs;if (s.tvUs>tvUsMax) tvUsMax=s.tvUs;tvDirReads+=s.tvDirReads;tvPrefetchHits+=s.tvPrefetchHits;
        ioReads+=s.ioReads;ioReadUs+=s.ioReadUs;if (s.ioReadUs>ioReadUsMax) ioReadUsMax=s.ioReadUs;
        ioOpens+=s.ioOpens;ioOpenUs+=s.ioOpenUs;artUs+=s.artUs;blockUs+=s.blockUs;
        if (s.runValid && s.wallUs>=s.runUs) {
            const uint32_t off=s.wallUs-s.runUs;
            ++runFrames;offCpuSum+=off;if (off>offCpuMax) offCpuMax=off;
        }
    }
};
}
