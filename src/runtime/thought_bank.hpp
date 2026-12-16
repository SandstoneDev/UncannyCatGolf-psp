#pragma once
#include "render_profile078.hpp"

#include "asset_file.hpp"
#include "perf077.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <zlib.h>

// UCTB stores the original swizzled frames. UCTG stores four-frame groups,
// keeping the logical timing rows and restoring the same 64x64 texture bytes.
//
// Build 084 (fast mode only; storage-legacy077.flag keeps the 080 path):
// - the whole group directory is read once at open (no directory page reads);
// - a ring of RingSlots compressed groups is filled outside the GU build from
//   the idle-vblank hook (prepare());
// - the next group is inflated ahead into a spare pixel buffer, so frame()
//   only swaps buffers. Every decode inflates exactly the bytes decode() reads
//   in 080 (same record offset/spec, same file), so the pixels are identical.
class ThoughtBank {
public:
    static constexpr unsigned ClipCount=385, FrameBytes=64*64*2;
    struct Entry { uint32_t first,count,fps,loops; };

    bool open(const char* path) {
        file.reset();
        cached=directoryFirst=prefetched=0;
        frames=0;
        resetFast();
        auto candidate=openAssetFile(path);
        auto* input=candidate.get();
        uint32_t header[3]{};
        if (!input || std::fseek(input,0,SEEK_END)!=0) return false;
        const long size=std::ftell(input);
        if (size<static_cast<long>(TimingEnd) || static_cast<uint64_t>(size)>UINT32_MAX || std::fseek(input,0,SEEK_SET)!=0 ||
            std::fread(header,sizeof header,1,input)!=1 ||
            (header[0]!=LegacyMagic && header[0]!=CompactMagic) ||
            header[1]!=ClipCount || !header[2] || header[2]>32768 ||
            std::fread(entries.data(),sizeof(Entry),entries.size(),input)!=entries.size()) return false;

        const unsigned total=header[2];
        unsigned end=0;
        for (const auto& entry:entries) {
            if (entry.first!=end || !entry.count || entry.count>total-end ||
                !entry.fps || entry.fps>60 || entry.loops>10) return false;
            end+=entry.count;
        }
        if (end!=total) return false;
        const bool grouped=header[0]==CompactMagic;
        const unsigned blocks=(total+FramesPerGroup-1)/FramesPerGroup;
        const unsigned payload=TimingEnd+(grouped?blocks*sizeof(Group):0);
        if (grouped ? size<=static_cast<long>(payload) :
                      size!=static_cast<long>(TimingEnd+total*FrameBytes)) return false;

        compact=grouped;
        frames=total;
        groups=blocks;
        dataStart=payload;
        fileBytes=static_cast<unsigned>(size);
        file=std::move(candidate);
        // Build 084: one read of the whole directory (<=64 KiB). On failure the
        // 080 paged lookup stays in use; nothing else depends on it.
        if (compact && !Perf077::legacy && groups<=fullDirectory.size() &&
            read(TimingEnd,fullDirectory.data(),groups*sizeof(Group))) fullDirectoryReady=true;
        return true;
    }

    const Entry& entry(unsigned index) const { return entries[index]; }
    static constexpr unsigned groupOf(unsigned source) { return source/FramesPerGroup; }
    // Group whose pixels are decoded now; ~0u when none (or the legacy UCTB bank).
    unsigned decodedGroup() const { return compact && cached?cached-1:~0u; }

    // Build 078r P2: read the compressed bytes of a group before the GU build
    // needs them. Only the read moves: decode() inflates exactly these bytes
    // (same record offset/spec, same file), so the pixels are identical.
    // Raw groups (stored uncompressed, larger than the buffer) are left to decode().
    bool prefetch(unsigned group) {
        if (!file || !compact || group>=groups || group+1==cached || group+1==prefetched) return false;
        RenderProfile078::PrefetchScope profile078;
        prefetched=0;
        const Group* item=record(group);
        if (!item || item->offset<dataStart || item->offset>fileBytes) return false;
        const unsigned bytes=item->spec&~Xor;
        const unsigned count=std::min(FramesPerGroup,frames-group*FramesPerGroup);
        const unsigned expanded=count*FrameBytes;
        if (!bytes || bytes>fileBytes-item->offset || bytes>=expanded || bytes>sizeof encoded ||
            !read(item->offset,encoded,bytes)) return false;
        prefetched=group+1;
        prefetchedOffset=item->offset;
        prefetchedSpec=item->spec;
        profile078.read=true;
        return true;
    }

