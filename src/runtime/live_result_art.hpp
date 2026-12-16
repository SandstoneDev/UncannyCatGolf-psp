#pragma once

#include "asset_file.hpp"
#include "perf077.hpp"
#include "live_result_chain078.hpp"
#include "storage_hooks.hpp"

#include <pspkernel.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <new>
#include <zlib.h>

inline constexpr unsigned ResultLargeBytes=320*1024,ResultClearBytes=64*1024,ResultConfettiBytes=288*1024;
inline constexpr unsigned ResultVramBytes=ResultLargeBytes+ResultClearBytes+ResultConfettiBytes;

class LiveResultArt {
public:
    static constexpr unsigned MaxSprites=160, MaxTilesPerSprite=4;

    struct Sprite {
        int16_t x,y;
        uint16_t width,height,first,count;
    };

    struct Tile {
        uint16_t x,y,width,height,pitch,rows,format,reference;
        uint32_t offset,compressed,bytes;
    };

    struct CachedTile {
        Tile tile{};
        const void* pixels=nullptr;
    };

    struct Slot {
        const LiveResultArt* owner=nullptr;
        unsigned id=0;
        Sprite sprite{};
        std::array<CachedTile,MaxTilesPerSprite> images{};
    };

    // Build 080: while a hole is being played, a bank that is prepared is read
    // whole into RAM once (bounded budget, heap reserve kept) and served from
    // memory until the course changes or the hole is left. Same bytes, no card
    // reads per frame. Off in legacy mode.
    static constexpr uint32_t ResidentBudget=16u<<20,ResidentMaxBank=12u<<20,ResidentReserve=6u<<20;
    // Build 086: banks used only after the hole ends (result screens) opt out. The
    // playing flag is sampled at the top of the frame, so the frame that scores would
    // otherwise read such a bank whole (results-win: 860 KB, ~350 ms on PSP-3000).
    bool residentEligible=true;
    static void residencyScope(unsigned course,bool playing) {
        if (course!=residentCourse_) {
            for (unsigned i=0;i<residentCount_;++i) residents_[i]->releaseResident();
            residentCount_=0;residentUsed_=0;residentCourse_=course;
        }
        residentPlaying_=playing && course!=~0u && !Perf077::legacy;
    }

    bool open(const std::string& filename,unsigned expectedSprites,unsigned scratchBytes) {
        const auto file=openAssetFile(filename.c_str());
        if (!file || !expectedSprites || expectedSprites>MaxSprites ||
            std::fseek(file.get(),0,SEEK_END)!=0) return false;
        const long fileBytes=std::ftell(file.get());
        uint32_t header[3];
        std::array<Sprite,MaxSprites> sprites;
        if (fileBytes<0 || std::fseek(file.get(),0,SEEK_SET)!=0 ||
            std::fread(header,sizeof header,1,file.get())!=1 || (header[0]!=0x32524355 && header[0]!=0x33524355) ||
            header[1]!=expectedSprites || !header[2] || header[2]>expectedSprites*MaxTilesPerSprite ||
            std::fread(sprites.data(),sizeof(Sprite),expectedSprites,file.get())!=expectedSprites) return false;
        const bool delta=header[0]==0x33524355;
        unsigned total=0;
        const unsigned firstTile=12+expectedSprites*sizeof(Sprite);
        uint32_t end=firstTile+header[2]*sizeof(Tile);
        if (end>static_cast<uint32_t>(fileBytes)) return false;
        for (unsigned id=0;id<expectedSprites;++id) {
            const auto& sprite=sprites[id];
            if (!sprite.width || !sprite.height || sprite.width>768 || sprite.height>512 ||
                sprite.first!=total || sprite.count>MaxTilesPerSprite || sprite.count>header[2]-total) return false;
            for (unsigned index=0;index<sprite.count;++index) {
                Tile tile;
                if (std::fread(&tile,sizeof tile,1,file.get())!=1 || !valid(tile,sprite) || tile.offset!=end ||
                    (tile.reference && (!delta || tile.reference>total+index)) ||
                    !tile.compressed || tile.compressed>scratchBytes || tile.compressed>fileBytes-end) return false;
                end+=tile.compressed;
            }
            total+=sprite.count;
        }
        if (total!=header[2] || end!=static_cast<uint32_t>(fileBytes)) return false;
        path=filename;
        // Build 078: prefer the lossless UCK1 chain sibling when present.
        chain_=false;stream.reset();
        if (!Perf077::legacy && filename.size()>4 && filename.compare(filename.size()-4,4,".ucr")==0) {
            chainPath_=filename.substr(0,filename.size()-4)+".uck";
            AssetFile probe(ucg_storage::openRawAsset(chainPath_.c_str()));
            chain_=probe && Chain078::openBank(fileSource(probe.get()),expectedSprites,bank_);
        }
        // Build 085: cross-cycle deltas for that chain (field switches on rhythm holes), when present.
        cross_=false;
        if (chain_) {
            crossPath_=filename.substr(0,filename.size()-4)+".ucx";
            AssetFile probe(ucg_storage::openRawAsset(crossPath_.c_str()));
            Chain078::Cross cross;
            cross_=probe && Chain078::openCross(fileSource(probe.get()),bank_,cross);
        }
        spriteCount=expectedSprites;
        tileOffset=firstTile;
        tileCount=header[2];
        bankBytes=static_cast<unsigned>(fileBytes);
        stream.reset();
        return true;
    }

