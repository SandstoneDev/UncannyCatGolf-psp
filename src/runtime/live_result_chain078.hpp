#pragma once
// Build 078: UCK1 lossless frame chain (see performance-078/uck_encode.py).
// Host-compilable: no PSP headers, I/O through a caller-provided Source.
// Every sprite decodes byte-identically to the UCR bank it was made from.
#include <cstdint>
#include <cstring>
#include <zlib.h>

namespace Chain078 {
struct Sprite { int16_t x,y; uint16_t width,height,first,count; };
struct Tile { uint16_t x,y,width,height,pitch,rows,format,reference; uint32_t offset,compressed,bytes; };
struct Record { uint32_t keyOffset,keyBytes,deltaOffset,deltaBytes; };
static_assert(sizeof(Sprite)==12 && sizeof(Tile)==28 && sizeof(Record)==16,"UCK1 layout");
constexpr unsigned MaxTiles=4,HeaderBytes=28;

// read(ctx, offset, out, bytes) must fill exactly `bytes` or return false.
struct Source { bool (*read)(void*,uint32_t,void*,uint32_t)=nullptr; void* ctx=nullptr; uint32_t size=0; };

struct Bank {
    uint32_t sprites=0,tiles=0,group=0,key=0,tilesOffset=0,recordsOffset=0,payloadOffset=0,size=0;
    bool valid=false;
};

inline bool openBank(const Source& in,uint32_t expectedSprites,Bank& bank) {
    bank=Bank{};
    unsigned char h[HeaderBytes];
    if (!in.read || in.size<HeaderBytes || !in.read(in.ctx,0,h,HeaderBytes) || std::memcmp(h,"UCK1",4)) return false;
    uint32_t w[6];std::memcpy(w,h+4,sizeof w);
    const uint32_t version=w[0],sprites=w[1],tiles=w[2],group=w[3],key=w[4],records=w[5];
    if (version!=1 || !sprites || sprites!=expectedSprites || !tiles || tiles>sprites*MaxTiles ||
        !group || sprites%group || !key || key>group) return false;
    const uint64_t tilesOffset=HeaderBytes+uint64_t(sprites)*sizeof(Sprite);
    const uint64_t payload=tilesOffset+uint64_t(tiles)*sizeof(Tile)+uint64_t(tiles)*sizeof(Record);
    if (records!=tilesOffset+uint64_t(tiles)*sizeof(Tile) || payload>in.size) return false;
    bank={sprites,tiles,group,key,static_cast<uint32_t>(tilesOffset),records,static_cast<uint32_t>(payload),in.size,true};
    return true;
}

struct SpriteMeta { Sprite sprite{}; Tile tiles[MaxTiles]{}; Record records[MaxTiles]{}; };

inline bool tileValid(const Tile& t,const Sprite& s) {
    if (t.format>1 || !t.width || !t.height || t.width>256 || t.height>256 || t.reference ||
        t.x+t.width>s.width || t.y+t.height>s.height) return false;
    const unsigned bpp=t.format?2:4;
    return t.pitch>=t.width && t.pitch<=256 && (t.pitch*bpp)%16==0 && t.rows>=t.height && t.rows<=256 &&
           t.rows%8==0 && t.bytes==uint32_t(t.pitch)*t.rows*bpp;
}

inline bool loadSprite(const Source& in,const Bank& bank,unsigned id,SpriteMeta& m) {
    if (!bank.valid || id>=bank.sprites ||
        !in.read(in.ctx,HeaderBytes+id*sizeof(Sprite),&m.sprite,sizeof m.sprite)) return false;
    const auto& s=m.sprite;
    if (!s.count || s.count>MaxTiles || s.first>bank.tiles || s.count>bank.tiles-s.first ||
        !s.width || !s.height || s.width>768 || s.height>512) return false;
    if (!in.read(in.ctx,bank.tilesOffset+s.first*sizeof(Tile),m.tiles,s.count*sizeof(Tile)) ||
        !in.read(in.ctx,bank.recordsOffset+s.first*sizeof(Record),m.records,s.count*sizeof(Record))) return false;
    for (unsigned i=0;i<s.count;++i) {
        const auto& r=m.records[i];
        if (!tileValid(m.tiles[i],s) || r.deltaBytes<4 || r.deltaOffset<bank.payloadOffset ||
            r.deltaOffset>bank.size || r.deltaBytes>bank.size-r.deltaOffset ||
            (r.keyBytes && (r.keyOffset<bank.payloadOffset || r.keyOffset>bank.size || r.keyBytes>bank.size-r.keyOffset)))
            return false;
    }
    return true;
}

// Writes the changed pixels of one tile; only writes inside [dst, dst+bytes).
// The block must be consumed exactly (runs + literals == blockBytes).
inline bool applyDelta(uint8_t* dst,uint32_t bytes,unsigned bpp,const uint8_t* block,uint32_t blockBytes) {
    if (blockBytes<4) return false;
    uint32_t runs;std::memcpy(&runs,block,4);
    if (runs>(blockBytes-4)/4) return false;
    const uint8_t* table=block+4;
    const uint8_t* literal=table+4*runs;
    uint32_t remaining=blockBytes-4-4*runs,position=0;
    for (uint32_t r=0;r<runs;++r) {
        uint16_t skip,copy;std::memcpy(&skip,table+4*r,2);std::memcpy(&copy,table+4*r+2,2);
        const uint32_t skipBytes=uint32_t(skip)*bpp,copyBytes=uint32_t(copy)*bpp;
        if (skipBytes>bytes-position) return false;
        position+=skipBytes;
        if (copyBytes>bytes-position || copyBytes>remaining) return false;
        std::memcpy(dst+position,literal,copyBytes);
        position+=copyBytes;literal+=copyBytes;remaining-=copyBytes;
    }
    return remaining==0;
}

// Build 085: UCX1 sidecar (<bank>.ucx, uck2_encode.py) with cross-cycle deltas for one UCK1 chain.
// Rhythm holes switch the field to another cycle at the same phase; the old cycle's frame is already
// in VRAM, so one delta "cycle a, phase p -> cycle b, phase p" replaces the keyframe inflate. The chain
// itself stays the unchanged UCK1 file, so it still fits the RAM pin budget (LiveResultArt).
// Layout: "UCX1", u32 version=1, sprites, group, chain file size, table offset (=24); table
// [sprite][cycle] -> u32 offset, u32 bytes (0 = none); a block holds, per tile, u32 size + a delta
// block in the applyDelta format.
constexpr unsigned CrossHeaderBytes=24;
struct Cross { uint32_t sprites=0,group=0,cycles=0,size=0; bool valid=false; };

inline bool openCross(const Source& in,const Bank& bank,Cross& cross) {
    cross=Cross{};
    unsigned char h[CrossHeaderBytes];
    if (!bank.valid || !in.read || in.size<CrossHeaderBytes || !in.read(in.ctx,0,h,CrossHeaderBytes) ||
        std::memcmp(h,"UCX1",4)) return false;
    uint32_t w[5];std::memcpy(w,h+4,sizeof w);
    if (w[0]!=1 || w[1]!=bank.sprites || w[2]!=bank.group || w[3]!=bank.size || w[4]!=CrossHeaderBytes) return false;
    const uint64_t blocks=CrossHeaderBytes+uint64_t(bank.sprites)*(bank.sprites/bank.group)*8;
    if (blocks>in.size) return false;
    cross.sprites=bank.sprites;cross.group=bank.group;cross.cycles=bank.sprites/bank.group;
    cross.size=in.size;cross.valid=true;
    return true;
}

// The block that turns sprite `target`'s phase in cycle `sourceCycle` into `target`.
inline bool loadCross(const Source& in,const Cross& cross,unsigned target,unsigned sourceCycle,uint32_t& offset,uint32_t& bytes) {
    offset=bytes=0;
    if (!cross.valid || target>=cross.sprites || sourceCycle>=cross.cycles || sourceCycle==target/cross.group) return false;
    uint32_t entry[2];
    const uint64_t at=CrossHeaderBytes+(uint64_t(target)*cross.cycles+sourceCycle)*8;
    if (!in.read(in.ctx,static_cast<uint32_t>(at),entry,sizeof entry)) return false;
    const uint64_t blocks=CrossHeaderBytes+uint64_t(cross.sprites)*cross.cycles*8;
    if (entry[1]<8 || entry[0]<blocks || entry[0]>cross.size || entry[1]>cross.size-entry[0]) return false;
    offset=entry[0];bytes=entry[1];
    return true;
}

// Applies one cross block to `count` tiles; it must be consumed exactly. On failure some tiles may be
// written; the caller then rebuilds the sprite from its keyframe, which rewrites every tile.
inline bool applyCross(uint8_t* const* dst,const Tile* tiles,unsigned count,const uint8_t* block,uint32_t blockBytes) {
    uint32_t at=0;
    for (unsigned i=0;i<count;++i) {
        if (blockBytes-at<4) return false;
        uint32_t size;std::memcpy(&size,block+at,4);at+=4;
        if (size>blockBytes-at || !applyDelta(dst[i],tiles[i].bytes,tiles[i].format?2:4,block+at,size)) return false;
        at+=size;
    }
    return at==blockBytes;
}
} // namespace Chain078