    // Build 084: idle-time preparation for the groups the TV shows next, in
    // play order (`upcoming`, distinct). Fills the compressed ring with at most
    // MaxReadsPerCall reads and inflates the first group that is not on screen
    // into the spare buffer. Changes no playback state; misses fall back to
    // the synchronous decode() in frame().
    bool prepare(const unsigned* upcoming,unsigned count) {
        if (!file || !compact || Perf077::legacy || !count) return false;
        RenderProfile078::PrefetchScope profile078;
        unsigned reads=0;
        bool worked=false;
        // 1) The first group not on screen: compressed bytes, then inflate ahead.
        for (unsigned i=0;i<count;++i) {
            const unsigned group=upcoming[i];
            if (group>=groups || group+1==cached) continue;
            if (group+1!=aheadKey) {
                const Group* item=record(group);
                if (!item) break;
                int slot=ringFind(group,*item);
                if (slot<0) {
                    slot=ringFill(group,*item,upcoming,count);
                    ++reads;
                }
                aheadKey=0;
                if (decodeInto(group,spare(),slot)) aheadKey=group+1;
                worked=true;
            }
            break;
        }
        // 2) Keep the ring ahead of playback.
        for (unsigned i=0;i<count && reads<MaxReadsPerCall;++i) {
            const unsigned group=upcoming[i];
            if (group>=groups || group+1==cached || group+1==aheadKey) continue;
            const Group* item=record(group);
            if (!item) break;
            if (ringFind(group,*item)>=0) continue;
            if (ringFill(group,*item,upcoming,count)<0) break;
            ++reads;
            worked=true;
        }
        profile078.read=worked;
        return worked;
    }
    unsigned totalFrames() const { return frames; }

    const uint16_t* frame(unsigned source) {
        if (!file || source>=frames) return nullptr;
        if (!compact) {
            if (source+1!=cached) {
                RenderProfile078::TvScope profile078;
                cached=0;
                if (!read(TimingEnd+source*FrameBytes,current()[0],FrameBytes)) return nullptr;
                cached=source+1;
            }
            return current()[0];
        }

        const unsigned group=source/FramesPerGroup;
        if (group+1!=cached) {
            if (aheadKey && group+1==aheadKey) {
                // Build 084: the group was inflated ahead. The GE finished with
                // the other buffer at the top of the loop (waitGe078).
                flipped=!flipped;
                cached=aheadKey;
                aheadKey=0;
                RenderProfile078::tvPrefetchHit();
            } else if (!decode(group)) return nullptr;
        }
        return current()[source%FramesPerGroup];
    }

private:
    static constexpr uint32_t LegacyMagic=0x42544355, CompactMagic=0x47544355;
    static constexpr uint32_t Xor=0x80000000;
    static constexpr unsigned FramesPerGroup=4, MaxCompressed=24576, DirectoryPage=64;
    static constexpr unsigned TimingEnd=12+ClipCount*sizeof(Entry);
    static constexpr unsigned RingSlots=16, MaxReadsPerCall=2;
    static_assert(sizeof(Entry)==16);

    struct Group { uint32_t offset,spec; };
    static_assert(sizeof(Group)==8);
    using Pixels=uint16_t[FramesPerGroup][FrameBytes/2];
    struct RingSlot { uint32_t key=0,offset=0,spec=0,age=0; };

    bool read(unsigned offset,void* target,unsigned bytes) {
        return std::fseek(file.get(),static_cast<long>(offset),SEEK_SET)==0 &&
               std::fread(target,1,bytes,file.get())==bytes;
    }

    void resetFast() {
        fullDirectoryReady=false;
        aheadKey=0;
        ringClock=0;
        for (auto& slot:ring) slot=RingSlot{};
    }

    const Group* record(unsigned group) {
        if (fullDirectoryReady) return group<groups?&fullDirectory[group]:nullptr;
        const unsigned start=group-group%DirectoryPage;
        if (start+1!=directoryFirst) {
            RenderProfile078::tvDirectoryRead();
            directoryFirst=0;
            const unsigned count=std::min(DirectoryPage,groups-start);
            if (!read(TimingEnd+start*sizeof(Group),directory.data(),count*sizeof(Group))) return nullptr;
            directoryFirst=start+1;
        }
        return &directory[group-start];
    }

    int ringFind(unsigned group,const Group& item) {
        for (unsigned i=0;i<RingSlots;++i)
            if (ring[i].key==group+1 && ring[i].offset==item.offset && ring[i].spec==item.spec) {
                ring[i].age=++ringClock;
                return static_cast<int>(i);
            }
        return -1;
    }