    bool preloadFrames(unsigned first,unsigned count,uint8_t* storage,unsigned capacity) {
        dropPreloadedFrames();
        if (first>=spriteCount || count>spriteCount-first || count>59 || capacity<sizeof(FrameCache)) return false;
        auto& cache=*new(storage) FrameCache{};
        storage+=sizeof cache;
        capacity-=sizeof cache;
        const auto input=openAssetFile(path.c_str());
        auto* file=input.get();
        if (!file || std::fseek(file,12+first*sizeof(Sprite),SEEK_SET)!=0 ||
            std::fread(cache.sprites.data(),sizeof(Sprite),count,file)!=count) return false;
        const unsigned tileStart=cache.sprites[0].first;
        const auto& last=cache.sprites[count-1];
        const unsigned tileEnd=last.first+last.count;
        if (tileStart>=tileEnd || tileEnd>tileCount || tileEnd-tileStart>cache.tiles.size() ||
            std::fseek(file,tileOffset+tileStart*sizeof(Tile),SEEK_SET)!=0 ||
            std::fread(cache.tiles.data(),sizeof(Tile),tileEnd-tileStart,file)!=tileEnd-tileStart) return false;
        const unsigned offset=cache.tiles[0].offset;
        if (offset>bankBytes || offset<tileOffset+tileCount*sizeof(Tile)) return false;
        const unsigned limit=std::min(capacity,bankBytes-offset);
        unsigned bytes=0;
        for (unsigned i=0;i<count;++i) {
            const auto& sprite=cache.sprites[i];
            if (sprite.first<tileStart || sprite.first>tileEnd || sprite.count>tileEnd-sprite.first ||
                sprite.count>MaxTilesPerSprite) return false;
            for (unsigned j=0;j<sprite.count;++j) {
                const auto& tile=cache.tiles[sprite.first-tileStart+j];
                if (!valid(tile,sprite) || tile.reference || tile.offset!=offset+bytes ||
                    !tile.compressed || tile.compressed>limit-bytes) return false;
                bytes+=tile.compressed;
            }
        }
        if (std::fseek(file,offset,SEEK_SET)!=0 || std::fread(storage,1,bytes,file)!=bytes) return false;
        cachedFirst=first;
        cachedCount=count;
        cachedTileStart=tileStart;
        cachedOffset=offset;
        cachedData=storage;
        cachedMetadata=&cache;
        return true;
    }

    void dropPreloadedFrames() { cachedCount=0; }
    bool hasPreloadedFrames() const { return cachedCount!=0; }

