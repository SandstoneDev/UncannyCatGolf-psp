#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include "perf077.hpp"
#include "render_profile078.hpp"
#include "frame079.hpp"
namespace FrameProfile066 {
struct Window {
 uint32_t kind=0,context=0,frames=0,frameMax=0,stepMax=0,renderMax=0,buildMax=0,syncMax=0,actorsMax=0;
 uint64_t frameSum=0,stepSum=0,renderSum=0,buildSum=0,syncSum=0;
 Perf077::Sums perf{};
 RenderProfile078::Window r078{};
 // Build 079: the slowest frame of the window and what it spent.
 uint32_t worstFrame=0,worstRender=0,worstBuild=0,worstSync=0,worstStep=0;Perf077::Counters worst{};
};
struct State {
 std::array<Window,32> records{};Window pending{};unsigned first=0,count=0,dropped=0;
 bool enabled=false,wasActive=false;Perf077::Counters perfLast{};uint32_t buildStamp=0,syncStamp=0,buildUs=0,syncUs=0;
 bool setActive(bool active){if(active&&!wasActive)perfLast=Perf077::counters;if(!active){RenderProfile078::discard();RenderProfile078::prefetchReads=RenderProfile078::prefetchUs=RenderProfile078::prefetchUsMax=0;RenderProfile078::geDeferredFrames=RenderProfile078::geWaitCount=RenderProfile078::geWaitUs=RenderProfile078::geWaitUsMax=0;}const bool flush=wasActive&&!active;wasActive=enabled=active;return flush;}
 void finish(){if(!pending.frames)return;if(count==records.size()){first=(first+1)%records.size();--count;++dropped;}records[(first+count++)%records.size()]=pending;pending={};}
 void observe(uint32_t kind,uint32_t context,uint32_t frame,uint32_t step,uint32_t render,uint32_t build,uint32_t sync,uint32_t actors){
  if(pending.frames&&(pending.kind!=kind||pending.context!=context))finish();
  const auto perfNow=Perf077::counters;
  const auto frameDelta=Perf077::delta(perfNow,perfLast);
  auto&w=pending;w.perf.add(frameDelta);perfLast=perfNow;w.kind=kind;
  if(frame>=w.worstFrame){w.worstFrame=frame;w.worstRender=render;w.worstBuild=build;w.worstSync=sync;w.worstStep=step;w.worst=frameDelta;}w.context=context;++w.frames;w.frameSum+=frame;w.stepSum+=step;w.renderSum+=render;w.buildSum+=build;w.syncSum+=sync;
  w.r078.addFrame(render);if(RenderProfile078::lastReady){w.r078.add(RenderProfile078::last);RenderProfile078::lastReady=false;}
  w.frameMax=std::max(w.frameMax,frame);w.stepMax=std::max(w.stepMax,step);w.renderMax=std::max(w.renderMax,render);w.buildMax=std::max(w.buildMax,build);w.syncMax=std::max(w.syncMax,sync);w.actorsMax=std::max(w.actorsMax,actors);
  if(w.frames==120)finish();
 }
 void begin(uint32_t stamp){buildStamp=stamp;RenderProfile078::begin(stamp);}
 void built(uint32_t stamp){buildUs+=stamp-buildStamp;syncStamp=stamp;RenderProfile078::built(stamp);}
 void synced(uint32_t stamp){syncUs+=stamp-syncStamp;}
 bool dump(FILE*out){
  finish();bool good=out!=nullptr;
  for(unsigned i=0;good&&i<count;++i){const auto&w=records[(first+i)%records.size()];
   good=std::fprintf(out,"build=066 kind=%u context=%u frames=%u frame_sum_us=%llu frame_max_us=%u step_sum_us=%llu step_max_us=%u render_sum_us=%llu render_max_us=%u cpu_build_sum_us=%llu cpu_build_max_us=%u ge_sync_sum_us=%llu ge_sync_max_us=%u actors_max=%u dropped=%u\n",unsigned(w.kind),unsigned(w.context),unsigned(w.frames),(unsigned long long)w.frameSum,unsigned(w.frameMax),(unsigned long long)w.stepSum,unsigned(w.stepMax),(unsigned long long)w.renderSum,unsigned(w.renderMax),(unsigned long long)w.buildSum,unsigned(w.buildMax),(unsigned long long)w.syncSum,unsigned(w.syncMax),unsigned(w.actorsMax),dropped)>=0;
   const auto&p=w.perf;
   if(good)good=std::fprintf(out,"build=077 kind=%u context=%u frames=%u storage=%s art_decodes=%llu art_us=%llu art_max_us=%u block_loads=%llu block_us=%llu block_max_us=%u index_record_reads=%llu io_opens=%llu io_open_us=%llu io_open_max_us=%u io_closes=%llu io_reads=%llu io_read_us=%llu io_read_max_us=%u io_read_bytes=%llu io_seeks=%llu virtual_opens=%llu raw_reopens=%llu chain_steps=%llu chain_keys=%llu index_bytes=%u index_peak=%u index_hits=%u index_fills=%u index_refusals=%u\n",
    unsigned(w.kind),unsigned(w.context),unsigned(w.frames),Perf077::legacy?"legacy":"fast",
    (unsigned long long)p.artDecodes,(unsigned long long)p.artUs,unsigned(p.artUsMax),(unsigned long long)p.blockLoads,(unsigned long long)p.blockUs,unsigned(p.blockUsMax),
    (unsigned long long)p.recordReads,(unsigned long long)p.ioOpens,(unsigned long long)p.ioOpenUs,unsigned(p.ioOpenUsMax),(unsigned long long)p.ioCloses,(unsigned long long)p.ioReads,
    (unsigned long long)p.ioReadUs,unsigned(p.ioReadUsMax),(unsigned long long)p.ioReadBytes,(unsigned long long)p.ioSeeks,(unsigned long long)p.virtualOpens,(unsigned long long)p.rawReopens,(unsigned long long)p.chainSteps,(unsigned long long)p.chainKeys,
    unsigned(Perf077::index.bytes),unsigned(Perf077::index.peak),unsigned(Perf077::index.hits),unsigned(Perf077::index.fills),unsigned(Perf077::index.refusals))>=0;
   const auto&q=w.worst;
   if(good)good=std::fprintf(out,"build=079 kind=%u context=%u frames=%u storage=%s cpu_mhz=%d bus_mhz=%d clock_set=%d v2=%llu v3=%llu v4plus=%llu gate_rescues=%llu ticks=%llu chuckle_us=%llu rd4k=%llu rd4k_us=%llu rd16k=%llu rd16k_us=%llu rd64k=%llu rd64k_us=%llu rdbig=%llu rdbig_us=%llu worst_frame_us=%u worst_render_us=%u worst_build_us=%u worst_sync_us=%u worst_step_us=%u worst_art_us=%u worst_block_us=%u worst_io_read_us=%u worst_io_reads=%u worst_io_open_us=%u worst_chain_steps=%u worst_chain_keys=%u worst_ticks=%u pins=%llu pin_kb=%llu pin_us=%llu pin_refusals=%llu\n",
    unsigned(w.kind),unsigned(w.context),unsigned(w.frames),Perf077::legacy?"legacy":"fast",Frame079::bootClock.cpu,Frame079::bootClock.bus,Frame079::bootClock.result,
    (unsigned long long)p.frames2v,(unsigned long long)p.frames3v,(unsigned long long)p.frames4v,(unsigned long long)p.gateRescues,(unsigned long long)p.ticks,(unsigned long long)p.chuckleUs,
    (unsigned long long)p.ioR4k,(unsigned long long)p.ioR4kUs,(unsigned long long)p.ioR16k,(unsigned long long)p.ioR16kUs,(unsigned long long)p.ioR64k,(unsigned long long)p.ioR64kUs,(unsigned long long)p.ioRbig,(unsigned long long)p.ioRbigUs,
    unsigned(w.worstFrame),unsigned(w.worstRender),unsigned(w.worstBuild),unsigned(w.worstSync),unsigned(w.worstStep),unsigned(q.artUs),unsigned(q.blockUs),unsigned(q.ioReadUs),unsigned(q.ioReads),unsigned(q.ioOpenUs),unsigned(q.chainSteps),unsigned(q.chainKeys),unsigned(q.ticks),(unsigned long long)p.pins,(unsigned long long)p.pinKb,(unsigned long long)p.pinUs,(unsigned long long)p.pinRefusals)>=0;
   const auto&r=w.r078;
   if(good)good=std::fprintf(out,"build=078r kind=%u context=%u frames=%u samples=%u render_ge30ms=%u"
    " zone_frame_us=%u zone_field_us=%u zone_hud_us=%u zone_world_us=%u zone_actors_us=%u zone_overlay_us=%u zone_hud_tv_us=%u zone_tail_us=%u"
    " worst_build_us=%u worst_zone=%s worst_zone_us=%u draw_calls=%u draw_calls_max=%u tex_images=%u clut_loads=%u dl_bytes_max=%u"
    " label_us=%u label_us_max=%u labels_max=%u label_switches_max=%u tv_decodes=%u tv_us=%u tv_us_max=%u tv_dir_reads=%u"
    " build_io_reads=%u build_io_read_us=%u build_io_read_us_max=%u build_io_opens=%u build_io_open_us=%u build_art_us=%u build_block_us=%u"
    " run_frames=%u build_offcpu_us=%u build_offcpu_max_us=%u"
    " tv_prefetches=%u tv_prefetch_us=%u tv_prefetch_us_max=%u tv_prefetch_hits=%u tex_binds_elided=%u ge_deferred=%u ge_waits=%u ge_wait_us=%u ge_wait_max_us=%u earthbound_colors=%d\n",
    unsigned(w.kind),unsigned(w.context),unsigned(w.frames),unsigned(r.samples),unsigned(r.renderGe30),
    unsigned(r.zoneSum[0]),unsigned(r.zoneSum[1]),unsigned(r.zoneSum[2]),unsigned(r.zoneSum[3]),unsigned(r.zoneSum[4]),unsigned(r.zoneSum[5]),unsigned(r.zoneSum[6]),unsigned(r.zoneSum[7]),
    unsigned(r.worstBuildUs),RenderProfile078::ZoneNames[r.worstZone<RenderProfile078::ZoneCount?r.worstZone:0],unsigned(r.worstZoneUs),
    unsigned(r.drawSum),unsigned(r.drawMax),unsigned(r.texSum),unsigned(r.clutSum),unsigned(r.dlMax),
    unsigned(r.labelUsSum),unsigned(r.labelUsMax),unsigned(r.labelsMax),unsigned(r.labelSwitchMax),unsigned(r.tvDecodes),unsigned(r.tvUsSum),unsigned(r.tvUsMax),unsigned(r.tvDirReads),
    unsigned(r.ioReads),unsigned(r.ioReadUs),unsigned(r.ioReadUsMax),unsigned(r.ioOpens),unsigned(r.ioOpenUs),unsigned(r.artUs),unsigned(r.blockUs),
    unsigned(r.runFrames),unsigned(r.offCpuSum),unsigned(r.offCpuMax),
    unsigned(r.tvPrefetches),unsigned(r.tvPrefetchUs),unsigned(r.tvPrefetchUsMax),unsigned(r.tvPrefetchHits),unsigned(r.bindsElided),
    unsigned(r.geDeferred),unsigned(r.geWaits),unsigned(r.geWaitUsSum),unsigned(r.geWaitUsMax),RenderProfile078::earthboundColors)>=0;
  }return good;
 }
 void clear(){first=count=dropped=0;pending={};}
};
}