    // Reads one compressed group into the ring. Prefers evicting a group not
    // listed in `keep`. Same validation as prefetch().
    int ringFill(unsigned group,const Group& item,const unsigned* keep,unsigned keepCount) {
        if (item.offset<dataStart || item.offset>fileBytes) return -1;
        const unsigned bytes=item.spec&~Xor;
        const unsigned count=std::min(FramesPerGroup,frames-group*FramesPerGroup);
        const unsigned expanded=count*FrameBytes;
        if (!bytes || bytes>fileBytes-item.offset || bytes>=expanded || bytes>MaxCompressed) return -1;
        const auto kept=[&](uint32_t key) {
            for (unsigned i=0;i<keepCount;++i) if (key==keep[i]+1) return true;
            return false;
        };
        int victim=-1;
        for (unsigned pass=0;pass<2 && victim<0;++pass)
            for (unsigned i=0;i<RingSlots;++i) {
                if (pass==0 && ring[i].key && kept(ring[i].key)) continue;
                if (!ring[i].key) { victim=static_cast<int>(i); break; }
                if (victim<0 || ring[i].age<ring[static_cast<unsigned>(victim)].age) victim=static_cast<int>(i);
            }
        if (victim<0) return -1;
        auto& slot=ring[static_cast<unsigned>(victim)];
        slot=RingSlot{};
        if (!read(item.offset,ringData[static_cast<unsigned>(victim)],bytes)) return -1;
        slot.key=group+1;slot.offset=item.offset;slot.spec=item.spec;slot.age=++ringClock;
        return victim;
    }

    bool decode(unsigned group) {
        RenderProfile078::TvScope profile078;
        cached=0;
        if (aheadKey==group+1) aheadKey=0;
        int slot=-1;
        if (!Perf077::legacy && compact) {
            const Group* item=record(group);
            if (item) slot=ringFind(group,*item);
        }
        if (!decodeInto(group,current(),slot)) return false;
        cached=group+1;
        return true;
    }

    // The 080 decode body, writing into `target`. Compressed bytes come from the
    // ring slot when it holds this record, else from the P2 read-ahead buffer,
    // else from the file (all three are the same bytes of the same record).
    bool decodeInto(unsigned group,Pixels& target,int slot) {
        const Group* item=record(group);
        if (!item || item->offset<dataStart || item->offset>fileBytes) return false;
        const unsigned bytes=item->spec&~Xor;
        if (!bytes || bytes>fileBytes-item->offset) return false;

        const unsigned count=std::min(FramesPerGroup,frames-group*FramesPerGroup);
        const unsigned expanded=count*FrameBytes;
        auto& pixels=target;
        if (bytes==expanded && !(item->spec&Xor)) {
            if (!read(item->offset,pixels,expanded)) return false;
        } else {
            const unsigned char* source=encoded;
            const bool inRing=slot>=0 && ring[static_cast<unsigned>(slot)].key==group+1 &&
                ring[static_cast<unsigned>(slot)].offset==item->offset && ring[static_cast<unsigned>(slot)].spec==item->spec;
            const bool ahead=!inRing && prefetched==group+1 && prefetchedOffset==item->offset && prefetchedSpec==item->spec;
            if (!inRing) prefetched=0;
            if (ahead || inRing) RenderProfile078::tvPrefetchHit();
            if (bytes>=expanded || bytes>sizeof encoded) return false;
            if (inRing) source=ringData[static_cast<unsigned>(slot)];
            else if (!ahead && !read(item->offset,encoded,bytes)) return false;
            uLongf written=expanded;
            uLong consumed=bytes;
            if (uncompress2(reinterpret_cast<Bytef*>(pixels),&written,source,&consumed)!=Z_OK ||
                written!=expanded || consumed!=bytes) return false;
            if (item->spec&Xor) {
                for (unsigned i=1;i<count;++i)
                    for (unsigned j=0;j<FrameBytes/2;++j) pixels[i][j]^=pixels[i-1][j];
            }
        }
        return true;
    }

    AssetFile file;
    std::array<Entry,ClipCount> entries{};
    std::array<Group,DirectoryPage> directory{};
    unsigned frames=0,groups=0,dataStart=0,fileBytes=0;
    // Store each cache key plus one so zero marks an empty cache.
    unsigned cached=0,directoryFirst=0;
    // Build 078r P2 read-ahead key (group+1, 0 = empty) and the record it came from.
    unsigned prefetched=0;uint32_t prefetchedOffset=0,prefetchedSpec=0;
    bool compact=false;
    alignas(64) uint16_t pixelsA[FramesPerGroup][FrameBytes/2]{};
    unsigned char encoded[MaxCompressed]{};
    // Build 084 state (unused in legacy mode). All zero-initialised so the
    // object stays in .bss: `flipped` selects which buffer is on screen.
    alignas(64) uint16_t pixelsB[FramesPerGroup][FrameBytes/2]{};
    bool flipped=false;
    Pixels& current() { return flipped?pixelsB:pixelsA; }
    Pixels& spare() { return flipped?pixelsA:pixelsB; }
    unsigned aheadKey=0;
    bool fullDirectoryReady=false;
    std::array<Group,8192> fullDirectory{};  // 32768 frames / 4
    std::array<RingSlot,RingSlots> ring{};
    uint32_t ringClock=0;
    unsigned char ringData[RingSlots][MaxCompressed]{};
};