    bool prepare(unsigned id,Slot& slot,uint8_t* vram,unsigned capacity,uint8_t* scratch,unsigned scratchBytes,bool cached=false) {
        if (id>=spriteCount || path.empty()) return false;
        if (slot.owner==this && slot.id==id && (!slot.sprite.count || slot.images[0].pixels==vram)) return true;
        if (residentEligible && residentPlaying_ && !residentData_ && !residentTried_) makeResident();
        const Slot previous=slot;
        slot.owner=nullptr;
        ++Perf077::counters.artDecodes;
        Perf077::Timer timer077(Perf077::counters.artUs);
        if (chain_ && !cached && !(id>=cachedFirst && id-cachedFirst<cachedCount))
            return prepareChain(id,slot,previous,vram,capacity,scratch,scratchBytes);
        const bool inMemory=id>=cachedFirst && id-cachedFirst<cachedCount;
        Sprite sprite;
        std::array<Tile,MaxTilesPerSprite> tiles;
        std::FILE* file=nullptr;
        if (inMemory) {
            sprite=cachedMetadata->sprites[id-cachedFirst];
            std::copy_n(cachedMetadata->tiles.data()+sprite.first-cachedTileStart,sprite.count,tiles.data());
        } else {
            if (!stream) stream=openAssetFile(path.c_str());
            file=stream.get();
            if (!file || std::fseek(file,12+id*sizeof(Sprite),SEEK_SET)!=0 ||
                std::fread(&sprite,sizeof sprite,1,file)!=1 || sprite.count>MaxTilesPerSprite ||
                std::fseek(file,tileOffset+sprite.first*sizeof(Tile),SEEK_SET)!=0 ||
                std::fread(tiles.data(),sizeof(Tile),sprite.count,file)!=sprite.count) return false;
        }
        const bool prefetched=!inMemory && readSpritePayload(file,sprite,tiles,scratch,scratchBytes);
        unsigned used=0;
        for (unsigned i=0;i<sprite.count;++i) {
            const auto& tile=tiles[i];
            used=(used+63)&~63u;
            if (!valid(tile,sprite) || used>capacity || tile.bytes>capacity-used) return false;
            auto* pixels=vram+used;
            auto* target=cached?pixels:reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(pixels)|0x40000000u);
            if (inMemory || prefetched) {
                unsigned long size=tile.bytes;
                const auto* source=inMemory?cachedData+(tile.offset-cachedOffset):scratch+(tile.offset-tiles[0].offset);
                if (uncompress(target,&size,source,tile.compressed)!=Z_OK || size!=tile.bytes) return false;
            } else if (!decodeTile(file,tile,sprite.first+i,target,scratch,scratchBytes,!cached)) return false;
            if (cached) sceKernelDcacheWritebackRange(pixels,tile.bytes);
            slot.images[i]={tile,pixels};
            used+=tile.bytes;
        }
        slot.id=id;
        slot.sprite=sprite;
        slot.owner=this;
        return true;
    }

    // A resident bank keeps its memory stream until releaseResident().
    void closeStream() {
        if (!residentData_) stream.reset();
        // Build 085: a card handle of the cross sidecar never outlives the hole (RAM copies stay).
        if (!crossData_) { crossStream_.reset();crossTried_=false; }
    }

