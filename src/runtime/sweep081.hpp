#pragma once
// Build 081 diagnostic sweep (compiled only with -DUCG_SWEEP). Runs from
// ms0:/PSP/GAME/UCGSWEEP/EBOOT.PBP, reads the game assets of UCG054, keeps all
// state (settings, logs) in its own folder and refuses every write elsewhere:
// file opens with write flags, remove/rename/mkdir/rmdir, and Saved Data Utility
// create/write. The owner's saves and files can only be read.
#ifdef UCG_SWEEP
#include <cstdio>
#include <cstring>
#include <pspiofilemgr.h>
#include <psputility.h>

namespace Sweep081 {
inline constexpr const char* StateDir="ms0:/PSP/GAME/UCGSWEEP/";
inline constexpr const char* AssetExe="ms0:/PSP/GAME/UCG054/EBOOT.PBP";
inline constexpr int Denied=static_cast<int>(0x80010001u);  // EPERM
inline unsigned deniedOpens=0,deniedOps=0,deniedSaves=0,restarts=0;

inline bool ownPath(const char* path) {
    if (!path) return false;
    const size_t n=std::strlen(StateDir);
    if (std::strstr(path,"..")) return false;
    // The folder itself (no trailing slash) or anything inside it.
    return std::strncmp(path,StateDir,n)==0 || (std::strncmp(path,StateDir,n-1)==0 && path[n-1]==0);
}
inline bool writes(int flags) {
    // PSP_O_RDONLY is 1 and PSP_O_RDWR is 3: test the WRONLY bit, never RDWR as a mask.
    return (flags&PSP_O_WRONLY) || (flags&(PSP_O_CREAT|PSP_O_TRUNC|PSP_O_APPEND));
}
inline void log(const char* path,const char* event,unsigned course,unsigned a=0,unsigned b=0) {
    if (std::FILE* f=std::fopen(path,"a")) {
        std::fprintf(f,"build=081s event=sweep_%s course=%u a=%u b=%u denied_opens=%u denied_ops=%u denied_saves=%u restarts=%u\n",
                     event,course,a,b,deniedOpens,deniedOps,deniedSaves,restarts);
        std::fclose(f);
    }
}
}

extern "C" {
int __real_sceIoRemove(const char*);
int __real_sceIoRename(const char*,const char*);
int __real_sceIoMkdir(const char*,SceMode);
int __real_sceIoRmdir(const char*);
int __real_sceUtilitySavedataInitStart(SceUtilitySavedataParam*);
int __wrap_sceIoRemove(const char* p){if(!Sweep081::ownPath(p)){++Sweep081::deniedOps;return Sweep081::Denied;}return __real_sceIoRemove(p);}
int __wrap_sceIoRename(const char* a,const char* b){if(!Sweep081::ownPath(a)||!Sweep081::ownPath(b)){++Sweep081::deniedOps;return Sweep081::Denied;}return __real_sceIoRename(a,b);}
int __wrap_sceIoMkdir(const char* p,SceMode m){if(!Sweep081::ownPath(p)){++Sweep081::deniedOps;return Sweep081::Denied;}return __real_sceIoMkdir(p,m);}
int __wrap_sceIoRmdir(const char* p){if(!Sweep081::ownPath(p)){++Sweep081::deniedOps;return Sweep081::Denied;}return __real_sceIoRmdir(p);}
// Only list (12), read (15) and size (22) requests reach the utility.
int __wrap_sceUtilitySavedataInitStart(SceUtilitySavedataParam* p){
    const int mode=p?static_cast<int>(p->mode):-1;
    if(mode!=12 && mode!=15 && mode!=22){++Sweep081::deniedSaves;return Sweep081::Denied;}
    return __real_sceUtilitySavedataInitStart(p);
}
}
#endif
