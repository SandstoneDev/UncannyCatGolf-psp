#pragma once
// Build 078r P4: consecutive GU_SPRITES drawn with the same GE state merged
// into one sceGuDrawArray. The vertices, their order and the GE state are the
// same as one-call-per-sprite, and the GE draws a sprite list pair by pair in
// order, so the pixels are identical; only PRIM/BASE/VTYPE commands, the
// sceGuGetMemory jumps and the per-draw stall-address syscalls go away.
//
// Rule for callers: while a batch holds sprites, issue NO other GU command
// (texture, CLUT, blend, scissor, another draw). Call flush() first. The
// destructor flushes. Display-list chunks are reserved per min(expected,64);
// a flush() in the middle of a chunk wastes its unused tail, so a caller that
// flushes between runs passes each run's exact length to expect(). storage-legacy077.flag (Perf077::legacy) restores one
// draw per sprite for same-binary A/B.
// Needs TextureVertex (main.cpp) and pspgu.h before inclusion.
#include "perf077.hpp"

class SpriteBatch078 {
public:
    // `expected` = upper bound of sprites this batch may receive; it only sizes
    // the display-list chunks (min(expected,Chunk) per chunk).
    explicit SpriteBatch078(unsigned expected=Chunk) : remaining(expected?expected:1) {}
    SpriteBatch078(const SpriteBatch078&)=delete;
    SpriteBatch078& operator=(const SpriteBatch078&)=delete;
    ~SpriteBatch078() { flush(); }

    void add(const TextureVertex& topLeft,const TextureVertex& bottomRight) {
        if (!pending) {
            capacity=Perf077::legacy?1u:(remaining<Chunk?remaining:Chunk);
            if (!capacity) capacity=1;
            vertices=static_cast<TextureVertex*>(sceGuGetMemory(2*capacity*sizeof(TextureVertex)));
        }
        vertices[2*pending]=topLeft;
        vertices[2*pending+1]=bottomRight;
        ++pending;
        if (remaining) --remaining;
        if (pending==capacity) flush();
    }

    // Re-size the next chunk for a new run (e.g. the labels of one tag), so
    // short runs do not each reserve a whole Chunk of display list.
    void expect(unsigned sprites) { remaining=sprites?sprites:1; }

    void flush() {
        if (!pending) return;
        sceGuDrawArray(GU_SPRITES,GU_TEXTURE_32BITF|GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,
                       2*pending,nullptr,vertices);
        pending=0;
    }

private:
    static constexpr unsigned Chunk=64;
    TextureVertex* vertices=nullptr;
    unsigned remaining=0,pending=0,capacity=0;
};