private:
    static_assert(sizeof(Sprite)==12 && sizeof(Tile)==28);
    static_assert(sizeof(Sprite)==sizeof(Chain078::Sprite) && sizeof(Tile)==sizeof(Chain078::Tile));
    bool chain_=false;
    bool cross_=false;  // Build 085: <bank>.ucx validated against this chain
    std::string crossPath_;
    // Build 085: the sidecar while the chain is pinned: a RAM copy within the pin budget, else the one
    // card handle kept open (the pinned chain holds none). Opening it costs 17-34 ms on hardware, so it
    // happens when the chain is pinned, never at a field switch.
    AssetFile crossStream_;
    uint8_t* crossData_=nullptr;
    bool crossTried_=false;
    Chain078::Bank bank_{};
    std::string chainPath_;
    uint8_t* residentData_=nullptr;
    uint32_t residentBytes_=0;
    bool residentTried_=false;
    static inline LiveResultArt* residents_[64]{};
    static inline unsigned residentCount_=0,residentCourse_=~0u;
    static inline uint32_t residentUsed_=0;
    static inline bool residentPlaying_=false;

    void releaseResident() {
        if (residentData_) { stream.reset();std::free(residentData_); }
        residentData_=nullptr;residentBytes_=0;residentTried_=false;
        crossStream_.reset();std::free(crossData_);crossData_=nullptr;crossTried_=false;
    }
    // Build 085: called once the chain is pinned. Same pin rules as the chain (budget, heap reserve).
    void attachCross() {
        crossTried_=true;
        if (!cross_ || !residentData_ || crossStream_) return;
        AssetFile input(ucg_storage::openRawAsset(crossPath_.c_str()));
        if (!input || std::fseek(input.get(),0,SEEK_END)!=0) return;
        const long length=std::ftell(input.get());
        if (length<=0) return;
        const uint32_t size=static_cast<uint32_t>(length);
        if (size<=ResidentMaxBank && residentUsed_+size<=ResidentBudget) {
            auto* memory=static_cast<uint8_t*>(std::malloc(size));
            void* reserve=memory?std::malloc(ResidentReserve):nullptr;
            if (reserve) {
                std::free(reserve);
                bool good=std::fseek(input.get(),0,SEEK_SET)==0;
                for (uint32_t at=0;good && at<size;) {
                    const uint32_t chunk=std::min<uint32_t>(size-at,256u*1024u);
                    good=std::fread(memory+at,1,chunk,input.get())==chunk;
                    at+=chunk;
                }
                std::FILE* memoryFile=good?fmemopen(memory,size,"rb"):nullptr;
                if (memoryFile) {
                    crossStream_=AssetFile(memoryFile);crossData_=memory;residentUsed_+=size;
                    ++Perf077::counters.pins;Perf077::counters.pinKb+=size/1024;
                    return;
                }
            }
            std::free(memory);
            ++Perf077::counters.pinRefusals;
        }
        crossStream_=std::move(input);
    }
    void makeResident() {
        residentTried_=true;
        const uint32_t size=chain_?bank_.size:bankBytes;
        if (!size || size>ResidentMaxBank || residentUsed_+size>ResidentBudget || residentCount_==64) {
            ++Perf077::counters.pinRefusals;return;
        }
        const uint32_t start=Perf077::now();
        auto* memory=static_cast<uint8_t*>(std::malloc(size));
        void* reserve=memory?std::malloc(ResidentReserve):nullptr;  // keep headroom for the rest of the game
        if (!reserve) { std::free(memory);++Perf077::counters.pinRefusals;return; }
        std::free(reserve);
        AssetFile input=chain_?AssetFile(ucg_storage::openRawAsset(chainPath_.c_str())):openAssetFile(path.c_str());
        bool good=input && std::fseek(input.get(),0,SEEK_SET)==0;
        for (uint32_t at=0;good && at<size;) {
            const uint32_t chunk=std::min<uint32_t>(size-at,256u*1024u);
            good=std::fread(memory+at,1,chunk,input.get())==chunk;
            at+=chunk;
        }
        std::FILE* memoryFile=good?fmemopen(memory,size,"rb"):nullptr;
        if (!memoryFile) { std::free(memory);++Perf077::counters.pinRefusals;return; }
        stream=AssetFile(memoryFile);
        residentData_=memory;residentBytes_=size;
        residents_[residentCount_++]=this;residentUsed_+=size;
        ++Perf077::counters.pins;Perf077::counters.pinKb+=size/1024;Perf077::counters.pinUs+=Perf077::now()-start;
        if (chain_ && cross_) attachCross();
    }

    static bool fileRead(void* context,uint32_t offset,void* output,uint32_t bytes) {
        auto* file=static_cast<std::FILE*>(context);
        return std::fseek(file,static_cast<long>(offset),SEEK_SET)==0 && std::fread(output,1,bytes,file)==bytes;
    }
    static Chain078::Source fileSource(std::FILE* file,uint32_t size=0) {
        Chain078::Source source;source.read=fileRead;source.ctx=file;source.size=size;
        if (file && !size && std::fseek(file,0,SEEK_END)==0) { const long n=std::ftell(file); if (n>0) source.size=static_cast<uint32_t>(n); }
        return source;
    }
    static uint8_t* uncachedAddress(uint8_t* pixels) {
#ifdef __PSP__
        return reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(pixels)|0x40000000u);
#else
        return pixels;  // host tests: plain memory
