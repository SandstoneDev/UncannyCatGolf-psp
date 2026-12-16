#pragma once
// Build 078r P7: lossless T8 form of a swizzled RGBA8888 texture.
// Colours are compared as exact 32-bit values; the palette keeps at most 256
// of them, so every texel the GE looks up through the CLUT is the identical
// 32-bit value it would have read from the 8888 texture. A 257th colour stops
// the conversion and the caller keeps the 8888 texture.
// Swizzle layout (same as credits_composite057.hpp): 8 rows per band, 16-byte
// blocks; 8888 block = 4 texels x 8 rows, T8 block = 16 texels x 8 rows.
#include <cstdint>
#include <cstring>

namespace TextureT8078 {
struct Palette {
    uint32_t colors[256]{};
    unsigned count=0;
    uint32_t keys[512]{};
    uint16_t slots[512]{};  // index+1, 0 = empty
    // Index of `color`, adding it if new; -1 when it would be the 257th colour.
    int find(uint32_t color) {
        for (unsigned h=(color*2654435761u)>>23;;h=(h+1)&511u) {
            if (!slots[h]) {
                if (count==256) return -1;
                keys[h]=color;colors[count]=color;slots[h]=static_cast<uint16_t>(++count);
                return static_cast<int>(count-1);
            }
            if (keys[h]==color) return slots[h]-1;
        }
    }
};

// `count` texels of one 8-row band of a swizzled 8888 texture `width` texels
// wide, starting at texel `first` of the band in file (memory) order, written
// as indices into the same band of the swizzled T8 texture (`band` = 8*width bytes).
inline bool convertTexels(const uint32_t* source,unsigned first,unsigned count,unsigned width,
                          uint8_t* band,Palette& palette) {
    for (unsigned i=0;i<count;++i) {
        const unsigned q=first+i,row=(q%32)/4,x=(q/32)*4+q%4;
        const int index=palette.find(source[i]);
        if (index<0) return false;
        band[(x/16)*128+row*16+x%16]=static_cast<uint8_t>(index);
    }
    (void)width;
    return true;
}
}
