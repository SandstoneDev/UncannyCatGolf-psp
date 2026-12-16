#pragma once
// Build 078r P5: CPU shadow of the texture state already written into the
// current GE list, fed by the linker wraps in main.cpp (sceGuTexMode/TexImage
// record it; sceGuStart, CLUT changes and raw sceGuSendCommand* clear it).
// setStaticTexture078() uses it to skip re-sending TexMode+TexImage(+TFLUSH)
// for a texture that is bound right now and whose pixels cannot change inside
// a frame (fonts, actor atlas). The first bind of every list is always sent.
#include "perf077.hpp"

namespace GuState078 {
struct Texture {
    bool modeValid=false,imageValid=false;
    int format=0,maxmips=0,mc=0,swizzle=0;
    int width=0,height=0,tbw=0;
    const void* pointer=nullptr;
};
inline Texture texture;

inline void invalidate() { texture.modeValid=texture.imageValid=false; }

// Build 078r P7: last CLUT mode/load written to the list, so a temporary CLUT
// change (T8 Earthbound background) can put the previous one back exactly.
struct Clut {
    bool modeValid=false,loadValid=false;
    unsigned cpsm=0,shift=0,mask=0,csa=0;
    int blocks=0;
    const void* pointer=nullptr;
};
inline Clut clut;
inline void clutMode(unsigned cpsm,unsigned shift,unsigned mask,unsigned csa) {
    clut.cpsm=cpsm;clut.shift=shift;clut.mask=mask;clut.csa=csa;clut.modeValid=true;
}
inline void clutLoad(int blocks,const void* pointer) { clut.blocks=blocks;clut.pointer=pointer;clut.loadValid=true; }
inline void clutUnknown() { clut.modeValid=clut.loadValid=false; }
inline void mode(int format,int maxmips,int mc,int swizzle) {
    texture.format=format;texture.maxmips=maxmips;texture.mc=mc;texture.swizzle=swizzle;
    texture.modeValid=true;
}
inline void image(int mipmap,int width,int height,int tbw,const void* pointer) {
    if (mipmap!=0) { invalidate(); return; }
    texture.width=width;texture.height=height;texture.tbw=tbw;texture.pointer=pointer;
    texture.imageValid=true;
}
// True when the list already has exactly setTexture(format,width,height,pointer)
// bound: TexMode(format,0,0,1) and level-0 TexImage(width,height,tbw=width,pointer).
inline bool bound(int format,int width,int height,const void* pointer) {
    const auto& t=texture;
    return !Perf077::legacy && t.modeValid && t.imageValid && t.format==format && t.maxmips==0 && t.mc==0 &&
           t.swizzle==1 && t.width==width && t.height==height && t.tbw==width && t.pointer==pointer;
}
}