#endif
    }
    // UCK1: rebuild sprite `id` in VRAM from the frame the slot already holds
    // (same cycle, fewer than key steps behind) or from the cycle's keyframe.
    // Writes go to the uncached VRAM alias only; the slot is valid only on
    // full success (the caller already cleared slot.owner).
    bool prepareChain(unsigned id,Slot& slot,const Slot& previous,uint8_t* vram,unsigned capacity,
                      uint8_t* scratch,unsigned scratchBytes) {
        if (!stream) stream=AssetFile(ucg_storage::openRawAsset(chainPath_.c_str()));
        auto* file=stream.get();
        if (!file || !bank_.valid) return false;
        const auto source=fileSource(file,bank_.size);
        Chain078::SpriteMeta target;
        if (!Chain078::loadSprite(source,bank_,id,target)) return false;
        const unsigned count=target.sprite.count;
        uint8_t* pixels[Chain078::MaxTiles]{};
        unsigned used=0;
        for (unsigned i=0;i<count;++i) {
            used=(used+63)&~63u;
            if (used>capacity || target.tiles[i].bytes>capacity-used) return false;
            pixels[i]=vram+used;used+=target.tiles[i].bytes;
        }
        const auto sameLayout=[&](const Chain078::SpriteMeta& m) {
            if (m.sprite.count!=count) return false;
            for (unsigned i=0;i<count;++i)
                if (m.tiles[i].bytes!=target.tiles[i].bytes || m.tiles[i].format!=target.tiles[i].format) return false;
            return true;
        };
        const unsigned group=bank_.group,key=bank_.key,cycle=id/group,phase=id%group;
        bool step=previous.owner==this && previous.id<bank_.sprites && previous.id/group==cycle &&
                  previous.sprite.count==count;
        for (unsigned i=0;step && i<count;++i)
            step=previous.images[i].pixels==pixels[i] && previous.images[i].tile.bytes==target.tiles[i].bytes &&
                 previous.images[i].tile.format==target.tiles[i].format;
        unsigned current=step?previous.id%group:0;
        // Build 085: a field switch (rhythm holes) keeps the phase and changes the cycle. The slot still
        // holds the old cycle's frame at these VRAM addresses, so one cross delta from <bank>.ucx turns it
        // into the same phase of the new cycle (27-49 KB for 6-08 instead of a 295,936 B keyframe inflate,
        // 45-60 ms on hardware); the normal steps below then reach the wanted phase. Only while the chain
        // is pinned in RAM; the sidecar was attached then (attachCross), so no file is opened here.
        // Any failure falls through to the keyframe path, which rewrites every tile.
        if (!step && cross_ && residentData_ && !crossStream_ && !crossTried_) attachCross();
        if (!step && crossStream_ && residentData_ && previous.owner==this && previous.id<bank_.sprites &&
            previous.id/group!=cycle && previous.sprite.count==count) {
            const unsigned held=previous.id%group;
            bool same=(phase+group-held)%group<key;
            for (unsigned i=0;same && i<count;++i)
                same=previous.images[i].pixels==pixels[i] && previous.images[i].tile.bytes==target.tiles[i].bytes &&
                     previous.images[i].tile.format==target.tiles[i].format;
            Chain078::SpriteMeta crossMeta;
            if (same && Chain078::loadSprite(source,bank_,cycle*group+held,crossMeta) && sameLayout(crossMeta)) {
                const auto crossSource=fileSource(crossStream_.get());
                Chain078::Cross cross;
                uint32_t crossOffset=0,crossBytes=0;
                if (Chain078::openCross(crossSource,bank_,cross) &&
                    Chain078::loadCross(crossSource,cross,cycle*group+held,previous.id/group,crossOffset,crossBytes) &&
                    crossBytes<=scratchBytes && crossSource.read(crossSource.ctx,crossOffset,scratch,crossBytes)) {
                    uint8_t* targets[Chain078::MaxTiles]{};
                    for (unsigned i=0;i<count;++i) targets[i]=uncachedAddress(pixels[i]);
                    if (Chain078::applyCross(targets,target.tiles,count,scratch,crossBytes)) {
                        step=true;
                        current=held;
                    }
                }
            }
        }
        if (!step || (phase+group-current)%group>=key) {
            const unsigned keyPhase=phase-phase%key;
            Chain078::SpriteMeta keyMeta;
            if (!Chain078::loadSprite(source,bank_,cycle*group+keyPhase,keyMeta) || !sameLayout(keyMeta)) return false;
            for (unsigned i=0;i<count;++i) {
                const auto& record=keyMeta.records[i];
                const uint32_t bytes=target.tiles[i].bytes;
                if (!record.keyBytes || record.keyBytes>scratchBytes ||
                    !source.read(source.ctx,record.keyOffset,scratch,record.keyBytes)) return false;
                unsigned long size=bytes;
                if (bytes<=scratchBytes-record.keyBytes) {
                    // Inflate into the cached scratch tail, then one VRAM copy.
                    auto* staged=scratch+record.keyBytes;
                    if (uncompress(staged,&size,scratch,record.keyBytes)!=Z_OK || size!=bytes) return false;
                    std::memcpy(uncachedAddress(pixels[i]),staged,bytes);
                } else if (uncompress(uncachedAddress(pixels[i]),&size,scratch,record.keyBytes)!=Z_OK || size!=bytes) return false;
            }
            current=keyPhase;
            ++Perf077::counters.chainKeys;
        }
        while (current!=phase) {
            current=(current+1)%group;
            Chain078::SpriteMeta stepMeta;
            if (current==phase) stepMeta=target;
            else if (!Chain078::loadSprite(source,bank_,cycle*group+current,stepMeta) || !sameLayout(stepMeta)) return false;
            const auto& first=stepMeta.records[0];
            const auto& last=stepMeta.records[count-1];
            bool contiguous=last.deltaOffset>=first.deltaOffset;
            for (unsigned i=1;contiguous && i<count;++i)
                contiguous=stepMeta.records[i].deltaOffset==stepMeta.records[i-1].deltaOffset+stepMeta.records[i-1].deltaBytes;
            const uint32_t span=contiguous?last.deltaOffset+last.deltaBytes-first.deltaOffset:0;
            if (contiguous && span<=scratchBytes) {
                if (!source.read(source.ctx,first.deltaOffset,scratch,span)) return false;
                for (unsigned i=0;i<count;++i) {
                    const auto& record=stepMeta.records[i];
                    if (!Chain078::applyDelta(uncachedAddress(pixels[i]),target.tiles[i].bytes,target.tiles[i].format?2:4,
                                              scratch+(record.deltaOffset-first.deltaOffset),record.deltaBytes)) return false;
                }
            } else {
                for (unsigned i=0;i<count;++i) {
                    const auto& record=stepMeta.records[i];
                    if (record.deltaBytes>scratchBytes || !source.read(source.ctx,record.deltaOffset,scratch,record.deltaBytes) ||
                        !Chain078::applyDelta(uncachedAddress(pixels[i]),target.tiles[i].bytes,target.tiles[i].format?2:4,
                                              scratch,record.deltaBytes)) return false;
                }
            }
            ++Perf077::counters.chainSteps;
        }
        std::memcpy(&slot.sprite,&target.sprite,sizeof slot.sprite);
        for (unsigned i=0;i<count;++i) {
            std::memcpy(&slot.images[i].tile,&target.tiles[i],sizeof(Tile));
            slot.images[i].pixels=pixels[i];
        }
        slot.id=id;
        slot.owner=this;
        return true;
    }

    unsigned spriteCount=0,tileOffset=0,tileCount=0,bankBytes=0;
    std::string path;
    AssetFile stream;
    struct FrameCache {
        std::array<Sprite,59> sprites;
        std::array<Tile,59*MaxTilesPerSprite> tiles;
    };
    const FrameCache* cachedMetadata=nullptr;
    const uint8_t* cachedData=nullptr;
    unsigned cachedFirst=0,cachedCount=0,cachedTileStart=0,cachedOffset=0;

    bool readSpritePayload(std::FILE* file,const Sprite& sprite,
                           const std::array<Tile,MaxTilesPerSprite>& tiles,
                           uint8_t* scratch,unsigned capacity) const {
        if (sprite.count<2) return false;
        const unsigned start=tiles[0].offset;
        if (start<tileOffset+tileCount*sizeof(Tile) || start>bankBytes) return false;
        const unsigned limit=std::min(capacity,bankBytes-start);
        unsigned length=0;
        for (unsigned i=0;i<sprite.count;++i) {
            const auto& tile=tiles[i];
            if (tile.reference || !valid(tile,sprite) || tile.offset!=start+length ||
                !tile.compressed || tile.compressed>limit-length) return false;
            length+=tile.compressed;
        }
        return std::fseek(file,start,SEEK_SET)==0 && std::fread(scratch,1,length,file)==length;
    }

    bool readPayload(std::FILE* file,const Tile& tile,uint8_t* scratch,unsigned scratchBytes) const {
        return tile.offset>=tileOffset+tileCount*sizeof(Tile) && tile.offset<=bankBytes &&
               tile.compressed && tile.compressed<=scratchBytes && tile.compressed<=bankBytes-tile.offset &&
               std::fseek(file,tile.offset,SEEK_SET)==0 && std::fread(scratch,tile.compressed,1,file)==1;
    }

    bool decodeTile(std::FILE* file,const Tile& tile,unsigned index,uint8_t* output,
                    uint8_t* scratch,unsigned scratchBytes,bool stageDelta) const {
        if (tile.reference) {
            Tile reference;
            if (tile.reference>index ||
                std::fseek(file,tileOffset+(tile.reference-1)*sizeof(Tile),SEEK_SET)!=0 ||
                std::fread(&reference,sizeof reference,1,file)!=1 || reference.reference ||
                reference.bytes!=tile.bytes || reference.pitch!=tile.pitch || reference.rows!=tile.rows ||
                reference.format!=tile.format) return false;
            auto* const destination=output;
            unsigned stagedBytes=0;
            if (stageDelta && tile.bytes<=scratchBytes) {
                const unsigned prefix=scratchBytes-tile.bytes;
                const uintptr_t outputAddress=reinterpret_cast<uintptr_t>(output)&~uintptr_t(0x40000000u);
                const uintptr_t scratchAddress=reinterpret_cast<uintptr_t>(scratch)&~uintptr_t(0x40000000u);
                const bool separate=outputAddress<scratchAddress?scratchAddress-outputAddress>=tile.bytes:
                    outputAddress-scratchAddress>=scratchBytes;
                if (separate && reference.compressed<=prefix && tile.compressed<=prefix-reference.compressed) {
                    // Reconstruct in the existing cached scratch tail, then write VRAM once.
                    output=scratch+prefix;
                    scratchBytes=prefix;
                    stagedBytes=tile.bytes;
                }
            }
            if (!readPayload(file,reference,scratch,scratchBytes)) return false;
            unsigned long bytes=reference.bytes;
            if (uncompress(output,&bytes,scratch,reference.compressed)!=Z_OK || bytes!=reference.bytes)
                return false;
            if (!readPayload(file,tile,scratch,scratchBytes)) return false;
            if (tile.bytes<=scratchBytes-tile.compressed) {
                auto* difference=scratch+tile.compressed;
                unsigned long bytes=tile.bytes,packedBytes=tile.compressed;
                if (uncompress2(difference,&bytes,scratch,&packedBytes)!=Z_OK ||
                    bytes!=tile.bytes || packedBytes!=tile.compressed) return false;
                for (unsigned i=0;i<tile.bytes;++i) output[i]+=difference[i];
                if (stagedBytes) std::memcpy(destination,output,stagedBytes);
                return true;
            }
            const bool decoded=addDelta(output,tile.bytes,scratch,tile.compressed);
            if (decoded && stagedBytes) std::memcpy(destination,output,stagedBytes);
            return decoded;
        }
        if (!readPayload(file,tile,scratch,scratchBytes)) return false;
        unsigned long bytes=tile.bytes;
        return uncompress(output,&bytes,scratch,tile.compressed)==Z_OK && bytes==tile.bytes;
    }

    static bool addDelta(uint8_t* output,unsigned size,uint8_t* packed,unsigned bytes) {
        z_stream stream{};
        if (inflateInit(&stream)!=Z_OK) return false;
        stream.next_in=packed;
        stream.avail_in=bytes;
        uint8_t buffer[2048];
        unsigned used=0;
        int status=Z_OK;
        while (status==Z_OK) {
            stream.next_out=buffer;
            stream.avail_out=sizeof buffer;
            status=inflate(&stream,Z_NO_FLUSH);
            const unsigned count=sizeof buffer-stream.avail_out;
            if (count>size-used || (!count && status==Z_OK)) break;
            for (unsigned i=0;i<count;++i) output[used+i]+=buffer[i];
            used+=count;
        }
        const bool ok=status==Z_STREAM_END && used==size && !stream.avail_in;
        inflateEnd(&stream);
        return ok;
    }

    static bool valid(const Tile& tile,const Sprite& sprite) {
        if (tile.format>1 || !tile.width || !tile.height || tile.width>256 || tile.height>256 ||
            tile.x+tile.width>sprite.width || tile.y+tile.height>sprite.height) return false;
        const unsigned bpp=tile.format?2:4;
        return tile.pitch>=tile.width && tile.pitch<=256 && (tile.pitch*bpp)%16==0 &&
               tile.rows>=tile.height && tile.rows<=256 && tile.rows%8==0 &&
               tile.bytes==static_cast<uint32_t>(tile.pitch*tile.rows*bpp);
    }
};
